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
void VehicleDetector::noteInvalidSample(uint32_t now_ms) { calibrator_.onInvalidSample(now_ms); }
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
void VehicleDetector::extract_features(uint32_t end_us, EventResult &ev)
{
    int n = signal_cnt_;
    ev.start_us = ev_start_us_;
    ev.peak_us = ev_peak_us_;
    ev.end_us = end_us;
    ev.duration_ms = (end_us - ev_start_us_) / 1000.0f;
    ev.sample_count = (uint32_t)n;
    ev.baseline_at_event = baseline_;
    ev.spatial_speed_ms = 0.0f;
    strncpy(ev.channel_id, id_, sizeof(ev.channel_id) - 1);
    ev.channel_id[sizeof(ev.channel_id) - 1] = '\0';

    if (dual_loop_mode_)
    {
        int copy_count = (n < EventResult::MAX_EVENT_SIGNAL) ? n : EventResult::MAX_EVENT_SIGNAL;
        for (int i = 0; i < copy_count; i++)
        {
            ev.time_sig[i] = signal_[i];
        }
    }

    // --- Basic stats ---
    int peak_idx = 0;
    ev.num_peaks = 0;
    for (int i = 1; i < n; i++)
    {
        if (signal_[i] > signal_[peak_idx])
            peak_idx = i;
    }
    ev.peak_dev = ev_peak_dev_;
    ev.rise_ms = (ev_peak_us_ - ev_start_us_) / 1000.0f;
    ev.decay_ms = (end_us - ev_peak_us_) / 1000.0f;

    // float sum = 0, sum_sq = 0;
    // for (int i = 0; i < n; i++)
    // {
    //     sum += signal_[i];
    //     sum_sq += signal_[i] * signal_[i];
    // }
    // ev.mean_dev = sum / n;
    // ev.energy = sum_sq * 5.0f / 1000.0f;
    // ev.area = sum * 5.0f / 1000.0f;

    // float var = 0;
    // for (int i = 0; i < n; i++)
    // {
    //     float v = signal_[i] - ev.mean_dev;
    //     var += v * v;
    // }
    // ev.std_dev = sqrtf(var / n);
    // if (ev.std_dev < 1e-6f)
    //     ev.std_dev = 1e-6f;

    // float rms = sqrtf(sum_sq / n);
    // ev.crest_factor = (rms > 1e-9f) ? (ev.peak_dev / rms) : 0.0f;

    // // --- Skewness, Kurtosis, CoM ---
    // float sk = 0;
    // float mass_sum = 0.0f;
    // float weight_sum = 0.0f;
    // for (int i = 0; i < n; i++)
    // {
    //     float v = signal_[i] - ev.mean_dev;
    //     float z = v / ev.std_dev;
    //     sk += z * z * z;

    //     float w = signal_[i] > 0.0f ? signal_[i] : 0.0f;
    //     weight_sum += w;
    //     mass_sum += (float)i * w;
    // }
    // ev.skewness = sk / n;
    // ev.kurtosis = 0.0f;
    // ev.com_idx = (weight_sum > 0.0f) ? (mass_sum / weight_sum) : 0.0f;

    // // --- Zero crossings (relative to mean) ---
    // ev.zero_crossings = 0;
    // for (int i = 1; i < n; i++)
    // {
    //     if ((signal_[i - 1] - ev.mean_dev) * (signal_[i] - ev.mean_dev) < 0)
    //         ev.zero_crossings++;
    // }

    // // --- Front energy ratio ---
    // float front_sum_sq = 0;
    // int half_n = n / 2;
    // for (int i = 0; i < half_n; i++)
    //     front_sum_sq += signal_[i] * signal_[i];
    // ev.front_energy_ratio = (sum_sq > 1e-9f) ? (front_sum_sq / sum_sq) : 0.5f;

    // --- Peak detection & axle distance ---
    const float peak_threshold = ev.peak_dev * cfg_.peak_prominence_ratio;
    const float min_prominence = fmaxf(cfg_.peak_prominence_abs, peak_threshold);
    const float min_peak_height = fmaxf(cfg_.peak_prominence_abs, ev.peak_dev * 0.25f);
    int peak_indices[8] = {-1, -1, -1, -1, -1, -1, -1, -1};
    int peak_count = 0;

    for (int i = 1; i < n - 1 && peak_count < 8; i++)
    {
        if (!(signal_[i] >= signal_[i - 1] && signal_[i] >= signal_[i + 1]))
            continue;

        if (signal_[i] < min_peak_height)
            continue;

        float left_min = signal_[i];
        for (int L = i - 1; L >= 0; --L)
        {
            if (signal_[L] < left_min)
                left_min = signal_[L];
        }

        float right_min = signal_[i];
        for (int R = i + 1; R < n; ++R)
        {
            if (signal_[R] < right_min)
                right_min = signal_[R];
        }

        float prominence = signal_[i] - fmaxf(left_min, right_min);
        if (prominence < min_prominence)
            continue;

        if (peak_count > 0)
        {
            const int min_spacing_samples = (int)ceilf(cfg_.min_axle_distance_ms / 5.0f);
            if ((i - peak_indices[peak_count - 1]) < min_spacing_samples)
                continue;
        }

        peak_indices[peak_count++] = i;
    }

    if (peak_count == 0 && ev.peak_dev >= effective_absolute_min_dev_)
        peak_count = 1;

    ev.num_peaks = peak_count;

    if (peak_count >= 2)
    {
        float total_dist = 0;
        for (int i = 1; i < peak_count; i++)
            total_dist += (peak_indices[i] - peak_indices[i - 1]) * 5.0f;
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

    // // --- Width at half max ---
    // float half_peak = ev.peak_dev * 0.5f;
    // int width_samples = 0;
    // for (int i = 0; i < n; i++)
    // {
    //     if (signal_[i] >= half_peak)
    //         width_samples++;
    // }
    // ev.width_half_max = width_samples;

    // // --- Max slope ---
    // float max_slope = 0;
    // for (int i = 1; i < n; i++)
    // {
    //     float sl = fabsf(signal_[i] - signal_[i - 1]) / 5.0f;
    //     if (sl > max_slope)
    //         max_slope = sl;
    // }
    // ev.max_slope = max_slope;

    // // --- Anomaly score ---
    // ev.anomaly_score = (int)((ev.peak_dev / fmaxf(effective_enter_thresh_, 1e-6f)) * 20.0f);
    // if (ev.anomaly_score > 100)
    //     ev.anomaly_score = 100;

    // --- Length estimation (single loop fallback) ---
    if (n > 1 && !dual_loop_mode_)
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
    float len = ev.estimated_length_m;
    int peaks = ev.num_peaks;
    float abs_skew = fabsf(ev.skewness);
    float crest = ev.crest_factor;
    float width_ratio = (ev.sample_count > 0) ? ((float)ev.width_half_max / (float)ev.sample_count) : 0.0f;
    float com_norm = (ev.sample_count > 1) ? (ev.com_idx / (float)(ev.sample_count - 1)) : 0.5f;
    float peak_to_thresh = ev.peak_dev / fmaxf(effective_enter_thresh_, 1e-6f);

    // Score buckets
    int motor = 0, car = 0, pickup = 0, van = 0, bus = 0;
    int truck_s = 0, truck_2 = 0, truck_3 = 0, truck_4 = 0;


    // // 3. AXLE SPACING (normalized to meters)
    if (ev.peak_distance_ms > 0)
    {
        float axle_spacing_meters = 0.0f;

        if (ev.spatial_speed_ms > 1.0f)
        {
            axle_spacing_meters = ev.peak_distance_ms * 0.001f * ev.spatial_speed_ms;
        }
        else
        {
            float assumed_speed_ms = cfg_.default_speed_kmh / 3.6f;
            axle_spacing_meters = ev.peak_distance_ms * 0.001f * assumed_speed_ms;
        }

        if (axle_spacing_meters < 2.5f)
        {
            car += 3;
            pickup += 2;
        }
        else if (axle_spacing_meters < 3.5f)
        {
            pickup += 3;
            van += 2;
            truck_s += 2;
        }
        else if (axle_spacing_meters < 5.0f)
        {
            truck_2 += 4;
            truck_s += 2;
            bus += 2;
        }
        else
        {
            truck_3 += 4;
            truck_4 += 5;
            bus += 3;
        }
    }

    // 4. CREST FACTOR
    if (crest > cfg_.classify_crest_spiky)
    {
        motor += 3;
        car += 3;
    }
    else if (crest > cfg_.classify_crest_broad)
    {
        car += 2;
        pickup += 2;
        van += 1;
    }
    else
    {
        bus += 3;
        truck_2 += 2;
        truck_3 += 2;
        truck_4 += 2;
        van += 1;
    }

    // 5. SKEWNESS & CoM (symmetry)
    if (abs_skew < cfg_.classify_skew_tol && com_norm > cfg_.classify_com_center_min && com_norm < cfg_.classify_com_center_max)
    {
        car += 2;
        van += 2;
        bus += 1;
    }
    else if (abs_skew > cfg_.classify_skew_high || com_norm < cfg_.classify_com_edge_min || com_norm > cfg_.classify_com_edge_max)
    {
        pickup += 2;
        truck_2 += 1;
        truck_3 += 1;
        truck_4 += 1;
    }

    // 6. RISE TIME
    if (ev.rise_ms < cfg_.classify_rise_short_ms)
    {
        motor += 3;
        car += 2;
    }
    else if (ev.rise_ms < cfg_.classify_rise_mid_ms)
    {
        car += 2;
        pickup += 2;
        van += 1;
    }
    else if (ev.rise_ms < cfg_.classify_rise_long_ms)
    {
        van += 1;
        bus += 2;
        truck_2 += 2;
    }
    else
    {
        bus += 3;
        truck_3 += 2;
        truck_4 += 2;
    }

    // 7. ENERGY LEVEL
    if (ev.energy < cfg_.classify_energy_low)
    {
        motor += 2;
        car += 1;
    }
    else if (ev.energy < cfg_.classify_energy_mid)
    {
        car += 2;
        pickup += 1;
        van += 1;
    }
    else if (ev.energy < cfg_.classify_energy_high)
    {
        pickup += 2;
        van += 2;
        truck_s += 1;
    }
    else
    {
        bus += 2;
        truck_2 += 2;
        truck_3 += 3;
        truck_4 += 3;
    }

    // 8. WIDTH RATIO
    if (width_ratio < cfg_.classify_width_medium)
    {
        motor += 2;
        car += 2;
    }
    else if (width_ratio < cfg_.classify_width_wide)
    {
        car += 2;
        pickup += 2;
        van += 2;
        truck_s += 1;
    }
    else
    {
        bus += 3;
        truck_2 += 2;
        truck_3 += 2;
        truck_4 += 2;
    }

    // 9. ZERO CROSSINGS
    if (ev.zero_crossings <= 1)
    {
        car += 2;
        motor += 1;
    }
    else if (ev.zero_crossings <= 3)
    {
        pickup += 2;
        van += 2;
        truck_s += 1;
    }
    else if (ev.zero_crossings <= 6)
    {
        truck_2 += 3;
        truck_s += 1;
        van += 1;
    }
    else
    {
        truck_3 += 3;
        truck_4 += 4;
        bus += 2;
    }

    // 10. FRONT ENERGY RATIO
    if (ev.front_energy_ratio < 0.4f || ev.front_energy_ratio > 0.6f)
    {
        truck_2 += 1;
        truck_3 += 1;
        truck_4 += 1;
        pickup += 1;
    }
    else
    {
        car += 1;
        van += 1;
        bus += 1;
    }


    // 2. NUM PEAKS (axle count proxy)
    if (peaks <= 1)
    {
        motor += 2;
        car += 2;
        van += 2;
        pickup  += 2;
        truck_s += 2;
        bus     +=2;
        truck_2 = truck_3 = truck_4 = 0;
    }
/** @brief Implements the if operation. */
    else if (peaks == 2)
    {
        //car += 2;
        //pickup += 4;
        motor = car = pickup = van = 0;
        van += 3;
        truck_s += 2;
        truck_2 += 8;
        truck_3 += 5;
    }
/** @brief Implements the if operation. */
    else if (peaks == 3)
    {
        motor = car = pickup = van = truck_s = 0;
        truck_2 += 5;
        truck_s += 3;
        van += 2;
        pickup += 1;
        truck_3 += 10;
        truck_4 += 8;
    }
/** @brief Implements the if operation. */
    else if (peaks == 4)
    {
        motor = car = pickup = van = truck_s = 0;
        truck_3 += 16;
        truck_2 += 12;
        truck_4 += 20;
        bus += 6;
    }
    else
    {
        motor = car = pickup = van = truck_s = 0;
        truck_4 += 20;
        truck_3 += 20;
        bus += 6;
    }

        // 1. LENGTH CLASSIFICATION (heaviest weight)
    if (len > 0.0f)
    {
        if (len < cfg_.motor_max_len)
        {
            motor += 8;
            car += 1;
            pickup = van = 0;
            truck_s= 0;
            bus    = 0;
            truck_4= 0;
            truck_3= 0;
            truck_2= 0;

        }
/** @brief Implements the if operation. */
        else if (len < cfg_.car_max_len)
        {
            car += 10;
            pickup += 2;
            motor += 1;

            van    = 0;
            truck_s= 0;
            bus    = 0;
            truck_4= 0;
            truck_3= 0;
            truck_2= 0;
        }
/** @brief Implements the if operation. */
        else if (len < cfg_.pickup_max_len)
        {
            motor   = 0;
            bus    = 0;
            truck_4= 0;
            truck_3= 0;
            truck_2= 0;
            pickup += 10;
            car += 2;
            van += 1;
        }
/** @brief Implements the if operation. */
        else if (len < cfg_.van_max_len)
        {
            motor   = 0;
            car     = 0;
            bus    = 0;
            truck_4= 0;
            truck_3= 0;
            truck_2= 0;
            van += 10;
            pickup += 2;
            bus += 1;
            truck_s += 5;
        }
/** @brief Implements the if operation. */
        else if (len < cfg_.truck_s_max_len)
        {
            motor   = 0;
            car     = 0;
            truck_s += 10;
            van += 2;
            truck_2 += 8;
            bus += 8;
        }
/** @brief Implements the if operation. */
        else if (len < cfg_.truck_2_max_len)
        {
            motor   = 0;
            car     = 0;
            pickup  = 0;
            truck_2 += 10;
            truck_s += 2;
            van     += 2;
            truck_3 += 8;
            bus += 8;
        }
/** @brief Implements the if operation. */
        else if (len < cfg_.truck_3_max_len)
        {
            motor = car = pickup = truck_s  = 0;
            truck_3 += 10;
            truck_2 += 4;
            truck_4 += 5;
            bus += 8;
        }
        else
        {
            motor = car = pickup = van = truck_s = truck_2 = 0;
            truck_4 += 14;
            truck_3 += 2;
            bus += 4;
        }
    }

    // ========== Winner selection ==========
    const char *label = "Unknown";
    int best = motor;

    if (car > best)        { best = car;      label = "Car"; }
    if (pickup > best)     { best = pickup;   label = "Pickup"; }
    if (van > best)        { best = van;      label = "Van"; }
    if (bus > best)        { best = bus;      label = "Bus"; }
    if (truck_s > best)    { best = truck_s;  label = "TruckS"; }
    if (truck_2 > best)    { best = truck_2;  label = "Truck2"; }
    if (truck_3 > best)    { best = truck_3;  label = "Truck3"; }
    if (truck_4 > best)    { best = truck_4;  label = "Truck4+"; }

    if (!label)
        label = "Unknown";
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
        if (!isfinite(ev.estimated_length_m) || ev.estimated_length_m <= 0.0f)
            return nullptr;
        if (ev.estimated_length_m >= detector.getConfig().bus_max_len)
            return "Bus";
        return "Truck3";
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
    EventResult ruleEvent = ev;
    classify(ruleEvent);
    char ruleLabel[sizeof(ruleEvent.vehicle_class)] = {};
    strncpy(ruleLabel, ruleEvent.vehicle_class,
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
