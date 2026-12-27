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

/* 
!!!IMPORTANT INFO!!!
!!upload with 3.3V voltage!! due to maximal voltage of external flash memory below 5V!!
!!otherwise the 5V from the Arduino will blow the flash IC!!

UPLOAD SETTINGS:
Development board: ATtiny24/44/84(a) (No bootloader)    
Chip: ATtiny84(a)    
Clock Source (Only set on bootload): 8 MHz (internal)    
Pin Mapping: Clockwise
LTO (1.6.11+ only): Enabled   
tinyNeoPixel port: Port A (CW:0~7,CCW:3~10)    
millis()/micros(): Disabled (saves flash)    
Save EEPROM (Only set on bootload): EEPROM retained    
B.O.D. Level (Only set on bootload): B.O.D. Disabled (saves power)    

Programmer: Arduino as ISP    
*/

#include <Arduino.h>
#include <util/delay.h> // Needed for hardware accurate timing _delay_ms()

// PIN DEFINITIONS FOR ATTINY84:
#define MOSI_PIN PIN_PA5  // Physical pin 8 (USI DO)  
#define MISO_PIN PIN_PA6  // Physical pin 7 (USI DI) 
#define SCK_PIN  PIN_PA4  // Physical pin 9 (USI USCK)
#define CS_PIN   PIN_PA3  // Physical pin 10 (CS)    

#define AUDIO_PIN PIN_PB2  // Physical pin 5 (OC0A)    
#define PWM_IN_PIN PIN_PA2 // Physical pin 11          

struct FileEntry {
    uint32_t id;
    uint32_t addr;
    uint32_t size;
};

// We will load a total of 17 sounds (ID 0 to 16)
// speed 1 -> ID 0, 1
// speed 2 -> ID 2, 3
// speed 3 -> ID 4, 5
// speed 4 -> ID 6, 7
// speed 5 -> ID 8, 9
// speed 6 -> ID 10, 11
// speed 7 -> ID 12, 13
// horn    -> ID 14, 15
// brake   -> ID 16
#define MAX_SOUNDS 17
FileEntry sounds[MAX_SOUNDS]; 

volatile bool is_playing = false;
volatile uint32_t bytes_left = 0;
volatile uint8_t sample_tick = 0;

// Global variables for alternating and timing
uint32_t active_time_ms = 0; // Accumulates total time for the horn
uint8_t next_chug_id = 0;    // Alternates two sound variants in the current speed pair
uint8_t next_horn_id = 14;   // Alternates 14 (sound 015) and 15 (sound 016)

// Last recognized speed
// 0 = stop
// 1 to 7 = LEGO speed
uint8_t current_speed_level = 0;

void spi_init() {
    pinMode(MOSI_PIN, OUTPUT);
    pinMode(MISO_PIN, INPUT);
    pinMode(SCK_PIN, OUTPUT);
    pinMode(CS_PIN, OUTPUT);
    digitalWrite(CS_PIN, HIGH); // CS HIGH by default
}

// Fast hardware transfer of one byte via USI
uint8_t spi_transfer(uint8_t data) {
    USIDR = data;
    USISR = (1 << USIOIF);
    while ((USISR & (1 << USIOIF)) == 0) {
        USICR = (1 << USIWM0) | (1 << USICS1) | (1 << USICLK) | (1 << USITC);
    }
    return USIDR;
}

// Helper function to read a 32-bit unsigned number (Little-Endian)
uint32_t read_u32_le() {
    uint32_t val = 0;
    val |= ((uint32_t)spi_transfer(0xFF));
    val |= ((uint32_t)spi_transfer(0xFF) << 8);
    val |= ((uint32_t)spi_transfer(0xFF) << 16);
    val |= ((uint32_t)spi_transfer(0xFF) << 24);
    return val;
}

// Load table of contents from address 0x000000 in flash memory
void read_toc() {
    _delay_ms(50); // Necessary pause for safe power-up and Flash memory startup

    digitalWrite(CS_PIN, LOW);
    spi_transfer(0x03); // READ command
    spi_transfer(0x00); // Address 0x000000
    spi_transfer(0x00);
    spi_transfer(0x00);
    
    uint32_t count = read_u32_le();
    
    // SAFETY FAILSAFE:
    if (count > 50) {
        count = 0; 
    }
    
    // Array initialization (reset sizes just to be safe)
    for(int i = 0; i < MAX_SOUNDS; i++) {
        sounds[i].size = 0;
    }
    
    for (uint32_t i = 0; i < count; i++) {
        uint32_t id = read_u32_le();
        uint32_t addr = read_u32_le();
        uint32_t size = read_u32_le();
        
        // Storing sounds ID 0 to 16
        if (id < MAX_SOUNDS) { 
            sounds[id].id = id;
            sounds[id].addr = addr;
            sounds[id].size = size;
        }
    }
    digitalWrite(CS_PIN, HIGH);
}

void audio_init() {
    pinMode(AUDIO_PIN, OUTPUT);
    
    TCCR0A = (1 << COM0A1) | (1 << WGM01) | (1 << WGM00);
    TCCR0B = (1 << CS00); 
    TIMSK0 |= (1 << TOIE0); 
    sei(); 
}

ISR(TIM0_OVF_vect) {
    sample_tick++;
    if (sample_tick >= 4) { 
        sample_tick = 0;
        if (is_playing) {
            USIDR = 0xFF;
            USISR = (1 << USIOIF);
            while ((USISR & (1 << USIOIF)) == 0) {
                USICR = (1 << USIWM0) | (1 << USICS1) | (1 << USICLK) | (1 << USITC);
            }
            OCR0A = USIDR; 
            
            bytes_left--;
            if (bytes_left == 0) {
                is_playing = false;
                PORTA |= (1 << PA3); // CS HIGH
            }
        } else {
            OCR0A = 128; // Idle center
        }
    }
}

// Immediately cuts off the playing sound (so the brake can start instantly)
void stop_sound() {
    if (is_playing) {
        is_playing = false;
        PORTA |= (1 << PA3); // CS HIGH
    }
}

// Function to play any sound by ID
void play_sound(uint8_t id) {
    if (is_playing) return; 
    if (id >= MAX_SOUNDS) return;
    if (sounds[id].size == 0 || sounds[id].size == 0xFFFFFFFF) return; 
    
    PORTA &= ~(1 << PA3); // CS LOW
    spi_transfer(0x03);   
    spi_transfer((sounds[id].addr >> 16) & 0xFF); 
    spi_transfer((sounds[id].addr >> 8) & 0xFF);
    spi_transfer(sounds[id].addr & 0xFF);
    
    bytes_left = sounds[id].size;
    is_playing = true; 
}

void custom_delay_ms(uint16_t ms) {
    while (ms--) {
        _delay_ms(1);
    }
}

void timer1_init_for_micros() {
    TCCR1A = 0;
    TCCR1B = (1 << CS11); 
}

// Returns:
// 0    = no PWM signal (stop)
// 1..7 = measured length of HIGH pulse in microseconds
// 1000 = continuous HIGH signal (LEGO speed 7)
unsigned int measurePulse_Timer1(int pin, int state, unsigned int timeout_us) {
    TCNT1 = 0;
    while (digitalRead(pin) == state) {
        if (TCNT1 > timeout_us) return 1000;
    }
    
    TCNT1 = 0;
    while (digitalRead(pin) != state) {
        if (TCNT1 > timeout_us) return 0;
    }
    
    TCNT1 = 0;
    while (digitalRead(pin) == state) {
        if (TCNT1 > timeout_us) return 1000;
    }
    
    return TCNT1; 
}

// Determines one of 7 speeds based on PWM pulse length
uint8_t get_speed_level(unsigned int pulse) {
    if (pulse == 1000) return 7;

    if (pulse < 285) return 1;
    if (pulse < 392) return 2;
    if (pulse < 497) return 3;
    if (pulse < 600) return 4;
    if (pulse < 705) return 5;
    if (pulse < 814) return 6;

    return 7;
}

void setup() {
    spi_init();
    read_toc();    
    audio_init();  
    timer1_init_for_micros(); 
    
    pinMode(PWM_IN_PIN, INPUT);

    // 1.2s delay for reliable audio amplifier startup
    _delay_ms(1200);

    // One-time playback of sound ID 15 at power-on
    play_sound(15);
    while (is_playing) {
        // Block loop start until intro sound finishes
    }
}

void loop() {
    unsigned int pulse = measurePulse_Timer1(PWM_IN_PIN, HIGH, 3000);
    uint16_t loop_delay_ms = 0;

    // STOP MODE (PWM = 0)
    if (pulse == 0) {
        // If we were moving a moment ago, cut off the chugging and play the brake (ID 16)
        if (current_speed_level > 0) {
            current_speed_level = 0;
            stop_sound();
            play_sound(16);
        }

        loop_delay_ms = 50;
        custom_delay_ms(loop_delay_ms);
    }
    // DRIVE MODE
    else {
        uint8_t measured_speed = get_speed_level(pulse);

        // Hysteresis
        if (current_speed_level == 0) {
            current_speed_level = measured_speed;
        }
        else if (measured_speed > current_speed_level) {
            current_speed_level = measured_speed;
        }
        else if (measured_speed < current_speed_level) {
            current_speed_level = measured_speed;
        }

        uint8_t sound_speed_level = current_speed_level - 1;
        uint8_t sound_id = sound_speed_level * 2 + next_chug_id;

        int pause = map(sound_speed_level, 0, 6, 400, 25);
        if (pause < 25) pause = 25;
        if (pause > 400) pause = 400;

        if (!is_playing) {
            play_sound(sound_id);
            next_chug_id = 1 - next_chug_id;
        }
        
        loop_delay_ms = pause;
        custom_delay_ms(loop_delay_ms);
    }

    //ADDING TIME FOR HORN (RUNS DURING DRIVE AND STOP)
    active_time_ms += loop_delay_ms;

    // Dynamic interval: 30 seconds (30000 ms) while driving, 1 minute (60000 ms) while stopped
    uint32_t horn_interval_ms = (current_speed_level > 0) ? 30000 : 60000;

    // HORN CHECK
    if (active_time_ms >= horn_interval_ms) {
        active_time_ms = 0; // Reset counter
        
        // We must wait until brake or chug finishes
        while (is_playing) { }

        play_sound(next_horn_id);
        next_horn_id = (next_horn_id == 14) ? 15 : 14; // Switch to the other one
        
        // We must wait until the horn finishes
        while (is_playing) { }
    }
}
