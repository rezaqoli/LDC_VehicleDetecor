#include "VehicleShape.h"
#include <math.h>

VehicleShape extractVehicleShape(const float *samples, uint32_t count, bool complete)
{
    VehicleShape out;
    out.truncated = !complete;
    if (!complete || !samples || count < 20 || count > 768) return out;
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
