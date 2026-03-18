#include <Arduino.h>

// Accumulator for total edges
uint32_t total_edges = 0;
uint32_t edges_this_second = 0;

// Tracking variables
uint16_t last_hardware_count = 0;
uint32_t last_print_time = 0;

#define IOMUXC_QTIMER1_TIMER0_SELECT_INPUT (*(volatile uint32_t *)0x401F85E0)

void setup()
{
    Serial.begin(115200);

    // 1. Enable the system clock to QuadTimer 1
    CCM_CCGR6 |= CCM_CCGR6_QTIMER1(CCM_CCGR_ON);

    // 2. Configure Pin 10 (Pad B0_00) to act as the Timer Input (ALT3)
    // This physically connects the pin to the timer hardware
    IOMUXC_SW_MUX_CTL_PAD_GPIO_B0_00 = 3;

    // Set pin features: 100k pullup, fast slew rate, etc.
    IOMUXC_SW_PAD_CTL_PAD_GPIO_B0_00 = 0x10B0;

    // Tell the multiplexer to use Pin 10 for QTIMER1_TIMER0
    IOMUXC_QTIMER1_TIMER0_SELECT_INPUT = 1;

    // 3. Configure the QuadTimer Registers
    TMR1_CTRL0 = 0;  // Stop the timer while we configure it
    TMR1_CNTR0 = 0;  // Reset the counter to 0
    TMR1_LOAD0 = 0;  // Set load register to 0
    TMR1_SCTRL0 = 0; // Clear status/control register

    // Start the timer!
    // Bits 13-15 (CM): 001 = Count rising edges of primary source
    // Bits 9-12 (PCS): 0000 = Primary Count Source is the Counter 0 input pin
    TMR1_CTRL0 = (1 << 13);
}

void loop()
{
    // Read the 16-bit hardware register
    // The hardware increments this entirely on its own, 0 CPU cycles used!
    uint16_t current_hardware_count = TMR1_CNTR0;

    // Calculate the difference since our last loop iteration
    // Unsigned 16-bit math naturally handles the 65,535 -> 0 rollover
    uint16_t diff = current_hardware_count - last_hardware_count;
    last_hardware_count = current_hardware_count;

    // Accumulate the edges
    edges_this_second += diff;
    total_edges += diff;

    // Print the 1-second average
    uint32_t current_time = millis();
    if (current_time - last_print_time >= 1000)
    {

        Serial.print("Total Edges: ");
        Serial.print(total_edges);
        Serial.print("  |  Average Edges/Sec (Hz): ");
        Serial.println(edges_this_second);

        edges_this_second = 0; // Reset for the next second
        last_print_time = current_time;
    }
}