// Standalone host regression tests. Run scripts/test_vehicle_shape.ps1.
#include <Arduino.h>
#include "AutoCalibrator.h"
// Inspect extraction with controlled captured waveforms, without changing the
// production API or substituting the classifier/feature extraction code.
#define private public
#include "VehicleDetector.h"
#undef private
#include <cassert>
#include <limits>
#include <vector>
#include <string>
#include <cstdio>

static std::vector<std::string> messages;
void wsSend(const char *) {}
void mqttPublishEvent(const char *) {}
static void capture(const char *s) { messages.emplace_back(s); }

static float profile(float t, bool articulated)
{
    float edge = fminf(1.0f, fminf(t, 1.0f - t) / 0.12f);
    float body = 0.95f + 0.05f * cosf(6.2831853f * t);
    if (articulated) body *= 1.0f - 0.93f * expf(-powf((t - 0.48f) / 0.10f, 4.0f));
    return fmaxf(0.0f, edge * body);
}

static EventResult event(VehicleDetector &d, int n, bool articulated,
                         float len = 14.0f, float amplitude = 0.02f,
                         bool reverse = false)
{
    EventResult ev{};
    d.signal_cnt_ = n;
    d.ev_start_us_ = 1000000;
    d.ev_peak_us_ = d.ev_start_us_;
    d.ev_peak_dev_ = 0;
    d.waveform_incomplete_ = false;
    for (int i = 0; i < n; ++i) {
        float t = (float)i / (n - 1);
        d.signal_[i] = amplitude * profile(reverse ? 1.0f - t : t, articulated);
        if (d.signal_[i] > d.ev_peak_dev_) {
            d.ev_peak_dev_ = d.signal_[i];
            d.ev_peak_us_ = d.ev_start_us_ + i * 5000;
        }
    }
    d.extract_features(d.ev_start_us_ + n * 5000, ev);
    ev.estimated_length_m = len;
    ev.spatial_speed_ms = 20;
    return ev;
}

static void expect(VehicleDetector &d, EventResult &e, const char *label)
{
    d.classify(e);
    if (strcmp(e.vehicle_class, label)) {
        fprintf(stderr, "Expected %s got %s (peaks=%d valley=%f width=%f continuity=%f)\n",
                label, e.vehicle_class, e.num_peaks, e.shape.valley_depth,
                e.shape.valley_width, e.shape.continuity);
        abort();
    }
}

static void extraction_regressions(VehicleDetector &d)
{
    EventResult ev = event(d, 240, false);
    // A single broad flat roof must not be counted repeatedly as axles.
    for (int i = 0; i < 240; ++i)
        d.signal_[i] = i >= 20 && i < 220 ? 0.02f : 0.0f;
    d.ev_peak_dev_ = 0.02f;
    d.ev_peak_us_ = d.ev_start_us_ + 20 * 5000;
    d.extract_features(2200000, ev);
    assert(ev.num_peaks == 1);
    ev.estimated_length_m = 14;
    ev.spatial_speed_ms = 20;
    expect(d, ev, "Bus");

    // Small ripples atop one body should not acquire prominence from the
    // distant quiet endpoints past a taller neighbouring peak.
    for (int i = 0; i < 240; ++i)
        d.signal_[i] = i >= 20 && i < 220 ?
            0.018f + 0.001f * cosf(i * 0.2f) : 0;
    d.signal_[120] = 0.02f;
    d.ev_peak_us_ = d.ev_start_us_ + 120 * 5000;
    d.extract_features(2200000, ev);
    assert(ev.num_peaks == 1);

    for (int count : {0, -1, EventResult::MAX_EVENT_SIGNAL + 1}) {
        d.signal_cnt_ = count;
        d.extract_features(2200000, ev);
        expect(d, ev, "Unknown");
        assert(ev.sample_count == 0 && ev.num_peaks == 0);
        assert(ev.energy == 0 && ev.estimated_length_m == 0);
    }
    ev = event(d, 240, false);
    d.signal_[100] = std::numeric_limits<float>::quiet_NaN();
    d.extract_features(2200000, ev);
    expect(d, ev, "Unknown");
    assert(ev.sample_count == 0 && isfinite(ev.energy));

    ev = event(d, 240, false);
    ev.peak_dev = 0;
    expect(d, ev, "Unknown");
    ev = event(d, 240, false);
    ev.energy = std::numeric_limits<float>::quiet_NaN();
    expect(d, ev, "Unknown");
    ev = event(d, 240, false);
    ev.shape.valley_left_energy = std::numeric_limits<float>::quiet_NaN();
    d.classify(ev);
    assert(strcmp(ev.vehicle_class, "Bus") != 0);
    ev = event(d, 240, false);
    ev.shape.energy_middle = 2;
    d.classify(ev);
    assert(strcmp(ev.vehicle_class, "Bus") != 0);

    // Two real, equal-height lobes with a deep saddle remain two peaks.
    ev = event(d, 240, false);
    for (int i = 0; i < 240; ++i)
        d.signal_[i] = (i >= 20 && i < 90) || (i >= 130 && i < 220) ? 0.02f : 0;
    d.ev_peak_dev_ = 0.02f;
    d.ev_peak_us_ = d.ev_start_us_ + 20 * 5000;
    d.extract_features(2200000, ev);
    assert(ev.num_peaks == 2);
    assert(fabsf(ev.peak_distance_ms - 600.0f) < 0.01f);

    // A shallow saddle between equal-height lobes is not a separate body.
    for (int i = 90; i < 130; ++i) d.signal_[i] = 0.019f;
    d.extract_features(2200000, ev);
    assert(ev.num_peaks == 1);

    // Unsigned timestamp wrap is legitimate; a peak outside the event is not.
    event(d, 240, false);
    d.ev_start_us_ = UINT32_MAX - 100000;
    d.ev_peak_us_ = d.ev_start_us_ + 600000;
    d.extract_features(d.ev_start_us_ + 1200000, ev);
    assert(ev.sample_count == 240 && ev.duration_ms == 1200);
    assert(ev.rise_ms == 600 && ev.decay_ms == 600);
    d.ev_peak_us_ = d.ev_start_us_ + 1300000;
    d.extract_features(d.ev_start_us_ + 1200000, ev);
    expect(d, ev, "Unknown");

    // Invalid assumed speed must not become a fabricated minimum-length car.
    VehicleDetector single("S1C1");
    event(single, 240, false);
    single.cfg_.default_speed_kmh = std::numeric_limits<float>::quiet_NaN();
    single.extract_features(2200000, ev);
    assert(ev.estimated_length_m == 0 && ev.spatial_speed_ms == 0);
}

static void feed_regression()
{
    DetectorConfig cfg;
    cfg.warmup_samples = 5;
    cfg.calib_samples = 40;
    cfg.smoothing_alpha = 1;
    cfg.confirm_samples = 2;
    VehicleDetector detector("S1C0", cfg);
    detector.setDualLoopMode(true);
    EventResult ev{};
    uint32_t tick = 0;
    for (int i = 0; i < 100; ++i, ++tick)
        assert(!detector.feed(100000, tick * 5000, ev));
    int events = 0;
    // Baseline entry requires confirm_samples consecutive rising samples.
    assert(!detector.feed(105000, tick++ * 5000, ev));
    for (int i = 0; i < 100; ++i, ++tick)
        if (detector.feed(110000, tick * 5000, ev)) ++events;
    for (int i = 0; i < 20; ++i, ++tick)
        if (detector.feed(100000, tick * 5000, ev)) ++events;
    if (events != 1 || ev.num_peaks != 1)
        fprintf(stderr, "feed: events=%d peaks=%d baseline=%f state=%d samples=%u\n",
            events, ev.num_peaks, detector.baseline(), (int)detector.state_, ev.sample_count);
    assert(events == 1 && ev.num_peaks == 1);
    assert(ev.shape.valid && !ev.shape.truncated);
}

int main()
{
    VehicleDetector d("S1C0");
    d.setDualLoopMode(true);
    extraction_regressions(d);
    feed_regression();
    EventResult bus = event(d, 240, false);
    assert(bus.shape.valid && bus.shape.continuity > 0.95f);
    assert(fabsf(bus.shape.energy_front + bus.shape.energy_middle + bus.shape.energy_rear - 1) < 1e-5f);
    expect(d, bus, "Bus");
    EventResult truck = event(d, 240, true);
    assert(truck.shape.valley_depth > 0.55f && truck.shape.valley_width > 0.04f);
    expect(d, truck, "Truck4+");
    // Reclassifying an older queued event must not inspect the newer waveform.
    d.reclassify(bus);
    assert(strcmp(bus.vehicle_class, "Bus") == 0);
    d.classifyHybrid(bus);
    assert(strcmp(bus.vehicle_class, "Bus") == 0);
    d.classifyHybrid(truck);
    assert(strcmp(truck.vehicle_class, "Truck4+") == 0);

    for (int n : {80, 160, 480}) {
        for (float gain : {0.002f, 0.02f, 0.2f}) {
            EventResult a = event(d, n, false, 14, gain);
            EventResult b = event(d, n, true, 14, gain, true);
            expect(d, a, "Bus");
            expect(d, b, "Truck4+");
            assert(fabsf(b.shape.valley_depth - truck.shape.valley_depth) < 0.05f);
        }
    }
    for (float len : {9.0f, 10.0f, 12.0f, 14.0f, 15.5f}) {
        EventResult missing = bus;
        missing.estimated_length_m = len;
        missing.shape = VehicleShape{};
        d.classify(missing);
        assert(strcmp(missing.vehicle_class, "Bus") != 0);
    }
    EventResult car = event(d, 160, false, 3.0f);
    expect(d, car, "Car");
    EventResult tooLong = event(d, 240, false, 16.0f);
    d.classify(tooLong);
    assert(strcmp(tooLong.vehicle_class, "Bus") != 0);
    EventResult manyPeaks = bus;
    manyPeaks.num_peaks = 5;
    d.classify(manyPeaks);
    assert(strcmp(manyPeaks.vehicle_class, "Bus") != 0);

    float bad[64] = {};
    assert(!VehicleDetector::extractVehicleShape(bad, 64, true).valid);
    bad[32] = std::numeric_limits<float>::quiet_NaN();
    assert(!VehicleDetector::extractVehicleShape(bad, 64, true).valid);
    assert(!VehicleDetector::extractVehicleShape(nullptr, 64, true).valid);
    assert(!VehicleDetector::extractVehicleShape(bad, 8, true).valid);
    assert(!VehicleDetector::extractVehicleShape(bad, 769, true).valid);
    VehicleShape cut = VehicleDetector::extractVehicleShape(bad, 64, false);
    assert(!cut.valid && cut.truncated);

    event(d, 240, false);
    d.signal_[120] = 0; // one-sample noise dropout must not suggest articulation
    VehicleShape narrow = VehicleDetector::extractVehicleShape(d.signal_, 240, true);
    assert(narrow.valid && narrow.valley_depth < 0.55f);
    d.waveform_incomplete_ = true;
    EventResult partial = bus;
    partial.estimated_length_m = 123;
    partial.spectral_flatness = 99;
    d.extract_features(2200000, partial);
    assert(!partial.shape.valid && partial.shape.truncated);
    assert(partial.estimated_length_m == 0 && partial.spectral_flatness == 0);
    partial.estimated_length_m = 14;
    d.classify(partial);
    assert(strcmp(partial.vehicle_class, "Bus") != 0);

    messages.clear();
    reportEvent(bus, capture);
    assert(messages.size() >= 2);
    assert(messages[0].find("EVENT_SHAPE|S1C0|start_us:") == 0);
    assert(messages[0].find("|valid:1") != std::string::npos);
    assert(messages[0].find("|class:Bus") != std::string::npos);
    assert(messages[0].size() < 448);
    puts("PASS: extraction, Bus/Truck4+, gain/duration/reversal, event ownership, invalid/truncated data, reporting");
}
