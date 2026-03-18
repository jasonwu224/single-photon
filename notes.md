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