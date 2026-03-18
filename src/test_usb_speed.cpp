/*
Bandwidth test for serial data collection.
Sends 10,000 EventPackets per second using hardware timer interrupt (IntervalTimer).
*/

#include <Arduino.h>

struct __attribute__((packed)) EventPacket
{
    uint64_t timestamp;
    uint8_t mask;
};

static_assert(sizeof(EventPacket) == 9, "EventPacket size must be 9 bytes");

// Test parameters
const uint32_t PACKETS_PER_SECOND = 1000000;
const uint32_t INTERVAL_US = 1000000 / PACKETS_PER_SECOND; // 100 microseconds

// Global state (accessed in ISR)
volatile uint64_t timestamp = 0;
volatile uint32_t packet_count = 0;

// Hardware timer
IntervalTimer sendTimer;

// ISR triggered every 100 microseconds
void sendPacketISR()
{
    // Create test packet with incrementing timestamp
    EventPacket packet;
    packet.timestamp = timestamp;

    // Cycle through different mask values to simulate real data
    // Mask: 0x01 = Q0, 0x02 = Q1, 0x03 = BOTH
    uint8_t masks[] = {0x01, 0x02, 0x03};
    packet.mask = masks[packet_count % 3];

    // Send packet
    Serial.write(reinterpret_cast<const uint8_t *>(&packet), sizeof(packet));

    // Increment timestamp (100 microseconds = 100,000 nanoseconds between packets)
    timestamp += INTERVAL_US * 1000; // convert microseconds to nanoseconds
    packet_count++;
}

void setup()
{
    Serial.begin(115200);
    while (!Serial)
    {
        delay(10); // Wait for main.py to open serial port
    }

    // Start hardware timer to send packets at 10kHz
    sendTimer.begin(sendPacketISR, INTERVAL_US);
}

void loop()
{
    // Main loop does nothing - all work done in ISR
    // Could add monitoring/statistics here if needed
}