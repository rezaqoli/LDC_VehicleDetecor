// ============================================================
// DetectionControl.cpp
// ============================================================
#include "DetectionControl.h"
#include "Globals.h"

volatile bool g_detectionPaused = false;

/** @brief Implements the detection set paused operation. */
void detectionSetPaused(bool paused)
{
  g_detectionPaused = paused;
}

/** @brief Implements the detection is paused operation. */
bool detectionIsPaused()
{
  return g_detectionPaused;
}

const char *detectionStateName()
{
  return g_detectionPaused ? "PAUSED" : "RUNNING";
}
