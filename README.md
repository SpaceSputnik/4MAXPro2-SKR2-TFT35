# Anycubic 4Max Pro 2.0 · SKR 2 + TFT35

This is the Marlin firmware for my 4Max Pro 2.0 conversion. I replaced the controller and display in 2023, kept the original hotend, extruder and external bed MOSFET, and added a removable magnetic probe.

I wanted to adjust the first layer without probing the bed 100 times again, and to keep the hotend at temperature when the slicer starts the fan. This build **keeps Live Z independent of the mesh** and **limits part cooling to about 30% PWM duty**.

[Build](#build-marlin) · [Install](#install-and-verify) · [Level the bed](#level-the-bed-and-set-live-z) · [Cooling](#part-cooling-and-heater-power) · [Board resources](#board-resources)

> [!IMPORTANT]
> **Rebuild the mesh when switching to or from this firmware's raw probe heights.** Older bilinear meshes use different values in the same EEPROM layout. Marlin cannot detect the difference. Start with `G28 L0` and follow the [leveling procedure](#level-the-bed-and-set-live-z) before printing.

## Hardware and configuration

| Component | Configuration on this machine |
| --- | --- |
| Controller | BIGTREETECH SKR 2 Rev B, STM32F407VGT6, TMC2209 drivers on X, Y, Z and E0 |
| Display | BIGTREETECH TFT35 V3.0.1, touch and Marlin modes |
| Power and bed | JOYNANO 12 V 40 A supply, original Anycubic external heated-bed MOSFET controlled by the SKR 2 |
| Motion | Cartesian, 250 × 210 × 180 mm configured build volume, X homes at −6 mm beside the bed |
| Z reference | Mechanical Z-min switch on Z-STOP (PC0), separate removable probe on PA0 |
| Leveling | 10 × 10 bilinear grid, two readings per point, 10 mm fade height |
| Temperature inputs | Marlin sensor type 11 for the hotend and type 5 for the bed |
| Serial | USB and UART1 at 250000 baud |

Build from [Marlin bugfix-2.0.9.2.x](Firmware/Marlin-bugfix-2.0.9.2.x/), which reports `bugfix-2.0.x` through `M115`. Skip the prebuilt binary in [RepRapFirmware](Firmware/RepRapFirmware/). It belongs to a different firmware project.

Review [Configuration.h](Firmware/Marlin-bugfix-2.0.9.2.x/Marlin/Configuration.h), [Configuration_adv.h](Firmware/Marlin-bugfix-2.0.9.2.x/Marlin/Configuration_adv.h) and the [SKR 2 pin assignments](Firmware/Marlin-bugfix-2.0.9.2.x/Marlin/src/pins/stm32f4/pins_BTT_SKR_V2_0_common.h) against your hardware before using this configuration.

## Build Marlin

Read the marking on the SKR 2 processor before selecting a [PlatformIO environment](Firmware/Marlin-bugfix-2.0.9.2.x/ini/stm32f4.ini).

| Processor | Environment | Status |
| --- | --- | --- |
| [STM32F407VGT6](Images/f407.jpg) | `BIGTREE_SKR_2` | Repository default, tested on this printer |
| [STM32F429VGT6](Images/f429.jpg) | `BIGTREE_SKR_2_F429` | Alternate SKR 2 variant, untested here |

Open the [Marlin project folder](Firmware/Marlin-bugfix-2.0.9.2.x/) in VS Code with PlatformIO installed. For a standard build, run `pio run -e BIGTREE_SKR_2` in a PlatformIO terminal. The result is `.pio/build/BIGTREE_SKR_2/firmware.bin`.

<details>
<summary>Reproduce the tested F407 build on Windows</summary>

The December 2026 build used PlatformIO Core 6.2.0, ST STM32 12.1.1, U8glib-HAL 0.5.2 and TMCStepper 0.7.3. The checked-in library ranges allow newer versions. To use the tested libraries, open a fresh PowerShell terminal in the Marlin project folder and run the following. This keeps the build separate and leaves the tracked `platformio.ini` untouched.

```powershell
New-Item -ItemType Directory -Force .pio | Out-Null
Copy-Item platformio.ini .pio/4max.ini
@'

[env:BIGTREE_SKR_2]
custom_marlin.HAS_MARLINUI_U8GLIB = U8glib-HAL@0.5.2
custom_marlin.HAS_TRINAMIC_CONFIG = TMCStepper@0.7.3
'@ | Add-Content .pio/4max.ini -Encoding ASCII
$env:PLATFORMIO_BUILD_DIR = "$PWD/.pio/4max-build"
$env:PLATFORMIO_LIBDEPS_DIR = "$PWD/.pio/4max-libs"
& "$HOME/.platformio/penv/Scripts/pio.exe" run -c .pio/4max.ini -e BIGTREE_SKR_2
```

Use `.pio/4max-build/BIGTREE_SKR_2/firmware.bin` from this build. Close the terminal afterwards to clear the two directory overrides.

</details>

## Install and verify

1. Keep a copy of the working firmware binary. Save the output of `M115`, `M503` and `M420 V` so you can identify the build and recover its settings and mesh.
2. Copy the new Marlin binary to the root of a FAT32 microSD card as `firmware.bin`. Eject the card. With printer power and USB disconnected, insert it into the **SKR 2 motherboard slot**. The TFT35 has its own separate slot.
3. Power up and let the board finish booting. Check the build date and time with `M115` over USB or in the TFT terminal. The bootloader normally renames the file to `FIRMWARE.CUR`. That file is the image just installed, so keep your previous binary separately.
4. Compare `M503` with your saved settings. Check room-temperature readings with `M105` and verify the switches and probe with `M119` before motion. A routine firmware update here needs no EEPROM reset.

## Level the bed and set Live Z

The Z switch establishes machine zero. The probe measures where the bed is relative to that switch. A mesh entry around 27 mm on this printer is a **probe trigger height**. For example, a 27.10 mm reading and a −26.50 mm probe offset give a +0.60 mm correction at Z0.

1. Remove the magnetic probe, clear the travel path and home with `G28 L0`. This keeps leveling off while replacing the mesh. Plain `G28` enables a valid stored mesh on this build.
2. Run `G29`. Attach and remove the probe when prompted. Check all 100 readings with `M420 V` for missing values or abrupt jumps between neighbors. If probing fails, keep leveling off and investigate before saving.
3. With the probe removed and leveling active, approach the bed center at **X125 Y105** from above in small steps. Watch the clearance. The switch can remain open even when the nozzle touches the bed.
4. Adjust **Probe Z Offset** in Marlin mode. Each increment is **0.01 mm** at 800 Z steps/mm. Once the gap is correct, use **Store Settings** or `M500` to save the mesh and all active settings.
5. Rehome with `G28` and verify the gap again before printing. Rebuild the mesh if you move the physical Z switch.

Live Z moves the motor immediately and updates `M851 Z`. At the next Z home, Marlin picks up the current offset and applies it to the same mesh. Rehome after editing `M851` directly. The compiled Z offset of −24.10 mm is a starting value for this probe. Measure your own clearance.

For routine prints with a saved, verified mesh, leave the probe detached. A plain `G28` in the slicer start code homes the printer and enables leveling. Use `M420` to check the leveling state. Reserve `G29` for a new measurement.

See [how Live Z works](docs/persistent-live-z.md) for the calculation, rollback procedure and [geometry tests](Firmware/Marlin-bugfix-2.0.9.2.x/tests/bilinear_probe_height.cpp).

## Part cooling and heater power

With unrestricted airflow the nozzle could fall from 240°C to about 220°C when the layer fan started, triggering **Heating Failed**. The firmware limits part cooling and keeps hotend and bed thermal protection enabled.

| Output | Control | Behavior |
| --- | --- | --- |
| FAN0 · part blower | `M106 S0` to `M106 S255`, or 0–100% in the menu | Maximum PWM is 76/255 (29.8%). The 100 ms startup pulse uses the same cap. |
| FAN1 · heatsink | Automatic | Full speed at 50°C and above, independent of the part fan setting |

Leave the slicer fan range at 0–100%. Setting a second 30% limit in the slicer would reduce the maximum to roughly 9% duty. Check that the blower actually spins. The display shows the request, and this build has no fan RPM feedback.

During a cold-start print after a blower wiring repair, the nozzle dipped to **234.6°C** when part cooling started and returned to **240°C** in about 15 seconds. The heater command peaked at **77.2%** during that transition. The 53-minute log contained no heating faults. These are observations from this machine.

In `M105`, `@:` is the hotend heater command on a 0–127 scale. For example, `@:64` means about 50% commanded heater duty. Check the active PID values with `M503`. This build defaults to `P12.13 I0.62 D58.97`, while this printer's EEPROM held `P13.06 I0.68 D62.96` after a later tune.

## Board resources

- [SKR 2 user manual](Hardware/BIGTREETECH%20SKR%202%20user%20manual.pdf) · [Pinout](Hardware/BIGTREETECH%20SKR%202-Pin.pdf) · [Schematic](Hardware/BIGTREETECH%20SKR%202-SCH.pdf) · [STEP model](3D/BIGTREETECH%20SKR%202-3D.step)
- [BIGTREETECH SKR 2 repository](https://github.com/bigtreetech/SKR-2) · [Board guide in English](https://3dwork.io/en/complete-guide-skr2/) · [Guía en español](https://3dwork.io/complete-guide-skr2/)
- [Marlin source and credits](Firmware/Marlin-bugfix-2.0.9.2.x/README.md) · [Marlin license](Firmware/Marlin-bugfix-2.0.9.2.x/LICENSE)
