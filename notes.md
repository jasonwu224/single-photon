## 3/3

- Day 2 of working on this
- last time, we got some issues with event detection
    - inconsistent triggering when done manually
    - sometimes the detector 2 pin would trigger even though we
    were only testing detector 1 pin and vice versa?? stray capacitance?
    - only collected like 40 events per second (or worse I forgot)
    when connected to photodiode, should be much higher (around 1k?)
- used oscilloscope to verify that photodiodes worked fine
- took a lot of trouble because of stray capacitance and impedance of wiring
but comparators seemed to work fine too with photodiode data, 
although the wiring changed the wave pulse shapes a lot (seemed to be dampened reflections)
- this time, we continued testing
- found that the usb serial port worked fine, could transmit 9 byte structs
past 200k events per second no problem at 115200 baud
- We are still in MHz range for the circuit, so it's not as cooked as 
GHz circuit engineering, but we need to be careful about impedance

# 3/20 or something idk before spring break

- managed to count events accurately from both function generator and photodiodes (likely, still have to rigorously test photodiodes) using teensy's FreqCount library and pin 9, which uses quadtimers under the hood
- quadtimers are a collection of four hardware counters that tick 16-bit registers on rising/falling/changing edges
- possible to chain together quadtimer registers
- supposedly can count up to 150 MHz, more than enough for our purposes
- confirmed it works up to 15 MHz with function generator

# 3/30

- Okay I found out there are actually FOUR quadtimers and there's the FreqCountMany library to use up to 10 of the smaller timers
- my only concern is overflowing the 16 bit counting registers, but it's possible to chain together registers (although this will be harder)
https://github.com/PaulStoffregen/FreqCountMany/blob/main/FreqCountMany.ino
- WOO it works, confirmed by using function generator and one SPAD

- we will use a 10 milliwatt 633nm HeNe laser, how many photons per sec
does this produce approx?

E = h*nu = h(c/lambda) = (6.626e-34)(2.998e8/(632.8e-9)) = 3.14e-19 joules
P = nE / t 
n = Pt/E = (0.01 W * 1 s)/(3.14e-19 J) = 32e15 photons per second??