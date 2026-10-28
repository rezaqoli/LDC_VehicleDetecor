/** Public interface and data declarations for VehicleRF. */
#pragma once
#include <stdint.h>

namespace VehicleRF {
static constexpr int kNumFeatures = 15;
static constexpr int kNumClasses = 6;
// Inputs MUST be in this exact order, matching the training dataset:
// duration_ms, peak_dev, energy, area, width_half_max, rise_ms, decay_ms,
// mean_dev, std_dev, num_peaks, max_slope, com_idx, crest_factor,
// skewness, kurtosis.
int predict(const float features[kNumFeatures], float probabilities[kNumClasses] = nullptr);
const char* className(int classId);
}
