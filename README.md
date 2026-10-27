# PF sound brick compatible with LEGO trains
With this device, you can add sound to trains and other projects compatible with LEGO® Power Functions.

The heart of the device is ATtiny84 microcontroller connected with SPI flash W25Q32 used for sound data storage. Microcontroller reads PWM duty cycle coming from LEGO IR receiver and plays sound via TPA3118 audio amplifier according to it. Maximum power of the amplifier is 10 W. The maximum power can be regulated via 10K potentiometer, so you can use any speaker you want, I will be using 3W speaker in my design. 

<img width="1278" height="812" alt="image" src="https://github.com/user-attachments/assets/a2d2814d-e4e1-420a-90c7-e1418e54d6cc" />
*Layout showing traces*

<img width="3507" height="2480" alt="Schematic" src="https://github.com/user-attachments/assets/1b413ae2-006c-4716-93a3-94c6c8b24602" />
*Schematic layout*
