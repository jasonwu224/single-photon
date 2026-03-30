#include <Arduino.h>

// Dual-pin frequency counter for Teensy 4.1 using QuadTimer hardware.
// This follows the FreqCountMany approach and prints counts once per second.

namespace
{

    constexpr uint32_t GATE_INTERVAL_US = 2000; // Small gate avoids 16-bit counter overflow.
    constexpr uint32_t GATE_ACCUM = 500;        // 2000 us * 500 = 1 second print interval.

    struct TimerInfo
    {
        IMXRT_TMR_t *timer;
        uint8_t channel;
        uint8_t pin;
        uint8_t pinConfig;
        volatile uint32_t *inputSelectReg;
        uint32_t inputSelectValue;
    };

    constexpr size_t kNumTimers = 2;
    TimerInfo kTimers[kNumTimers];

    volatile bool g_countsReady = false;
    volatile uint32_t g_outputCounts[kNumTimers] = {0};

    uint16_t readCount(size_t index)
    {
        static uint16_t prior[kNumTimers] = {0};
        if (index >= kNumTimers)
        {
            return 0;
        }

        const TimerInfo &t = kTimers[index];
        uint16_t now = t.timer->CH[t.channel].CNTR;
        uint16_t increment = now - prior[index]; // rollover-safe on uint16_t
        prior[index] = now;
        return increment;
    }

    void gateTimerISR()
    {
        static uint32_t gateCount = 0;
        static uint32_t accum[kNumTimers] = {0};

        for (size_t i = 0; i < kNumTimers; ++i)
        {
            accum[i] += readCount(i);
        }

        ++gateCount;
        if (gateCount >= GATE_ACCUM)
        {
            for (size_t i = 0; i < kNumTimers; ++i)
            {
                g_outputCounts[i] = accum[i];
                accum[i] = 0;
            }
            g_countsReady = true;
            gateCount = 0;
        }
    }

    void configureTimers()
    {
        // Enable clocks to all quad timer blocks.
        CCM_CCGR6 |= CCM_CCGR6_QTIMER1(CCM_CCGR_ON) |
                     CCM_CCGR6_QTIMER2(CCM_CCGR_ON) |
                     CCM_CCGR6_QTIMER3(CCM_CCGR_ON) |
                     CCM_CCGR6_QTIMER4(CCM_CCGR_ON);

        for (size_t i = 0; i < kNumTimers; ++i)
        {
            const TimerInfo &t = kTimers[i];
            IMXRT_TMR_t *timer = t.timer;
            uint8_t ch = t.channel;

            timer->CH[ch].CTRL = 0;
            timer->CH[ch].CNTR = 0;
            timer->CH[ch].LOAD = 0;
            timer->CH[ch].COMP1 = 65535;
            timer->CH[ch].CMPLD1 = 65535;
            timer->CH[ch].SCTRL = 0;

            // Count rising edges on the timer input pin.
            timer->CH[ch].CTRL = TMR_CTRL_CM(1) | TMR_CTRL_PCS(ch) | TMR_CTRL_LENGTH;

            *portConfigRegister(t.pin) = t.pinConfig;
            if (t.inputSelectReg != nullptr)
            {
                *t.inputSelectReg = t.inputSelectValue;
            }
        }
    }

    void initTimerMap()
    {
        // Pin 9  -> QuadTimer4 channel 2
        // Pin 10 -> QuadTimer1 channel 0
        kTimers[0].timer = &IMXRT_TMR4;
        kTimers[0].channel = 2;
        kTimers[0].pin = 9;
        kTimers[0].pinConfig = 1;
        kTimers[0].inputSelectReg = nullptr;
        kTimers[0].inputSelectValue = 0;

        kTimers[1].timer = &IMXRT_TMR1;
        kTimers[1].channel = 0;
        kTimers[1].pin = 10;
        kTimers[1].pinConfig = 1;
        kTimers[1].inputSelectReg = nullptr;
        kTimers[1].inputSelectValue = 0;
    }

} // namespace

void setup()
{
    Serial.begin(115200);
    while (!Serial && millis() < 2000)
    {
    }

    initTimerMap();
    configureTimers();

    static IntervalTimer gateTimer;
    gateTimer.begin(gateTimerISR, GATE_INTERVAL_US);

    Serial.println("Dual-pin hardware counter started (pins 9 and 10)");
    Serial.println("Printing once per second: Pin9 and Pin10 counts");
}

void loop()
{
    if (!g_countsReady)
    {
        return;
    }

    uint32_t pin9 = 0;
    uint32_t pin10 = 0;

    noInterrupts();
    pin9 = g_outputCounts[0];
    pin10 = g_outputCounts[1];
    g_countsReady = false;
    interrupts();

    Serial.print("Pin9: ");
    Serial.print(pin9);
    Serial.print("  Pin10: ");
    Serial.println(pin10);
}
