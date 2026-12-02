# 📟 UI & Display

Part of the [PIC24 Lux Logger](README.md). This document covers the **UI & display** role:
font and framebuffer; live, day-list and graph screens; touch-pad navigation; RGB LED status.

**Modules:** `Font` · `UI` (plus a framebuffer layer on top of the existing `SH1101A` driver)

> [!NOTE]
> Status: **planned**. The starter drivers below already exist; `Font` and `UI` are not written yet.
> Update the status tables as each part is finished.

---

## 🎯 Scope

| Part | What it does | Status |
|------|--------------|:------:|
| Font | Bitmap font for text and digits on the 128×64 OLED | ⬜ |
| Framebuffer | RAM copy of the screen, drawn to first and sent to the OLED in one go | ⬜ |
| Live screen | Shows the current lux value | ⬜ |
| Day-list screen | Lists the logged days and lets the user pick one | ⬜ |
| Graph screen | Draws the lux readings of the selected day | ⬜ |
| Touch-pad navigation | Moves between screens and selects entries | ⬜ |
| RGB LED status | Shows logging, USB error or idle | ⬜ |

<sub>⬜ to do · 🟨 in progress · ✅ done</sub>

## 🧱 What the starter code already gives us

| File | What we use from it |
|------|---------------------|
| `SH1101A.c/.h` | `ResetDevice()`, `ClearDevice()`, `PutPixel(x, y)`, `GetPixel(x, y)`, `SetColor(BLACK / WHITE)`; display is 128×64 |
| `TouchSense.c/.h` | `ReadCTMU()` fills `buttons[5]` (up, right, down, left, center) and `_potADC` |
| `RGBLeds.c/.h` | `RGBTurnOnLED()`, `SetRGBs(r, g, b)` (0–255 per colour) |

`PutPixel()` reads the display byte, changes one bit and writes it back, so every pixel is a read-modify-write
over the parallel port. That is why the plan is to draw into a RAM framebuffer instead and send it to the OLED
once per screen update.

## 🖼️ Font and framebuffer

- **Framebuffer size:** 128 × 64 pixels at 1 bit each = **1024 bytes** (8 pages × 128 columns, the same layout as the SH1101A pages). The MCU has 16 KB RAM.
- **Font:** a small fixed-width bitmap font stored in flash (digits, letters, `:` `.` `-` `/`), drawn pixel by pixel into the framebuffer.
- **Flush:** one function copies the framebuffer to the OLED page by page.

## 🖥️ Screens

| Screen | Content | Data comes from |
|--------|---------|-----------------|
| **Live** | Current lux value, time | `LightSensor`, `RTC` |
| **Day list** | One line per logged day (`YYYYMMDD`), cursor on the selected one | `Storage_ListDays()` |
| **Graph** | Lux over the selected day, readings from `Storage_ReadDay()` | `Storage` |

Modules talk only through their header files. Until the other modules are ready, `UI` works with fake data.

## 👆 Touch-pad navigation

Pads: up, right, down, left, center (`buttons[0..4]`).

| Pad | Planned action |
|-----|----------------|
| up / down | Move the cursor in the day list |
| right | Next screen |
| left | Previous screen |
| center | Select / confirm |

> [!NOTE]
> This mapping is a first proposal and may change after testing on the board.

## 🚦 RGB LED status

| State | Colour (proposal) |
|-------|-------------------|
| Logging | green |
| USB error / no stick | red |
| Idle | blue |

## 🧭 Milestones

| Week of | Milestone | Status |
|---------|-----------|:------:|
| 14.12.2026 | Day-selection UI | ⬜ |
| 21.12.2026 | Midterm presentation: sensor → OLED → USB demo | ⬜ |
| 04.01.2027 | Daily graph; handling a missing or removed stick | ⬜ |

## 🔗 Planned files

```
Font.c/.h     # bitmap font + text drawing
UI.c/.h       # framebuffer, screens, navigation, LED status
```

## ⚠️ Notes

- Don't time screen updates with `delay()`/`DelayMs()`: they run about 25 % short at 16 MIPS (see [docs/hardware-notes.md](docs/hardware-notes.md)).
- `ReadCTMU()` reconfigures the ADC on every call, so call it from the main loop, not from an interrupt.
