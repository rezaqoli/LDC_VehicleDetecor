# LDC1614 firmware: program flow and function reference

This guide describes the source inspected on 2026-10-31, with the classification section updated on 2026-11-07. It covers the C++ files in `src`, including internal helpers, background tasks, and the generated ML inference functions. Related declarations and constants live in `include`. For the new Bus/Truck4+ shape features, thresholds, tests, and limitations, see [BUS_TRUCK_CLASSIFICATION.md](BUS_TRUCK_CLASSIFICATION.md).

## 1. What the program does

The ESP32-S3 reads two LDC1614 inductance sensors, each with four channels. Each channel represents an inductive road loop. A vehicle changes the loop signal; the firmware detects the change, captures its duration and shape, assigns a vehicle class, and sends reports through WebSocket and MQTT. Configured pairs of loops also measure travel time, from which speed and estimated length are calculated.

Names such as `S1C0` mean sensor 1, channel 0. Internally, sensor indices are zero-based: sensor 1 is index 0 and sensor 2 is index 1. Channels are 0 through 3. A channel number alone does not determine its physical lane: speed pairs and loop geometry are separate configuration objects.

```mermaid
flowchart TD
    A[setup: restore configuration and initialize hardware] --> B[FreeRTOS tasks]
    B --> C[Sensor task: read eight channels]
    C --> D[rawQueue: timestamped RawFrame]
    D --> E[Detector task: one detector per channel]
    E --> F[Single loop: classify and report]
    E --> G[eventQueue: completed events from paired loops]
    G --> H[Speed task: match two events]
    H --> I[Speed and length calculation, then reclassification]
    I --> J[Traffic rules and optional between-lines aggregation]
    F --> K[WebSocket queue and MQTT queue]
    J --> K
    K --> L[Browser dashboards and remote broker]
```

### Startup and scheduling

`setup()` restores NVS configuration before configuring the sensors. It initializes two I2C buses, the HTTP and WebSocket servers, MQTT, queues, mutexes, traffic statistics, power monitoring, GNSS state, and SMS contacts. It fills the free-event and free-WebSocket-message queues with pointers to preallocated objects, then starts the tasks below. Failed creation of the checked queues, mutexes, or tasks stops startup in an infinite loop.

| Task function | Core / priority in current `setup()` | Work |
| --- | --- | --- |
| `taskSensorReading` | 0 / 2 | Attempts eight channel reads every `SAMPLING_MS`, currently 5 ms. |
| `taskDetector` | 0 / 1 | Calibrates detectors and consumes frames to detect vehicles. |
| `taskSpeedMatch` | 0 / 1 | Pairs completed channel events and computes speed. |
| `taskStatsReporter` | 0 / 2 | Checks reporting deadlines about once per second. |
| `taskPowerMonitor` | 0 / 5 | Measures battery and solar voltages periodically. |
| `taskTimeSync` | 0 / 4 | Synchronizes the system clock through the modem. |
| `taskMqttPublisher` | 1 / 5 | Publishes queued messages and services MQTT reception/reconnection. |
| `taskWsLoop` | 1 / 3 | Services WebSocket connections and outgoing messages. |
| `taskLTEInit` | 1 / 3 | Initializes the modem and data connection, then deletes itself. |
| `taskLTEStatusMonitor` | 1 / 6 | Checks connectivity and attempts recovery every minute. |
| `taskWebServer` | 1 / 4 | Services HTTP requests. |

These values come from task creation calls, which take precedence over older comments above task definitions. `loop()` blocks indefinitely; the application runs in FreeRTOS tasks. `taskSmsService`, `taskGnssIdleWatcher`, and `taskLTECommandConsole` exist but their task-creation calls are commented out in the inspected `setup()`.

### Main data structures and ownership

| Structure / resource | Meaning and use |
| --- | --- |
| `RawFrame` | Eight sensor readings plus a microsecond timestamp. Despite the field name `filtered`, the driver fills these fields with sensor results; detector smoothing happens later. |
| `VehicleDetector det[2][4]` | Independent calibration, entry/exit state, and waveform buffer for each channel. |
| `EventResult` | Start/peak/end times, duration, shape features, class, estimated length, and waveform arrays. A field's presence does not guarantee it is currently calculated. |
| `LoopConfig` / `loopCfg` | Enabled flag, two channel addresses, and physical distance for each of four possible speed pairs. |
| `SpeedPairState` / `speedState` | Pending events plus the last completed speed, length, class, delay, and update time. |
| `SensorDataSnapshot` / `latestData` | Shared latest readings and detector status, protected by `dataMutex`. |
| `eventPool` / `eventPoolRefs` | Fixed storage for completed events. Reference counts allow one event to belong to multiple configured pairs. |
| `wsTxPool` | Fixed outgoing WebSocket message storage, recycled after broadcasting. |
| `statsMutex`, bus mutexes, `wsMutex`, modem mutex | Protect statistics, I2C transactions, WebSocket broadcasting, and modem access respectively. |

Queue sends commonly have zero wait time. A full queue or exhausted pool can therefore cause data loss; this is a bounded-memory design rather than durable event storage.

## 2. Vehicle detection and classification

Source: [VehicleDetector.cpp](src/VehicleDetector.cpp).

### `VehicleDetector::feed(raw, ts_us, result)` — the critical detection function

This function consumes one reading for one channel. It returns `true` only when it has completed an event and populated `result`.

1. **WARMUP:** count startup samples, then switch to calibration. The detector task also requests calibration at startup.
2. **CALIBRATING:** smooth readings, accumulate mean and variance using incremental statistics, and estimate noise from adjacent sample differences. Call `finishCalibration()` after enough samples.
3. **IDLE:** smooth the sample and calculate relative deviation: `(filtered - baseline) / baseline`. Decide whether the signal indicates a vehicle using the configured entry mode.
4. **IN_EVENT:** store deviation samples, update the peak and its timestamp, and wait for a sustained fall below the exit level. Once minimum duration, peak, sample-count, and exit-hysteresis conditions pass, extract features and run `classify()`. Exceeding `max_event_ms` also emits a truncated event. Buffer overflow, invalid samples during an event, and timeout mark its body shape incomplete.

Baseline entry mode accepts either a sufficiently strong, fast rise or a smaller sustained rise above the absolute minimum. Derivative mode compares sample-to-sample changes with calibrated difference noise; it accepts a sharp edge or accumulated slow rise and confirms that the signal does not immediately collapse. The event starts at confirmation, not at the earliest physical leading edge.

During a suspected or active event, activity flags keep the adaptive calibrator from treating ordinary vehicle changes as quiet baseline samples. Exit thresholds combine a fraction of the event peak with a noise/threshold floor. Several consecutive low samples are required to finish the event.

### Detector configuration, calibration, and state helpers

| Function | What it does and how |
| --- | --- |
| `VehicleDetector(...)` | Copies the channel ID/configuration, transfers calibration settings to `AutoCalibrator`, resets to warmup, and initializes calibration bookkeeping. |
| `setConfig(c)` | Replaces the detector configuration, clears entry tracking when entry mode changes, updates calibrator settings, and refreshes effective thresholds. |
| `getConfig()` | Returns a copy of the active detector configuration. |
| `setDualLoopMode(enabled)` / `isDualLoopMode()` | Set/read whether this channel belongs to an enabled speed pair. This controls waveform copying and single-loop length estimation. |
| `startCalibration()` | Requests manual calibration. If no baseline exists, switches the detector into its initial calibration state. |
| `finishCalibration()` | Converts accumulated statistics into baseline/noise values, rejects unstable windows, seeds the adaptive calibrator, and emits calibration status messages. |
| `recalcThresholds()` | Derives relative thresholds from noise divided by baseline, bounded by configured minimum/maximum values; falls back to manual thresholds when adaptation is unavailable. |
| `smoothInput(val)` | Applies exponential smoothing: previous value times `1-alpha` plus new value times `alpha`; the first sample seeds the filter. |
| `syncCalibration(update, now_ms)` | Copies the calibrator's active model into detection state. Applied manual/automatic models reset filter history and can end an in-progress event; reports model changes and rejected windows. |
| `resetFilterHistory(seed)` | Seeds smoothed/previous readings and resets entry tracking to avoid a false edge after calibration. |
| `reset_state(s)` | Changes state and clears startup/calibration/event counters, waveform count, anomaly, timestamps, and entry tracking. |
| `reset_entry_tracking()` | Clears derivative candidate, origin, timestamps, confirmation count, and slow-entry tracking. |
| `clampf(v, lo, hi)` | Swaps reversed bounds if needed, then constrains a float to the interval. |
| `noteInvalidSample(now_ms)` | Forwards a failed/zero sensor read to calibrator health tracking and marks an active event's waveform incomplete. |
| `setAutoReanchorEnabled(enabled)` / `autoReanchorEnabled()` | Update/read permission to replace a drifted baseline using stable shadow measurements. |
| `baseline()`, `noiseStd()`, `noiseRms()`, `noisePercent()` | Read the calibrator's model. `noisePercent()` is a ratio, despite its name; multiplying by 100 gives percent. |
| `id()`, `currentAnomaly()`, `activitySuspected()` | Return channel name, current relative deviation, and whether a suspected/active event exists. |
| `calibrator()` (const and mutable) | Return a reference to the channel's calibration engine. |
| `confidence()`, `driftScore()`, `health()` | Expose calibration confidence, baseline drift, and sensor health; these are distinct from ML confidence. |
| `buildCalibStatus(...)`, `buildDetailedCalibStatus(...)` | Delegate formatted diagnostic output to the calibrator. |

### `extract_features(end_us, ev)`

Writes event timestamps, duration, sample count, baseline, channel ID, peak deviation, rise time, decay time, peak count, and average spacing between accepted peaks. For paired channels it also copies the recorded waveform. Local maxima must exceed height/prominence checks and be separated by `min_axle_distance_ms`; up to eight peaks are accepted. Peak timing, slopes, and integrals use `SAMPLING_MS`.

Flat plateaus contribute one centered candidate. Prominence searches stop at equal or taller neighbouring peaks, so a shallow ripple cannot borrow prominence from distant quiet endpoints. Within the minimum spacing, the stronger candidate replaces the weaker one. Empty/out-of-bounds captures, nonfinite samples, and peak timestamps outside the event are rejected before buffer access; unsigned timestamp wrap remains valid. Output waveform storage is cleared on reuse. `classify()` rejects malformed basic statistics and validates body-feature ratios and their energy sum before using them.

For a single loop, estimated length is `duration_seconds * default_speed_kmh / 3.6`, with a 0.5 m minimum. That speed is assumed, not measured. For paired channels, the speed task supplies length later.

Mean, standard deviation, energy, area, crest factor, amplitude skewness, kurtosis, center of mass, half-height width, maximum slope, and front energy ratio are actively calculated. Disabled spectral outputs and pending paired-event length are reset to zero. `VehicleDetector::extractVehicleShape()` in `src/VehicleDetector.cpp` adds normalized valley depth/width, lobe energies, energy thirds, continuity, broadness, temporal center, and temporal skewness. These descriptors travel with `EventResult`, so later reclassification does not read another vehicle's waveform. Incomplete or invalid waveforms cannot provide Bus body evidence. The separate temporal skew does not change the meaning of the forest's existing amplitude-skew input.

### Classification functions

| Function | What it does and how |
| --- | --- |
| `classify(ev)` | Builds floating-point scores from overlapping length bands, peak counts, and statistical shape. Bus additionally requires complete continuous-body evidence and a 1.5-point winning margin. A substantial internal valley in a long vehicle supports Truck4+. Weak or nearly tied evidence becomes Unknown. |
| `predictVehicleML(ev, probabilities)` | Constructs the exact 15-feature vector expected by `VehicleRF`; rejects nonpositive duration and delegates forest inference. |
| `copyVehicleClass(ev, label)` | Copies a label into the fixed-size class buffer and terminates it; null labels become `Unknown`. |
| `mlAndRuleAgree(ruleLabel, mlLabel)` | Checks exact equality and treats Bus/Truck3 or Van/TruckS as agreeing with the corresponding ML combined class. |
| `ruleResultIsAmbiguous(detector, ev)` | Returns true for invalid/missing length, nonpositive peak count, or length near a configured boundary. The boundary margin is `max(0.25 m, 8% of boundary)`. |
| `resolveMLLabel(detector, ev, mlLabel)` | Leaves `Bus+Truck3` unresolved to preserve the rule result; length alone cannot safely split it. `Van+TruckS` becomes TruckS at/above `truck_s_max_len`, otherwise Van. Invalid length prevents that split. |
| `classifyML(ev)` | Runs only the forest and copies its winning label, including combined labels. Invalid inference becomes `Unknown`. |
| `classifyHybrid(ev)` | Runs rules first and preserves their result for finite lengths at least 10.5 m. For shorter or missing lengths, evaluates ML and overrides a disagreement only if rules are ambiguous and the largest ML score is at least 0.72. Unresolved combined labels preserve the rule result. |
| `reclassify(ev)` | Runs `classify()` again, typically after the speed task supplies measured speed and estimated length. |
| `send_full_features(ev, callback)` | Formats a detailed `EVENT` record and sends it through the callback and MQTT. Checks whether its local formatting buffer truncated the message. |
| `reportEvent(ev, callback)` | Sends a separate bounded `EVENT_SHAPE` diagnostic, then detailed reporting when `send_full_event_features` is true; otherwise formats a shorter `EVENT` record. The diagnostic is not an additional vehicle count. |

Winner selection permits Motor to win and rejects low scores or insufficient margins. The hybrid's separate ambiguity test does not measure the actual rule score margin. A 0.72 ML score is a decision threshold, not demonstrated 72% real-world accuracy. The active feed/reclassification paths currently select rules, not hybrid inference.

## 3. The embedded random forest

Source: [VehicleRF.cpp](src/VehicleRF.cpp), interface: [VehicleRF.h](include/VehicleRF.h).

The large generated node arrays contain an already trained model exported from `model.joblib`; the firmware does inference, not training. Each node occupies eight bytes. Branch nodes encode a feature index, floating-point threshold bits, and a relative jump. Leaves pack six class scores quantized to bytes.

| Function | What it does and how |
| --- | --- |
| `VehicleRF::predict(features, probabilities)` | Rejects null/nonfinite inputs. Traverses each tree from its root: left when the chosen feature is at most the threshold, otherwise jump to the right child. Adds the leaf scores, selects the largest total, and optionally divides totals by `255 * tree_count` to return class scores. Returns `-1` on invalid input. |
| `VehicleRF::className(id)` | Maps a valid class index to its label; invalid indices return `Unknown`. |

Feature order must remain: duration, peak deviation, energy, area, half-height width, rise time, decay time, mean deviation, standard deviation, peak count, maximum slope, center of mass, crest factor, skewness, kurtosis. The model has six labels: `Bus+Truck3`, `Car`, `Pickup`, `Truck2`, `Truck4+`, `Van+TruckS`. It has no separate Motor class and does not directly consume estimated length or measured speed.

The hybrid may help near rule boundaries when ML inputs match the training pipeline. Its actual benefit requires labeled vehicle recordings and comparison of rules, ML, and hybrid on the same held-out data. Assumed single-loop speed and training/deployment differences limit any accuracy claim. The new body descriptors are not inputs to the existing forest; using them in ML requires retraining/export. Calling the hybrid also makes the large forest reachable in the firmware image; flash size must be checked before deployment.

## 4. Sampling, event ownership, and speed calculation

Sources: [SensorDriver.cpp](src/SensorDriver.cpp), [Tasks.cpp](src/Tasks.cpp).

| Function | What it does and how |
| --- | --- |
| `configureSensor<I2C>(bus, ldc, lc)` | Programs conversion time and drive current for four channels, then enables multichannel configuration using the first channel's L/C values. Explicit instantiations support `TwoWire` and `SoftWire`. |
| `readSensorChannels<I2C>(...)` | Locks the selected I2C bus for up to 4 ms, reads four channel results, stores successful nonzero readings, then releases the mutex. Unread entries stay zero. |
| `taskSensorReading(...)` | Uses `vTaskDelayUntil` for periodic acquisition, timestamps a frame, reads both sensors, and attempts to queue the frame without waiting. |
| `allocEventSlot()` | Pops a free event pointer and initializes its protected reference count to one. Returns null if none is available. |
| `retainEventSlot(slot)` | Increments a pool object's reference count under a critical section when another speed-pair slot also owns it. |
| `releaseEventSlot(slot)` | Decrements references; returns the pointer to the free-event queue when the last reference is released. |
| `onRecalibrate(id)` | Queues `AUTO_RECALIBRATED` for dashboards after automatic baseline replacement. |
| `ledBlink(index, interval_ms)` | Toggles a sensor LED when enough time has passed. Its argument is an index into the eight-element LED array, despite being named `pin`. |
| `taskDetector(...)` | Requests calibration for all channels; consumes raw frames; forwards zero readings as invalid samples; calls each detector's `feed`. Runs raw traffic checks on every completed event. Single-loop events are reported/counted immediately; paired-channel events are copied into pooled queue slots. Also refreshes the shared sensor snapshot and LED indications. |
| `taskSpeedMatch(...)` | Consumes pooled events, assigns them to matching enabled pair endpoints, and retains references for shared events. Replaces pending events when new ones arrive, expires lone events after the pair timeout, rejects identical endpoints, and computes results when both endpoints are available. Releases both event references afterward. |
| `taskWebServer(...)` | Services HTTP approximately every 10 ms and advertises mDNS after station connectivity. Skips HTTP handling during modem OTA to avoid concurrent use of Arduino's global flash updater. |
| `taskWsLoop(...)` | Services incoming WebSocket traffic, drains up to four queued messages per iteration, recycles their buffers, and sends a latest-reading snapshot about every 50 ms when streaming is enabled. |
| `taskStatsReporter(...)` | Calls `trafficStatsPeriodic()` approximately once per second. |

### Exact speed formula

The speed task uses **event end timestamps**, not start times or waveform cross-correlation:

```text
delay_seconds = abs(event1.end_us - event2.end_us) / 1,000,000
speed_m_s = configured_distance_m / delay_seconds
speed_km_h = speed_m_s * 3.6
length_m = speed_m_s * average(event1.duration_ms, event2.duration_ms) / 1000
```

Accepted delays are greater than 0.05 ms and less than 1000 ms. With 2 m separation and 100 ms delay, speed is 72 km/h; an average event duration of 250 ms gives 5 m estimated length. Matching is by configured channel and pending arrival, not a full vehicle identity association algorithm. Absolute delay removes direction information, and occupancy time can include loop geometry and detector entry/exit effects.

After calculation, the task updates both events' estimated length, calls `reclassify`, updates `speedState`, records dual-match statistics, reports two channel events, optionally reports an aggregate, and emits an ordinary `SPEED` message. Two pair matches therefore still yield two vehicle counts in the current statistics path even if they also form a between-lines aggregate.

## 5. Adaptive calibration

Source: [AutoCalibrator.cpp](src/AutoCalibrator.cpp).

The calibrator maintains an active baseline/noise model and separate shadow blocks. Active tracking follows small quiet changes; shadow analysis looks for a stable replacement baseline after a larger shift. Event flags and post-event holdoff reduce contamination from passing vehicles.

| Function | What it does and how |
| --- | --- |
| `AutoCalibrator()` / `AutoCalibrator(cfg)` | Initialize model/state/counters and shadow arrays; the second constructor applies custom settings. |
| `elapsed(now, then)` | Computes unsigned elapsed milliseconds using subtraction. |
| `setConfig(cfg)` / `getConfig()` | Set/read adaptation configuration. |
| `begin(now_ms)` | Resets the model, establishes initial times, and resets shadow collection. |
| `reset()` | Clears model/noise/confidence, event flags, health timers, and both collectors. |
| `setCalibrationResult(...)` | Applies a supplied baseline/noise model as a manual result and leaves collection state idle. |
| `resetManualCollector()` | Clears incremental mean/variance and difference-noise accumulators. |
| `resetShadow(now_ms)` | Clears current block, block history indices, and stable-time qualification. |
| `startManualCalibration()` | Marks manual collection pending and resets its accumulators. |
| `startAutoRecalibration()` | Restarts shadow collection and switches to quiet monitoring. |
| `setAutoReanchorEnabled(enabled)` / `autoReanchorEnabled()` | Enable/read automatic replacement permission. |
| `collectManual(sample)` | Updates mean and variance with Welford's incremental algorithm and accumulates squared adjacent differences. |
| `finishManual(now_ms)` | Requires enough samples, computes noise estimates, rejects invalid/noisy windows, and otherwise applies the new model. |
| `collectShadow(sample, now_ms)` | Accumulates statistics for one short time block without immediately changing the active baseline. |
| `median(values, count)` | Sorts a small float array using insertion sort and returns its middle value or average middle pair. |
| `evaluateShadow(center, stddev, rms, slope)` | Requires enough recent blocks; uses medians, median absolute deviation, and normalized slope to judge whether the candidate window is stable. |
| `finishShadowBlock(now_ms)` | Adds block statistics to the ring history, evaluates stability, and replaces the active model only when displacement is material and event/manual/permission guards permit it. |
| `applyModel(...)` | Sets baseline and noise, synchronizes fast/slow trackers, resets health timers, and sets confidence to 0.9. |
| `updateActiveModel(sample)` | Rejects large innovations, updates baseline trackers and noise with exponential filters, and refreshes drift. |
| `updateDrift()` | Calculates fast-versus-slow baseline separation relative to a noise floor. |
| `updateConfidence(accepted)` | Raises/lowers calibration confidence within 0..1 and penalizes excessive drift. |
| `checkFault(now_ms)` | Uses drift thresholds and holdoff timers to classify health as healthy, degraded, or fault. |
| `onSample(sample, now_ms, activity_suspected)` | Main coordinator: validates input, services manual and shadow collection, conditionally tracks quiet baseline, updates confidence/health, and returns a `CalibrationUpdate`. |
| `onInvalidSample(now_ms)` | Resets shadow qualification, reduces confidence, and marks a fault after sustained invalid input. |
| `onEventStart(now_ms)` / `onEventEnd(now_ms)` | Set/clear the active-event flag and reset shadow qualification; ending an event starts the post-event holdoff. |
| `isQuiet()`, `shouldRecalibrate()` | Check stable-window qualification and whether shadow displacement warrants replacement. |
| `isFault()`, `isDegraded()`, `isCalibrating()` | Expose health/collection predicates. |
| `baseline()`, `baselineFast()`, `baselineSlow()` | Return main and comparison baseline estimates. |
| `noiseStd()`, `noiseRms()`, `noisePercent()` | Return noise spread, adjacent-difference noise estimate, and noise-to-baseline ratio. |
| `confidence()`, `driftScore()`, `shadowCenter()`, `shadowOffset()`, `stableDurationMs()`, `health()`, `state()` | Return diagnostic values; shadow offset is normalized by baseline. |
| `snapshot()` | Packages current model, diagnostics, validity, and reanchor permission into a value object. |
| `enterThreshold(...)`, `absoluteMinDev(...)` | Return clamped `sigma * noise_std / baseline`, with minimum fallback. |
| `buildStatusString(...)`, `buildDetailedStatusString(...)` | Format compact/detailed model diagnostics for commands and dashboards. |

## 6. Traffic rules and between-lines aggregation

Source: [TrafficMonitor.cpp](src/TrafficMonitor.cpp).

| Function | What it does and how |
| --- | --- |
| `parseChannelId(id, s, ch)` | Extracts sensor/channel digits from a channel name and validates the supported ranges. |
| `intervalsOverlap(a, b, overlap_ms, overlap_ratio)` | Intersects cached intervals, divides overlap by the shorter stored duration, and checks minimum overlap milliseconds and ratio. |
| `speedPairsAreAdjacent(a, b)` | Looks up four configured endpoints in loop geometry and requires adjacency between both first endpoints and both second endpoints. |
| `trafficMonitorOnRawEvent(ev)` | When lane rules are enabled, compares the event with the latest event of each configured adjacent channel. Qualifying overlap increments lane statistics subject to that adjacency pair's cooldown. Stores the event's timing for future comparisons. |
| `trafficMonitorOnSingleEvent(ev)` | Counts a single-loop vehicle using available spatial speed, then checks the gap from the previous event on that channel against headway/distance limits. Can use configured assumed speed for distance. |
| `trafficMonitorOnDualMatch(pairIdx, e1, e2, speed)` | Counts a matched pair as one vehicle, checks speed against limit plus tolerance, and estimates following distance from gap and average consecutive vehicle speeds. Maintains history per speed pair. |
| `trafficMonitorBuildBetweenLinesEvent(...)` | Copies completed-match metadata into a short-lived cache; searches another enabled geometrically adjacent pair; checks interval overlap; averages speed, length, and duration; formats `SPEED` with `between_lines:1` and both pairs' endpoints. Consumes the other cached match and optionally increments lane statistics. |
| `trafficMonitorSetAdjacent(...)` | Updates an existing adjacent channel pair or reuses a disabled entry; validates sensor/channel bounds. |
| `trafficMonitorSyncFromGeometry()` | Disables existing adjacency entries and rebuilds/enables entries from geometry, up to the fixed adjacency-table capacity. |

**Current aggregate limitations:** cached intervals span the earliest start to latest end of a complete speed pair, rather than comparing corresponding upstream/downstream events separately. The cooldown branch discards a candidate when the cached end time is later than the current end by less than the cooldown; it does not store a general last-emission timestamp. Raw overlap checks and aggregate checks can both increment lane statistics for the same vehicle. Aggregate generation itself is not disabled by the lane-statistics enable flag. These details mean exact-once lane counting and arrival-order-independent detection are not guaranteed by the current implementation.

Source: [TrafficStats.cpp](src/TrafficStats.cpp).

| Function | What it does and how |
| --- | --- |
| `trafficStatsResetUnlocked()` | Clears counters and starts a new measurement window; callers provide locking. |
| `trafficStatsInit()` / `trafficStatsReset()` | Create the statistics mutex and initialize counters / reset counters under protection. |
| `vehicleClassIndexFromString(s)` / `vehicleClassIndexToString(idx)` | Map supported individual class names to indices and back, with Unknown fallback. Combined ML names are not individual statistics classes. |
| `trafficStatsRecordVehicle(cls, speed)` | Updates total/per-class vehicle counts; records a speed sample when speed exceeds 1 km/h. |
| `trafficStatsRecordSpeedViolation(...)`, `trafficStatsRecordDistanceViolation(...)`, `trafficStatsRecordLaneViolation(...)` | Increment total/per-class violation counters under the mutex when the corresponding rule is enabled. |
| `trafficStatsSetReportSender(fn)` | Registers the function used to send periodic reports. |
| `trafficStatsBuildReport(clear_after)` | Copies counters under lock, optionally clears them, then formats totals, averages, window duration, class counts, and an optional wall-clock timestamp. Returns an error record if statistics are unavailable/busy. |
| `trafficStatsPeriodic()` | Checks report enable/interval, builds a report when due, and invokes the registered sender. |

## 7. Physical loop geometry

Source: [LoopGeometry.cpp](src/LoopGeometry.cpp).

| Function | What it does and how |
| --- | --- |
| `LoopGeometryManager()` / `reset()` | Initialize/clear site metadata and the bounded loop array. |
| `loadDefaults()` | Builds a four-lane layout: sensor 1 at upstream y=0, sensor 2 at downstream y=10 m, corresponding channels on the same lane; computes adjacency. This default differs from the disabled same-sensor speed-pair defaults. |
| `setSiteConfig(cfg)` | Replaces site metadata; does not itself rebuild adjacency. |
| `setLoop(index, loop)` / `getLoop(index)` / `getLoopCount()` | Store a loop and extend count, return a loop copy, or return count. Out-of-range accesses are guarded. |
| `findLoop(sensor, channel)` / `findLoopIndex(sensor, channel)` | Linear-search by hardware address; return pointer/null or index/-1. |
| `areAdjacent(idx1, idx2)` | Searches the first loop's stored adjacency entries for the second index. |
| `getAdjacentLoops(...)` | Converts a loop's adjacency indices into sensor/channel output arrays. |
| `computeAdjacency()` | Clears adjacency and compares every loop pair using coordinate thresholds: lateral neighbors, aligned longitudinal pairs, or nearby cross-loops. Stores at most four neighbors per loop. |
| `distanceBetween(a, b)` / `getLoopDistance(i, j)` | Compute Euclidean coordinate distance; indexed version validates bounds. Speed calculation still uses `LoopConfig.distance` directly. |
| `getLaneId(sensor, channel)` | Returns configured lane ID, or zero if no loop exists. |
| `buildStatusString(...)` | Serializes site and loop metadata into a status buffer. |
| `parseFromCommand(cmd)` | Handles `SET_LOOP_GEOMETRY` (reset/site values), `SET_LOOP_ADD` (insert/update loop), and `SET_LOOP_DONE` (compute adjacency). The command dispatcher handles persistence/synchronization afterward. |

The header also provides inline site-config and lane-width accessors. Adjacency includes longitudinal relationships, so it should not automatically be interpreted as only neighboring lanes.

## 8. Browser interface and command handling

Sources: [main.cpp](src/main.cpp), [WsUtils.cpp](src/WsUtils.cpp), [WsCommandHandler.cpp](src/WsCommandHandler.cpp), [ReplyChannel.cpp](src/ReplyChannel.cpp).

### Main application helpers

| Function | What it does and how |
| --- | --- |
| `setup()` | Performs startup and task creation described above. Registers dashboard routes and firmware-upload integration. |
| `loop()` | Blocks the Arduino loop task indefinitely. |
| `wsSendToClient(num, msg)` | Sends text directly to one WebSocket client. |
| `wsBroadcast(msg)` | Takes `wsMutex`, broadcasts text, then releases the mutex. |
| `sendTrafficReport(msg)` | Broadcasts a statistics report and queues it for MQTT. |
| `wsLoop()` | Calls the WebSocket library's connection/event pump. |
| `requireDashboardAuthentication()` | Checks configured HTTP Basic credentials and challenges requests that fail. |

The route lambdas serve `/dev`, `/tech`, `/setup`, and `/mqtt` after the authentication check. `/` serves an index. `ESP2SOTA.begin()` registers the library's upload handling. Current Wi-Fi startup creates `ESP-AP`; station connection calls are commented out. The dashboard credentials and network constants should be read from configuration, not copied from this document.

### WebSocket utilities

| Function | What it does and how |
| --- | --- |
| `wsSend(msg)` | Obtains a free fixed-size message slot, copies text, and queues its pointer without waiting. Recycles the slot if enqueue fails; no free slot means the message is skipped. |
| `sendCombinedWebSocketData(data)` | Uses a bounds-checked local `append` lambda to build `SENSOR_DATA` containing eight readings, then broadcasts it. |
| `formatLoopChannelId(...)` | Converts internal sensor/channel indices to `S1C0`-style names with output-buffer checks. |
| `isChannelInEnabledSpeedPair(id)` | Searches all enabled speed-pair endpoints for a matching channel name. |
| `refreshDetectorLoopModes()` | Updates all eight detectors' paired/single-loop modes using that membership check. |
| `applySpeedPairConfig(...)` | Updates endpoints, enable flag, and positive distance; releases pending pair events, clears pending flags, and refreshes detector modes. |
| `sendSpeedPairConfig(...)` / `sendAllSpeedPairConfigs(...)` | Format `CONFIG_ACK` for one/all pairs through the chosen reply channel. |
| `sendAllSpeedResults(...)` | Reports last-result fields and current mapping as `SPEED_STATE` records. |

### Command dispatcher and reply functions

`webSocketEvent(num, type, payload, len)` accepts text frames, trims the command, and passes it to `processSystemCommand()` with a WebSocket reply object. `parsePipeFloats()` splits numeric command arguments into a bounded float array. `processSystemCommand(cmd, reply, num)` is the central sequence of command branches; it parses values, validates supported ranges, invokes modules, and sends acknowledgements/status through the provided medium.

| Command family handled inside `processSystemCommand` | Work performed |
| --- | --- |
| `CALIBRATE`, `CALIBRATE_CHANNEL`, `AUTO_CALIB`, `GET_CALIB_STATUS` | Request calibration or report model/health state. |
| `SET_THRESHOLD`, `SET_EVENT_RANGE`, `SET_DETECTOR`, `SET_AUTO_THRESH`, `SET_ENTRY_MODE` | Change detection thresholds, event limits, smoothing/confirmation, and baseline/derivative settings. |
| `SET_CLASSIFY`, `SET_DEFAULT_KMH`, `GET_DEFAULT_KMH` | Change rule parameters and fallback speed; these do not retrain the forest. |
| `CONFIG`, `CONFIG_SET`, `GET_SPEED_CONFIG`, `GET_SPEED_STATE`, `GET_LOOP_CFG` | Update/report speed pairs and results. |
| `SET_LC`, `GET_SENSOR_LC` | Update/report sensor tuning and hardware settings. |
| `SET_LOOP_GEOMETRY`, `SET_LOOP_ADD`, `SET_LOOP_DONE`, `GET_LOOP_GEOMETRY`, `SET_ADJACENT` | Edit/report coordinates and adjacency. |
| `GET_CONFIG`, `GET_CPU`, `GET_STATUS`, `GET_SYSTEM_STATUS`, `GET_NOISE`, `GET_WIFI` | Return configuration and runtime diagnostics. |
| `GET_REPORT`, `RESET_STATS`, `SET_REPORT_INTERVAL`, `SET_REPORT_ENABLE`, `SET_REPORT_CLEAR`, `GET_REPORT_CFG` | Request/reset traffic data and configure periodic output. |
| `SET_RULES`, `GET_TRAFFIC_RULES` | Update/report speed, headway, following-distance, and overlap thresholds. |
| `SET_MQTT_ID`, `SET_MQTT_SERVER`, `SET_MQTT_FULL`, `GET_MQTT_ID`, `GET_MQTT_CFG`, `GET_MQTT_SERVER` | Manage broker identity and connection configuration. |
| `GET_MQTT_PUB_STATS`, `RESET_MQTT_PUB_STATS` | Inspect/reset publish diagnostics. |
| `GET_WS_DATA_STREAM`, `SET_WS_DATA_STREAM` | Inspect/change live sensor streaming. |
| `GET_POWER`, `GET_TIME`, `GET_GPS`, `GET_GPS_LAST`, `GET_GPS_STATUS`, `GPS_OFF` | Read measurements/time and request/control GNSS. |
| `DETECTION_STOP`, `DETECTION_START`, `GET_DETECTION_STATE` | Set/read the detection pause flag. |
| `SMS_SEND`, `SMS_REPORT_POWER`, `SMS_REPORT_GPS`, `SMS_ADD_CONTACT`, `SMS_DEL_CONTACT`, `SMS_LIST_CONTACTS`, `GET_SMS_STATS` | Send SMS, manage allowed contacts, and inspect SMS state. |
| `SAVE_ALL`, `RESET`, `OTA_UPDATE` | Persist supported configuration, restart, or launch modem firmware update. |

`WsReplyChannel::send()` sends to the requesting browser; its `medium()` returns WS. `MqttReplyChannel::send()` wraps correlated replies as `RSP|id|...` on board/global topics or sends bare legacy replies; its `medium()` returns MQTT. `SerialReplyChannel::send()` prints to Serial; its `medium()` identifies the serial medium. `wsReplyChannel()`, `mqttReplyChannel()`, and `serialReplyChannel()` return the shared implementation objects.

## 9. MQTT communications

Source: [MqttHandler.cpp](src/MqttHandler.cpp).

| Function | What it does and how |
| --- | --- |
| `setLastErr(s)` | Stores a bounded diagnostic string. |
| `mqttInit()` | Configures server/IP, callback, socket timeout and packet buffer; creates a 16-item publish queue. |
| `enqueuePublish(kind, payload)` | Copies a bounded payload into the queue. Counts drops when full; before queue initialization it attempts a direct modem-locked publication. |
| `unwrapCmdEnvelope(in, id, body)` | Splits optional `CMD|id|command` envelopes; preserves bare commands. |
| `mqttCallback(topic, payload, length)` | Converts received bytes to text, extracts a correlation ID, invokes the shared command dispatcher with MQTT replies, then clears the ID. |
| `mqttLastCmdId()` / `mqttClearLastCmdId()` | Read/reset the command correlation token. |
| `mqttHasClientId()` | Checks for a nonempty board/client identity. |
| `mqttTopicEventsBoard()`, `mqttTopicCommandsBoard()`, `mqttTopicResponsesBoard()` | Return currently constructed per-board topic names. |
| `mqttPublishLocked(topic, payload)` | Calls the MQTT library publish method and records failure; the caller is responsible for modem ownership. |
| `mqttConnect()` | Requires a client ID, constructs board topics, connects with configured credentials, subscribes to board/global command topics, and publishes an identity announcement. |
| `mqttPublishEventInternal(payload)` | Checks LTE/data state, reconnects if necessary, and publishes to board/configured global event topics. |
| `mqttPublishResponseInternal(payload)` | Publishes replies to board, legacy global, and distinct configured response topics. |
| `mqttPublishResponseToInternal(topic, payload)` | Publishes a reply to one explicitly selected topic. |
| `mqttPublishEvent(payload)` / `mqttPublishResponse(payload)` | Enqueue event/response work for asynchronous delivery. |
| `mqttPublishResponseTo(topic, payload)` | Enqueues a targeted response with bounded topic and payload copies. |
| `taskMqttPublisher(...)` | Drains the queue under modem ownership, services MQTT callbacks, and retries connection periodically. Waits while OTA owns the modem. |

The queue stores copies, so callers can reuse stack buffers after enqueueing. Delivery is not durable: disconnected states, lock timeouts, or queue overflow can lose messages. Publishing the same event on board and global topics also means a consumer subscribed to both must account for duplicate delivery.

## 10. LTE and GNSS

Source: [LteModem.cpp](src/LteModem.cpp). UART is the default transport; USB is selected at compile time. TinyGSM provides the AT-command interface.

| Function | What it does and how |
| --- | --- |
| `modemMutexInit()` / `modemMutexReady()` | Create the shared modem mutex once / check its existence. |
| `takeModem(timeoutMs)` / `giveModem()` | Obtain/release modem ownership; requests from other tasks fail during OTA exclusivity. |
| `otaSetModemExclusive(exclusive, ownerTask)` / `otaIsModemExclusive()` | Set/read exclusive ownership and track the allowed OTA task. |
| `printLteStatus()` / `printLteInfo()` | Lock the modem and print connectivity/signal or modem identity information. |
| `initEc200u()` | Tests AT response, disables echo/registration notifications, and requires a ready, unlocked SIM. |
| `hardwareResetModem()` | Pulses reset GPIO, waits, and clears initialization/data-connected flags. |
| `softResetDataConnection()` | Disconnects and reconnects the PDP/data context using the configured APN. |
| `taskLTEInit(...)` | Initializes the selected transport, locks the modem, checks the device/SIM, waits for registration, connects data, releases the lock, and deletes itself. |
| `taskLTEStatusMonitor(...)` | Samples connection/signal every minute, attempts soft recovery at selected failure counts, and resets hardware after 20 data-down checks. |
| `taskLTECommandConsole(...)` | Optional Serial task for raw AT commands and LTE status/info/help. Not started by current setup. |
| `gnssInit()` | Clears GNSS state, request time, and cached fix. |
| `gnssGetState()`, `gnssGetLastRequestMs()`, `gnssGetLastFix()` | Return GNSS power/state information and the cached fix. |
| `gnssFormatUtcTimestamp(...)` | Formats plausible system UTC time, otherwise uses boot-relative text. |
| `gnssGetFix(out)` | Records request time, lazily enables GPS, locks the modem for a GPS query, fills/caches coordinates and quality values on success, and marks GNSS running. |
| `gnssShutdown()` | Attempts modem GPS disable and sets software GNSS state off. |
| `taskGnssIdleWatcher(...)` | Optional task to shut down GNSS after inactivity; not started by current setup. |

Recovery caveat: the status task currently calls `softResetDataConnection()` after releasing the modem mutex even though the helper expects ownership. Hardware reset clears initialization state, but the one-shot initialization task has already deleted itself. These paths should not be read as a guaranteed complete reconnection state machine.

## 11. Firmware updates

Source: [OtaUpdater.cpp](src/OtaUpdater.cpp).

| Function | What it does and how |
| --- | --- |
| `report(message)` | Logs OTA status and queues WebSocket, MQTT event, and MQTT reply notifications. |
| `isValidMd5(md5)` | Accepts an omitted checksum or exactly 32 hexadecimal characters. |
| `parseUrl(...)` | Extracts supported HTTP/HTTPS scheme, host, optional port, and path into bounded buffers. |
| `readHeaderLine(client, line, length, timeout)` | Reads characters until newline, timeout, or buffer exhaustion; removes trailing carriage return. |
| `otaFinishAndExit(error, modemHeld, updateStarted)` | Reports error, aborts flash update if active, clears exclusivity, releases ownership, resets running state, and deletes the task. |
| `doOtaDownload(...)` | Opens HTTP(S), requires status 200 and acceptable Content-Length, configures optional MD5, streams bytes into `Update`, reports progress, validates completion, and restarts on success. Handles failures and overall timeout. |
| `otaTask(arg)` | Copies/frees request data, parses URL/checksum, acquires exclusive modem use, disconnects MQTT, chooses plain/TLS client, and performs the download. |
| `otaStartFromModem(url, md5)` | Rejects concurrent/oversize requests, allocates request storage, and starts the OTA task; rolls back on task creation failure. |
| `otaIsRunning()` | Returns whether modem OTA is active; HTTP servicing uses this to avoid two simultaneous flash writers. |

The download requires a known positive image length; the shown path does not implement redirect or chunked-body processing. HTTPS depends on TinyGSM SSL support. Optional MD5 is an integrity check; the code described here does not add model-specific firmware signing.

## 12. Persistent configuration

Source: [PersistentConfig.cpp](src/PersistentConfig.cpp). Functions below are static members of `PersistentConfig`.

| Function | What it does and how |
| --- | --- |
| `init()` | Initializes ESP NVS and opens the `vehicle_cfg` namespace. On specific NVS version/full-page initialization errors, erases/reinitializes NVS. |
| `getString(...)` / `setString(...)` | Read a string with bounded fallback/default behavior / write and commit a string. Missing string defaults can be saved automatically. |
| `getInt(...)`, `getUint(...)` | Read signed/unsigned stored integers and handle missing keys through defaults. |
| `setInt(...)`, `setUint(...)` | Write and commit signed/unsigned integers. |
| `getWsDataStreamEnabled(...)` / `setWsDataStreamEnabled(...)` | Read/write the sensor-stream switch as an integer. |
| `getMqttClientId(...)`, `setMqttClientId(...)`, `getMqttServer(...)`, `setMqttServer(...)` | Convenience wrappers for named MQTT string keys. |
| `setConfig(...)` / `loadConfig(...)` | Store/load broker identity/address, port, credentials, APN, and configured topics using primitive getters/setters. |
| `saveDetectorConfig(sensor, ch, cfg)` | Store one detector configuration as a binary blob. |
| `loadDetectorConfig(sensor, ch, cfg)` | Load the blob into default-initialized configuration, reject larger/newer blobs, validate entry mode, and save an expanded blob when size differs. |
| `saveDetectorConfigs()` / `loadDetectorConfigs()` | Iterate all eight channels; loading applies each configuration with `setConfig()`. |
| `saveSensorLC(sensor, lc)` / `loadSensorLC(sensor, lc)` | Store/read hardware tuning blobs; missing values use and save defaults. |
| `saveLoopConfig(idx, cfg)` / `loadLoopConfig(idx, cfg)` | Store/parse one pipe-delimited speed-pair configuration, constrain indices, and provide defaults when absent. |
| `saveAllLoopConfigs()` / `loadAllLoopConfigs()` | Iterate the four speed-pair slots. |
| `saveTrafficRules()` / `loadTrafficRules()` | Serialize/restore rule flags, speed limits, following-distance/headway, overlap thresholds, and cooldown. |
| `saveReportConfig()` / `loadReportConfig()` | Store/restore report enable, interval, and clear-after-report settings. |
| `saveLoopGeometry()` / `loadLoopGeometry()` | Serialize site metadata plus loops, coordinates, flags, and adjacency indices; restore parsed loops or create defaults if missing/malformed. |
| `saveSmsContacts(joined)` / `loadSmsContacts(...)` | Store/read the joined contact list. |
| `saveAllConfigs()` / `loadAllConfigs()` | Coordinate detector, sensor, pair, rules, reports, geometry, and streaming persistence. Loading also restores MQTT/LTE configuration; saving does not itself call every specialized network/contact setter. |

**Geometry restoration detail:** `loadLoopGeometry()` restores adjacency indices but sets `adjacent_count` to zero and does not recompute it on that load path. `setLoop()` only stores the object. Consequently a restored geometry may not provide usable adjacency until `computeAdjacency()` is run, for example by `SET_LOOP_DONE`. Binary detector configuration persistence also depends on compatible struct layout, not a general versioned schema.

## 13. Time, power, and pause control

Source: [TimeManager.cpp](src/TimeManager.cpp).

| Function | What it does and how |
| --- | --- |
| `isTimeSynced()` / `getLastSyncTime()` | Return synchronization status and last successful sync epoch. |
| `getEpochTime()` | Return current epoch only after synchronization; otherwise zero. |
| `formatIsoTime(...)` | Use configured local timezone to format ISO-like time; return empty text if unsynchronized. |
| `getEventTimestamp(...)` | Return formatted wall-clock time or `BOOT+milliseconds`. |
| `syncTimeFromHttp()` | Locks the modem, requests worldtimeapi.org, extracts UTC `unixtime`, validates it, sets system time/timezone, and records success. Defined but its task call is commented out. |
| `syncTimeFromModem()` | Locks the modem, requests `AT+CCLK?`, parses date/time, uses `mktime`, sets the clock/timezone, and records success. Parsed modem timezone is not explicitly applied. |
| `taskTimeSync(...)` | Waits the initial configured delay, skips modem-exclusive OTA periods, and periodically calls modem time sync. |

Vehicle timing is boot-relative microseconds and does not require synchronized wall-clock time. Timezone formatting affects human-readable reports, not loop-to-loop travel time.

Source: [PowerMonitor.cpp](src/PowerMonitor.cpp).

| Function | What it does and how |
| --- | --- |
| `powerMonitorInit()` | Configures ADC resolution/attenuation and clears cached measurements. |
| `powerMonitorGet()` | Returns a reference to the latest cached voltage/status record. |
| `readVoltage(pin, r1, r2)` | Averages ADC millivolt readings, converts to volts, then applies resistor-divider scaling `(r1+r2)/r2`. |
| `publishPowerEvent(low)` | Queues a `POWER` MQTT record with battery/solar voltage and low status. |
| `announceLowTransition(nowLow)` | Prints/broadcasts/queues `BATTERY_LOW` or `BATTERY_OK`. |
| `taskPowerMonitor(...)` | Waits five seconds, measures periodically, updates the cache, publishes readings, and uses separate low/recovery thresholds for transition hysteresis. |

The configured power interval is currently five minutes, despite older comments describing per-minute output. Cached `battery_low` follows the low threshold immediately; recovery notification has its own higher threshold.

Source: [DetectionControl.cpp](src/DetectionControl.cpp).

`detectionSetPaused(paused)` writes the shared pause flag; `detectionIsPaused()` reads it; `detectionStateName()` returns `PAUSED` or `RUNNING`. Pausing makes the detector task discard incoming frames and the speed task discard received events. It does not by itself stop sensor acquisition or reset every detector/cache.

## 14. SMS service

Source: [SmsManager.cpp](src/SmsManager.cpp). The current setup initializes contacts but does not start the background inbox task.

| Function | What it does and how |
| --- | --- |
| `smsInit()` | Clears contacts, loads persisted numbers, or optionally imports compile-time defaults and saves them. |
| `smsContactCount()` / `smsGetContact(index)` | Count enabled entries / retrieve the indexed enabled number. |
| `smsIsAllowed(number)` | Compare sender against enabled contacts. |
| `smsCheckPin(body)` | Require the configured PIN as a prefix followed by a space or end of text. |
| `persistContacts()` | Joins enabled numbers with pipes and saves the string. |
| `smsAddContact(number)` | Reject empty input, accept existing numbers, otherwise fill/save a free contact entry. |
| `smsDelContact(number)` / `smsClearContacts()` | Disable a matching/all contacts and persist the result. |
| `smsSentCount()`, `smsRcvdCount()`, `smsUnauthorizedCount()`, `smsLastSender()`, `smsLastBody()` | Return diagnostics and last received message information. |
| `smsSend(number, text)` | Takes modem ownership, calls TinyGSM SMS sending, releases ownership, and counts successes. |
| `readSmsAt(index, ...)` | Reads a modem inbox slot with `AT+CMGR`, extracts sender/body into bounded buffers, and releases the modem. |
| `deleteSmsAt(index)` | Deletes a modem SMS slot with `AT+CMGD` under the mutex. |
| `countInbox()` | Queries `AT+CPMS?` and parses storage usage fields. |
| `handleSmsCommand(sender, body)` | Trims/uppercases the authorized command and handles STOP, START/RESUME, STATUS, GET_POWER, GET_GPS, GET_TIME, and SAVE_ALL. Replies by SMS when implemented. |
| `taskSmsService(...)` | Waits for LTE, configures text mode/storage, periodically scans slots, reads/deletes messages, updates diagnostics, checks sender/PIN, and dispatches authorized commands. |

## 15. Optional USB modem transport

Source: [UsbModemStream.cpp](src/UsbModemStream.cpp). Compiled only for ESP32-S3 with `MODEM_TRANSPORT_USB`. It adapts USB bulk transfers to Arduino's stream interface used by TinyGSM.

| Function | What it does and how |
| --- | --- |
| `UsbModemStream()` | Initializes disconnected state, descriptor tracking, and empty receive/peek storage. |
| `begin()` | Allocates a receive ring buffer, installs USB host/CDC drivers, registers callbacks, and starts the host event task. |
| `waitForDevice(timeoutMs)` | Waits for enumeration, then tries the preferred AT interface and discovered bulk interfaces until one opens. |
| `newDeviceCallback(device)` | Walks USB descriptors, records vendor/product IDs, and finds interfaces with bulk IN and OUT endpoints. |
| `connected()` | Checks software connection flag and device handle. |
| `available()` | Reports queued receive bytes plus a cached peeked byte. |
| `read()` | Returns the peeked byte first, otherwise pops one byte from the ring buffer; returns -1 if empty. |
| `peek()` | Reads and caches one byte without consuming it from the caller's perspective. |
| `write(byte)` / `write(buffer, size)` | Forward one byte or a block using a blocking CDC transmit; return bytes accepted or zero. |
| `flush()` | No additional work because transmit calls already block until completion. |
| `rxCallback(data, length, arg)` | Copies incoming USB data into the receive ring buffer and reports overflow drops. |
| `eventCallback(event, arg)` | Clears connected state/device handle on disconnection. |
| `usbHostTask(...)` | Continuously handles USB-host library events. |

## 16. Hardware abstraction and test-only code

Sources: [hal_esp32.cpp](src/hal/hal_esp32.cpp), [hal_native.cpp](src/hal/hal_native.cpp), [test_stubs.cpp](src/test_stubs.cpp).

| Function | ESP32 implementation / host implementation |
| --- | --- |
| `hal::millis_now()` | Arduino milliseconds / steady-clock milliseconds. |
| `hal::sleep_ms(ms)` | FreeRTOS delay / no-op. |
| `hal::adcReadMilliVolts(pin)` | Real ADC measurement / lookup in a mock-value map. |
| `hal::setAdcMock(pin, value)` | No-op / set the mock map entry. |
| `hal::unixTimeSec()` | System epoch / stored test epoch. |
| `hal::setUnixTimeSec(t)` | No-op / set the stored test epoch. |

`test_stubs.cpp` supplies replacements for omitted hardware/network modules. The WebSocket send functions, detector-loop refresh/config/report helpers, MQTT initialization/publication/task functions, LTE initialization/status/console tasks, and time/GNSS task/shutdown functions are no-ops. Stub `isChannelInEnabledSpeedPair()` and `mqttConnect()` return false; `takeModem()` and `modemMutexReady()` return true; `giveModem()`/`modemMutexInit()` do nothing. Time status/epoch getters return false/zero, formatters clear their output, GNSS getters return OFF/empty values, and `gnssGetFix()` returns false. Stub `setLastErr()` still copies the diagnostic text. `mqttPublishCallback()` is also an empty test replacement.

These functions permit selected host tests to link; they do not simulate complete networking behavior. The active firmware build excludes `hal_native.cpp` and `test_stubs.cpp`. Native/hardware test environments are currently commented out in `platformio.ini`.

## 17. Related header-only code and practical reading order

The `dashboard_*.h` files embed HTML/JavaScript for the four browser interfaces. They send commands to the dispatcher and display sensor/events/status. They are not additional C++ processing engines.

`include/SignalProcessing.h` contains available helper algorithms: `crossCorrelation()` searches integer lag using average product; `fractionalDelay()` estimates phase-based fractional delay from a DFT bin; `estimateDelay()` combines them; `phaseShiftDelayMs()` converts cross-spectrum phase into delay; `spatialResample()` interpolates a time waveform on a distance grid; and `normalize()` removes mean and scales by standard deviation. The inspected speed task does not call these functions: it uses event-end timing.

To understand one passing vehicle, follow `setup()` -> `taskSensorReading()` -> `readSensorChannels()` -> `taskDetector()` -> `feed()` -> `extract_features()` (including `extractVehicleShape()`) -> `classify()`. For measured speed, continue through `taskSpeedMatch()` -> `reclassify()` -> `trafficMonitorOnDualMatch()` -> `reportEvent()` and `SPEED` formatting. For delivery, follow `wsSend()` -> `taskWsLoop()` and `mqttPublishEvent()` -> `taskMqttPublisher()`.

This documentation was checked against source behavior, not a new hardware test or accuracy benchmark. The limitations above are observations to help interpret results; they were not fixed by this documentation change.
