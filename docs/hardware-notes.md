# Hardware notes

Read this before writing the light sensor, RTC and USB modules.
Pin facts come from the starter code. For anything not listed here, check the schematics in the
*MPLAB Starter Kit for PIC24F User's Guide* (DS51725, Appendix A) on Microchip's DM240011 page.

## Pins and peripherals the starter code already uses

| Function | Pins / peripheral | Set up in |
|----------|-------------------|-----------|
| Potentiometer | AN0 / RB0 | `TouchSense.c`, `ReadPotentiometer()` |
| Touch pads up, right, down, left, center | AN8, AN9, AN10, AN11, AN12 (RB8–RB12) | `TouchSense.c`, `ReadCTMU()` |
| OLED data bus and strobes | PMD0–PMD7, PMRD (RD5), PMWR (RD4) | `SH1101A.c` |
| OLED chip select, reset, A0 | RD11, RD2, RB15 | `SH1101A.h` |
| RGB LED red, green, blue | RF4+RF5, RG8+RG9, RG6+RG7 (OC1–OC3 through PPS) | `RGBLeds.c` |
| PWM time base for the RGB LED | Timer2 | `RGBTurnOnLED()` |
| Busy-wait `delay()` | Timer1 | `main.c` |
| Debugger | PGEC2/PGED2 pair (`ICS = PGx2`) | `PIC24FStarter.h` |

So a free analog input for the sensor has to come from AN1–AN7, AN13 or AN14 (RB1–RB7, RB13, RB14).
Before choosing one, look up which of these the PGEC2/PGED2 debugger pair uses and which are wired to something on the board.

Microchip's 2009 product sheet for DM240011 says "PIC24FJ256GB110". The working project targets the
**PIC24FJ256GB106**, and MPLAB checks the device ID when it programs the board, so GB106 is correct.

## Pitfalls in the starter code

1. **`CTMUInit()` overwrites `TRISB`.** `TRISB = 0x1F01` makes RB0 and RB8–RB12 inputs and every other PORTB pin an output.
   All 16 analog inputs are PORTB pins, so the sensor pin would be driven against the sensor's output.
   Initialise the sensor after `CTMUInit()` and make its pin an analog input again:
   ```c
   CTMUInit();
   TRISBbits.TRISB2 = 1;   // example: sensor on AN2 / RB2
   AD1PCFGL &= ~(1 << 2);  // 0 = analog
   ```
2. **Every ADC user reconfigures the ADC.** `ReadCTMU()` and `ReadPotentiometer()` rewrite `AD1CON1–3` and `AD1CHS` on every call.
   A sensor read must set up the whole ADC itself; copy `ReadPotentiometer()` and change `AD1CHS`.
   Don't read the ADC inside an interrupt that can fire in the middle of `ReadCTMU()`. Set a flag in the ISR and sample in the main loop.
3. **`INIT_CLOCK()` does not start the 32 kHz oscillator the RTCC needs.** It assigns `OSCCON = 0x3302` directly,
   but OSCCON only accepts writes after an unlock sequence, so the SOSCEN bit it tries to set never sticks.
   Do what [mkdmc/pic24-secret-key](https://github.com/mkdmc/pic24-secret-key) does in `RTCC_Init()`:
   ```c
   __builtin_write_OSCCONL(OSCCON | 0x02);  // SOSCEN = 1: start the 32.768 kHz oscillator
   __builtin_write_RTCWEN();                // unlock RTCC registers for writing
   ```
   The kit's original demo had a time and date screen, so the crystal is fitted.
4. **The busy-wait delays run about 25 % short.** `delay()` (Timer1, 1:256, `PR1 = 47`) and `DelayMs()` (`CLOCK_FREQ = 12000000`)
   were tuned for a 12 MHz instruction clock, but the chip runs at 16 MIPS: `delay(1)` lasts 48 × 256 / 16 MHz = 0.768 ms.
   Don't time the log interval with them. Use an RTCC alarm, or a timer interrupt (Timer1 at 1:64 with `PR1 = 249` gives exactly 1 ms).
5. **The sensor must output 0–3.3 V.** The ADC reference is AVDD (3.3 V). Power the sensor from 3.3 V, not from USB 5 V.
6. **File names must be 8.3.** Without long-file-name support the MDD file system only takes names like `20261124.CSV`.

## Open questions

- Where on the board can the sensor connect to a free ANx pin? Check Appendix A of DS51725 or ask in the lab.
- Which sensor part is it? Note the part number and the load resistor in the README.
