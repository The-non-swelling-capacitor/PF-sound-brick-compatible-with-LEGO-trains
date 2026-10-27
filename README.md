# PF-sound-brick-compatible-with-LEGO-trains
With this device, you can add sound to trains and other projects compatible with LEGO® Power Functions.

The heart of the device is ATtiny84 microcontroller connected with SPI flash W25Q32 used for sound data storage. Microcontroller reads PWM duty cycle coming from LEGO IR receiver and plays sound via TPA3118 audio amplifier according to it. Maximum power of the amplifier is 10 W. I will be using 3W speaker in my design. The maximum power can be regulated via 10K potentiometer, so you can use any speaker you want.

<img width="800" src="https://github.com/user-attachments/assets/82921383-2ab7-44c4-904a-a0e76feb15b8" />

*Obrázek 1: Deska plošných spojů s mikrokontrolérem ATtiny84 a zvukovým zesilovačem.*
