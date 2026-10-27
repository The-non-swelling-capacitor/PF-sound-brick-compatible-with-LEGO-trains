# PF sound brick compatible with LEGO trains
With this device, you can add sound to trains and other projects compatible with LEGO® Power Functions.

The heart of the device is ATtiny84 microcontroller connected with SPI flash W25Q32 used for sound data storage. Microcontroller reads PWM duty cycle coming from LEGO IR receiver and plays sound via TPA3118 audio amplifier according to it. Maximum power of the amplifier is 10 W. The maximum power can be regulated via 10K potentiometer, so you can use any speaker you want, I will be using 3W speaker in my design. 





# How does the sound board work?
## Hardware
<img width="3507" height="2480" alt="Schematic" src="https://github.com/user-attachments/assets/1b413ae2-006c-4716-93a3-94c6c8b24602" />
*Schematic layout*

If you are familiar with electronics, it should be quite easy for you to figure out how does it work.

The core of the circuit is an ATtiny84A microcontroller, which processes input signals at the pin and manages the overall logic. Power and the control PWM signal are supplied by a LEGO Power Functions receiver via an input connector (the left pin is ground, middle two are PWM pins and 9V is on the right). A bridge rectifier ensures correct power polarity, regardless of the connector's orientation. Rectified voltage signal is lowered by voltage divider a fed into the pin 11 of the microcontroller 

The input voltage is protected by diode D2 and stabilized at 3.3 V by a linear regulator, which safely powers the microcontroller and the external flash memory. Audio samples are stored permanently in a W25Q32 SPI flash memory chip. The flash data can be overrided.

An integrated audio amplifier TPA3118 handles sound output from the pin 5, with its maximum power adjustable via a 10K potentiometer RV1. The maximum power limit is also set by the voltage diveder consisting of R5 and R6, but you should always adjust the power by RV1 trimmer according to your speaker. I added approx. 1 second start-up delay for the amplifier ic, made by R9 and C11, to protect speaker from a voltage peak at the output occuring when amplifier ic gets powered.

I also added an option of connecting tactile switch, so you can control the functions of the device by your hand, such as switching between saved audio tracks.

<img width="1278" height="812" alt="image" src="https://github.com/user-attachments/assets/a2d2814d-e4e1-420a-90c7-e1418e54d6cc" />
*Layout showing traces*

## Software
The microcontroller uses Timer1 to precisely measure the duration of incoming PWM pulses, allowing it to detect whether the system is stopped or operating at one of seven speed levels. Upon startup, the device loads a table of contents from the flash memory's base address, mapping the addresses and sizes of audio tracks. Audio playback is achieved by reading data via the SPI and outputting it through Timer0 using pulse-width modulation (PWM). 

You can see that in the "sounds" folder are .raw tracks numbered from 0000 to 0017. The are made in Audacity and exported as unsigned 8-bit PCM format with 8000 Hz sample frequency. I recommend not to change the numbers! It is important for correct indexing.
Each locomotive running effect consists of 2 audio tracks repeating after each other. In initial 14 tracks (twice the number of speeds) each 2 tracks are connected to each other: 0000 with 0001, 0002 with 0003 and so on... With the increasing IR receiver's PWM duty cycle, the speed is changed from lowest to highest.
There are 17 sounds in total. First 14 for speeds, 15 and 16 for whistle and the last one is braking when the train stops.

The program logic dynamically switches between motor sound loops based on the current speed; it triggers a braking sound immediately upon detecting a stop, and independently activates a horn—every 30 seconds while in motion, or every 60 seconds while stationary.
