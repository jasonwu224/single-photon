'''
TODO:
- how to take account of dark counts for statistics?
- how to calculate dt (coincidence window)? 
right now we're inputting it from the command line, 
but maybe we could calculate it from the data? necessary for g2(0)
- when getting N1 and N2, do we need to exclude the coincidence counts N12?
- optional: have two threads, one reading in data to a list and the other writing to disk
- optional: have this script signal the arduino to begin data collection
'''

import serial
import csv
import struct
import time
# import threading
# import queue
import argparse
import sys

# ===== CONFIGURATION =====
# Packet structure: 
#   uint64_t timestamp (8 bytes)
#   uint8_t  mask      (1 byte)
# Total = 9 bytes
PACKET_SIZE = 9
PACKET_FORMAT = '<QB'  # Little-endian unsigned long long + unsigned char

def decode_packet(raw_bytes):
    """Unpacks binary data into a usable tuple."""
    try:
        timestamp, mask = struct.unpack(PACKET_FORMAT, raw_bytes)
        
        # Decode Mask to String for CSV
        if mask == 1:
            channel = "Q0"
        elif mask == 2:
            channel = "Q1"
        elif mask == 3:
            channel = "BOTH"
        else:
            channel = "UNKNOWN"
            
        return timestamp, channel
    except struct.error:
        return None, None

# ===== statistics =====

def calculate_g2_zero(N12, N1, N2, T, dt):
    """
    Calculates the zero-delay second-order correlation function g^(2)(0).
    
    Parameters:
    N12 (int): Number of coincidence counts between detector 1 and 2.
    N1 (int): Total photon counts from detector 1.
    N2 (int): Total photon counts from detector 2.
    T (float): Total integration/measurement time.
    dt (float): Coincidence time window.
    
    Returns:
    float: The normalized g^(2)(0) value.
    """
    # Prevent division by zero if no photons were detected
    if N1 == 0 or N2 == 0 or dt == 0:
        return 0.0
        
    # Calculate expected accidental coincidences
    expected_accidentals = (N1 * N2 * dt) / T
    
    # Calculate g2(0)
    g2_0 = N12 / expected_accidentals
    
    return g2_0


# ===== MODE 1: NAIVE (Single Threaded) =====
def run_naive(ser, duration_seconds=5, verbose=True):
    if verbose:
        print("[Mode] Naive: Single-threaded blocking I/O.")
        print("Warning: High event rates may cause buffer overflows.")
        print(f"Data collection duration: {duration_seconds:.3f} seconds")
    
    count = 0
    data_rows = []
    start_time = time.time()
    try:
        while True:
            elapsed = time.time() - start_time
            if elapsed >= duration_seconds:
                print(f"\nData collection finished ({elapsed:.3f}s). Events: {count}. Stopping.")
                break
            # 1. BLOCKING READ: Waits here until 9 bytes arrive
            data = ser.read(PACKET_SIZE)

            if len(data) == PACKET_SIZE:
                # 2. PROCESS
                ts, ch = decode_packet(data)

                data_rows.append([time.time(), ts, ch])

                count += 1
                if verbose and count % 1000 == 0:
                    sys.stdout.write(f"\rEvents captured: {count}")
                    sys.stdout.flush()
    except KeyboardInterrupt:
        print(f"\nStopped. Total events: {count}")
    finally:
        return data_rows


def main():
    default_filename = f"data/{time.strftime('%Y%m%d_%H%M%S')}.csv"

    parser = argparse.ArgumentParser(description="Capture photon events to CSV.")
    parser.add_argument("--port", default="/dev/tty.usbmodem187177701", help="Serial port, e.g. /dev/tty.usbmodemXXXX")
    parser.add_argument("--baud", type=int, default=115200, help="Serial baud rate")
    parser.add_argument("--output", default=default_filename, help="CSV output path")
    parser.add_argument("--duration", type=float, default=5.0, help="Capture duration in seconds")
    parser.add_argument("--dt", type=float, default=1e-6, help="Coincidence window in seconds")
    parser.add_argument("--quiet", action="store_true", help="Disable progress output")
    parser.add_argument("--test", action="store_true", help="Testing mode: don't save to CSV file")
    args = parser.parse_args()

    # make timeout = args.duration so it doesn't block indefinitely on serial read
    with serial.Serial(args.port, args.baud, timeout=args.duration) as ser:
        if args.test:
            # don't save data in testing mode
            data_rows = run_naive(ser, duration_seconds=args.duration, verbose=not args.quiet)
        else:
            with open(args.output, "w", newline="") as csv_file:
                writer = csv.writer(csv_file)
                writer.writerow(["wall_time (s)", "timestamp (ns)", "channel"])
                data_rows = run_naive(ser, duration_seconds=args.duration, verbose=not args.quiet)
                writer.writerows(data_rows)
    
    # Calculate g2(0) if we have data
    if data_rows:
        # Count events by channel
        N1 = sum(1 for row in data_rows if row[2] in ("Q0", "BOTH"))  # Q0 + BOTH
        N2 = sum(1 for row in data_rows if row[2] in ("Q1", "BOTH"))  # Q1 + BOTH
        N12 = sum(1 for row in data_rows if row[2] == "BOTH")         # BOTH only
        
        # Calculate total measurement time from first to last event
        if len(data_rows) > 1:
            T = data_rows[-1][0] - data_rows[0][0]  # wall-clock timestamps
        else:
            T = args.duration
        
        g2_0 = calculate_g2_zero(N12, N1, N2, T, args.dt)
        print(f"\ng²(0) = {g2_0:.4f}")
        print(f"N1 = {N1}, N2 = {N2}, N12 = {N12}, T = {T:.3f}s, dt = {args.dt*1e6:.3f}μs")


if __name__ == "__main__":
    main()

