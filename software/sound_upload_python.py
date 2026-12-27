"""
Copyright (c) 2026 Jan Jasansky. All rights reserved.

This software is provided "as is", without warranty of any kind, express or 
implied, including but not limited to any warranties of correctness, 
functionality, or fitness for a particular purpose.

In no event shall the author be liable for any direct, indirect, incidental, 
or consequential damages, errors, or any claims arising out of or in 
connection with the use of this software. The user assumes full responsibility 
for how and for what purpose this software is used.
"""

"""
USAGE:
First, ensure the sound_upload_arduino.ino code is uploaded to your Arduino board.
Then, connect your board to the PF sound brick board's flash memory via the interface.
The only thing you need to do here is change the "PORT" variable to match your COM port and click Run.
"""

# The program takes all .raw files from the sounds folder and uploads them to an external flash memory.
# A struct is added at the very beginning of the flash for easy addressing of individual sounds during playback.

import serial
import os
import struct
import time

PORT = 'COM7' # Adjust according to your COM port
BAUD = 115200
DATA_FOLDER = './sounds'
START_ADDR_DATA = 0x001000
FLASH_SIZE_MB = 4 
FLASH_TOTAL_BYTES = FLASH_SIZE_MB * 1024 * 1024

def upload_system():
    # Sort files alphabetically using sorted() so IDs match
    files = sorted([f for f in os.listdir(DATA_FOLDER) if f.endswith('.raw')])
    
    print(f"Opening serial port {PORT}...")
    ser = serial.Serial(PORT, BAUD, timeout=10)
    
    print("Waiting 2 seconds for Arduino restart...")
    time.sleep(2)
    
    current_addr = START_ADDR_DATA
    toc_entries = []
    total_raw_size = 0

    print(f"Found {len(files)} files. Starting upload...")

    for file_name in files:
        path = os.path.join(DATA_FOLDER, file_name)
        size = os.path.getsize(path)
        total_raw_size += size
        file_id = files.index(file_name) 
        
        print(f"Uploading {file_name} (ID: {file_id}) to address {hex(current_addr)}...")
        
        ser.write(b'W' + struct.pack('>I', current_addr) + struct.pack('>I', size))
        
        if ser.read(1) != b'A':
            print("Error erasing! Arduino did not respond.")
            return

        with open(path, 'rb') as f:
            sent = 0
            while sent < size:
                chunk = f.read(256)
                ser.write(chunk)
                if ser.read(1) != b'K': 
                    print("Error writing page!")
                    break
                sent += len(chunk)
        
        toc_entries.append({'id': file_id, 'addr': current_addr, 'size': size})
        # Align next file address to 4KB (sector)
        current_addr = (current_addr + size + 4095) & ~4095

    print("Writing Table of Contents (ToC)...")
    
    # Prepare table data (Little-Endian)
    toc_data = struct.pack('<I', len(toc_entries)) 
    for entry in toc_entries:
        toc_data += struct.pack('<III', entry['id'], entry['addr'], entry['size'])
    
    # Align to 512 bytes (2 pages)
    toc_data = toc_data.ljust(512, b'\x00')
    
    # Command to write 512 bytes to address 0
    ser.write(b'W' + struct.pack('>I', 0) + struct.pack('>I', 512))
    
    # Wait for 'A' (confirmation of sector 0 erase)
    if ser.read(1) != b'A':
        print("Error: Chip did not respond before ToC write")
        return

    # Write table in 256B chunks
    for i in range(0, 512, 256):
        chunk = toc_data[i:i+256]
        ser.write(chunk)
        if ser.read(1) != b'K':
            print(f"Error writing ToC block {i//256}")
            break
        
    used_bytes = current_addr 
    free_bytes = FLASH_TOTAL_BYTES - used_bytes
    percent_used = (used_bytes / FLASH_TOTAL_BYTES) * 100

    print("\n" + "="*30)
    print("FLASH USAGE STATISTICS:")
    print(f"Total capacity: {FLASH_SIZE_MB} MB ({FLASH_TOTAL_BYTES:,} B)")
    print(f"Raw sound data: {total_raw_size:,} B")
    print(f"Used (incl. alignment): {used_bytes:,} B")
    print(f"Free space: {free_bytes:,} B")
    print(f"Usage: {percent_used:.2f} %")
    print("="*30)
    ser.close()
    print("Upload done!")

if __name__ == "__main__":
    upload_system()
