/*
TODO:
- replace serial.print with serial.write
- use serial.write to send an aligned struct of (timestamp, mask)
- optional: add a buffer to store events in case the main loop is too slow
  - this could be a ring buffer
  - only necessary if our signal rate is too low compared to the dark rate
  - we know dark count is about 1000/s, so an ideal target for signal rate
  is 10,000/s, but the statistics still might work with 1000/s?
*/

#include <Arduino.h>

// ===== PIN DEFINITIONS =====
#define PIN_Q0 2  // DFF0 Q output
#define PIN_Q1 3  // DFF1 Q output
#define PIN_CLR 6 // Shared async clear (active LOW)
#define PIN_CLK 4 // DFF clock input (≤100 MHz)

// ===== EVENT STATE =====
volatile uint32_t eventCycle = 0; // cycle count of first ISR
volatile uint8_t eventMask = 0;   // bit0 = Q0, bit1 = Q1
volatile bool eventPending = false;

// ===== CLEAR TIMING =====
// 600 cycles @ 600 MHz ≈ 1 µs
const uint32_t CLR_PULSE_CYCLES = 600;

// ===== ROLLOVER-SAFE TIMEBASE =====
uint32_t lastCycle = 0;
uint64_t totalCycles = 0;

// ===== ENABLE CPU CYCLE COUNTER =====
void enableCycleCounter()
{
  ARM_DEMCR |= ARM_DEMCR_TRCENA;
  ARM_DWT_CTRL |= ARM_DWT_CTRL_CYCCNTENA;
}

struct __attribute__((packed)) EventPacket
{
  uint64_t timestamp;
  uint8_t mask;
};

static_assert(sizeof(EventPacket) == 9, "EventPacket size must be 9 bytes");

// ===== ISR FOR Q0 =====
void dff0ISR()
{
  uint32_t now = ARM_DWT_CYCCNT;

  if (!eventPending)
  {
    eventCycle = now; // timestamp first detection
    eventPending = true;
  }
  eventMask |= 0x01; // mark Q0 occurred
}

// ===== ISR FOR Q1 =====
void dff1ISR()
{
  uint32_t now = ARM_DWT_CYCCNT;

  if (!eventPending)
  {
    eventCycle = now;
    eventPending = true;
  }
  eventMask |= 0x02; // mark Q1 occurred
}

void setup()
{
  enableCycleCounter();

  pinMode(PIN_Q0, INPUT);
  pinMode(PIN_Q1, INPUT);
  pinMode(PIN_CLR, OUTPUT);
  pinMode(PIN_CLK, OUTPUT);

  digitalWriteFast(PIN_CLR, HIGH); // /CLR inactive
  digitalWriteFast(PIN_CLK, LOW);

  attachInterrupt(digitalPinToInterrupt(PIN_Q0), dff0ISR, RISING);
  attachInterrupt(digitalPinToInterrupt(PIN_Q1), dff1ISR, RISING);

  lastCycle = ARM_DWT_CYCCNT;

  Serial.begin(115200);
}

void loop()
{

  // Generate DFF clock if needed (remove if external)
  digitalToggleFast(PIN_CLK);

  // ----- Maintain rollover-safe cycle accumulator -----
  uint32_t now = ARM_DWT_CYCCNT;
  uint32_t delta = now - lastCycle; // rollover-safe
  lastCycle = now;
  totalCycles += delta;

  if (eventPending)
  {
    noInterrupts();
    uint32_t evtCycle = eventCycle;
    uint8_t mask = eventMask;
    eventPending = false;
    eventMask = 0;
    interrupts();

    // Reconstruct absolute cycle count of event
    uint64_t eventTotalCycles = totalCycles - (now - evtCycle);

    // Convert cycles → nanoseconds (exact at 600 MHz)
    uint64_t eventTimeNs = (eventTotalCycles * 5) / 3;

    EventPacket packet{eventTimeNs, mask};
    Serial.write(reinterpret_cast<const uint8_t *>(&packet), sizeof(packet));

    // Clear both DFFs
    uint32_t start = ARM_DWT_CYCCNT;
    digitalWriteFast(PIN_CLR, LOW);
    while ((ARM_DWT_CYCCNT - start) < CLR_PULSE_CYCLES)
      ;
    digitalWriteFast(PIN_CLR, HIGH);
  }
}