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
  <a href="#-storage">💾&nbsp;Storage</a> ·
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

> [!NOTE]
> The repository and the plan are in place; the firmware comes next. This README grows with every milestone.

---

| | Role | Owner | Modules | Responsibilities |
|:-:|------|:-----:|---------|------------------|
| 🌞 | **Sensing & time** | _TBD_ | `LightSensor` · `RTC` · `Logger` | Sensor wiring, ADC driver, lux calibration; RTCC clock and minute alarm; reading schedule and RAM buffer; low-power idle |
| 💾 | **Storage** | _TBD_ | `Storage` | MLA USB host + FAT file system; daily CSV files; listing days and reading one back; missing or removed stick |
| 📟 | **UI & display** | _TBD_ | `UI` · `Font` | Font and framebuffer; live, day-list and graph screens; touch-pad navigation; RGB LED status |

**Members:** Kireet Singh · Justin P. George · Brandon

Each role brings up its own hardware, owns its own data and demo, and drives two milestones.
Modules talk only through their header files so until a module is ready, the others use a fake version of it.

## 🧭 Roadmap

| Week of | Milestone | Drives | Status |
|---------|-----------|:------:|:------:|
| 23.11.2026 | Repo set up, roles assigned, everyone can build and flash the starter demo | 👥 | 🟨 |
| 30.11.2026 | Sensor values on the OLED; RTC keeps time | 🌞 | ⬜ |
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
| 🌞 | Light sensor via the ADC, converted to lux | ⬜ |
| ⏰ | Logging every minute with RTCC timestamps | ⬜ |
| 💾 | CSV files on a USB stick (FAT) | ⬜ |
| 📟 | OLED: live lux value and day selection | ⬜ |
| 📈 | Graph of a selected day | ⬜ |
| 🚦 | RGB LED status: logging, USB error, idle | ⬜ |
| 🎚️ | Potentiometer for the log interval or graph scrolling | optional |

Planned log format: `LUXLOG/YYYYMMDD.CSV` (8.3 file names), with rows like `08:00:00,312`.

## 💾 Storage

The `Storage` module saves readings to a USB stick and reads them back for the UI.
It uses the board's USB-A port in host mode, with the legacy MLA USB Host MSD driver and MDD File System (FAT16/FAT32).

**How it works**

- **One file per day:** `LUXLOG/20261207.CSV`, with a `time,lux` header row. A new file starts at midnight.
- **Buffered writes:** readings collect in a RAM buffer, and every few minutes they're appended in one go.
  The file is closed after each write, so pulling out the stick loses at most the readings still in the buffer.
- **No stick:** logging keeps going in RAM, the RGB LED shows a USB error, and the buffer is written once a stick is plugged in again.
- **Reading back:** `FindFirst`/`FindNext` lists the `.CSV` files for the day menu, and the chosen file is read line by line for the graph.

**Planned interface** (`Storage.h`)

```c
bool     Storage_IsReady(void);                         // stick mounted?
bool     Storage_Append(const LogEntry *e, uint8_t n);  // write buffered readings
uint8_t  Storage_ListDays(uint32_t *days, uint8_t max); // YYYYMMDD of every logged day
bool     Storage_ReadDay(uint32_t day, void (*cb)(const LogEntry *e));
```

> [!NOTE]
> Work in progress: the first goal is writing one CSV file to the stick (week of 07.12.2026).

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
| OUT | AN? / RB? | load resistor: ? Ω |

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
2. **Open** the folder in MPLAB X (`File → Open Project`). It generates `nbproject/Makefile-*.mk` itself.
3. **Build and flash:** connect the board's mini-USB debug port and click **Make and Program Device**.
4. **Check:** a circle on the OLED moves when you touch the pads, and the RGB LED changes colour.

> [!TIP]
> For the USB stick, copy the `USB/` and `MDD File System/` folders from legacy MLA **v2013-06-15** into the project folder. They are not committed.
> Our own library config files (`FSconfig.h`, `usb_config.c/.h`, `HardwareProfile.h`) are.

## 📁 Project Structure

```
.
├── main.c                 # main loop (starter demo for now)
├── PIC24FStarter.h        # config bits, clock, driver includes
├── SH1101A.c/.h           # OLED driver
├── TouchSense.c/.h        # touch pads + potentiometer
├── RGBLeds.c/.h           # RGB LED PWM
├── Makefile               # MPLAB X project makefile
├── docs/
│   └── hardware-notes.md  # pins in use, starter-code pitfalls
└── nbproject/             # MPLAB X project (configurations.xml, project.xml)
```

**Planned modules:** `LightSensor` (ADC → lux) · `RTC` (date, time, alarm) · `Logger` (CSV to the stick) · `UI` (screens, graph) · `Font` (bitmap font)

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
