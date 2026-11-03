# PF sound brick compatible with LEGO trains
With this device, you can add sound to trains and other projects compatible with LEGO® Power Functions.

<p align="center">
  <img src="https://github.com/user-attachments/assets/26915472-ae3e-4f76-8ba2-372f83f34d31" width="49.5%" alt="p1">
  <img src="https://github.com/user-attachments/assets/ee2a08a3-d931-4516-821f-0df58a731d78" width="50%" alt="p2"><br>
  <sub><em>PF sound brick photos</em></sub>
</p>


The heart of the device is ATtiny84 microcontroller connected with SPI flash W25Q32 used for sound data storage. Microcontroller reads PWM duty cycle coming from LEGO IR receiver and plays sound via TPA3118 audio amplifier according to it. Maximum power of the amplifier is 10 W. The maximum power can be regulated via 10K potentiometer, so you can use any speaker you want, I will be using miniature 3W speaker in my design. 

# Quick links
## Operation and Schematics
## Setting up and testing

# All you need to have to do for this project:
- 2 pcb boards: Sound brick board and programing interface (Gerber files and bills of materials are included in file "Hardware")
- upload the sound data, main program upload, Arduino Uno/Nano kit is necessary for succesful software upload
- high current baattery box (optional but highly recommended), official LEGO train battery box is not able to deliver current high enough to drive motor and sound brick on the same port at the same time: look at my project

if you don't want to assemble everything by yourself or want to have sound brick fully assembled, write to my e-mail address.
Also if you have found any mistake in my guide or you need to ask anything, do not hesitate to contact me.

# How does the sound board work?
## Hardware
<p align="center">
  <img width="3507" height="2480" alt="Schematic" src="https://github.com/user-attachments/assets/1b413ae2-006c-4716-93a3-94c6c8b24602"><br><sub><em>Schematic layout</em></sub>
</p>

If you are familiar with electronics, it should be quite easy for you to figure out how it works.

The core of the circuit is an ATtiny84A microcontroller, which processes input signals and manages the overall logic. Power and the control PWM signal are supplied by a LEGO Power Functions receiver via an input connector (the left pin is ground, the middle two are PWM pins, and 9V is on the right). You can buy the compatible connectors on places such as ebay or just simply cut your old original LEGO PF cable you don't need. You can see the pin configaration in the following picture. 

<p align="center">
  <img src="https://github.com/user-attachments/assets/1f54d1c1-1048-41e6-b4c4-8cd26a5eb168" width="400" Alt="Input connector" ><br><sub><em>Input connector</em></sub>
</p>

Pins C1 and C2 go to a bridge rectifier that ensures correct power polarity, regardless of the connector's orientation. The rectified voltage signal is lowered by a voltage divider and fed into pin 11 of the microcontroller.
The input voltage is protected by diode D2 and stabilized at 3.3 V by a linear regulator, which safely powers the microcontroller and the external flash memory. Audio samples are stored permanently in a W25Q32 SPI flash memory chip. The flash data can be overwritten by software I included.

An integrated audio amplifier TPA3118 handles sound output from pin 5, with its maximum power adjustable via a 10K potentiometer RV1. The absolute maximum power limit is set by the voltage divider consisting of R5 and R6. You should always adjust the power using the RV1 trimmer according to your speaker. I also added an approximately 1-second start-up delay for the amplifier IC, created by R9 and C11, to protect the speaker from a voltage peak at the output occurring when the amplifier IC gets powered. You can find more information in TPA3118 Texas Instruments datasheet. My chip connection is inspired by typical applications example 10.2 (figure 20), where I used only right channel.

Optional tactile switch SW1 together with R13 can be connected, so you can manually control the functions of the device, such as switching between saved audio tracks. However, for this option you need to change the software by yourself.

<p align="center">
  <img width="1278" height="812" alt="board" src="https://github.com/user-attachments/assets/a2d2814d-e4e1-420a-90c7-e1418e54d6cc"><br><sub><em>Board layout showing traces</em></sub>
</p>

## Software
The microcontroller uses Timer1 to precisely measure the duration of incoming PWM pulses, allowing it to detect whether the system is stopped or operating at one of seven speed levels. Upon startup, the device loads a table of contents from the flash memory's base address, mapping the addresses and sizes of the audio tracks. Audio playback is achieved by reading data via SPI and outputting it through Timer0 using pulse-width modulation (PWM).

In the "sounds" folder, you will find .raw tracks numbered from 0000 to 0016. They were created in Audacity and exported in unsigned 8-bit PCM format with an 8000 Hz sampling frequency. I recommend not changing the file numbers, as they are essential for correct indexing.

Each locomotive running effect consists of 2 audio tracks alternating with each other. Among the first 14 tracks (2 for each of the 7 speed levels), the tracks are paired together: 0000 with 0001, 0002 with 0003, and so on. As the IR receiver's PWM duty cycle increases, the speed transitions from lowest to highest.

There are 17 sounds in total: the first 14 are for speed levels, the next two (0014 and 0015) are for the horn, and the last one (0016) is the brake sound played when the train stops.

The program logic dynamically switches between motor sound loops based on the current speed; it triggers a braking sound immediately upon detecting a stop, and independently activates a horn—every 30 seconds while in motion, or every 60 seconds while stationary.

To upload sound data, I created an Arduino sketch to upload to your Arduino board and a Python script to run on your computer, which will write the data to the flash memory.

However, for uploading code and data to the board, you need an interface that converts 5V Arduino signals to a safe 3.3V level.

## Programming interface
<p align="center">
  <img width=600" alt="p5" src="https://github.com/user-attachments/assets/33b415b0-d87e-46ba-a566-3f4f8444e405"><br><sub><em>Homemade interface board with 2.54mm to 1.27mm pin socket adapter (made on a single-sided PCB)</em></sub>
</p>

It is just a board you connect between the Sound Brick and your master Arduino board. Its role is very important: the maximum voltage of the external flash memory is lower than 5V! Be careful and never exceed the nominal voltage of 3.3 V!

It uses first 3 buffers of the CD74HC4050 ic.

<p align="center">
  <img src="https://github.com/user-attachments/assets/1e981500-1e2c-42e4-a8cb-f3e38fae43b3" width="49%" alt="Board">
  <img src="https://github.com/user-attachments/assets/7e77b109-db95-4125-928b-323e7a897c48" width="49%" alt="Schematic"><br>
  <sub><em>Board layout (left) & Schematic layout (right)</em></sub>
</p>

Using it is very simple: just set all 5 switches to either FLASH or ATtiny, depending on which one you want to program.

## Box






<img width="1024" height="778" alt="image" src="https://github.com/user-attachments/assets/1f54d1c1-1048-41e6-b4c4-8cd26a5eb168" />

## Thermal analysis
<p align="center">
  <img src="https://github.com/user-attachments/assets/3cc9a5f1-7927-4b1a-b290-0713dff6cb5c" width="49%" alt="back">
  <img src="https://github.com/user-attachments/assets/9c7cb646-0264-4170-94c4-86ab9a43de9d" width="49%" alt="front"><br>
  <sub><em>Thermal analysis of the back side (left) & front side (right)</em></sub>
</p>

I used Xinfrared T2 thermal camera. After 15 minutes of operation (photographs taken while running), the hottest parts were the audio amplifier and the linear voltage regulator. The device maintains a temperature below 40 degrees Celsius at a power output of 3 W, which is a very good result. 
