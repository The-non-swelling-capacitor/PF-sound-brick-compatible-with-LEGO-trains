/*
Copyright (c) 2026 Jan Jasansky. All rights reserved.

This software is provided "as is", without warranty of any kind, express or 
implied, including but not limited to any warranties of correctness, 
functionality, or fitness for a particular purpose.

In no event shall the author be liable for any direct, indirect, incidental, 
or consequential damages, errors, or any claims arising out of or in 
connection with the use of this software. The user assumes full responsibility 
for how and for what purpose this software is used.
*/

#include <Arduino.h>
#include <SPI.h>

#define CS_PIN 10

extern "C" {
    #include "w25qxx.h"
    
    void CS_Select(bool active) {
        if (active) {
            digitalWrite(CS_PIN, LOW);
        } else {
            digitalWrite(CS_PIN, HIGH);
        }
    }

    uint8_t spi_transfer(uint8_t data) {
        return SPI.transfer(data);
    }
}

void setup() {
    Serial.begin(115200);
 
    pinMode(CS_PIN, OUTPUT);
    digitalWrite(CS_PIN, HIGH);
    
    SPI.begin();
    // Nano runs at 16 MHz. For fast writing, set SPI to half speed (8 MHz)
    SPI.setClockDivider(SPI_CLOCK_DIV2); 
}

// Helper function to read a 32-bit number from Python
uint32_t receive_u32() {
    uint32_t val = 0;
    // Block until all 4 bytes arrive
    while (Serial.available() < 4) {} 
    
    val |= ((uint32_t)Serial.read() << 24);
    val |= ((uint32_t)Serial.read() << 16);
    val |= ((uint32_t)Serial.read() << 8);
    val |= ((uint32_t)Serial.read());
    
    return val;
}

void loop() {
    // Wait for a command from the Python script
    if (Serial.available() > 0) {
        uint8_t cmd = Serial.read();
        
        if (cmd == 'W') { // Write command
            uint32_t addr = receive_u32();
            uint32_t len = receive_u32();
            
            // 1. Erase 4KB sectors for this file
            for (uint32_t a = addr; a < addr + len; a += 4096) {
                W25Q_EraseSector(a); 
                while(W25Q_IsBusy());
            }
            Serial.write('A'); // Erase confirmed, send data
            
            // Receive and write data page by page (max 256 bytes)
            uint32_t received = 0;
            uint8_t buf[256];
            
            while (received < len) {
                uint16_t chunk = (len - received > 256) ? 256 : (len - received);
                
                // Read chunk from UART
                for (uint16_t i = 0; i < chunk; i++) {
                    while (Serial.available() == 0) {} // Wait for byte in buffer
                    buf[i] = Serial.read();
                }
                
                // Write page to external Flash
                W25Q_WritePage(addr + received, buf, chunk);
                while(W25Q_IsBusy());
                
                received += chunk;
                Serial.write('K'); // Page confirmed
            }
        }
    }
}
