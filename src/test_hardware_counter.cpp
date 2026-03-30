#include <Arduino.h>
#include <FreqCount.h>

void setup()
{
    Serial.begin(115200);

    // FreqCount automatically configures the hardware QuadTimer on Pin 9.
    // The parameter is the "gate interval" in milliseconds.
    // 1000 ms = exactly 1 second of counting.
    // THIS IS A LIE, IT LOOKS LIKE IT'S IN UNITS OF MICROSECONDS NOT MILLISECONDS
    FreqCount.begin(1000000);
}

void loop()
{
    // FreqCount.available() returns true exactly once per second
    // when the hardware timer finishes its counting window.
    // However, the buffer can only hold one FreqCount result, so while it's
    // waiting to be read it won't update with new counts. Some counts will be missed.
    if (FreqCount.available())
    {

        // Read the accumulated count from the hardware register
        uint32_t count = FreqCount.read();

        Serial.print("Frequency (Hz): ");
        Serial.println(count);

        // Note: FreqCount counts full cycles (rising edges).
        // If you specifically need the total number of state changes
        // (both rising AND falling edges), multiply the result by 2.
        // Serial.print("Total Edge Changes: ");
        // Serial.println(count * 2);
    }

    // You can now put any other non-blocking code here!
    // The CPU is completely free while the QuadTimer handles the pin in the background.
}