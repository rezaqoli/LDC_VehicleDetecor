#pragma once
#include <stdint.h>

// Features belong to one completed event, never to the detector's next buffer.
// Ratios are dimensionless. These are heuristic descriptors, not probabilities.
struct VehicleShape
{
    bool valid = false;
    bool truncated = false;
    float valley_depth = 0.0f;
    float valley_width = 0.0f;
    float valley_left_energy = 0.0f;
    float valley_right_energy = 0.0f;
    float energy_front = 0.0f;
    float energy_middle = 0.0f;
    float energy_rear = 0.0f;
    float continuity = 0.0f;
    float broad_fraction = 0.0f;
    float center = 0.0f;
    float temporal_skew = 0.0f;
};

// Bounded scratch storage, no heap allocation. A partial event is rejected.
VehicleShape extractVehicleShape(const float *samples, uint32_t count, bool complete);
