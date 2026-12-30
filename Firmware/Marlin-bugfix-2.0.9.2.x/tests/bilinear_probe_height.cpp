// SPDX-License-Identifier: GPL-3.0-or-later
// Compile with arm-none-eabi-g++ -std=c++11 -fsyntax-only
#include "../Marlin/src/feature/bedlevel/abl/probe_height.h"

constexpr bool near(const float a, const float b) {
  return a - b < 0.00001f && b - a < 0.00001f;
}

// A probe triggers at a fixed distance from the mechanical switch. Physical
// babysteps bypass the planner, so they are absent from the reported position.
constexpr float grid_point(const float trigger, const float m851, const float steps) {
  return bilinear_trigger_height(trigger - steps + m851, m851, steps);
}
static_assert(near(grid_point(26.30f, -24.10f, 0), 26.30f), "Store trigger, not nozzle height");
static_assert(near(grid_point(26.30f, -24.30f, 0), 26.30f), "New M851, same grid");
static_assert(near(grid_point(26.30f, -24.30f, -0.20f), 26.30f), "Reprobe after a downward babystep");
static_assert(near(grid_point(26.30f, -23.90f,  0.20f), 26.30f), "Reprobe after an upward babystep");
static_assert(near(grid_point(26.30f, -24.10f,  0.12f), 26.30f), "Temporary M290 P0");
static_assert(near(grid_point(7.90f, -6.40f, 0), 7.90f), "Other probe length");
static_assert(near(grid_point(1.50f, 0, 0), 1.50f), "Zero probe offset");

// Model the planner's existing fade and direct motor steps separately.
constexpr float z_at(const float z, const float home_offset, const float fade, const float steps) {
  return z + fade * bilinear_nozzle_height(26.30f, home_offset) + steps;
}
static_assert(near(z_at(0, -24.10f, 1, 0), 2.20f), "Initial clearance");
static_assert(near(z_at(0, -24.10f, 1, -0.20f), 2.00f), "Live adjustment once");
static_assert(near(z_at(0, -24.30f, 1, 0), 2.00f), "Same clearance after homing");
static_assert(near(z_at(0, -23.90f, 1, 0), 2.40f), "Saved adjustment away from bed");
static_assert(near(z_at(0.20f, -24.30f, 0.98f, 0), 2.16f), "First-layer fade");
static_assert(near(z_at(5, -24.30f, 0.5f, 0), 6.00f), "Fade the combined correction");
static_assert(near(z_at(10, -24.30f, 0, 0), 10), "No probe-length term above fade");
static_assert(near(bilinear_nozzle_height(7.90f, -6.40f), 1.50f), "No fixed reference");
