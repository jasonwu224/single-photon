#include <Arduino.h>

// 600 MHz = 600,000,000 cycles per second
const uint32_t CYCLES_PER_SECOND = 600000000;

void setup()
{
    Serial.begin(115200);
    pinMode(0, INPUT);

    // Ensure the ARM Cycle Counter is enabled (required for some Teensy cores)
    ARM_DEMCR |= ARM_DEMCR_TRCENA;
    ARM_DWT_CTRL |= ARM_DWT_CTRL_CYCCNTENA;
}

void loop()
{
    uint32_t edge_count = 0;
    uint32_t start_cycles = ARM_DWT_CYCCNT;

    // Read the initial state of the pin
    // digitalReadFast compiles down to a single hardware register read!
    uint8_t last_state = digitalReadFast(0);

    // TIGHT POLLING LOOP
    // Unsigned math naturally handles the cycle counter rolling over
    while ((ARM_DWT_CYCCNT - start_cycles) < CYCLES_PER_SECOND)
    {

        uint8_t current_state = digitalReadFast(0);

        // Detect a CHANGING edge
        // if (current_state != last_state)
        // {
        //     edge_count++;
        // }
        edge_count += current_state ^ last_state;
        // could change this to edge_count += current_state^last_state for SPEED

        last_state = current_state;
    }

    // Exactly 1 second of CPU cycles has passed. Print the result.
    Serial.print("Edges per second (Hz): ");
    Serial.println(edge_count);
}