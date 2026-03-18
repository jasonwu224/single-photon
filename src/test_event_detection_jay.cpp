// Teensy 4.x edge timestamp + pulse count + running average per second
#include <Arduino.h>

volatile uint32_t last_cycles = 0;
volatile uint32_t edge_count = 0;
volatile bool new_event = false;

uint32_t start_cycles;

const float CPU_FREQ = 600000000.0;
const float NS_PER_CYCLE = 1e9 / CPU_FREQ;

void edgeISR()
{

    last_cycles = ARM_DWT_CYCCNT;
    edge_count++;

    new_event = true;
}

void setup()
{

    Serial.begin(115200);

    pinMode(0, INPUT);

    // enable CPU cycle counter
    ARM_DEMCR |= ARM_DEMCR_TRCENA;
    ARM_DWT_CTRL |= ARM_DWT_CTRL_CYCCNTENA;

    start_cycles = ARM_DWT_CYCCNT;

    attachInterrupt(digitalPinToInterrupt(0), edgeISR, CHANGE);
}

void loop()
{

    if (new_event)
    {

        noInterrupts();
        uint32_t cycles = last_cycles;
        uint32_t count = edge_count;
        new_event = false;
        interrupts();

        uint32_t elapsed_cycles = cycles - start_cycles;

        double elapsed_seconds = elapsed_cycles / CPU_FREQ;

        uint64_t time_ns = (uint64_t)(elapsed_cycles * NS_PER_CYCLE);

        double avg_per_sec = count / elapsed_seconds;

        Serial.print("Edge:");
        Serial.print(count);

        Serial.print(" Time(ns):");
        Serial.print(time_ns);

        Serial.print(" AvgEdges/s:");
        Serial.println(avg_per_sec, 2);
    }
}
