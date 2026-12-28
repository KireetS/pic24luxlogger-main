/* Author: kvl@eti.uni-siegen.de
 * Created on July 25, 2025, 11:18 AM
 */

#include "PIC24FStarter.h"
#include "RTC.h"
#include "LightSensor.h"
#include "Logger.h"
#include "Storage.h"

void delay(unsigned int milliseconds) {
    T1CONbits.TCKPS = 0b11; // Prescale 1:256
    PR1 = 47; TMR1 = 0; // Reset timer counter
    T1CONbits.TON = 1; // Turn on Timer1
    unsigned int count = 0;
    while (count < milliseconds) {
        while (!IFS0bits.T1IF); // Wait for Timer1 interrupt flag
        IFS0bits.T1IF = 0; // Clear Timer1 interrupt flag
        count++;
    }
    T1CONbits.TON = 0; // Turn off Timer1
}

// helper function for drawing a circle
void plotPoints(uint8_t xctr, uint8_t yctr, uint8_t x, uint8_t y) {
    PutPixel(xctr + x, yctr + y ); PutPixel(xctr - x, yctr + y );
    PutPixel(xctr + x, yctr - y ); PutPixel(xctr - x, yctr - y );
    PutPixel(xctr + y, yctr + x ); PutPixel(xctr - y, yctr + x );
    PutPixel(xctr + y, yctr - x ); PutPixel(xctr - y, yctr - x );
}
// draw a circle at (x,y) with radius r
void drawCircle(uint8_t x1, uint8_t y1, uint8_t r) {
    uint8_t x = 0, y = r;
    uint8_t p = 1 - r;
    plotPoints(x1, y1, x, y);
    while (x < y) {
        x++;
        if (p < 0) p += 2 * x + 1;
        else p += 2 * (x - --y) + 1;
        plotPoints(x1, y1, x, y);
    }
}


int main(void) {
    INIT_CLOCK(); CTMUInit(); RGBMapColorPins();
    RTC_Init();  // 32.768 kHz crystal, date and time, minute alarm
    LightSensor_Init();  // after CTMUInit(), which makes the sensor pin an output
    Logger_Init();       // empty buffer of readings
    Storage_Init();      // USB stick (StorageFs.c is still a placeholder: no stick)
    DateTime now;
    uint8_t lastSecond = 0xFF;
    uint8_t barLength = 0;  // light sensor bar, in pixels
    uint8_t logLength = 0;  // logger bar: readings waiting in RAM, in pixels
    uint16_t timeout=10;  // milliseconds
    uint8_t x = 63, y = 32;  // circle middle
    RGBTurnOnLED();
    ResetDevice();
    ClearDevice();
    int16_t aggr[5]; aggr[0]=aggr[1]=aggr[2]=aggr[3]=0;
    while(1) { 
        ReadCTMU();  // fills _potADC and buttons
        SetColor(BLACK);  // erase old circle:
        drawCircle(x,y, 9);drawCircle(x,y, 8);drawCircle(x,y, 7);
        SetColor(WHITE);  // draw circle:
        x = 63 + aggr[1] - aggr[3]; y = 32 - aggr[0] + aggr[2];        
        drawCircle(x,y, 9);drawCircle(x,y, 8);drawCircle(x,y, 7);
        delay(timeout);
        for (uint8_t i=0; i<5; i++) {
            if (buttons[i]) aggr[i]++; else aggr[i]--;
            if (aggr[i] < 0) aggr[i]=0; 
            if (i==0 || i==2) { if (aggr[i]>22) aggr[i]=22; }
            else { if (aggr[i]>54) aggr[i]=54; }
        }
        SetRGBs(aggr[0]*4,aggr[1]*4,aggr[2]*4);

        // RTC check, until the UI shows the time: one dot per second along
        // the top row, cleared when the minute alarm fires at :00. The
        // Logger takes the minute's reading then, and reports the tick.
        if (Logger_Update()) {
            SetColor(BLACK);
            for (uint8_t s = 0; s < 60; s++) PutPixel(4 + 2 * s, 0);
        }
        RTC_Now(&now);
        if (now.second != lastSecond) {
            lastSecond = now.second;
            SetColor(WHITE);
            PutPixel(4 + 2 * now.second, 0);
        }

        // Light sensor check, until the UI shows lux: a bar along the bottom
        // row that grows with the light (reading 0..1023 -> 0..127 pixels).
        uint8_t length = (uint8_t)(LightSensor_ReadRaw() >> 3);
        SetColor(WHITE);
        while (barLength < length) PutPixel(barLength++, 63);
        SetColor(BLACK);
        while (barLength > length) PutPixel(--barLength, 63);

        // Storage: once five readings are waiting, writes them to the stick.
        // StorageFs.c is still a placeholder, so for now they stay in RAM.
        Storage_Update();

        // Logger check: a bar along row 61, one pixel per reading waiting in
        // RAM. It grows every minute and shrinks when Storage saves them.
        uint8_t waiting = Logger_Pending();
        if (waiting > 127) waiting = 127;  // the screen is 128 pixels wide
        SetColor(WHITE);
        while (logLength < waiting) PutPixel(logLength++, 61);
        SetColor(BLACK);
        while (logLength > waiting) PutPixel(--logLength, 61);
    }
    RGBTurnOffLED();
}
