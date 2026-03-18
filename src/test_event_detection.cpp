#include <Arduino.h>

// Teensy 4.x fast edge timestamp + pulse counter
volatile uint32_t capture_cycles = 0;
volatile uint32_t edge_count = 0;

const float NS_PER_CYCLE = 1e9 / 600000000.0; // 1.667 ns

// Variables for computing the 1-second average
uint32_t last_print_time = 0;
uint32_t last_edge_count = 0;

void edgeISR()
{
    capture_cycles = ARM_DWT_CYCCNT; // CPU cycle counter
    edge_count++;

    // new_event flag removed to prevent serial bottlenecking
    // at high frequencies, but cycle capture is preserved.
}

void setup()
{
    Serial.begin(115200);
    pinMode(0, INPUT);

    // Note: ARM_DWT_CYCCNT is usually enabled by default on Teensy 4.x,
    // but if you ever get 0s, you may need to enable the DWT trace register.

    attachInterrupt(digitalPinToInterrupt(0), edgeISR, CHANGE);
}

void loop()
{
    uint32_t current_time = millis();

    // Check if 1 second (1000 ms) has passed
    if (current_time - last_print_time >= 1000)
    {

        // Safely grab the current edge count.
        // Disabling interrupts briefly prevents the ISR from modifying
        // the variable while we are reading it.
        noInterrupts();
        uint32_t current_edge_count = edge_count;
        interrupts();

        // Calculate how many edges occurred in the last second
        uint32_t edges_per_second = current_edge_count - last_edge_count;

        // Print the results
        Serial.print("Total Edges: ");
        Serial.print(current_edge_count);
        Serial.print("  |  Average Edges/Sec (Hz): ");
        Serial.println(edges_per_second);

        // Update trackers for the next second
        last_print_time = current_time;
        last_edge_count = current_edge_count;
    }
}