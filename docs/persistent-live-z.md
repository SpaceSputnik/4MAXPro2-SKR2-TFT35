# 4MAX Live Z with a zero reference

## First use after changing firmware

**Rebuild the mesh before printing.** The old grid contains nozzle heights.
This build expects probe trigger heights. The two grids use the same EEPROM
layout and cannot be distinguished automatically. There is no format marker,
migration, or automatic settings reset.

1. Verify the firmware identity with `M115` and inspect `M851`. Z0 is the
   mechanical switch. Keep the measured nozzle-to-probe calibration in M851.
2. With the removable probe detached, use `G28 L0` to home with leveling off.
   Plain `G28` normally enables the stored mesh on this machine.
3. Run `G29` and follow the attachment and removal prompts. If it fails, keep
   leveling off and repeat the measurement before saving or printing.
4. Inspect `M420 V` for 100 plausible trigger heights. Verify clearance by
   approaching from above under supervision. Use `M500` to store the new
   mesh and settings once verified. No EEPROM reset is required.

Use the same procedure if returning to firmware that expects nozzle heights,
or restore the corresponding backup. Never reuse the other format's grid.

## How it works

The switch stays at Z0. At each Z home, Marlin copies the current M851 Z for
use during leveled moves. The Live Z control still moves the motor directly
and updates M851. This prevents the planner from applying the same adjustment
twice during the current print. Store Settings saves M851 for future homes.
After a direct edit with M851, home Z again before evaluating the gap.

G29 removes the probe calibration from each measurement and accounts for
physical babysteps since homing. The regular grid, M420 V, M503, G29 W and
absolute M421 Z edits now use switch-relative trigger heights.

```text
leveled Z = commanded Z + fade × (interpolated trigger height + M851 Z at home)
```

For example, a 26.30 mm trigger and a −24.30 mm calibration give a 2.00 mm
correction at Z0. The combined correction fades to zero at the configured
10 mm. A physical babystep during a print is immediate and independent of fade.
Travel limits cannot guarantee clearance from the bed.

Run the geometry checks from the Marlin project directory in PowerShell.

```powershell
& "$HOME/.platformio/packages/toolchain-gccarmnoneeabi/bin/arm-none-eabi-g++.exe" '-std=c++11' '-fsyntax-only' 'tests/bilinear_probe_height.cpp'
```
