// ============================================================
// VehicleDetector.cpp  —  v5.2 Implementation
// ============================================================
#include "VehicleDetector.h"
#include "MqttHandler.h" // Include the new header
#include "config.h"

#include "VehicleRF.h"
#include <math.h>
// ============================================================
// Feature flag
// ============================================================
bool send_full_event_features = true;

// ============================================================
// Constructor
// ============================================================
VehicleDetector::VehicleDetector(const char *id, DetectorConfig cfg)
/** @brief Implements the cfg  operation. */
    : cfg_(cfg)
{
    strncpy(id_, id, sizeof(id_) - 1);
    id_[sizeof(id_) - 1] = '\0';
    AutoCalibConfig auto_cfg = calibrator_.getConfig();
    auto_cfg.calibration_samples = cfg_.calib_samples ? cfg_.calib_samples : 1;
    auto_cfg.baseline_alpha_main = cfg_.baseline_alpha;
    auto_cfg.auto_reanchor_enabled = cfg_.auto_reanchor_enabled;
    calibrator_.setConfig(auto_cfg);
    reset_state(DetectorState::WARMUP);
    calibrator_.begin(millis());
}

// ============================================================
// Public Accessors
// ============================================================
void VehicleDetector::setConfig(const DetectorConfig &c)
{
    if (cfg_.entry_mode != c.entry_mode)
        reset_entry_tracking();
    cfg_ = c;
    AutoCalibConfig auto_cfg = calibrator_.getConfig();
    auto_cfg.calibration_samples = cfg_.calib_samples ? cfg_.calib_samples : 1;
    auto_cfg.baseline_alpha_main = cfg_.baseline_alpha;
    auto_cfg.auto_reanchor_enabled = cfg_.auto_reanchor_enabled;
    calibrator_.setConfig(auto_cfg);
    if (calibrator_.baseline() > 0.0f)
        syncCalibration(CalibrationUpdate::NONE, millis());
    else
    {
        effective_enter_thresh_ = cfg_.enter_thresh;
        effective_absolute_min_dev_ = cfg_.absolute_min_dev;
    }
}
/** @brief Implements the get config operation. */
DetectorConfig VehicleDetector::getConfig() const { return cfg_; }
/** @brief Implements the set dual loop mode operation. */
void VehicleDetector::setDualLoopMode(bool enabled) { dual_loop_mode_ = enabled; }
/** @brief Implements the is dual loop mode operation. */
bool VehicleDetector::isDualLoopMode() const { return dual_loop_mode_; }

/** @brief Implements the baseline operation. */
float VehicleDetector::baseline() const { return calibrator_.baseline(); }
const char *VehicleDetector::id() const { return id_; }
/** @brief Implements the noise std operation. */
float VehicleDetector::noiseStd() const { return calibrator_.noiseStd(); }
/** @brief Implements the noise rms operation. */
float VehicleDetector::noiseRms() const { return calibrator_.noiseRms(); }
/** @brief Implements the noise percent operation. */
float VehicleDetector::noisePercent() const
{
    return calibrator_.noisePercent();
}
/** @brief Implements the current anomaly operation. */
float VehicleDetector::currentAnomaly() const { return current_anomaly_; }
/** @brief Implements the activity suspected operation. */
bool VehicleDetector::activitySuspected() const { return activity_suspected_ || state_ == DetectorState::IN_EVENT; }
/** @brief Implements the note invalid sample operation. */
void VehicleDetector::noteInvalidSample(uint32_t now_ms)
{
    if (state_ == DetectorState::IN_EVENT) waveform_incomplete_ = true;
    calibrator_.onInvalidSample(now_ms);
}
/** @brief Implements the set auto reanchor enabled operation. */
void VehicleDetector::setAutoReanchorEnabled(bool enabled)
{
    cfg_.auto_reanchor_enabled = enabled;
    calibrator_.setAutoReanchorEnabled(enabled);
}
/** @brief Implements the auto reanchor enabled operation. */
bool VehicleDetector::autoReanchorEnabled() const { return calibrator_.autoReanchorEnabled(); }

// ============================================================
// Auto-Calibration Accessors
// ============================================================
AutoCalibrator &VehicleDetector::calibrator() { return calibrator_; }
const AutoCalibrator &VehicleDetector::calibrator() const { return calibrator_; }
/** @brief Implements the confidence operation. */
float VehicleDetector::confidence() const { return calibrator_.confidence(); }
/** @brief Implements the drift score operation. */
float VehicleDetector::driftScore() const { return calibrator_.driftScore(); }
/** @brief Implements the health operation. */
SensorHealth VehicleDetector::health() const { return calibrator_.health(); }
/** @brief Implements the build calib status operation. */
void VehicleDetector::buildCalibStatus(char *buf, size_t bufSize) const { calibrator_.buildStatusString(buf, bufSize); }
/** @brief Implements the build detailed calib status operation. */
void VehicleDetector::buildDetailedCalibStatus(char *buf, size_t bufSize) const { calibrator_.buildDetailedStatusString(buf, bufSize); }

// ============================================================
// Calibration
// ============================================================
void VehicleDetector::startCalibration()
{
    calibrator_.startManualCalibration();
    if (baseline_ <= 0.0f)
        reset_state(DetectorState::CALIBRATING);
}

/** @brief Implements the finish calibration operation. */
void VehicleDetector::finishCalibration()
{
    baseline_ = (float)calib_mean_;
    float var_sample = 0.0f;
    if (calib_cnt_ > 1)
    {
        var_sample = (float)(calib_m2_ / (double)(calib_cnt_ - 1));
    }
    if (var_sample < 0.0f)
        var_sample = 0.0f;
    noise_std_ = sqrtf(var_sample);

    float diff_rms = 0.0f;
    if (calib_cnt_ > 1)
    {
        diff_rms = sqrtf((float)(calib_diff_sq_sum_ / (double)(calib_cnt_ - 1)));
    }
    noise_rms_ = diff_rms * 0.70710678f;
    if (noise_rms_ < 1e-6f)
        noise_rms_ = noise_std_;

    const AutoCalibConfig auto_cfg = calibrator_.getConfig();
    if (baseline_ <= 0.0f || noise_std_ / baseline_ > auto_cfg.quiet_max_std_ratio)
    {
        char rejected[128];
        snprintf(rejected, sizeof(rejected),
                 "CALIBRATION_REJECTED|%s|noise_ratio:%.7f", id_, noise_std_ / fmaxf(baseline_, 1.0f));
        wsSend(rejected);
        reset_state(DetectorState::CALIBRATING);
        return;
    }

    // Seed the adaptive calibrator with the initial calibration. Calling
    // begin() here used to erase these values, leaving it unable to adapt.
    calibrator_.setCalibrationResult(baseline_, noise_std_, noise_rms_, millis());

    syncCalibration(CalibrationUpdate::MANUAL_APPLIED, millis());

    state_ = DetectorState::IDLE;
    char msg[512];
    snprintf(msg, sizeof(msg),
             "[%s] Calibration done: baseline=%.6f, noise_std=%.6f, noise_rms=%.6f, noise_percent=%.6f, enter_thresh=%.6f, absolute_min_dev=%.6f",
             id_, baseline_, noise_std_, noise_rms_, noisePercent(), effective_enter_thresh_, effective_absolute_min_dev_);
    wsSend(msg);
    Serial.printf(
        "[%s] Baseline=%.1f std=%.2f rms=%.2f noise=%.6f -> enter=%.6f abs=%.6f\n",
        id_, baseline_, noise_std_, noise_rms_, noisePercent(), effective_enter_thresh_, effective_absolute_min_dev_);
}

// ============================================================
// Threshold Recalculation
// ============================================================
void VehicleDetector::recalcThresholds()
{
    if (cfg_.auto_threshold && baseline_ > 0.0f && noise_std_ > 0.0f)
    {
        effective_absolute_min_dev_ = calibrator_.absoluteMinDev(
            cfg_.abs_sigma, cfg_.min_abs_dev, cfg_.max_abs_dev);
        effective_enter_thresh_ = calibrator_.enterThreshold(
            cfg_.enter_sigma, cfg_.min_enter_thresh, cfg_.max_enter_thresh);
        if (effective_enter_thresh_ < effective_absolute_min_dev_)
            effective_enter_thresh_ = effective_absolute_min_dev_;

        char msg[128];
        snprintf(msg, sizeof(msg),
                 "[%s] Thresholds updated: enter=%.6f, abs=%.6f (sigma=%.2f)",
                 id_, effective_enter_thresh_, effective_absolute_min_dev_, cfg_.enter_sigma);
        wsSend(msg);
    }
    else
    {
        effective_enter_thresh_ = cfg_.enter_thresh;
        effective_absolute_min_dev_ = cfg_.absolute_min_dev;
    }
}

// ============================================================
// Internal Utilities
// ============================================================
float VehicleDetector::clampf(float v, float lo, float hi)
{
    if (lo > hi)
    {
        float t = lo;
        lo = hi;
        hi = t;
    }
    if (v < lo)
        return lo;
    if (v > hi)
        return hi;
    return v;
}

/** @brief Implements the smooth input operation. */
float VehicleDetector::smoothInput(float val)
{
    if (fabsf(filtered_val_) < 1e-6f)
    {
        filtered_val_ = val;
    }
    else
    {
        filtered_val_ = filtered_val_ * (1.0f - cfg_.smoothing_alpha) + val * cfg_.smoothing_alpha;
    }
    return filtered_val_;
}

/** @brief Implements the reset filter history operation. */
void VehicleDetector::resetFilterHistory(float seed)
{
    filtered_val_ = seed;
    prev_filtered_ = seed;
    prev_filtered_us_ = 0;
    reset_entry_tracking();
}

/** @brief Implements the sync calibration operation. */
void VehicleDetector::syncCalibration(CalibrationUpdate update, uint32_t now_ms)
{
    if (update == CalibrationUpdate::REJECTED)
    {
        char msg[96];
        snprintf(msg, sizeof(msg), "CALIBRATION_REJECTED|%s|unstable_window", id_);
        wsSend(msg);
    }
    const CalibrationSnapshot snap = calibrator_.snapshot();
    if (!snap.valid) return;
    baseline_ = snap.baseline;
    noise_std_ = snap.noise_std;
    noise_rms_ = snap.noise_rms;
    if (cfg_.auto_threshold && baseline_ > 0.0f && noise_std_ > 0.0f)
    {
        effective_absolute_min_dev_ = calibrator_.absoluteMinDev(
            cfg_.abs_sigma, cfg_.min_abs_dev, cfg_.max_abs_dev);
        effective_enter_thresh_ = calibrator_.enterThreshold(
            cfg_.enter_sigma, cfg_.min_enter_thresh, cfg_.max_enter_thresh);
        if (effective_enter_thresh_ < effective_absolute_min_dev_)
            effective_enter_thresh_ = effective_absolute_min_dev_;
    }
    else
    {
        effective_enter_thresh_ = cfg_.enter_thresh;
        effective_absolute_min_dev_ = cfg_.absolute_min_dev;
    }

    if (update == CalibrationUpdate::REANCHORED || update == CalibrationUpdate::MANUAL_APPLIED)
    {
        if (state_ == DetectorState::IN_EVENT)
        {
            calibrator_.onEventEnd(now_ms);
            reset_state(DetectorState::IDLE);
        }
        resetFilterHistory(baseline_);
        char msg[160];
        snprintf(msg, sizeof(msg), "CALIBRATION_APPLIED|%s|type:%s|baseline:%.3f|noise:%.3f",
                 id_, update == CalibrationUpdate::REANCHORED ? "AUTO" : "MANUAL",
                 baseline_, noise_std_);
        wsSend(msg);
        if (update == CalibrationUpdate::REANCHORED && onRecalibrateNeeded)
            onRecalibrateNeeded(id_);
    }
}

/** @brief Implements the reset state operation. */
void VehicleDetector::reset_state(DetectorState s)
{
    state_ = s;
    calib_cnt_ = 0;
    calib_mean_ = 0.0;
    calib_m2_ = 0.0;
    prev_calib_val_ = 0.0f;
    calib_diff_sq_sum_ = 0.0;
    warmup_cnt_ = 0;
    signal_cnt_ = 0;
    waveform_incomplete_ = false;
    exit_counter_ = 0;
    above_thresh_count_ = 0;
    sustained_dev_cnt_ = 0;
    slow_dev_start_us_ = 0;
    activity_suspected_ = false;
    current_anomaly_ = 0.0f;
    ev_start_us_ = 0;
    ev_peak_us_ = 0;
    ev_peak_dev_ = 0;
    reset_entry_tracking();
}

/** @brief Implements the reset entry tracking operation. */
void VehicleDetector::reset_entry_tracking()
{
    derivative_initialized_ = false;
    prev_filtered_us_ = 0;
    derivative_origin_dev_ = 0.0f;
    derivative_origin_us_ = 0;
    derivative_rise_samples_ = 0;
    derivative_candidate_ = false;
    derivative_candidate_floor_ = 0.0f;
    above_thresh_count_ = 0;
    sustained_dev_cnt_ = 0;
    slow_dev_start_us_ = 0;
}

// ============================================================
// Feed (main state machine)
// ============================================================
bool VehicleDetector::feed(uint32_t raw, uint32_t ts_us, EventResult &result)
{
    float val = (float)raw;

    switch (state_)
    {
    case DetectorState::WARMUP:
    {
        if (++warmup_cnt_ >= cfg_.warmup_samples)
        {
            reset_state(DetectorState::CALIBRATING);
        }
        return false;
    }

    case DetectorState::CALIBRATING:
    {
        // Calibrate the same smoothed signal domain used for detection.
        val = smoothInput(val);
        if (calib_cnt_ == 0)
        {
            calib_mean_ = val;
            calib_m2_ = 0.0;
            prev_calib_val_ = val;
            calib_diff_sq_sum_ = 0.0;
            calib_cnt_ = 1;
        }
        else
        {
            ++calib_cnt_;
            double delta = (double)val - calib_mean_;
            calib_mean_ += delta / (double)calib_cnt_;
            double delta2 = (double)val - calib_mean_;
            calib_m2_ += delta * delta2;

            double d = (double)val - (double)prev_calib_val_;
            calib_diff_sq_sum_ += d * d;
            prev_calib_val_ = val;
        }

        uint32_t needed = cfg_.calib_samples ? cfg_.calib_samples : 1;

        if (calib_cnt_ >= needed)
        {
            finishCalibration();
        }
        return false;
    }

    case DetectorState::IDLE:
    {
        float filtered = smoothInput(val);
        // The calibrator is the single source of truth for the active model.
        syncCalibration(CalibrationUpdate::NONE, ts_us / 1000);
        if (baseline_ <= 1e-6f)
            return false;
        float dev = (filtered - baseline_) / baseline_;
        current_anomaly_ = dev;
        activity_suspected_ = false;

        bool enter_condition = false;
        const bool derivative_mode = (cfg_.entry_mode == EntryDetectionMode::DERIVATIVE);

        if (!derivative_mode)
        {
            // Preserve the original baseline-threshold detector.
            float dt_ms = (prev_filtered_us_ != 0 && ts_us > prev_filtered_us_)
                              ? (ts_us - prev_filtered_us_) / 1000.0f
                              : 5.0f;
            float slope = 1000.0f * fabsf(filtered - prev_filtered_) /
                          fmaxf(baseline_ * dt_ms, 0.001f);
            bool fast_entry = (dev >= effective_enter_thresh_ && dev >= effective_absolute_min_dev_ &&
                               slope >= cfg_.min_entry_slope);

            if (dev >= effective_absolute_min_dev_ && dev < effective_enter_thresh_)
            {
                if (slow_dev_start_us_ == 0) slow_dev_start_us_ = ts_us;
                sustained_dev_cnt_++;
            }
            else
            {
                sustained_dev_cnt_ = 0;
                slow_dev_start_us_ = 0;
            }

            const uint32_t slow_elapsed_ms = slow_dev_start_us_ ? (ts_us - slow_dev_start_us_) / 1000 : 0;
            bool slow_entry = slow_elapsed_ms >= cfg_.min_slow_enter_ms &&
                              dev >= effective_absolute_min_dev_;
            enter_condition = fast_entry || slow_entry;
        }
/** @brief Implements the if operation. */
        else if (!derivative_initialized_)
        {
            // The first filtered sample only initializes the differentiator;
            // otherwise startup would look like a very large rising edge.
            derivative_initialized_ = true;
            derivative_origin_dev_ = dev;
            derivative_origin_us_ = ts_us;
            derivative_rise_samples_ = 1;
        }
        else
        {
            const float adaptive_rms = calibrator_.noiseRms() > 1e-6f
                                           ? calibrator_.noiseRms()
                                           : noise_rms_;
            // noise_rms is the underlying sample noise estimate. sqrt(2)
            // converts it to the standard deviation of adjacent differences.
            // One raw count is retained as a floor for a perfectly quiet,
            // quantized calibration signal.
            const float diff_noise_dev = fmaxf(1.41421356f * adaptive_rms / baseline_,
                                               1.0f / baseline_);
            const float delta_dev = (filtered - prev_filtered_) / baseline_;
            const uint32_t rise_ms = (ts_us - derivative_origin_us_) / 1000;

            if (delta_dev < -diff_noise_dev ||
                rise_ms > cfg_.derivative_slow_window_ms ||
                dev < derivative_origin_dev_)
            {
                derivative_origin_dev_ = dev;
                derivative_origin_us_ = ts_us;
                derivative_rise_samples_ = 1;
            }
            else
            {
                derivative_rise_samples_++;
            }

            const float net_rise = dev - derivative_origin_dev_;
            const float sharp_threshold = cfg_.derivative_sigma * diff_noise_dev;
            const float slow_threshold = cfg_.derivative_slow_sigma * diff_noise_dev *
                                         sqrtf((float)derivative_rise_samples_);
            const bool sharp_entry = delta_dev >= sharp_threshold;
            const bool slow_entry = rise_ms >= cfg_.min_slow_enter_ms &&
                                    net_rise >= slow_threshold;

            if (!derivative_candidate_ && (sharp_entry || slow_entry))
            {
                derivative_candidate_ = true;
                derivative_candidate_floor_ = derivative_origin_dev_ + 0.25f * net_rise;
                above_thresh_count_ = 1;
            }
/** @brief Implements the if operation. */
            else if (derivative_candidate_)
            {
                // Confirm that the rise did not immediately collapse. The
                // initiating derivative need not repeat on a sharp step.
                if (dev + 2.0f * diff_noise_dev >= derivative_candidate_floor_)
                    above_thresh_count_++;
                else
                {
                    derivative_candidate_ = false;
                    above_thresh_count_ = 0;
                }
            }

            enter_condition = derivative_candidate_;
        }

        prev_filtered_ = filtered;
        prev_filtered_us_ = ts_us;

        if (enter_condition)
        {
            activity_suspected_ = true;
            if (!derivative_mode)
                above_thresh_count_++;
            if (above_thresh_count_ >= cfg_.confirm_samples)
            {
                state_ = DetectorState::IN_EVENT;
                calibrator_.onEventStart(ts_us / 1000);
                ev_start_us_ = ts_us;
                ev_peak_us_ = ts_us;
                ev_peak_dev_ = dev;
                signal_cnt_ = 0;
                waveform_incomplete_ = false;
                exit_counter_ = 0;
                above_thresh_count_ = 0;
                signal_[signal_cnt_++] = dev;
                sustained_dev_cnt_ = 0;
                slow_dev_start_us_ = 0;
                derivative_candidate_ = false;
            }
        }
        else
        {
            above_thresh_count_ = 0;
        }
        // Update adaptive statistics after making the entry decision, so the
        // leading edge cannot raise its own derivative threshold. Once entry
        // is confirmed, mark this sample active to keep it out of quiet noise.
        CalibrationUpdate update = calibrator_.onSample(
            filtered, ts_us / 1000,
            state_ == DetectorState::IN_EVENT || derivative_candidate_ || enter_condition);
        syncCalibration(update, ts_us / 1000);
        return false;
    }

    case DetectorState::IN_EVENT:
    {
        float filtered = smoothInput(val);
        if (baseline_ <= 1e-6f)
            return false;
        float dev = (filtered - baseline_) / baseline_;
        current_anomaly_ = dev;
        activity_suspected_ = true;

        CalibrationUpdate update = calibrator_.onSample(filtered, ts_us / 1000, true);
        if (update == CalibrationUpdate::REANCHORED || update == CalibrationUpdate::MANUAL_APPLIED)
        {
            syncCalibration(update, ts_us / 1000);
            return false;
        }

        if (signal_cnt_ < MAX_SIGNAL)
        {
            signal_[signal_cnt_++] = dev;
        }
        else
            waveform_incomplete_ = true;

        if (dev > ev_peak_dev_)
        {
            ev_peak_dev_ = dev;
            ev_peak_us_ = ts_us;
        }

        uint32_t elapsed_ms = (ts_us - ev_start_us_) / 1000;
        const bool derivative_mode = (cfg_.entry_mode == EntryDetectionMode::DERIVATIVE);
        // Use the stable calibration deviation for exit. The adaptive
        // calibrator may have observed part of a slow ramp before entry was
        // confirmed, which must not be allowed to lift the exit floor.
        const float derivative_exit_floor = cfg_.abs_sigma * noise_std_ / baseline_;
        float exit_level = derivative_mode
                               ? fmaxf(ev_peak_dev_ * cfg_.exit_ratio, derivative_exit_floor)
                               : fmaxf(ev_peak_dev_ * cfg_.exit_ratio,
                                       effective_enter_thresh_ * cfg_.exit_hysteresis_ratio);
        bool exit_condition = (dev < exit_level);
        bool duration_ok = (elapsed_ms >= cfg_.min_event_ms);
        // Slow entry is intentionally valid below the fast-entry threshold.
        bool peak_ok = derivative_mode || ev_peak_dev_ >= effective_absolute_min_dev_;

        if (exit_condition)
        {
            exit_counter_++;
        }
        else
        {
            exit_counter_ = 0;
        }

        if (exit_counter_ >= cfg_.exit_hysteresis_cnt && duration_ok && peak_ok && signal_cnt_ >= cfg_.min_event_samples)
        {
            calibrator_.onEventEnd(ts_us / 1000);
            state_ = DetectorState::IDLE;
            activity_suspected_ = false;
            extract_features(ts_us, result);
            //classifyHybrid(result);
            classify(result);
            return true;
        }

        if (elapsed_ms > cfg_.max_event_ms)
        {
            waveform_incomplete_ = true;
            Serial.printf("[%s] Event timeout - emitting truncated event\n", id_);
            calibrator_.onEventEnd(ts_us / 1000);
            state_ = DetectorState::IDLE;
            activity_suspected_ = false;
            extract_features(ts_us, result);
            //classifyHybrid(result);
            classify(result);
            return true;
        }
        return false;
    }
    }
    return false;
}

// ============================================================
// Feature Extraction
// ============================================================
VehicleShape VehicleDetector::extractVehicleShape(const float *samples, uint32_t count, bool complete)
{
    VehicleShape out;
    out.truncated = !complete;
    if (!complete || !samples || count < 20 || count > MAX_SIGNAL) return out;
    float peak = 0.0f;
    for (uint32_t i = 0; i < count; ++i) {
        if (!isfinite(samples[i])) return out;
        peak = fmaxf(peak, samples[i]);
    }
    if (peak <= 1e-8f) return out;

    // Trim only quiet endpoints. Internal valleys must remain in the profile.
    uint32_t first = 0, last = count - 1;
    while (first < last && samples[first] < 0.1f * peak) ++first;
    while (last > first && samples[last] < 0.1f * peak) --last;
    if (last - first + 1 < 20) return out;

    // Resample before five-point smoothing: the filter spans a fixed fraction
    // of the vehicle passage rather than changing with speed/sample count.
    constexpr int N = 64;
    float raw[N], smooth[N];
    for (int i = 0; i < N; ++i) {
        float position = first + (last - first) * (float)i / (N - 1);
        uint32_t lo = (uint32_t)position;
        uint32_t hi = lo < last ? lo + 1 : last;
        float fraction = position - lo;
        raw[i] = fmaxf(0.0f, samples[lo] * (1.0f - fraction) + samples[hi] * fraction) / peak;
    }
    float smoothPeak = 0.0f;
    for (int i = 0; i < N; ++i) {
        float sum = 0.0f;
        int used = 0;
        for (int j = i - 2; j <= i + 2; ++j) {
            if (j >= 0 && j < N) { sum += raw[j]; ++used; }
        }
        smooth[i] = sum / used;
        smoothPeak = fmaxf(smoothPeak, smooth[i]);
    }
    if (smoothPeak <= 1e-8f) return out;
    float energy = 0.0f, weight = 0.0f, moment = 0.0f;
    int middleCount = 0, occupiedMiddle = 0, broad = 0;
    for (int i = 0; i < N; ++i) {
        smooth[i] /= smoothPeak;
        const float x = smooth[i], e = x * x;
        energy += e;
        weight += x;
        moment += x * i / (N - 1);
        if (i < N / 3) out.energy_front += e;
        else if (i < 2 * N / 3) out.energy_middle += e;
        else out.energy_rear += e;
        if (x >= 0.5f) ++broad;
        if (i >= N / 5 && i < 4 * N / 5) {
            ++middleCount;
            if (x >= 0.35f) ++occupiedMiddle;
        }
    }
    if (energy <= 1e-8f || weight <= 1e-8f) return out;
    out.energy_front /= energy;
    out.energy_middle /= energy;
    out.energy_rear /= energy;
    out.center = moment / weight;
    out.continuity = (float)occupiedMiddle / middleCount;
    out.broad_fraction = (float)broad / N;
    float variance = 0.0f, third = 0.0f;
    for (int i = 0; i < N; ++i) {
        float d = (float)i / (N - 1) - out.center;
        variance += smooth[i] * d * d / weight;
        third += smooth[i] * d * d * d / weight;
    }
    if (variance > 1e-8f) out.temporal_skew = third / powf(variance, 1.5f);

    // Search interior troughs with substantial lobes on BOTH sides. Select
    // the strongest depth*width evidence, not a single noisy minimum.
    float bestEvidence = 0.0f;
    for (int v = N / 6; v < 5 * N / 6; ++v) {
        if (smooth[v] > smooth[v - 1] || smooth[v] > smooth[v + 1]) continue;
        int left = 0, right = N - 1;
        for (int i = 1; i < v; ++i) if (smooth[i] > smooth[left]) left = i;
        for (int i = v + 1; i < N; ++i) if (smooth[i] > smooth[right]) right = i;
        float smallerPeak = fminf(smooth[left], smooth[right]);
        if (left >= v || right <= v || smallerPeak < 0.35f || right - left < N / 5) continue;
        float depth = 1.0f - smooth[v] / smallerPeak;
        if (depth < 0.5f) continue;
        int a = v, b = v;
        while (a > left && smooth[a - 1] < 0.5f * smallerPeak) --a;
        while (b < right && smooth[b + 1] < 0.5f * smallerPeak) ++b;
        float width = (float)(b - a + 1) / N;
        float evidence = depth * width;
        if (evidence <= bestEvidence) continue;
        bestEvidence = evidence;
        out.valley_depth = depth;
        out.valley_width = width;
        float before = 0.0f, after = 0.0f;
        for (int i = 0; i < a; ++i) before += smooth[i] * smooth[i];
        for (int i = b + 1; i < N; ++i) after += smooth[i] * smooth[i];
        out.valley_left_energy = before / energy;
        out.valley_right_energy = after / energy;
    }
    out.valid = true;
    return out;
}

void VehicleDetector::extract_features(uint32_t end_us, EventResult &ev)
{
    int n = signal_cnt_;
    // Validate before indexing the fixed buffer or doing any arithmetic. A
    // rejected capture is represented by zero samples and finite zero features.
    bool invalidCapture = n <= 0 || n > MAX_SIGNAL ||
        !isfinite(ev_peak_dev_) || ev_peak_dev_ <= 0.0f ||
        (uint32_t)(ev_peak_us_ - ev_start_us_) > (uint32_t)(end_us - ev_start_us_);
    if (!invalidCapture) {
        for (int i = 0; i < n; ++i) {
            if (!isfinite(signal_[i])) { invalidCapture = true; break; }
        }
    }
    if (invalidCapture) n = 0;
    // The caller reuses EventResult storage. Never inherit length or disabled
    // spectral features from a previous vehicle.
    ev.estimated_length_m = 0.0f;
    ev.dft_re = ev.dft_im = ev.spectral_flatness = ev.dominant_freq_hz = 0.0f;
    ev.shape = extractVehicleShape(signal_, (uint32_t)n, !waveform_incomplete_);
    ev.start_us = ev_start_us_;
    ev.peak_us = invalidCapture ? ev_start_us_ : ev_peak_us_;
    ev.end_us = end_us;
    ev.duration_ms = (end_us - ev_start_us_) / 1000.0f;
    ev.sample_count = (uint32_t)n;
    ev.baseline_at_event = baseline_;
    ev.spatial_speed_ms = 0.0f;
    strncpy(ev.channel_id, id_, sizeof(ev.channel_id) - 1);
    ev.channel_id[sizeof(ev.channel_id) - 1] = '\0';
    strcpy(ev.vehicle_class, "Unknown");
    // Unused waveform slots must not expose the previous vehicle on reuse.
    memset(ev.time_sig, 0, sizeof(ev.time_sig));
    memset(ev.resampled_sig, 0, sizeof(ev.resampled_sig));

    if (dual_loop_mode_)
    {
        int copy_count = (n < EventResult::MAX_EVENT_SIGNAL) ? n : EventResult::MAX_EVENT_SIGNAL;
        for (int i = 0; i < copy_count; i++)
        {
            ev.time_sig[i] = signal_[i];
        }
    }

    // --- Basic stats ---
    ev.num_peaks = 0;
    ev.peak_dev = invalidCapture ? 0.0f : ev_peak_dev_;
    ev.rise_ms = invalidCapture ? 0.0f : (ev_peak_us_ - ev_start_us_) / 1000.0f;
    ev.decay_ms = invalidCapture ? 0.0f : (end_us - ev_peak_us_) / 1000.0f;

    // Signal features -- the former implementation had these calculations
    // commented out. They must be populated before shape-based classification.
    const float dt_seconds = SAMPLING_MS / 1000.0f;
    float sum = 0.0f, sum_sq = 0.0f;
    for (int i = 0; i < n; ++i) {
        const float x = signal_[i];
        sum += x;
        sum_sq += x * x;
    }
    ev.mean_dev = n > 0 ? sum / n : 0.0f;
    ev.energy = sum_sq * dt_seconds;
    ev.area = sum * dt_seconds;

    float var = 0.0f, positive_weight = 0.0f, weighted_position = 0.0f;
    int zero_crossings = 0;
    for (int i = 0; i < n; ++i) {
        const float d = signal_[i] - ev.mean_dev;
        var += d * d;
        const float w = fmaxf(0.0f, signal_[i]);
        positive_weight += w;
        weighted_position += (float)i * w;
        if (i > 0 &&
            (signal_[i - 1] - ev.mean_dev) * d < 0.0f)
            ++zero_crossings;
    }
    ev.std_dev = n > 0 ? sqrtf(fmaxf(var / n, 0.0f)) : 0.0f;
    ev.zero_crossings = zero_crossings;
    ev.com_idx = positive_weight > 1e-12f
                     ? weighted_position / positive_weight : 0.0f;
    const float rms = n > 0 ? sqrtf(sum_sq / n) : 0.0f;
    ev.crest_factor = rms > 1e-9f ? ev.peak_dev / rms : 0.0f;

    ev.skewness = 0.0f;
    ev.kurtosis = 0.0f;
    if (n >= 3 && ev.std_dev > 1e-8f) {
        float third = 0.0f, fourth = 0.0f;
        for (int i = 0; i < n; ++i) {
            const float z = (signal_[i] - ev.mean_dev) / ev.std_dev;
            const float z2 = z * z;
            third += z2 * z;
            fourth += z2 * z2;
        }
        ev.skewness = third / n;
        ev.kurtosis = fourth / n - 3.0f; // excess kurtosis
    }

    float front_sq = 0.0f;
    for (int i = 0; i < n / 2; ++i)
        front_sq += signal_[i] * signal_[i];
    ev.front_energy_ratio = sum_sq > 1e-12f ? front_sq / sum_sq : 0.0f;

    // --- Peak detection & axle distance ---
    const float peak_threshold = ev.peak_dev * cfg_.peak_prominence_ratio;
    const float min_prominence = fmaxf(cfg_.peak_prominence_abs, peak_threshold);
    const float min_peak_height = fmaxf(cfg_.peak_prominence_abs, ev.peak_dev * 0.25f);
    int peak_indices[8] = {-1, -1, -1, -1, -1, -1, -1, -1};
    int peak_count = 0;
    // Clamp before converting to int (NaN/huge config values are not valid
    // integer conversions). Zero spacing still means distinct sample indices.
    const float spacing = isfinite(cfg_.min_axle_distance_ms) ?
        cfg_.min_axle_distance_ms / SAMPLING_MS : 1.0f;
    const int min_spacing_samples = (int)ceilf(clampf(spacing, 1.0f, (float)MAX_SIGNAL));

    for (int i = 1; i < n - 1; i++)
    {
        if (signal_[i] <= signal_[i - 1])
            continue;
        const int first = i;
        while (i + 1 < n && signal_[i + 1] == signal_[first]) ++i;
        const int last = i;
        if (last + 1 >= n || signal_[last] <= signal_[last + 1]) continue;
        const int candidate = first + (last - first) / 2;

        if (signal_[candidate] < min_peak_height)
            continue;

        // Prominence stops at an equal or taller neighbouring peak. Quiet endpoints
        // beyond it must not make a shallow ripple look like a separate lobe.
        float left_min = signal_[candidate];
        for (int L = first - 1; L >= 0; --L)
        {
            if (signal_[L] >= signal_[candidate]) break;
            if (signal_[L] < left_min)
                left_min = signal_[L];
        }

        float right_min = signal_[candidate];
        for (int R = last + 1; R < n; ++R)
        {
            if (signal_[R] >= signal_[candidate]) break;
            if (signal_[R] < right_min)
                right_min = signal_[R];
        }

        float prominence = signal_[candidate] - fmaxf(left_min, right_min);
        if (prominence < min_prominence)
            continue;

        if (peak_count > 0)
        {
            if ((candidate - peak_indices[peak_count - 1]) < min_spacing_samples) {
                if (signal_[candidate] > signal_[peak_indices[peak_count - 1]])
                    peak_indices[peak_count - 1] = candidate;
                continue;
            }
        }

        if (peak_count < 8) peak_indices[peak_count++] = candidate;
    }

    if (n > 0 && peak_count == 0 && ev.peak_dev > 0.0f &&
        ev.peak_dev >= effective_absolute_min_dev_)
        peak_count = 1;

    ev.num_peaks = peak_count;

    if (peak_count >= 2)
    {
        float total_dist = 0;
        for (int i = 1; i < peak_count; i++)
            total_dist += (peak_indices[i] - peak_indices[i - 1]) * (float)SAMPLING_MS;
        ev.peak_distance_ms = total_dist / (peak_count - 1);
    }
    else
    {
        ev.peak_distance_ms = 0.0f;
    }

    // --- Spectral Flatness & Dominant Freq (using DFT bin 1..10) ---
    // ev.dft_re = 0.0f;
    // ev.dft_im = 0.0f;
    // ev.dominant_freq_hz = 0.0f;
    // ev.spectral_flatness = 0.0f;

    // if (n > 20)
    // {
    //     float max_mag = 0.0f;
    //     int max_bin = 1;
    //     for (int k = 1; k <= 2 && k < n / 2; k++)
    //     {
    //         float re = 0, im = 0;
    //         float angle_step = -2.0f * PI * k / n;
    //         for (int i = 0; i < n; i++)
    //         {
    //             float angle = angle_step * i;
    //             re += signal_[i] * cosf(angle);
    //             im += signal_[i] * sinf(angle);
    //         }
    //         float mag = sqrtf(re * re + im * im);
    //         if (mag > max_mag)
    //         {
    //             max_mag = mag;
    //             max_bin = k;
    //             ev.dft_re = re;
    //             ev.dft_im = im;
    //         }
    //     }
        // float fs = 200.0f;
        // ev.dominant_freq_hz = max_bin * fs / n;

        // float log_sum = 0;
        // for (int i = 0; i < n; i++)
        // {
        //     float a = fabsf(signal_[i]) + 1e-10f;
        //     log_sum += logf(a);
        // }
        // float geo_mean = expf(log_sum / n);
        // float arith_mean = sum / n + 1e-10f;
        // ev.spectral_flatness = geo_mean / arith_mean;
    //}

    // Width above half of the positive event peak.
    ev.width_half_max = 0;
    const float half_peak = ev.peak_dev * 0.5f;
    if (half_peak > 0.0f) {
        for (int i = 0; i < n; ++i)
            if (signal_[i] >= half_peak)
                ++ev.width_half_max;
    }

    // Maximum absolute adjacent-sample slope, in normalized dev / ms.
    ev.max_slope = 0.0f;
    for (int i = 1; i < n; ++i) {
        const float slope = fabsf(signal_[i] - signal_[i - 1]) / SAMPLING_MS;
        ev.max_slope = fmaxf(ev.max_slope, slope);
    }
    ev.anomaly_score = (int)fminf(100.0f,
        fmaxf(0.0f, ev.peak_dev /
               fmaxf(effective_enter_thresh_, 1e-6f) * 20.0f));

    // --- Length estimation (single loop fallback) ---
    if (n > 1 && !dual_loop_mode_ && isfinite(cfg_.default_speed_kmh) &&
        cfg_.default_speed_kmh > 0.0f)
    {
        float speed_ms = cfg_.default_speed_kmh * 1000.0f / 3600.0f;
        ev.estimated_length_m = (ev.duration_ms / 1000.0f) * speed_ms;
        ev.estimated_length_m = fmaxf(ev.estimated_length_m, 0.5f);
        ev.spatial_speed_ms = speed_ms;
    }
}

// ============================================================
// Classification Engine v5.2
// ============================================================
void VehicleDetector::classify(EventResult &ev)
{
    enum VehicleClass {
        MOTOR, CAR, PICKUP, VAN, BUS, TRUCK_S, TRUCK_2, TRUCK_3,
        TRUCK_4, CLASS_COUNT
    };

    const char *const names[CLASS_COUNT] = {
        "Motor", "Car", "Pickup", "Van", "Bus", "TruckS",
        "Truck2", "Truck3", "Truck4+"
    };
    float score[CLASS_COUNT] = {};

    // Unknown is a meaningful fallback: do not classify malformed events.
    const bool validEvent = isfinite(ev.duration_ms) && ev.duration_ms > 0.0f &&
                            ev.sample_count > 0 && ev.sample_count <= EventResult::MAX_EVENT_SIGNAL &&
                            isfinite(ev.peak_dev) && ev.peak_dev > 0.0f &&
                            ev.num_peaks >= 0 && ev.num_peaks <= 8 &&
                            isfinite(ev.mean_dev) && isfinite(ev.std_dev) && ev.std_dev >= 0.0f &&
                            isfinite(ev.energy) && ev.energy >= 0.0f && isfinite(ev.area);
    if (!validEvent) {
        strncpy(ev.vehicle_class, "Unknown", sizeof(ev.vehicle_class) - 1);
        ev.vehicle_class[sizeof(ev.vehicle_class) - 1] = '\0';
        return;
    }

    const float len = ev.estimated_length_m;
    const bool validLength = isfinite(len) && len >= 0.5f && len <= 30.0f;
    const int peaks = ev.num_peaks;
    // Pair membership alone does not mean a speed match has completed.
    const bool measuredSpeed = dual_loop_mode_ && isfinite(ev.spatial_speed_ms) &&
                               ev.spatial_speed_ms > 0.0f;
    const float lengthWeight = measuredSpeed ? 1.0f : 0.65f;

    // Smoothly score ranges rather than deleting other classes at each boundary.
    // Each range has a transitional margin to avoid abrupt label changes.
    auto addLengthBand = [&](int cls, float lo, float hi,
                             float points, float margin) {
        if (!validLength || !isfinite(lo) || !isfinite(hi) ||
            lo >= hi || margin <= 0.0f) return;
        float weight = 0.0f;
        if (len >= lo && len <= hi)
            weight = 1.0f;
        else if (len < lo && len >= lo - margin)
            weight = 1.0f - (lo - len) / margin;
        else if (len > hi && len <= hi + margin)
            weight = 1.0f - (len - hi) / margin;
        if (weight > 0.0f)
            score[cls] += points * weight * lengthWeight;
    };

    // Length intervals overlap intentionally. Bus and rigid/articulated trucks
    // can share the same length; a long bus is NOT automatically Truck4+.
    addLengthBand(MOTOR,   0.5f, cfg_.motor_max_len,      9.0f, 0.45f);
    addLengthBand(CAR,     2.5f, cfg_.car_max_len,        9.0f, 0.75f);
    addLengthBand(PICKUP,  cfg_.car_max_len - 0.5f,
                           cfg_.pickup_max_len,         8.0f, 0.70f);
    addLengthBand(VAN,     cfg_.pickup_max_len - 0.1f,
                           cfg_.van_max_len,            8.0f, 0.90f);
    addLengthBand(TRUCK_S, cfg_.van_max_len - 0.7f,
                           cfg_.truck_s_max_len + 0.5f, 7.0f, 1.00f);
    addLengthBand(TRUCK_2, cfg_.truck_s_max_len - 0.5f,
                           cfg_.truck_2_max_len + 0.8f, 7.0f, 1.00f);
    addLengthBand(TRUCK_3, cfg_.truck_2_max_len - 0.6f,
                           cfg_.truck_3_max_len + 1.0f, 7.0f, 1.10f);
    // A 4+-axle vehicle can be shorter than 14 m: length is weak evidence.
    addLengthBand(TRUCK_4, cfg_.truck_s_max_len + 1.0f,
                           30.0f,                     4.5f, 1.50f);
    // Length only admits a bus candidate; it cannot establish body type.
    const bool busLengthCandidate = validLength && isfinite(cfg_.bus_max_len) &&
        cfg_.bus_max_len >= 10.5f && len >= 10.5f && len <= cfg_.bus_max_len;
    if (busLengthCandidate) score[BUS] += 1.5f * lengthWeight;

    // Peaks are NOT an exact axle counter with a single inductive loop.
    // Keep their weight moderate and never zero out another class.
    if (peaks == 1) {
        score[MOTOR] += 1.5f; score[CAR] += 2.0f;
        score[PICKUP] += 1.0f; score[VAN] += 1.0f;
        score[BUS] += 2.5f; score[TRUCK_S] += 1.0f;
        score[TRUCK_2] += 0.7f; score[TRUCK_3] += 0.7f;
        score[TRUCK_4] += 0.5f;
    } else if (peaks == 2) {
        score[CAR] += 0.7f; score[PICKUP] += 1.0f;
        score[VAN] += 1.5f; score[BUS] += 1.8f;
        score[TRUCK_S] += 2.0f; score[TRUCK_2] += 2.5f;
        score[TRUCK_3] += 1.5f; score[TRUCK_4] += 1.0f;
    } else if (peaks == 3) {
        score[VAN] += 0.5f; score[BUS] += 2.2f;
        score[TRUCK_S] += 0.8f; score[TRUCK_2] += 1.8f;
        score[TRUCK_3] += 3.0f; score[TRUCK_4] += 2.0f;
    } else if (peaks >= 4) {
        score[BUS] += 1.0f; score[TRUCK_2] += 0.8f;
        score[TRUCK_3] += 2.3f; score[TRUCK_4] += 3.5f;
    }

    // Statistical shape evidence must be finite and non-degenerate.
    const bool shapeAvailable = !ev.shape.truncated && ev.sample_count >= 3 &&
        isfinite(ev.mean_dev) && isfinite(ev.std_dev) &&
        isfinite(ev.energy) && ev.std_dev > 1e-8f &&
        ev.energy > 1e-12f;

    if (shapeAvailable) {
        const float crest = ev.crest_factor;
        if (isfinite(crest) && crest > 0.0f) {
            if (crest > cfg_.classify_crest_spiky) {
                score[MOTOR] += 1.8f; score[CAR] += 1.6f;
            } else if (crest > cfg_.classify_crest_broad) {
                score[CAR] += 0.8f; score[PICKUP] += 1.0f;
                score[VAN] += 0.8f; score[TRUCK_S] += 0.5f;
            } else {
                score[BUS] += 1.0f; score[TRUCK_2] += 0.5f;
                score[TRUCK_3] += 0.5f; score[TRUCK_4] += 0.5f;
            }
        }

        if (ev.width_half_max > 0 &&
            (uint32_t)ev.width_half_max <= ev.sample_count) {
            const float widthRatio = (float)ev.width_half_max /
                                     (float)ev.sample_count;
            if (widthRatio < cfg_.classify_width_medium) {
                score[MOTOR] += 0.9f; score[CAR] += 0.9f;
            } else if (widthRatio < cfg_.classify_width_wide) {
                score[CAR] += 0.8f; score[PICKUP] += 1.0f;
                score[VAN] += 1.0f;
            } else {
                score[BUS] += 1.4f; score[TRUCK_2] += 0.5f;
                score[TRUCK_3] += 0.5f; score[TRUCK_4] += 0.5f;
            }
        }

        if (isfinite(ev.skewness) && isfinite(ev.com_idx)) {
            const float absSkew = fabsf(ev.skewness);
            const float com = ev.sample_count > 1 ?
                ev.com_idx / (float)(ev.sample_count - 1) : 0.5f;
            if (com >= 0.0f && com <= 1.0f) {
                const bool centered =
                    com >= cfg_.classify_com_center_min &&
                    com <= cfg_.classify_com_center_max;
                const bool edge =
                    com < cfg_.classify_com_edge_min ||
                    com > cfg_.classify_com_edge_max;
                if (absSkew < cfg_.classify_skew_tol && centered) {
                    score[CAR] += 0.8f; score[VAN] += 0.7f;
                    score[BUS] += 1.3f;
                } else if (absSkew > cfg_.classify_skew_high || edge) {
                    score[PICKUP] += 0.7f; score[TRUCK_2] += 0.6f;
                    score[TRUCK_3] += 1.0f; score[TRUCK_4] += 1.0f;
                }
            }
        }

        if (isfinite(ev.front_energy_ratio) &&
            ev.front_energy_ratio > 0.0f &&
            ev.front_energy_ratio < 1.0f) {
            const float r = ev.front_energy_ratio;
            if (r >= 0.40f && r <= 0.60f) {
                score[BUS] += 1.0f; score[VAN] += 0.4f;
                score[CAR] += 0.4f;
            } else {
                score[TRUCK_2] += 0.5f;
                score[TRUCK_3] += 0.8f;
                score[TRUCK_4] += 0.8f;
            }
        }

        // Absolute energy changes with sensor/loop and speed. Use a small
        // contribution, only if the configured thresholds are increasing.
        if (cfg_.classify_energy_low < cfg_.classify_energy_mid &&
            cfg_.classify_energy_mid < cfg_.classify_energy_high) {
            if (ev.energy < cfg_.classify_energy_low) {
                score[MOTOR] += 0.6f; score[CAR] += 0.4f;
            } else if (ev.energy < cfg_.classify_energy_mid) {
                score[CAR] += 0.5f; score[PICKUP] += 0.4f;
            } else if (ev.energy < cfg_.classify_energy_high) {
                score[PICKUP] += 0.4f; score[VAN] += 0.5f;
                score[TRUCK_S] += 0.5f;
            } else {
                score[BUS] += 0.5f; score[TRUCK_2] += 0.5f;
                score[TRUCK_3] += 0.6f; score[TRUCK_4] += 0.6f;
            }
        }
    }

    // Only use peak distance as a spatial metric when speed was measured.
    // In single-loop mode spatial_speed_ms is merely default_speed_kmh.
    if (dual_loop_mode_ && peaks >= 2 &&
        isfinite(ev.spatial_speed_ms) && ev.spatial_speed_ms > 1.0f &&
        isfinite(ev.peak_distance_ms) && ev.peak_distance_ms > 0.0f) {
        const float spacingM = ev.peak_distance_ms *
                               ev.spatial_speed_ms * 0.001f;
        if (spacingM < 3.0f) {
            score[PICKUP] += 0.5f; score[VAN] += 0.5f;
        } else if (spacingM < 5.0f) {
            score[BUS] += 0.4f; score[TRUCK_2] += 0.7f;
        } else if (spacingM < 12.0f) {
            score[TRUCK_3] += 0.6f; score[TRUCK_4] += 0.7f;
        }
    }

    // Shape is extracted once and travels with the queued event. Do not read
    // signal_ here: reclassification may happen after the next vehicle starts.
    const VehicleShape &body = ev.shape;
    auto validRatio = [](float value) {
        return isfinite(value) && value >= 0.0f && value <= 1.0f;
    };
    const bool bodyAvailable = body.valid && !body.truncated && shapeAvailable &&
        validRatio(body.valley_depth) && validRatio(body.valley_width) &&
        validRatio(body.valley_left_energy) && validRatio(body.valley_right_energy) &&
        validRatio(body.energy_front) && validRatio(body.energy_middle) &&
        validRatio(body.energy_rear) && validRatio(body.center) &&
        validRatio(body.continuity) && validRatio(body.broad_fraction) &&
        fabsf(body.energy_front + body.energy_middle + body.energy_rear - 1.0f) <= 0.001f &&
        body.valley_left_energy + body.valley_right_energy <= 1.001f &&
        isfinite(body.temporal_skew);
    const bool articulationLike = bodyAvailable &&
        body.valley_depth >= 0.55f && body.valley_width >= 0.04f &&
        body.valley_width <= 0.35f && body.valley_left_energy >= 0.15f &&
        body.valley_right_energy >= 0.15f;
    const bool continuousWave = bodyAvailable && body.continuity >= 0.90f;
    const bool broad = bodyAvailable && body.broad_fraction >= 0.55f;
    const bool centered = bodyAvailable && body.center >= 0.35f && body.center <= 0.65f;
    const bool balanced = bodyAvailable && body.energy_middle >= 0.20f &&
        fabsf(body.energy_front - body.energy_rear) <= 0.25f;
    const int busSigns = (int)broad + (int)centered + (int)balanced;
    const bool busEligible = busLengthCandidate && continuousWave &&
        !articulationLike && busSigns >= 2 && peaks >= 1 && peaks <= 3;
    if (!busEligible) score[BUS] = -1000.0f;
    else {
        score[BUS] += 6.0f;
        // Temporal skew measures asymmetry along the vehicle, unlike the
        // existing amplitude-distribution skewness used by the trained RF.
        if (fabsf(body.temporal_skew) < 0.6f) score[BUS] += 0.5f;
    }
    // A deep, broad internal trough is supporting evidence, not an axle count.
    // Keep the existing Truck4+ protocol label; do not invent a Trailer label.
    if (validLength && len >= 12.0f && peaks >= 2 && articulationLike)
        score[TRUCK_4] += 8.0f;

    // Correct selection also allows "Motor" to win (old code returned Unknown).
    int winner = 0;
    float best = score[0];
    float second = -1.0f;
    for (int i = 1; i < CLASS_COUNT; ++i) {
        if (score[i] > best) {
            second = best;
            best = score[i];
            winner = i;
        } else if (score[i] > second) {
            second = score[i];
        }
    }

    // Reject very weak or essentially tied evidence. This can be tuned on
    // validation data; it is not a calibrated probability/confidence score.
    const float requiredMargin = winner == BUS ? 1.5f : 0.40f;
    const char *label = (best < 2.0f || best - second < requiredMargin)
                            ? "Unknown" : names[winner];
    strncpy(ev.vehicle_class, label, sizeof(ev.vehicle_class) - 1);
    ev.vehicle_class[sizeof(ev.vehicle_class) - 1] = '\0';
}


static int predictVehicleML(const EventResult &ev,
                            float probabilities[VehicleRF::kNumClasses])
{
    const float features[VehicleRF::kNumFeatures] = {
        ev.duration_ms, ev.peak_dev, ev.energy, ev.area,
        (float)ev.width_half_max, ev.rise_ms, ev.decay_ms,
        ev.mean_dev, ev.std_dev, (float)ev.num_peaks,
        ev.max_slope, ev.com_idx, ev.crest_factor,
        ev.skewness, ev.kurtosis
    };

    if (ev.duration_ms <= 0.0f)
        return -1;

    return VehicleRF::predict(features, probabilities);
}

static void copyVehicleClass(EventResult &ev, const char *label)
{
    if (!label)
        label = "Unknown";
    strncpy(ev.vehicle_class, label, sizeof(ev.vehicle_class) - 1);
    ev.vehicle_class[sizeof(ev.vehicle_class) - 1] = '\0';
}

static bool mlAndRuleAgree(const char *ruleLabel, const char *mlLabel)
{
    if (!ruleLabel || !mlLabel)
        return false;

    if (strcmp(ruleLabel, mlLabel) == 0)
        return true;

    // The trained forest deliberately combines classes where the available
    // loop features cannot reliably separate them. Preserve the more precise
    // rule-based label when it belongs to the ML model's combined group.
    if (strcmp(mlLabel, "Bus+Truck3") == 0)
        return strcmp(ruleLabel, "Bus") == 0 || strcmp(ruleLabel, "Truck3") == 0;

    if (strcmp(mlLabel, "Van+TruckS") == 0)
        return strcmp(ruleLabel, "Van") == 0 || strcmp(ruleLabel, "TruckS") == 0;

    return false;
}

static bool ruleResultIsAmbiguous(const VehicleDetector &detector,
                                  const EventResult &ev)
{
    if (!isfinite(ev.estimated_length_m) || ev.estimated_length_m <= 0.0f)
        return true;

    // Length is the strongest rule-based feature. Treat a result close to a
    // configured boundary as uncertain because sensor noise can move it to
    // either side of the bucket.
    const float len = ev.estimated_length_m;
    const float boundaries[] = {
        detector.getConfig().motor_max_len,
        detector.getConfig().car_max_len,
        detector.getConfig().pickup_max_len,
        detector.getConfig().van_max_len,
        detector.getConfig().truck_s_max_len,
        detector.getConfig().truck_2_max_len,
        detector.getConfig().truck_3_max_len
    };

    for (float boundary : boundaries)
    {
        const float margin = fmaxf(0.25f, boundary * 0.08f);
        if (fabsf(len - boundary) <= margin)
            return true;
    }

    // A missing/invalid peak count means the rule classifier has less shape
    // evidence and ML may provide a useful independent tie-breaker.
    return ev.num_peaks <= 0;
}

static const char *resolveMLLabel(const VehicleDetector &detector,
                                  const EventResult &ev,
                                  const char *mlLabel)
{
    if (!mlLabel)
        return "Unknown";

    if (strcmp(mlLabel, "Bus+Truck3") == 0)
    {
        // A combined ML label cannot be reliably split by length alone.
        // Especially, bus_max_len is an UPPER limit, not a lower Bus bound.
        // Keep the rule-based result rather than forcing Bus or Truck3.
        return nullptr;
    }

    if (strcmp(mlLabel, "Van+TruckS") == 0)
    {
        if (!isfinite(ev.estimated_length_m) || ev.estimated_length_m <= 0.0f)
            return nullptr;
        if (ev.estimated_length_m >= detector.getConfig().truck_s_max_len)
            return "TruckS";
        return "Van";
    }

    return mlLabel;
}

/** @brief Implements the ML-only classification operation. */
void VehicleDetector::classifyML(EventResult &ev)
{
    float probabilities[VehicleRF::kNumClasses] = {};
    const int prediction = predictVehicleML(ev, probabilities);
    copyVehicleClass(ev, VehicleRF::className(prediction));
}

/**
 * Rule-first hybrid classifier.
 *
 * The hand-tuned classifier remains the authority for normal, well-separated
 * events. The random forest is evaluated on the same event features and can
 * correct only an ambiguous rule result when its vote confidence is high.
 * This avoids allowing a noisy ML prediction to override reliable measured
 * length/shape rules while still using ML at bucket boundaries and when rule
 * evidence is incomplete.
 */
void VehicleDetector::classifyHybrid(EventResult &ev)
{
    classify(ev);
    // The existing six-class forest was not trained on the body descriptors.
    // Keep its optional corrections away from this heavy-vehicle decision.
    if (isfinite(ev.estimated_length_m) && ev.estimated_length_m >= 10.5f)
        return;
    char ruleLabel[sizeof(ev.vehicle_class)] = {};
    strncpy(ruleLabel, ev.vehicle_class,
            sizeof(ruleLabel) - 1);

    float probabilities[VehicleRF::kNumClasses] = {};
    const int prediction = predictVehicleML(ev, probabilities);
    const char *mlLabel = VehicleRF::className(prediction);

    // Rule-based classification is the default and remains the output when
    // the ML model is invalid, uncertain, or agrees with the rule result.
    copyVehicleClass(ev, ruleLabel);
    if (prediction < 0 || mlAndRuleAgree(ruleLabel, mlLabel))
        return;

    float mlConfidence = 0.0f;
    for (float probability : probabilities)
        mlConfidence = fmaxf(mlConfidence, probability);

    static constexpr float kHighMLConfidence = 0.72f;
    if (mlConfidence < kHighMLConfidence ||
        !ruleResultIsAmbiguous(*this, ev))
        return;

    const char *resolvedMLLabel = resolveMLLabel(*this, ev, mlLabel);
    if (resolvedMLLabel)
        copyVehicleClass(ev, resolvedMLLabel);
}

/** @brief Implements the reclassify operation. */
void VehicleDetector::reclassify(EventResult &ev)
{
    //classifyHybrid(ev);
    classify(ev);
}

// ============================================================
// Utility Functions
// ============================================================

/** @brief Implements the send full features operation. */
void send_full_features(const EventResult &ev, void (*wsCallback)(const char *))
{
    char msg[1024];
    int written = snprintf(msg, sizeof(msg),
                           "EVENT|%s|start_us:%lu|peak_us:%lu|end_us:%lu|dur:%.1f|peak:%.3f|mean:%.3f|std:%.3f|energy:%.3f|area:%.3f|rise:%.1f|decay:%.1f|skew:%.3f|kurt:%.3f|max_slope:%.3f|w50:%d|score:%d|class:%s|baseline:%.1f|spatial_speed:%.3f|samples:%lu|est_len:%.1f|num_peaks:%d|com_idx:%.2f|dft_re:%.3f|dft_im:%.3f|crest:%.3f|pk_dist:%.1f|zcr:%d|front_en:%.3f|flat:%.3f|dom_hz:%.1f",
                           ev.channel_id,
                           (unsigned long)ev.start_us,
                           (unsigned long)ev.peak_us,
                           (unsigned long)ev.end_us,
                           ev.duration_ms,
                           ev.peak_dev,
                           ev.mean_dev,
                           ev.std_dev,
                           ev.energy,
                           ev.area,
                           ev.rise_ms,
                           ev.decay_ms,
                           ev.skewness,
                           ev.kurtosis,
                           ev.max_slope,
                           ev.width_half_max,
                           ev.anomaly_score,
                           ev.vehicle_class,
                           ev.baseline_at_event,
                           ev.spatial_speed_ms,
                           (unsigned long)ev.sample_count,
                           ev.estimated_length_m,
                           ev.num_peaks,
                           ev.com_idx,
                           ev.dft_re,
                           ev.dft_im,
                           ev.crest_factor,
                           ev.peak_distance_ms,
                           ev.zero_crossings,
                           ev.front_energy_ratio,
                           ev.spectral_flatness,
                           ev.dominant_freq_hz,
                           "");
    if (written < 0)
        return;
    if (written >= (int)sizeof(msg))
        Serial.println("[WARN] Event message truncated");

    if (wsCallback)
        wsCallback(msg);
    #ifdef ENABLE_MQTT
        mqttPublishEvent(msg);
    #endif
    Serial.println(msg);
}

/** @brief Implements the report event operation. */
void reportEvent(const EventResult &ev, void (*wsCallback)(const char *))
{
    // Separate bounded record: the legacy full EVENT can exceed the MQTT
    // payload limit. Keep the new diagnostic features together and identifiable.
    char shapeMsg[448];
    snprintf(shapeMsg, sizeof(shapeMsg),
             "EVENT_SHAPE|%s|start_us:%lu|valid:%u|truncated:%u|valley:%.3f|valley_w:%.3f|left_en:%.3f|right_en:%.3f|e_front:%.3f|e_mid:%.3f|e_rear:%.3f|continuity:%.3f|broad:%.3f|center:%.3f|time_skew:%.3f|len:%.2f|class:%s",
             ev.channel_id, (unsigned long)ev.start_us,
             ev.shape.valid ? 1U : 0U, ev.shape.truncated ? 1U : 0U,
             ev.shape.valley_depth, ev.shape.valley_width,
             ev.shape.valley_left_energy, ev.shape.valley_right_energy,
             ev.shape.energy_front, ev.shape.energy_middle, ev.shape.energy_rear,
             ev.shape.continuity, ev.shape.broad_fraction, ev.shape.center,
             ev.shape.temporal_skew, ev.estimated_length_m, ev.vehicle_class);
    if (wsCallback) wsCallback(shapeMsg);
    #ifdef ENABLE_MQTT
        mqttPublishEvent(shapeMsg);
    #endif
    if (send_full_event_features)
    {
        send_full_features(ev, wsCallback);
        return;
    }

    char msg[256];
    snprintf(msg, sizeof(msg),
             "EVENT|%s|dur:%.1f|peak:%.3f|w50:%d|rise:%.1f|class:%s|score:%d|crest:%.6f|len:%.1f|peaks:%d|pkdist:%.1f",
             ev.channel_id, ev.duration_ms, ev.peak_dev, ev.width_half_max,
             ev.rise_ms, ev.vehicle_class, ev.anomaly_score, ev.crest_factor,
             ev.estimated_length_m, ev.num_peaks, ev.peak_distance_ms);
    if (wsCallback)
        wsCallback(msg);
    Serial.printf("[%s] %.1fms peak=%.3f w50=%d class=%s len=%.1fm peaks=%d\n",
                  ev.channel_id, ev.duration_ms, ev.peak_dev, ev.width_half_max,
                  ev.vehicle_class, ev.estimated_length_m, ev.num_peaks);

    #ifdef ENABLE_MQTT
        mqttPublishEvent(msg);
    #endif
}
