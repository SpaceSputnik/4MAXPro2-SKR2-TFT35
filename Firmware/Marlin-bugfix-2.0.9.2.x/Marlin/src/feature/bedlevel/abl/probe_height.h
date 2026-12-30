// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Recover switch-relative trigger height from Marlin's nozzle measurement.
constexpr float bilinear_trigger_height(const float measured, const float probe_z, const float stepped) {
  return measured - probe_z + stepped;
}

constexpr float bilinear_nozzle_height(const float trigger, const float probe_z) {
  return trigger + probe_z;
}
