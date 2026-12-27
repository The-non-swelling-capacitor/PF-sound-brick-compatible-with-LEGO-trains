PF Sound Brick for LEGO Trains
The PF Sound Brick adds sound effects to trains and other projects that use LEGO® Power Functions.
<p align="center">
  <img src="https://github.com/user-attachments/assets/26915472-ae3e-4f76-8ba2-372f83f34d31" width="49.5%" alt="p1">
  <img src="https://github.com/user-attachments/assets/ee2a08a3-d931-4516-821f-0df58a731d78" width="50%" alt="p2"><br>
  <sub><em>PF Sound Brick</em></sub>
</p>

Quick links
- How it works and circuit schematics
- Programming interface
- Enclosure
- Thermal testing
- Programming
<!-- Add the setup and testing link when the section is ready. -->What you’ll need
- Two PCBs — the sound brick and the programming interface. The hardware folder contains the Gerber files and bills of materials for both boards.
- An Arduino Uno or Nano to program the microcontroller and upload the sound files to flash memory.
- A high-current battery box (optional but highly recommended). In my experience, the standard LEGO train battery box couldn’t supply enough current to run the motor and the sound brick simultaneously from the same receiver port.
<!-- Add a link to the battery box project. -->If you’d prefer a fully assembled sound brick, feel free to email me.
You’re also welcome to get in touch if you have any questions or spot an error in this guide.
How the sound brick works
Hardware
<p align="center">
  <img width="3507" height="2480" alt="Schematic" src="https://github.com/user-attachments/assets/1b413ae2-006c-4716-93a3-94c6c8b24602"><br><sub><em>Sound brick schematic</em></sub>
</p>The LEGO Power Functions receiver supplies both power and the motor control signal through a four-pin connector. With the connector oriented as shown below, the leftmost pin is ground, the two middle pins carry the motor control signal (C1 and C2), and the rightmost pin supplies 9 V.

You can buy compatible connectors on eBay or cut the connector off a spare LEGO Power Functions cable.
<p align="center">
  <img src="https://github.com/user-attachments/assets/1f54d1c1-1048-41e6-b4c4-8cd26a5eb168" width="400" alt="Input connector"><br><sub><em>Input connector</em></sub>
</p>
An ATtiny84A microcontroller measures the PWM pulses from the LEGO Power Functions IR receiver to determine the selected speed. It then reads the matching sound clips from a W25Q32 SPI flash chip and plays them through a TPA3118 audio amplifier.

The amplifier can deliver up to 10 W. A 10 kΩ potentiometer lets you adjust the volume to suit your speaker. I plan to use a miniature 3 W speaker in my build.

C1 and C2 feed a bridge rectifier so that the microcontroller receives pulses of the same polarity in both directions of travel. A voltage divider reduces the signal level before it reaches pin 11 of the ATtiny84A.

Diode D2 protects the regulator input against reverse polarity. The linear regulator supplies 3.3 V to the microcontroller and the W25Q32 flash chip. The chip retains the sound files when power is off. You can replace them using the included software.

The TPA3118 amplifier receives the audio signal from pin 5 of the microcontroller. The 10 kΩ trimmer (RV1) controls the volume, while R5 and R6 set the amplifier’s output power limit. Start with the volume turned down, then adjust RV1 to suit your speaker.

I added R9 and C11 to delay amplifier startup by about a second and reduce the pop you might otherwise hear when you switch on the brick. I based the circuit on the typical application shown in Section 10.2, Figure 20 of the Texas Instruments TPA3118 datasheet. My design uses only the right channel.

You can also fit a pushbutton (SW1) and resistor R13 for manual control. For example, you could use the button to switch between sound clips. You’ll need to modify the firmware to enable this feature.
<p align="center">
  <img width="1278" height="812" alt="board" src="https://github.com/user-attachments/assets/a2d2814d-e4e1-420a-90c7-e1418e54d6cc"><br><sub><em>Board layout showing traces</em></sub>
</p>Software
At startup, the ATtiny84A reads a table of contents from the beginning of flash memory. Each entry gives the starting address and length of a sound clip.

Timer1 measures how long each incoming PWM pulse stays high. The firmware uses this measurement to distinguish between a stop and seven speed settings. During playback, the microcontroller reads audio samples over SPI and uses Timer0 to generate the PWM audio signal.

I created the sound clips in Audacity and exported them as unsigned 8-bit PCM at 8,000 Hz. The firmware uses files 0000.raw through 0016.raw in the sounds folder. Keep the four-digit filenames unchanged because the upload script assigns sound IDs in alphabetical order.

The first 14 clips simulate the chuffing of a steam locomotive. At each speed, the firmware alternates between two clips. Speed 1 uses 0000.raw and 0001.raw, speed 2 uses 0002.raw and 0003.raw, and so on. As the PWM duty cycle increases, the firmware switches to faster chuffing sounds.

The two horn sounds are 0014.raw and 0015.raw. The brick plays 0015.raw once at startup, then alternates between the two horn sounds at intervals of roughly 30 seconds while moving or 60 seconds while stopped.

When the firmware detects that the train has come to a stop, it cuts off the current chuff and plays the braking sound (0016.raw) once.

I wrote two programs to upload the sounds. A Python script on your computer sends the audio files to the Arduino over a serial connection. A sketch running on the Arduino writes the files to the sound brick’s flash memory over SPI.
Programming interface
<p align="center">
  <img width="600" alt="Programming interface and adapter" src="https://github.com/user-attachments/assets/33b415b0-d87e-46ba-a566-3f4f8444e405"><br><sub><em>My programming interface with a 2.54 mm to 1.27 mm adapter made on a single-sided PCB</em></sub>
</p>Connect the programming interface between the Arduino and the sound brick when uploading firmware or sound files.

Use 3.3 V for the flash chip. Never connect the Arduino’s 5 V outputs directly to it. The interface uses three of the six buffers in the CD74HC4050 to convert the Arduino’s 5 V signals to 3.3 V.
<p align="center">
  <img src="https://github.com/user-attachments/assets/1e981500-1e2c-42e4-a8cb-f3e38fae43b3" width="49%" alt="Board">
  <img src="https://github.com/user-attachments/assets/7e77b109-db95-4125-928b-323e7a897c48" width="49%" alt="Schematic"><br>
  <sub><em>Programming interface layout (left) and schematic (right)</em></sub>
</p>
Set all five jumpers to the same position. Choose FLASH to upload sound files or ATtiny to program the microcontroller.
Enclosure
<img width="1042" height="729" alt="PF_sound_brick_1" src="https://github.com/user-attachments/assets/c998476b-6739-498c-91f8-8de7cc41bada" />
<img width="1184" height="762" alt="PF_sound_brick_2" src="https://github.com/user-attachments/assets/2b3577c8-c302-4426-9699-af54bc3dc566" />
enclosure is made for this speaker i found at digikey: https://www.digikey.cz/cs/products/detail/pui-audio-inc/AS02204MR-2/24385609?s=N4IgTCBcDaIMoAUCiBBA0kgSgAjGAsvtgMwDq2AHAPIASRxADAzQFqUMAiAQiALoC%2BQA

Thermal testing
<p align="center">
  <img src="https://github.com/user-attachments/assets/3cc9a5f1-7927-4b1a-b290-0713dff6cb5c" width="49%" alt="back">
  <img src="https://github.com/user-attachments/assets/9c7cb646-0264-4170-94c4-86ab9a43de9d" width="49%" alt="front"><br>
  <sub><em>Thermal images of the back (left) and front (right) of the sound brick</em></sub>
</p>I took these thermal images with an Xinfrared T2 camera after the sound brick had been running for 15 minutes. At an output power of 3 W, the hottest components were the audio amplifier and the linear regulator. Both stayed below 40 °C during the test.

Programming
programming setup
<img width="4080" height="3060" alt="20261227_170438" src="https://github.com/user-attachments/assets/10eb5485-d6c6-4511-9697-05e234574836" />

upload "data_ipload_arduino" sketch to your nano/uno
<img width="1920" height="1030" alt="01" src="https://github.com/user-attachments/assets/385d024e-be89-4d0b-899f-459c36bac887" />

make sure the switched are in position flash and open the python code and click run. make sure you changed PORT according to your connected COM port.
<img width="1920" height="1032" alt="02" src="https://github.com/user-attachments/assets/c013159c-e0cd-4501-8338-ca3e1057f6e9" />

if everything is ok, the upload is done. make sure your connections are OK, otherwise you will not hear any sound from the brick even if you see Upload done.
<img width="1920" height="1032" alt="03" src="https://github.com/user-attachments/assets/21db16ee-01e8-49d2-b953-b69d889bc1e1" />

disconnect the sound brick and upload arduino ISP sketch from examples to your arduino nano/uno
<img width="1920" height="1030" alt="04" src="https://github.com/user-attachments/assets/f2d5bd1c-0a1c-47b2-90d7-1ebc37d6423c" />

switch the switches to position attiny. connecting 10 uF capacitor between rst and gnd of arduino nano/uno is a good idea.
<img width="4080" height="3060" alt="20261227_161934" src="https://github.com/user-attachments/assets/f2579354-93c2-4b2f-a1d4-f140f3184391" />

connect the sound brick back and burn the bootloader on your ATtiny84 according instructions.
<img width="1920" height="1032" alt="06" src="https://github.com/user-attachments/assets/f4733ef5-4c43-4076-a58b-b1c4848ded93" />

if everything is ok, click upload and your brick is fully programmed. 
<img width="1920" height="1032" alt="08" src="https://github.com/user-attachments/assets/40446766-0c38-466b-86e6-7b3082f32ced" />

Next set the amplifier power through RV1 trimmer according to your speaker. Test it while the board is powered from your LEGO. Start low and go higher until your are satisfied with the speaker loudness. Be careful! never exceed the maximum power rating of your speaker! The maximum power of the amplifier is up to 10 W.







