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

dark count: 400-500
microWatts, counts
100, 4800 pm 200
120, 6100 pm 200
130, 6600 pm 100
140, 7500 pm 150
151, 8200 pm 200
162, 10000 pm 150
171, 10500 pm 200
198, 10700 pm 300
217, 11300 pm 200
250, 12500 pm 200
275, 13400 pm 200
319, 15200 pm 200
342, 1600 pm 200
380, 17200 pm 200
414, 17800 pm 300
545, 22000 pm 300
595, 26500 pm 300
610, 25200 pm 400
730, 27500 pm 300
900, 35200 pm 450
1060, 42000 pm 400
1150, 46000 pm 400
1270, 50000 pm 400
1370, 56300 pm 400
1470, 61000 pm 450
1570, 64900 pm 400
1700, 68000 pm 400
1900, 80000 pm 400
2000, 83000 pm 400
2270, 96300 pm 450
2620, 104200 pm 450
2900, 115700 pm 450
3030, 120200 pm 500
3330, 131200 pm 500
3460, 138000 pm 500
3580, 143200 pm 600
3950, 158400 pm 600
4260, 169600 pm 600
4600, 183600 pm 700
4750, 187900 pm 800
5050, 198600 pm 1000
5450, 214600 pm 2000
5580, 216300 pm 2000
5730, 222800 pm 2500
6000, 230900 pm 2500
6300, 244000 pm 3000
6820, 261700 pm 2500
7000, 275700 pm 2500
7530, 281000 pm 3000
7780, 297800 pm 3000
8120, 305700 pm 4000
8800, 333000 pm 4000
9100, 338200 pm 5000
9400, 351000 pm 4500

we can't get much higher power than this.