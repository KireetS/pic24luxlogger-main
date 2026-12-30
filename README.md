<h1 align="center">💡 PIC24 Lux Logger</h1>

<p align="center">
  <b>A minute-by-minute light logger for the PIC24F Starter Kit:<br>
  readings saved to a USB stick, browsable by day on the 128×64 OLED.</b>
</p>

<p align="center">
  <img alt="MCU: PIC24FJ256GB106" src="https://img.shields.io/badge/MCU-PIC24FJ256GB106-0b5394?style=for-the-badge">
  <img alt="C with XC16 2.10" src="https://img.shields.io/badge/C-XC16_2.10-00599C?style=for-the-badge&logo=c&logoColor=white">
  <img alt="IDE: MPLAB X" src="https://img.shields.io/badge/IDE-MPLAB_X-e4002b?style=for-the-badge">
</p>
<p align="center">
  <img alt="Status: in development" src="https://img.shields.io/badge/status-in_development-e67e22?style=flat-square">
  <img alt="Last commit" src="https://img.shields.io/github/last-commit/KireetS/pic24luxlogger-main?style=flat-square">
  <img alt="Contributors" src="https://img.shields.io/github/contributors/KireetS/pic24luxlogger-main?style=flat-square">
  <img alt="License: GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-2ea44f?style=flat-square">
</p>

<p align="center">
  <a href="#-project-goal">🎯&nbsp;Goal</a> ·
  <a href="#-team">👥&nbsp;Team</a> ·
  <a href="#-roadmap">🧭&nbsp;Roadmap</a> ·
  <a href="#-features">✨&nbsp;Features</a> ·
  <a href="#-sensing--time">🌞&nbsp;Sensing&nbsp;&&nbsp;Time</a> ·
  <a href="#-storage">💾&nbsp;Storage</a> ·
  <a href="#-ui--display">📟&nbsp;UI&nbsp;&&nbsp;Display</a> ·
  <a href="#-hardware">🔌&nbsp;Hardware</a> ·
  <a href="#-getting-started">🚀&nbsp;Getting&nbsp;Started</a> ·
  <a href="#-project-structure">📁&nbsp;Structure</a> ·
  <a href="#-contributing">🤝&nbsp;Contributing</a>
</p>

<p align="center"><sub>Ubiquitous Systems Lab · University of Siegen</sub></p>

---

## 🎯 Project Goal

A stand-alone light logger on the PIC24F Starter Kit that:

- 🌞 **measures** ambient light with an external sensor and converts it to lux
- 💾 **logs** a timestamped reading every minute to a USB stick, one CSV file per day
- 📈 **shows** the live value and any logged day as a graph on the OLED, chosen with the touch pads

<p align="center">
  <img src="docs/architecture.svg" width="780" alt="How a reading travels: light reaches the sensor, LightSensor turns its 0 to 3.3 V output into lux, the Logger stores a LogEntry at every minute tick from the RTC, Storage appends the entries as CSV rows to the USB stick, and UI plus Font show live and logged values on the OLED.">
</p>
<p align="center"><sub>How a reading travels through the firmware. Solid boxes are firmware modules, with their owner; dashed outlines are hardware.</sub></p>

> [!NOTE]
> Work in progress: the `RTC`, `LightSensor` and `Logger` modules are in, `Storage` is written but not yet tried on a board, and the UI screens come next. This README grows with every milestone.

---

## 👥 Team

| | Role | Owner | Modules | Responsibilities |
|:-:|------|:-----:|---------|------------------|
| 🌞 | **Sensing & time** | Takudzwa Kucherera | `LightSensor` · `RTC` · `Logger` | Sensor wiring, ADC driver, lux calibration; RTCC clock and minute alarm; reading schedule and RAM buffer; low-power idle |
| 💾 | **Storage** | Kireet Singh | `Storage` | MLA USB host + FAT file system; daily CSV files; listing days and reading one back; missing or removed stick |
| 📟 | **UI & display** | Justin George | `UI` · `Font` | Font and framebuffer; live, day-list and graph screens; touch-pad navigation; RGB LED status |

**Members:** Kireet Singh · Justin P. George · Brandon

Each role brings up its own hardware, owns its own data and demo, and drives two milestones.
Modules talk only through their header files so until a module is ready, the others use a fake version of it.

## 🧭 Roadmap

| Week of | Milestone | Drives | Status |
|---------|-----------|:------:|:------:|
| 23.11.2026 | Repo set up, roles assigned, everyone can build and flash the starter demo | 👥 | 🟨 |
| 30.11.2026 | Sensor values on the OLED; RTC keeps time | 🌞 | 🟨 |
| 07.12.2026 | CSV file written to the USB stick | 💾 | ⬜ |
| 14.12.2026 | Periodic logging; day-selection UI; midterm slides | 📟 | ⬜ |
| 21.12.2026 | 🎤 **Midterm presentation**: sensor → OLED → USB demo | 👥 | ⬜ |
| 04.01.2027 | Daily graph; handling a missing or removed stick | 📟 💾 | ⬜ |
| 11.01.2027 | Power and robustness tests | 🌞 | ⬜ |
| 18.01.2027 | Final integration, documentation, slides | 👥 | ⬜ |
| 01.02.2027 | 🏁 **Final presentation** | 👥 | ⬜ |

<sub>Drives: wires the milestone into `main.c` and demos it · 👥 everyone · ⬜ to do · 🟨 in progress · ✅ done</sub>

## ✨ Features

| | Feature | Status |
|:-:|---------|:------:|
| 🌞 | Light sensor via the ADC, converted to lux | 🟨 |
| ⏰ | Logging every minute with RTCC timestamps | 🟨 |
| 💾 | CSV files on a USB stick (FAT) | 🟨 |
| 🔤 | Bitmap font and OLED framebuffer | ⬜ |
| 📟 | OLED: live lux value screen | ⬜ |
| 🗓️ | OLED: day-list screen to pick a logged day | ⬜ |
| 📈 | OLED: graph of a selected day | ⬜ |
| 👆 | Touch-pad navigation between screens | ⬜ |
| 🚦 | RGB LED status: logging, USB error, idle | ⬜ |
| 🎚️ | Potentiometer for the log interval or graph scrolling | optional |

Planned log format: `LUXLOG/YYYYMMDD.CSV` (8.3 file names), with rows like `08:00:00,312,0` (time, lux, and 1 if the sensor was saturated).

## 🌞 Sensing & Time

The `RTC`, `LightSensor` and `Logger` modules produce the data: one lux reading per minute, stamped with the date and time.

| | Module | What it does | Status |
|:-:|--------|--------------|:------:|
| ⏰ | `RTC` | Date and time from the RTCC and its 32.768 kHz crystal; a tick every minute | 🟨 |
| 🌞 | `LightSensor` | Reads the light sensor through the ADC and converts it to lux | 🟨 |
| 📝 | `Logger` | Takes a reading every minute and buffers it in RAM for `Storage` | 🟨 |

### ⏰ RTC

- **Starts by itself:** `RTC_Init()` starts the crystal oscillator, the clock and the minute alarm.
  After a power-up the clock starts at the firmware's build time; after a reset or re-flash it keeps running.
- **Real time or not:** `RTC_IsSet()` stays false until the time is set with `RTC_Set()`, so the UI can ask for it.
- **Minute tick:** the RTCC alarm fires at every `:00`, and `RTC_MinuteElapsed()` reports it once, for the logger.
- **Day numbers:** `RTC_DayStamp()` turns a date into `YYYYMMDD` (e.g. `20261209`), the format `Storage` uses.

**Interface** (`RTC.h`)

```c
typedef struct { uint16_t year; uint8_t month, day, hour, minute, second, weekday; } DateTime;

void     RTC_Init(void);
bool     RTC_IsSet(void);
bool     RTC_Set(const DateTime *t);       // false if a field is out of range
void     RTC_Now(DateTime *t);
bool     RTC_MinuteElapsed(void);          // true once per minute, at :00
uint32_t RTC_DayStamp(const DateTime *t);  // e.g. 20261209
```

**Tests** run on a laptop with gcc, no board needed (on Windows, run `test_rtc` without `./`):

```bash
gcc -Wall -I tests/host -o test_rtc tests/test_rtc.c && ./test_rtc
```

### 🌞 LightSensor

- **ADC reading:** `LightSensor_ReadRaw()` converts the sensor pin 16 times and averages: `0` = 0 V (dark) … `1023` = 3.3 V.
  Each reading sets up the whole ADC itself, because the touch pads and the potentiometer reconfigure it on every call.
- **Lux:** `LightSensor_ReadLux()` scales the reading linearly from one calibration point, `CAL_LUX` at `CAL_RAW` in `LightSensor.c`.
  Until the part is known, the placeholder assumes a typical TEMT6000 with a 10 kΩ load resistor: 5 mV per lux, about 660 lx at full scale.
- **Pin:** `LIGHT_SENSOR_CHANNEL` in `LightSensor.h`, AN2 by default. `LightSensor_Init()` must run after `CTMUInit()`, which makes the pin an output.
  Set the channel to `0` to read the potentiometer instead, to try everything out before the sensor is wired.
- **Saturation:** at or above `LIGHT_SENSOR_SATURATED` the sensor is at its limit, and `LightSensor_Saturated()` says so: the light may be brighter than the lux value.
  A phototransistor's output stops a little below 3.3 V, so the limit is under 1023. The placeholder is 950 (3.06 V); on the board, shine a phone torch at the sensor, note where the reading stops rising, and set the limit a little below it.
- **On-board check:** until the UI shows lux, a bar along the bottom row of the OLED grows with the light.

**Calibrating:** hold the sensor next to a lux meter (a phone app will do), note the lux and `LightSensor_ReadRaw()`, and put both numbers into `CAL_LUX` and `CAL_RAW`.

**Interface** (`LightSensor.h`)

```c
void     LightSensor_Init(void);     // after CTMUInit()
uint16_t LightSensor_ReadRaw(void);  // 0..1023, averaged over 16 conversions
uint16_t LightSensor_ReadLux(void);  // lux, from the calibration in LightSensor.c
bool     LightSensor_Saturated(void); // was the last reading at the sensor's limit?
```

**Tests:**

```bash
gcc -Wall -I tests/host -o test_light_sensor tests/test_light_sensor.c && ./test_light_sensor
```

No gcc on Windows? The same tests build in a *Developer Command Prompt for VS*: `cl /nologo /I tests\host tests\test_light_sensor.c && .\test_light_sensor`

### 📝 Logger

- **A reading every minute:** `Logger_Update()` runs in the main loop. At each minute tick from the RTC it reads the clock and the light sensor and stores a `LogEntry`.
  It uses up the tick, so nothing else should call `RTC_MinuteElapsed()`.
- **RAM buffer for Storage:** readings wait in a ring buffer of 120 entries (two hours, 1,200 bytes) until Storage saves them.
  If the stick stays missing longer, the oldest readings make room for new ones, and `Logger_Lost()` counts them.
- **Hand-off:** `Logger_Oldest()` copies the oldest readings, all from one day, so a batch goes into one file.
  `Logger_Saved()` forgets them once they're written; after a failed write they stay for the next try.
- **Clock not set yet:** until `RTC_Set()` is called, readings carry the time counted from the firmware's build time.
- **On-board check:** until Storage exists, a bar along row 61 of the OLED grows by one pixel per reading waiting in RAM.

**Interface** (`Logger.h`)

```c
typedef struct {
    uint32_t day;      // 20261218, from RTC_DayStamp(): also the file name
    uint8_t  hour;     // 0..23
    uint8_t  minute;   // 0..59; readings are taken at :00 seconds
    uint16_t lux;
    bool     saturated;  // the sensor was at its limit
} LogEntry;

void     Logger_Init(void);
bool     Logger_Update(void);                        // true when a reading was taken
uint8_t  Logger_Pending(void);                       // readings waiting in RAM
uint8_t  Logger_Oldest(LogEntry *out, uint8_t max);  // oldest readings, one day at most
void     Logger_Saved(uint8_t n);                    // forget the n oldest, now saved
uint16_t Logger_Lost(void);                          // dropped because the buffer was full
```

This is what `Storage_Update()` does once five readings are waiting:

```c
LogEntry batch[10];
uint8_t n = Logger_Oldest(batch, 10);
if (n > 0 && Storage_Append(batch, n))   // appended to LUXLOG/<day>.CSV
    Logger_Saved(n);                     // only now forget them
```

**Tests** run the Logger with the real `RTC.c` and `LightSensor.c` on the fake registers:

```bash
gcc -Wall -I tests/host -o test_logger tests/test_logger.c && ./test_logger
```

## 💾 Storage

The `Storage` module saves readings to a USB stick and reads them back for the UI.
It uses the board's USB-A port in host mode, with the legacy MLA USB Host MSD driver and MDD File System (FAT16/FAT32).

**How it works**

- **One file per day:** `LUXLOG/20261207.CSV`, with a `time,lux,saturated` header row. A new file starts at midnight.
- **Buffered writes:** readings collect in the Logger's RAM buffer. Once five are waiting, `Storage_Update()` appends them in one go, and only then lets the Logger forget them.
  The file is closed after each write, so pulling out the stick loses at most the readings still in the buffer.
- **No stick or a failed write:** logging keeps going in RAM, and the waiting readings are written once a stick works again, each of them once. Showing a USB error on the RGB LED belongs to the UI's LED status.
- **Reading back:** `Storage_ListDays()` lists the logged days for the day menu, oldest first (the newest, if there are more than asked for), and `Storage_ReadDay()` reads one day back, reading by reading, for the graph.
- **Two layers:** `Storage.c` holds the logic and runs in laptop tests. It reaches the stick only through `StorageFs.h`, eight small file operations.
  `StorageFs.c` does them with the MLA's USB host and MDD File System. It mounts a stick when one is plugged in, creating the `LUXLOG` folder; a stick it cannot read (an exFAT or NTFS one, say) is only tried again every few seconds.

**Interface** (`Storage.h`)

```c
void     Storage_Init(void);
void     Storage_Update(void);                         // main loop: writes waiting readings
bool     Storage_IsReady(void);                        // stick mounted?
bool     Storage_Append(const LogEntry *e, uint8_t n); // up to 10 readings, all from one day
uint8_t  Storage_ListDays(uint32_t *days, uint8_t max);// YYYYMMDD of the logged days, oldest first
bool     Storage_ReadDay(uint32_t day, void (*cb)(const LogEntry *e));
```

**Tests** run Storage on a fake stick in memory (`tests/host/fake_fs.c`), with the real Logger, LightSensor, RTC and CSV code:

```bash
gcc -Wall -I tests/host -o test_storage tests/test_storage.c && ./test_storage
```

`StorageFs.c` has its own test, on a small fake of Microchip's library (`tests/host/fake_mla/`): when it mounts, that every file is closed again, and how it splits a file into lines.

```bash
gcc -Wall -I tests/host/fake_mla -I tests/host -o test_storage_fs tests/test_storage_fs.c && ./test_storage_fs
```

### CSV format (`Csv.c/.h`)

The text side of Storage, with no USB or file system, so it runs in laptop tests:

- **File names:** `Csv_FileName()` turns a day into its 8.3 name, `20261218.CSV`, and `Csv_DayFromFileName()` turns a name found on the stick back into a day, skipping any other file.
- **Rows:** `Csv_FormatRow()` writes a reading as `08:00:00,312,0`, where the last field is 1 if the sensor was saturated, and `Csv_ParseRow()` reads one back into a `LogEntry`, rejecting the header row and malformed lines.
- **Small:** numbers are written and read digit by digit. This takes about 1.2 KB of flash; `sprintf` and `sscanf` would take about 15 KB.
- Lines end in CR LF, so the files open cleanly in Excel.

```c
void    Csv_FileName(uint32_t day, char name[CSV_NAME_SIZE]);     // "20261218.CSV"
bool    Csv_DayFromFileName(const char *name, uint32_t *day);
uint8_t Csv_FormatRow(const LogEntry *e, char row[CSV_ROW_SIZE]);  // "08:00:00,312,0\r\n"
bool    Csv_ParseRow(const char *row, uint32_t day, LogEntry *e);
```

**Tests:**

```bash
gcc -Wall -I tests/host -o test_csv tests/test_csv.c && ./test_csv
```

> [!NOTE]
> Work in progress: the logic is tested on a laptop and the firmware builds with the MLA, but nothing has run on a board yet.
> Next: try it on the board with a FAT32 stick.

---

## 📟 UI & Display

The `UI` and `Font` modules turn the logger's data into something you can see and navigate on the board:
text and graphics on the OLED, the touch pads as input, and the RGB LED as a status light.
They only read data through the `LightSensor`, `RTC` and `Storage` headers; until those are ready, fake versions feed the screens.

**Scope**

| | Task | What it covers |
|:-:|------|----------------|
| 🔤 | **Font & framebuffer** | Bitmap font and text drawing; a RAM framebuffer that is flushed to the SH1101A in one go |
| 📺 | **Screens** | Live, day-list and graph screen |
| 👆 | **Touch-pad navigation** | Pad events (with debouncing) move between screens and select a day |
| 🚦 | **RGB LED status** | One colour per logger state: logging, USB error, idle |

### 🔤 Font & framebuffer

- **Framebuffer:** the 128×64 mono display needs 128 × 64 ÷ 8 = **1024 bytes** of RAM (8 pages × 128 columns, 1 bit per pixel).
  All drawing happens in RAM and the whole buffer is sent to the display in a single flush, so the screen never shows half-drawn content.
- **Font:** a fixed-width bitmap font stored in flash (`const`), so it costs no RAM. Text is drawn glyph by glyph into the framebuffer.
- **Drawing primitives:** pixel, line, filled rectangle and text — just what the three screens need.

### 📺 Screens

| Screen | Shows | Data source |
|--------|-------|-------------|
| **Live** | Current lux value, current time, logging / USB state | `LightSensor`, `RTC`, `Storage_IsReady()` |
| **Day list** | Scrollable list of logged days (`YYYYMMDD`), one highlighted | `Storage_ListDays()` |
| **Graph** | Lux over time for the selected day, with time axis | `Storage_ReadDay()` |

The graph has one reading per minute (up to 1440 per day) but only 128 columns, so several readings share a column
(for example the average or the maximum of each bucket) and the graph is drawn from that.

### 👆 Touch-pad navigation

The board has 5 capacitive pads (read by `TouchSense`). Navigation is a small state machine over the three screens:

```
         ┌────────── back ──────────┐
         ▼                          │
      [ Live ] ── open ──► [ Day list ] ── select ──► [ Graph ]
                               ▲                          │
                               └────────── back ──────────┘
```

Exact pad-to-action mapping (up / down / select / back) is decided when the day-selection UI is built (week of 14.12.2026).
Pad readings are debounced so one touch gives one event.

### 🚦 RGB LED status

| State | Meaning | Colour |
|-------|---------|:------:|
| Logging | Readings are being logged and saved normally | _TBD_ |
| USB error | No stick or write failed; readings are buffered in RAM | _TBD_ |
| Idle | Nothing being logged right now | _TBD_ |

Colours are set through the existing `RGBLeds` PWM driver once chosen.

**Planned interface** (`UI.h`, `Font.h`)

```c
// Font.h
void Font_DrawChar(uint8_t x, uint8_t y, char c);
void Font_DrawText(uint8_t x, uint8_t y, const char *s);

// UI.h
typedef enum { UI_LIVE, UI_DAYLIST, UI_GRAPH } UiScreen;
typedef enum { LED_LOGGING, LED_USB_ERROR, LED_IDLE } UiStatus;

void UI_Init(void);                 // framebuffer, font, first screen
void UI_Update(void);               // read pads, redraw current screen, flush to OLED
void UI_SetLux(uint16_t lux);       // value for the live screen
void UI_SetStatus(UiStatus s);      // RGB LED colour
```

> [!NOTE]
> Planned interface, subject to change while the screens are built. First goal: day-selection UI by the week of 14.12.2026, daily graph by 04.01.2027.

---

## 🔌 Hardware

| | Part | Details |
|:-:|------|---------|
| 🧩 | Board | PIC24F Starter Kit 1 (DM240011) |
| 🧠 | MCU | **PIC24FJ256GB106**: 16-bit, 256 KB flash, 16 KB RAM, USB OTG |
| 📟 | Display | 128×64 mono OLED, SH1101A on the parallel master port |
| 👆 | Input | 5 capacitive touch pads (CTMU) + potentiometer |
| 🚦 | Output | RGB LED (PWM) |
| 💾 | Storage | USB stick on the USB-A host port |
| 🌞 | Sensor | 3-pin analog ambient light sensor, *part number TBD* |
| ⏰ | Clock | 12 MHz crystal → 96 MHz PLL → 32 MHz (16 MIPS) |

### ⚡ Sensor Wiring

| Sensor pin | Board pin | Notes |
|------------|-----------|-------|
| VCC | 3.3 V | not 5 V: the ADC reference is 3.3 V |
| GND | GND | |
| OUT | AN? / RB? (code default: AN2, see `LightSensor.h`) | load resistor: ? Ω |

> [!WARNING]
> `CTMUInit()` sets the whole `TRISB` register, so every PORTB pin except RB0 and RB8–RB12 becomes an output, including every free analog input.
> Set the sensor pin back to an input after `CTMUInit()`. More in [docs/hardware-notes.md](docs/hardware-notes.md).

---

## 🚀 Getting Started

**You need:** [MPLAB X IDE](https://www.microchip.com/en-us/tools-resources/develop/mplab-x-ide) · MPLAB XC16 v2.10 · the `PIC24F-GA-GB_DFP` 1.10.375 pack · the board and a mini-USB cable

1. **Clone**
   ```bash
   git clone https://github.com/KireetS/pic24luxlogger-main.git
   ```
2. **Add Microchip's library** (the build needs it): install the legacy MLA **v2013-06-15** ([Windows installer on Microchip's server](https://ww1.microchip.com/downloads/en/softwarelibrary/microchip-libraries-for-applications-v2013-06-15-windows-installer.exe), about 290 MB; it is not digitally signed), then copy the folders `Include`, `USB` and `MDD File System` from its `Microchip/` folder into a `Microchip/` folder in the project.
3. **Open** the folder in MPLAB X (`File → Open Project`). It generates `nbproject/Makefile-*.mk` itself.
4. **Build and flash:** connect the board's mini-USB debug port and click **Make and Program Device**.
5. **Check:** a circle on the OLED moves when you touch the pads, and the RGB LED changes colour.

> [!NOTE]
> `Microchip/` is not committed. Our settings for the library (`FSconfig.h`, `usb_config.c/.h`, `HardwareProfile.h`) are.

## 📁 Project Structure

```
.
├── main.c                 # main loop (starter demo for now)
├── PIC24FStarter.h        # config bits, clock, driver includes
├── SH1101A.c/.h           # OLED driver
├── TouchSense.c/.h        # touch pads + potentiometer
├── RGBLeds.c/.h           # RGB LED PWM
├── RTC.c/.h               # date, time, minute alarm (RTCC)
├── LightSensor.c/.h       # light sensor: ADC reading -> lux
├── Logger.c/.h            # a reading every minute, RAM buffer for Storage
├── Csv.c/.h               # log file format: day file names and CSV rows, for Storage
├── Storage.c/.h           # saves readings to the stick in batches and reads days back
├── StorageFs.c/.h         # those file operations on the USB stick, using Microchip's library
├── usb_config.c/.h        # ┐
├── FSconfig.h             # ├ our settings for Microchip's library
├── HardwareProfile.h      # ┘
├── Microchip/             # the library itself, copied in by hand (not committed)
├── UI.c/.h                # framebuffer, screens, navigation, LED status (planned)
├── Font.c/.h              # bitmap font and text drawing (planned)
├── Makefile               # MPLAB X project makefile
├── docs/
│   ├── architecture.svg   # how a reading travels (diagram at the top)
│   └── hardware-notes.md  # pins in use, starter-code pitfalls
├── tests/                 # unit tests that run on a laptop (gcc)
└── nbproject/             # MPLAB X project (configurations.xml, project.xml)
```

**Planned modules:** `LightSensor` (ADC → lux) · `RTC` (date, time, alarm) · `Logger` (CSV to the stick) · `UI` (framebuffer, screens, navigation, LED status) · `Font` (bitmap font)

## 🤝 Contributing

- 🌿 One branch per feature (`feature/light-sensor`, …). Never push straight to `main`.
- 🔍 Open a pull request, get **1 review**, test on the board, then merge.
- ✍️ Short, imperative commit messages, e.g. `Add ADC driver for light sensor`.
- 🗂️ One issue per task; close it from the PR with `Closes #12`.
- 🧪 Everyone writes tests and docs for their own module and reviews someone else's PR.
- 🚫 Don't commit build output, `nbproject/Makefile-*.mk`, or MLA library sources.

**Contributors**

<a href="https://github.com/KireetS/pic24luxlogger-main/graphs/contributors">
  <img src="https://contrib.rocks/image?repo=KireetS/pic24luxlogger-main" alt="Contributors">
</a>

---

## 📜 Credits and License

Built on [kristofvl/pic24fStarter](https://github.com/kristofvl/pic24fStarter) by kvl@eti.uni-siegen.de; the starter files are unmodified copies of upstream `27f727e`. Co-authored-by [Claude](https://claude.ai) by Anthropic.
Licensed under [GPL-3.0](LICENSE).
c.
Licensed under [GPL-3.0](LICENSE).
