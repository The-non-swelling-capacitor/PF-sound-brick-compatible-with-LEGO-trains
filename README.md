# PF Sound Brick for LEGO® Trains

The PF Sound Brick adds steam locomotive sounds to a LEGO Power Functions train. Plug it into the same IR receiver port as the motor. The chuffs speed up as you turn the dial, the horn sounds automatically, and the brakes squeal when you stop.

<p align="center">
  <img src="https://github.com/user-attachments/assets/26915472-ae3e-4f76-8ba2-372f83f34d31" width="48%" alt="PF Sound Brick">
  <img src="https://github.com/user-attachments/assets/ee2a08a3-d931-4516-821f-0df58a731d78" width="48%" alt="Assembled sound brick"><br>
  <sub><em>PF Sound Brick · Assembled sound brick</em></sub>
</p>

## Contents

1. [Parts and build files](#parts-and-build-files)
2. [How it works](#how-it-works) · [Circuit](#circuit) · [Sound files](#sound-files)
3. [Programming interface](#programming-interface)
4. [Programming](#programming) · [Upload the sounds](#upload-the-sounds) · [Program the ATtiny84A](#program-the-attiny84a)
5. [First test](#first-test)
6. [Enclosure](#enclosure)
7. [Thermal testing](#thermal-testing)
8. [Troubleshooting](#troubleshooting)

## Parts and build files

| Board | Schematic | Parts list | PCB files |
| --- | --- | --- | --- |
| [Sound brick](hardware/sound%20brick) | [Circuit](hardware/sound%20brick/Schematic.JPG) | [PDF](hardware/sound%20brick/BOM_PF_sound_brick.csv.pdf) | [Gerbers](hardware/sound%20brick/Gerbers.zip) |
| [Programming interface](hardware/programing%20interface) | [Circuit](hardware/programing%20interface/Schematic.JPG) | [PDF](hardware/programing%20interface/BOM_ATtiny_interface.csv.pdf) | [Gerbers](hardware/programing%20interface/Gerbers.zip) |

You’ll also need the following items.

- A Power Functions IR receiver, a battery box and a four-wire PF plug. You can reuse the plug from a spare PF cable or buy a compatible connector.
- A speaker that fits the [enclosure](#enclosure). I designed it around a 22 mm, 4 Ω, 3 W speaker.
- A classic Arduino Uno or Nano, a USB cable and leads for the programming interface.
- The Arduino IDE with [ATTinyCore](https://github.com/SpenceKonde/ATTinyCore), Python 3 and `pyserial`.

**Battery box.** In my tests, the standard LEGO train battery box struggled to power the motor and sound brick together on the same receiver port. I recommend a battery box that can supply more current at the same voltage.

## How it works

The brick follows the speed setting sent to the motor. It has no wheel sensor, so the chuffs follow the controller even if the wheels slip or the motor stalls.

### Circuit

<p align="center">
  <img src="https://github.com/user-attachments/assets/1b413ae2-006c-4716-93a3-94c6c8b24602" width="100%" alt="Sound brick schematic"><br>
  <sub><em>Sound brick schematic</em></sub>
</p>

**Power and speed input.** With the plug oriented as shown below, the contacts from left to right are **GND, C1, C2 and +9 V**. Connect the cable to J2. The two middle contacts carry the motor drive signal.

<p align="center">
  <img src="https://github.com/user-attachments/assets/1f54d1c1-1048-41e6-b4c4-8cd26a5eb168" width="400" alt="Power Functions plug orientation"><br>
  <sub><em>Power Functions plug orientation</em></sub>
</p>

The bridge rectifier (D1) gives the pulses the same polarity in both directions. R2 and R3 scale the signal for PA2 (pin 11) on the ATtiny84A. Timer1 measures the high pulse width to distinguish a stop from seven speed settings.

D2 protects the regulator input against reverse polarity. The regulator supplies 3.3 V to the ATtiny84A and the W25Q32JV flash memory. The amplifier runs from the 9 V rail.

**Audio output.** The ATtiny84A reads samples over SPI and generates PWM on PB2 (pin 5) using Timer0. R4 and C7 filter the signal before it reaches the 10 kΩ volume trimmer (RV1) and the right channel of the [Texas Instruments TPA3138D2](https://www.ti.com/product/TPA3138D2).

Connect the speaker across **both pins of J1**. Both outputs are driven, so keep both speaker leads isolated from ground. R5 and R6 set the amplifier’s power limit. R9 and C11 delay startup to reduce the power-on pop.

**Optional button.** SW1 and R13 can be left unpopulated. The current firmware ignores the button. You could add a handler to trigger the horn manually.

<p align="center">
  <img src="https://github.com/user-attachments/assets/a2d2814d-e4e1-420a-90c7-e1418e54d6cc" width="100%" alt="Sound brick PCB layout"><br>
  <sub><em>Sound brick PCB layout</em></sub>
</p>

### Sound files

At power-up, the [firmware](software/PF_sound_brick/PF_sound_brick.ino) reads a table of sound IDs, addresses and lengths from flash. It waits about 1.2 seconds, plays `0015.raw` (horn sound) once and starts reading the receiver after the horn finishes.

| Speed setting | Alternating chuffs |
| --- | --- |
| 1 | `0000.raw` and `0001.raw` |
| 2 | `0002.raw` and `0003.raw` |
| 3 | `0004.raw` and `0005.raw` |
| 4 | `0006.raw` and `0007.raw` |
| 5 | `0008.raw` and `0009.raw` |
| 6 | `0010.raw` and `0011.raw` |
| 7 | `0012.raw` and `0013.raw` |

- **Horn.** The firmware alternates between `0014.raw` and `0015.raw` roughly every 30 seconds while moving or 60 seconds while stopped. It lets the current clip finish first. Speed updates pause while the horn plays.
- **Brakes.** When the firmware detects a transition from motion to a stop, it interrupts the chuff and plays `0016.raw` once. The periodic horn remains active.
- **Extra file.** The uploader includes `0017.raw`, but the firmware only uses IDs 0–16.

**To use your own sounds**, replace clips in [software/sounds](software/sounds) and repeat [the sound upload](#upload-the-sounds). Make sure, only sounds you want to use are in the "Sounds" directory - this is what will be uploaded in your Sound brick. I exported the originals from Audacity as **headerless, mono, unsigned 8-bit PCM at 8,000 Hz**. Keep the four-digit filenames and lowercase `.raw` extension. The uploader assigns IDs by sorted position, so removing a file in the middle shifts every subsequent ID.

At an 8 MHz CPU clock, Timer0 outputs one sample every four PWM cycles. The nominal playback rate is `8,000,000 / 256 / 4 = 7,812.5 Hz`, so 8 kHz recordings play about 2.3% slower.

## Programming interface

<p align="center">
  <img src="https://github.com/user-attachments/assets/33b415b0-d87e-46ba-a566-3f4f8444e405" width="640" alt="Programming interface with my single-sided 2.54 mm to 1.27 mm adapter"><br>
  <sub><em>Programming interface with my single-sided 2.54 mm to 1.27 mm adapter</em></sub>
</p>

> [!WARNING]
> Disconnect the PF battery before programming. Use the Arduino’s **3.3 V** pin and the programming interface. Direct 5 V signals can damage the flash chip. Disconnect power before changing jumpers or wiring.

The CD74HC4050 shifts the Arduino’s output signals to 3.3 V. Wire the Arduino to **J5 on the interface** in the order printed on the PCB.

| J5 pin | Uno / Nano | Function |
| --- | --- | --- |
| 1 | GND | Common ground |
| 2 | D10 | Flash chip select or ATtiny reset |
| 3 | D11 | MOSI |
| 4 | D12 | MISO |
| 5 | D13 | SPI clock |
| 6 | 3.3 V | Target supply |

Connect **J3 on the interface** to **J5 on the sound brick**. Match pin 1 (GND) at both ends. Set all five jumpers to the same side.

<p align="center">
  <img src="https://github.com/user-attachments/assets/1e981500-1e2c-42e4-a8cb-f3e38fae43b3" width="48%" alt="Programming interface layout">
  <img src="https://github.com/user-attachments/assets/7e77b109-db95-4125-928b-323e7a897c48" width="48%" alt="Programming interface schematic"><br>
  <sub><em>Programming interface layout · Programming interface schematic</em></sub>
</p>

## Programming

The Arduino does two jobs. First it writes the audio to external flash. Then it acts as an ISP programmer for the ATtiny84A. Once the brick works, you can update either part independently.

| Task | Sketch running on the Arduino | All five jumpers |
| --- | --- | --- |
| Write sound files | `data_upload_arduino` | **FLASH** |
| Set fuses and upload firmware | `ArduinoISP` | **ATtiny** |

<p align="center">
  <img src="https://github.com/user-attachments/assets/10eb5485-d6c6-4511-9697-05e234574836" width="640" alt="Arduino, programming interface and sound brick"><br>
  <sub><em>Arduino, programming interface and sound brick</em></sub>
</p>

### Upload the sounds

1. With the brick disconnected, select your Uno or Nano and its serial port in the Arduino IDE. Upload [data_upload_arduino.ino](software/sound_upload_arduino/data_upload_arduino/data_upload_arduino.ino). Keep `w25qxx.c` and `w25qxx.h` beside the sketch.
2. Unplug USB, set the jumpers to **FLASH**, connect the brick through the interface and reconnect USB.
3. Close the Serial Monitor. In [sound_upload_python.py](software/sound_upload_python.py), change `PORT` from `'COM7'` to your Arduino’s port. Leave the baud rate at `115200`.
4. Open a terminal in the repository root and run the commands below. The script looks for `./sounds` in the current working directory.

```sh
cd software
python -m pip install pyserial
python sound_upload_python.py
```

With the supplied files, expect **18 files** followed by flash usage statistics. Check the entire log for errors. The uploader prints `Upload done!` without reading the data back, so use the [first test](#first-test) to confirm playback.

<details>
<summary>Show the Arduino sketch, Python settings and upload log</summary>

<p align="center">
  <img src="https://github.com/user-attachments/assets/385d024e-be89-4d0b-899f-459c36bac887" width="100%" alt="Uploading the flash writer to the Arduino"><br>
  <sub><em>Uploading the flash writer to the Arduino</em></sub>
</p>

<p align="center">
  <img src="https://github.com/user-attachments/assets/c013159c-e0cd-4501-8338-ca3e1057f6e9" width="100%" alt="Selecting the serial port in Python"><br>
  <sub><em>Selecting the serial port in Python</em></sub>
</p>

<p align="center">
  <img src="https://github.com/user-attachments/assets/21db16ee-01e8-49d2-b953-b69d889bc1e1" width="100%" alt="Upload log and flash usage"><br>
  <sub><em>Upload log and flash usage</em></sub>
</p>

</details>

### Program the ATtiny84A

1. Disconnect the brick. With the Uno or Nano still selected, open **File → Examples → 11.ArduinoISP → ArduinoISP** and upload it to the Arduino.
2. Unplug USB and move all five jumpers to **ATtiny**. If your Arduino resets when programming starts, fit a 10 µF capacitor between **RESET (+)** and **GND (−)** on the Arduino after uploading ArduinoISP. Remove it before uploading another sketch to the Arduino.
3. Reconnect the brick through the interface, reconnect USB and open [PF_sound_brick.ino](software/PF_sound_brick/PF_sound_brick.ino). Keep the Arduino’s serial port selected and use the settings below.

| Arduino IDE setting | Value |
| --- | --- |
| Board | ATtiny24/44/84(a) (No bootloader) |
| Chip | ATtiny84(a) |
| Clock source | 8 MHz (internal) |
| Pin mapping | Clockwise |
| LTO | Enabled |
| tinyNeoPixel port | Port A |
| millis() / micros() | Disabled |
| Save EEPROM | EEPROM retained |
| B.O.D. level | Disabled |
| Programmer | Arduino as ISP |

4. On a new chip or after changing the clock settings, choose **Tools → Burn Bootloader**. With the **No bootloader** board selected, this sets the fuses, including the clock configuration.
5. Choose **Sketch → Upload Using Programmer** to write the firmware to the ATtiny84A.

<details>
<summary>Show ArduinoISP, the reset capacitor, board settings and firmware upload</summary>

<p align="center">
  <img src="https://github.com/user-attachments/assets/f2d5bd1c-0a1c-47b2-90d7-1ebc37d6423c" width="100%" alt="Uploading ArduinoISP"><br>
  <sub><em>Uploading ArduinoISP</em></sub>
</p>

<p align="center">
  <img src="https://github.com/user-attachments/assets/f2579354-93c2-4b2f-a1d4-f140f3184391" width="640" alt="Arduino reset capacitor and interface setup"><br>
  <sub><em>Arduino reset capacitor and interface setup</em></sub>
</p>

<p align="center">
  <img src="https://github.com/user-attachments/assets/f4733ef5-4c43-4076-a58b-b1c4848ded93" width="100%" alt="ATTinyCore settings and fuse programming"><br>
  <sub><em>ATTinyCore settings and fuse programming</em></sub>
</p>

<p align="center">
  <img src="https://github.com/user-attachments/assets/40446766-0c38-466b-86e6-7b3082f32ced" width="100%" alt="Uploading the sound brick firmware"><br>
  <sub><em>Uploading the sound brick firmware</em></sub>
</p>

</details>

## First test

1. Disconnect the programmer, connect the speaker to J1 and turn RV1 down. Plug the brick into the motor’s receiver port.
2. Switch on the PF battery box. Listen for the startup horn. Raise the volume gradually and stay within the speaker’s power rating. The amplifier’s 10 W rating depends on the supply and load. RV1 has no calibrated wattage scale.
3. Run through the seven speed settings in both directions. The chuffs should get faster as you increase the speed. Stop the train and listen for a single braking sound.

## Enclosure

I designed the two-piece enclosure for the [PUI Audio AS02204MR-2](https://puiaudio.com/product/speakers-and-receivers/as02204mr-2) ([DigiKey](https://www.digikey.cz/cs/products/detail/pui-audio-inc/AS02204MR-2/24385609)). Check the diameter, depth and mounting clearance if you use a different speaker.

[Download STL part 1](models/PF_sound_brick_1.stl) · [Download STL part 2](models/PF_sound_brick_2.stl)

<p align="center">
  <img src="https://github.com/user-attachments/assets/c998476b-6739-498c-91f8-8de7cc41bada" width="48%" alt="Enclosure part 1">
  <img src="https://github.com/user-attachments/assets/2b3577c8-c302-4426-9699-af54bc3dc566" width="48%" alt="Enclosure part 2"><br>
  <sub><em>Enclosure part 1 · Enclosure part 2</em></sub>
</p>

## Thermal testing

After 15 minutes of operation at 3 W output, I took these images with an Xinfrared T2 camera. The amplifier and linear regulator were the hottest components. Both stayed below 40 °C in this test.

<p align="center">
  <img src="https://github.com/user-attachments/assets/3cc9a5f1-7927-4b1a-b290-0713dff6cb5c" width="48%" alt="Back of the sound brick">
  <img src="https://github.com/user-attachments/assets/9c7cb646-0264-4170-94c4-86ab9a43de9d" width="48%" alt="Front of the sound brick"><br>
  <sub><em>Back of the sound brick · Front of the sound brick</em></sub>
</p>

## Troubleshooting

| Symptom | What to check |
| --- | --- |
| Python cannot find `sounds` | Run the script from the `software` directory. |
| Serial port busy or no response | Close the Serial Monitor, check `PORT` and confirm that the Arduino is running the flash writer. |
| Upload finishes but the brick is silent | Check the 3.3 V supply, cable orientation and all five jumper positions. Repeat the flash upload in **FLASH** mode. Test with PF power and check RV1 and J1. |
| Startup horn works but there are no chuffs | Check that the motor and brick share a receiver port. Inspect C1 and C2 at J2 and the signal path through D1 to PA2. |
| Sounds play much too slowly | Check the 8 MHz internal clock setting, burn the fuses again and upload the firmware. |
| The brick resets when the motor starts | Check the battery voltage under load and try a battery box with more current capacity. |

If you’d like a fully assembled brick, have a question or spot an error in this guide, feel free to email me.

[Back to contents](#contents)
