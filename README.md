# STM32L476RG PCR Thermocycle UI (ST7796S + XPT2046 + LVGL)

Firmware for an **STM32L476RG** (Nucleo-L476RG) driving a **480×320 4-wire SPI TFT display (ST7796S)** and **resistive touchscreen (XPT2046)** with **LVGL v8.4.0** to configure PCR thermocycle profiles.

---

## Build & Flash

```bash
make clean && make -j$(nproc)
make flash
```

- Toolchain: `arm-none-eabi-gcc`, `openocd` (`interface/stlink.cfg`, `target/stm32l4x.cfg`).
- Latest verified build size: `171,456 B` text, `116 B` data, `51,064 B` bss (`96 KB` SRAM1 + `32 KB` SRAM2, `1024 KB` Flash in [STM32L476RGTx_FLASH.ld](ld/STM32L476RGTx_FLASH.ld)).

### Build and Run the UI Simulator

```bash
make clean && make sim
```

---

## Hardware & Wiring (Nucleo-L476RG)

The display module has an onboard 3.3V regulator, so **`VCC` must be powered from `5V`** (not `3V3`), while all SPI/GPIO logic signals remain 3.3V. Both the **ST7796S** display and **XPT2046** touch controller share `SPI1`.

| Module Pin | Function | STM32 Pin | Nucleo Header | Notes |
| :--- | :--- | :--- | :--- | :--- |
| `VCC` | Power | `5V` | `5V` | Required for onboard 3.3V LDO regulator |
| `GND` | Ground | `GND` | `GND` | Common ground |
| `LED` / `BL` | Backlight | `3V3` | `3V3` | Always on |
| `SCK` / `T_CLK` | SPI1 Clock | `PA5` | `D13` | Shared (also drives Nucleo `LD2`) |
| `SDO` / `T_DO` | SPI1 MISO | `PA6` | `D12` | Shared (required for touch) |
| `SDI` / `T_DIN` | SPI1 MOSI | `PA7` | `D11` | Shared |
| `CS` | Display CS | `PB6` | `D10` | Active low |
| `DC` / `RS` | Data / Command | `PC7` | `D9` | Low = command, High = data |
| `RESET` / `RST` | Display Reset | `PA9` | `D8` | Active low |
| `T_CS` | Touch CS | `PB5` | `D4` | Active low |
| `T_IRQ` | Touch IRQ | *(unused)* | — | Touch detected via `Z1` pressure over SPI |

## BOM

|Product|Price|Link|
|---|---|---|
|Nucleo-L476RG|10$|[https://www.st.com/en/evaluation-tools/nucleo-l476rg.html](https://www.st.com/en/evaluation-tools/nucleo-l476rg.html)|
|ST7796S 4.0" TFT Touchscreen Display|$10|[https://www.aliexpress.com/item/1005057015311670.html](https://www.aliexpress.com/item/1005057015311670.html)|
|HP05-1/14-12/24ET|$18.95|https://www.digikey.com/en/products/detail/european-thermodynamics-ltd/HP05-1-14-12-24ET/22611882?s=N4IgjCBcoExaAHALlEBVAdgSyQeQGYCyApgIYDOArgE7EgA0IlqA6gyALZYaoAsADCAC%2BQxgDZ4ILABNUAWjD8IjZKnZIAngjqQQFAMbChQA|
|Switching Power Supply ALRS24V7R5AT|$22|https://www.digikey.com/en/products/detail/analog-technologies/Switching-Power-Supply-ALRS24V7R5AT/21723621?s=N4IgjCBcpgrATLKoDGUBmBDANgZwKYA0IA9lANriyxgAcAzCALrEAOALlCAMrsBOASwB2AcxABfYvABsAdkbQQHLgFUhA9gHl0AWXyZcAVz74QxQ1wCCZkAFthXJOMkh4FEAAUSAd3x8ABNyGrKzYAvi4zMRIiqxQ8GxxkIgu0sggAgAmXAC0YAAMEGyckCA27ACerKalBmjOQA&_gl=1*t3gv1s*_up*MQ..*_gs*MQ..&gclid=CjwKCAiAuaPZBhBXEiwAYNuvujIT6f7R5n11EY7lSNVvc9mepsDQD1Gnlr63BaYD61d5yQVzeiC9sBoCGtsQAvD_BwE&gclsrc=aw.ds&gbraid=0AAAAADrbLlhI2ymhyrMHOtIPlssbjlKzE|

---

## Architecture & File Map

| File | Purpose |
| :--- | :--- |
| [src/main.c](src/main.c) | 80 MHz PLL clock config, `SPI1` init, LVGL display/touch driver registration, main `lv_timer_handler()` loop |
| [inc/st7796s.h](inc/st7796s.h), [src/st7796s.c](src/st7796s.c) | ST7796S 4-wire SPI driver (`480×320` landscape, RGB565 `0x55`, `ST7796S_Flush()` for LVGL) |
| [inc/xpt2046.h](inc/xpt2046.h), [src/xpt2046.c](inc/xpt2046.c) | XPT2046 touch driver (pressure-based detection via `Z1`, 4-sample averaging) |
| [inc/pcr_ui.h](inc/pcr_ui.h), [src/pcr_ui.c](src/pcr_ui.c) | LVGL PCR thermocycle graph and touch editor UI; exposes `PCR_UI_GetProfile()` |
| [inc/lv_conf.h](inc/lv_conf.h) | LVGL v8.4.0 configuration (`16-bit` swapped RGB565, `32 KB` heap, `HAL_GetTick()` tick source) |
| [Middlewares/lvgl](Middlewares/lvgl) | LVGL v8.4.0 library (cloned from `github.com/lvgl/lvgl` tag `v8.4.0`) |
| [src/sim_main.c](src/sim_main.c) | Configure LVGL elements to be run on a desktop simulation instead of real hardware |

---

## Key Technical Decisions & Known Quirks

1. **Display Orientation & Byte Order**:
   - `MADCTL` (`0x36`) is set to `0xE8` in [src/st7796s.c](src/st7796s.c) for 480×320 landscape (rotated 180°, BGR).
   - `LV_COLOR_16_SWAP` is `1` in [inc/lv_conf.h](inc/lv_conf.h) so LVGL's 16-bit pixel buffer is big-endian and can be streamed directly over SPI without per-pixel byte swapping.
2. **Shared `SPI1` Speed Switching**:
   - `SystemClock_Config()` runs at **80 MHz** (4 MHz MSI → PLL).
   - Display writes run at **20 MHz SCK** (`SPI_BAUDRATEPRESCALER_4`).
   - `XPT2046_ReadRaw()` temporarily switches `SPI1->CR1` `BR` to **`/64` (1.25 MHz SCK)** during touch reads (XPT2046 max is ~2 MHz), then restores `/4`.
3. **Touch Mapping & Edge Dead Zone**:
   - `XPT2046_GetTouch()` in [src/xpt2046.c](src/xpt2046.c) maps `ry → sx` (`width`) and `rx → sy` (`height`) across `XPT2046_RAW_MIN` (`200`) to `XPT2046_RAW_MAX` (`3900`).
   - **Note**: Touch sensing stops just short of the **top and bottom physical edges** of the display. To keep all controls reliable, the UI in [src/pcr_ui.c](src/pcr_ui.c) is inset **≥12 px** from the top and **≥14 px** from the bottom. Future UI elements should stay within `y = 12..306` (or add separate Y calibration bounds in `src/xpt2046.c`).

---

## Current PCR UI Features (`src/pcr_ui.c`)

- **Data Model (`pcr_profile_t`)**:
  - `start_temp_c` (`20–105 °C`, default `95 °C`), `start_time_s` (`0–1800 s`, default `180 s`)
  - `steps[PCR_MAX_STEPS]` (up to 8 steps; default 3 steps: `95 °C / 30 s`, `58 °C / 30 s`, `72 °C / 60 s`)
  - `cycles` (`1–99`, default `30`)
  - `end_temp_c` (`4–105 °C`, default `72 °C`), `end_time_s` (`0–3600 s`, default `300 s`)
- **Graph (`lv_chart`, 100 points)**:
  - **Start** and **End** are fixed to `EDGE_STAGE_POINTS` (`8` points each, or `0` if `time_s == 0`) on the outer edges so long pre-heat/final-hold times don't compress the cycle view.
  - **Cycle** steps scale proportionally to their hold durations (`time_s`) across the remaining points (minimum 2 points per step).
  - Dashed cyan vertical separator lines (`sep_line1`, `sep_line2`) and section labels (`Start`, `Cycle (Nx)`, `End`) divide the chart regions.
- **Touch Controls**:
  - 4 tabs (`Start`, `Cycle`, `Reps`, `End`) with step navigation (`<`, `>`), `+ Add`, `- Del`, and coarse/fine temperature & time buttons.

---

## Suggested Next Steps

- Add a **Run / Stop** button and a live run-status screen (current cycle `k/N`, current temperature from thermistor/ADC, elapsed/remaining time, and progress indicator on the chart).
- Implement hardware thermal control (PWM heater / Peltier H-bridge + thermistor/RTD ADC + PID loop) reading `PCR_UI_GetProfile()`.
- Optional: Persist saved PCR profiles to internal STM32 Flash (or add preset buttons like Standard Taq / Fast PCR).
