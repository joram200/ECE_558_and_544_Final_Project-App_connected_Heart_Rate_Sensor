# Development Log

> Curated engineering record, not a transcript. If a category doesn't apply, write "None encountered". Don't invent entries.

**Project:** 
**Author:** 
**Last updated:** 

## Table of Contents

1. [Overview](#1-overview)
2. [Architecture and Work Division](#2-architecture-and-work-division)
3. [Design Decisions](#3-design-decisions)
4. [Test Strategy and Results](#4-test-strategy-and-results)
5. [Problems and Resolutions](#5-problems-and-resolutions)
6. [AI Corrections and Refinements](#6-ai-corrections-and-refinements)
7. [Milestones](#7-milestones)
8. [Session Summaries](#8-session-summaries)
9. [Next Steps](#9-next-steps)
10. [Appendix](#10-appendix)

---

## 1. Overview

- **Goal:** 
- **Tech stack:** 
  - tentative mqtt broker: broker.hivemq.com 
  - tetative topic :  psu/ece/544-558/FPJ/excercise-biometrics/
  ### Esp32 (Nhat)
    - Dev platform : platform IO/VS code
    - Esp32-32 (Diligent Pmod) and Esp32-s3 microcrontrollers 
    - Stretch : Drive i2c oled display
    - Stretch : Heart Rate Sensor Module MAX30102 into i2c + display + esp32-c3 wearable band 
    - very far stretch (incorporate build from existing projects) : Ollama + Piper local llm (chat ai) and tts (text to speech ai) on a html-server, connected to Mqtt loop via esp32-html
    - Portland side build 
  ### Android device (Jose)
    - Dev platform : Android Studio 
    - Excercise app
    - control application to talk to esp via Json-mqtt.   
  ### Nexys4 A7 fpga (Matt)
    - Dev platform : vivado/vitis 
    - Microblaze softcore output data from custom driver to Pmod esp32-32
    - custom driver 
    - California side build   
  ### Peripheral
    - heartbeat sensor
    - Diligent Pmod ADC (for robustness)

- **How AI was used:** 

## 2. Architecture and Work Division

**Architecture:** <!-- components, data flow, diagram -->

| Component | Owner (Me / AI / Shared) | Notes |
|---|---|---|
| | | |

## 3. Design Decisions

### 3.1 <!-- Title -->
- **Context:** 
- **Options considered:** 
- **Decision and rationale:** 
- **Tradeoffs:** 

## 4. Test Strategy and Results

- **Strategy:** <!-- levels, tools, what's not tested -->

| Date | Suite / area | Pass | Fail | Notes |
|---|---|---|---|---|
| | | | | |

## 5. Problems and Resolutions

| # | Symptom | Investigation | Root cause | Resolution |
|---|---|---|---|---|
| 1 | sck did not fire from fpga| cheked wire ok| Typo in top file | fix the typo  `esp_clk` -> `esp_sck` |
|
## 6. AI Corrections and Refinements

| # | Asked | AI produced | What was wrong | How caught / fixed |
|---|---|---|---|---|
| 1 | | | | |

## 7. Milestones

### week 9: Build the individual part (thanksgiving reserved) 
  - no stretch until core success
### week 10: Join applications and debug asap (sun-tues reserved for final)
### week final: Debug, write up and presentation

| # | Milestone | Target date | Completed | Notes |
|---|---|---|---|---|
| 1 | Initial Setup & proposal | 22-NOV-26 | | setup git repo/googledrive/proposal, also make a case for nexys since it would be in a backpack|
|2| MQTT setup on ESP | 29-NOV-26|| this involves the wifi drivers, mqtt drivers; (stretch): i2c driver for display successful connection with android and FPGA|
|3|FPGA application|29-NOV-26||Hook the hearbeatsensor to the dac and to fpga , write a driver, expose this to the esp32 via i2c or spi IP|
|4|Android Development| 29-NOV-26||Have android application communicate over MQTT and subscribe/ control heartbeat monitor|
|5| Join projects, Testing/Debug |06-DEC-26|| allocate several days to debug, so make sure individual parts are done at the end of week 10|
|6| final debug, writeup, presentation prep|  09-DEC-26 ||Be ready for submission|
 
## 8. Session Summaries

<details>
<summary>End-of-session prompt for AI</summary>

```
Summarize this session for my development log. Be factual; don't invent
anything. Headings: Goal, What was done, Decisions and tradeoffs,
Troubleshooting, AI corrections, Tests and results, Milestones met,
Next steps. Write "None" for any that don't apply.
```

</details>

### Session 24-NOV-2026:
- MQTT was extracted from PJ2 and a standalone mqtt module created
- ds_adc.c/h was created with ai assist as a template for the adc control
- ds_ssd1306.c/h was updated to support a waveform output
  - some issues with alignment corrected after debug, simple incrementing value was used as test input. 
  - function accepts a number and a max and outputs a value on the left most pixel, old values are first shifted right
  - added vertical line support so that pixel show a continuous line instead of one isolated dot per reading. 
  - the shift updates the display per funciton call
  - Task support was added
  - Tested with ds_adc.c to show a adc waveform output on i2c display (simple voltage divider with pot was created on breadboard.)
  - noted pulse-like patern observed on oled monitor when probe placed on skin
### Session 27-NOV-2026:
- diligent ad1 chip was added to breadboard to read the analog signal instead of using esp32
- ESP api documentation was read for spi implementation, this would be done again for microblaze where the reading is actually handled in the project. this run is a proof of concept, and preparation for ESP-to-FPGA via SPI pmod.
- ai was used to learn more about freeRTOS queue implementation, this copies the data on peak so we do not risk the hazard of unsynchronized sharing when using a shared global buffer. The technique is to hold the queue handler in one place and present a function to read, this is like reading variables from Kotlin objects. 
- spi + queue task implementation done in ds_spi.h
  - atomic: single independent value shared between tasks `_Atomic uint8_t name`
  - length-1 queue or mutex: struct fields that must update together
  - longer queue: every value matters and must arrive in order
- the AD1 was connected to ESP32 s3 on SPI, a task tied together spi readout to wave value for another task to update oled display. this confirmed working SPI and AD1 on breadboard. 
- verified a flash and workable flash sequence via usb-uart to j2 on the Digilent esp32, needs 3.3v power and ground on j1 as well (hello world base test that updates each second on uart)
- Next step is to instantiate SPI-AXI IP on boolean board and establish communication. Constraints would be slightly different for Nexys. loop confirmation: make a mqtt 16 bit value display on the FPGA SSEG display.
### Session 28-NOV-2026:
- IP BLOCK of embsys in boolean board reconfig to support spi master on fpga (used PJ1 version to minimize area)
  - reconfig constraint to include Pmod A for ESP32
  - synthesis successful
  - needs vitis program to push values to axi_spi at `0x44A1_0000` note, this is axi_lite (maybe issue?)
- in ESP dev, wifi, mqtt, mqtt_parse, ssd1306, spi_m (spi for AD1) moved to their respective library
  - confirmed working mqtt to esp32 s3 to oled module (can change the display bar via mqtt)
  - our line will be fpga -spi-> esp32 -mqtt-> android so heartrate update will be reversed in direction.  
  - made ds_config.h to hold all gpio  and task repeat rates for all files in libraries to prevent conflict and ease handling multi library files.
  - needs spi_p (peripheral) module to accept spi data, pend in gpio line, and 

### Session 29-NOV-2026:
- created spi peripheral (slave) module to library with queues for rx and tx 
  - originally used a funarg to inject functions (like lamda) into spi task but this is changed to a generic tasknotify.
  - bundled all shared globals into `SPIpdev`
  - many wires connecting between different libraries can be hard to keep track of
- added a on notifyPublish task to mqtt library, task handle and funcition is pushed in before mqtt_init (mqtt_app_start)
- ai used to make a test for microblaze software, this push values to axi_spi at `0x44A1_0000`, this outputs to a pmod that the periphetionary bike test of HII showed smooth bmp increases and decrease when in workout vs rest mode respectively. 
- Next step is ral esp32 listen in on and pubhlish to mqtt.
  - issue with sck pin, ai generated ai_gpio_spi_test.c to count gpio edges and verify pin issues. 
- Full loop confirmed to work with spi test application on mb `ai_mb_spi_test.c`: fpga -spi-> esp32-s3 -topic/cmd-> mqtt broker -topic/cmd-> esp32-s3 -i2c-> oled
  - config SPI length 8 , mode 2, **NOTE: temporary fpga sends 16 bits but esp accept first 8 bits and drops the rest this is intentional for testing as we are waiting to see what fpga side actually builds and match that later on esp**
  
### Session 2-DEC-2026:
- Attempted to flash esp32-pmod success, on runtime triggered brownout detector. Claude explains this was a power supply issue, tried to add a capacitor across vcc and ground, did not work
  - connected strait to fpga powered by host computer motherboard, enough power was supplied. and run was ok, mqtt connect was good. 
  - battery power was likely too volatile or low to supply enough current for wifi calibration
- Isolated wireless loop work as expected:
  - fpga -spi-> ESP32-PMOD -mqtt-pub-> hiveMQ Broker -mqtt-sub-> ESP32-s3 -i2c-> oled display
  - test heartrate increment was observed on heart rate display while no wires between fpga and oled display
  - pausing debug on fpga correctly stops the mqtt sending and no more increment observed on oled
- Next step (optional)is to port this to esp32-c3 (smaller board) and connect max30102 heartbeat sensor
  - pull up resistor removed and i2c still works fine, (esp internal pullup used, slower i2c communication is ok)
- next step (required) is to test Matt's program do full loop of sensor -> ad1 -> fpga then the rest of the loop
- created bash script to flash current working firmware.bin to esp32 with esptool for easy team flashing w/o having to setup platform io or full esptool

### session 3-DEC-2026:
- wifi driver was rewritten with claude to allow for reconnection and tries multiple wifi. todo: go to a park away from home wifi and test mobile wifi
- platformio.ini was modified and ds_config.h was modified to support multiple boards building
- hardware soldering and porting to ESP32-c3 supermini is successful
  - claude suggested to lower wifi gain on c3 board since too much power draw may trigger issues.
- isolated wifi test success: fpga->pmod-esp32 (home wifi) communicates to eps32-c3->oled (mobile hotspot)


### session 4-DEC-2026:
- boolean port builds, same top file with slight changes for missing buttons, following debug is done with help of claude: 
  - AD1 sends 0xffff not 0x0fff indicating incorrect function
  - my debug: instructed claude to generate bit and topfile to test pmod pins on pmodB
    - pmod pins are pulled high and tied to led, manually pulleld low with jumper to ground
    - this indicated the website original documentation constraint had incorrect ordering for constraint values
- Figured out how to flash FPGA boolean board, encountered some issues, resolved with to constraints: 
``` 
set_property BITSTREAM.CONFIG.SPI_BUSWIDTH 1 [current_design]
set_property BITSTREAM.CONFIG.CONFIGRATE 33 [current_design]
```
- FPGA and ESP32 can now all be portable. next step is to maximize conection robustness per Prof. Roy
- Notes: sparkfun green led HR sensor can get better/smoother readings when moving. 
  - a ESP32 was configured to listen to mqtt and output on led, this is useful for testing any mqtt full loop uploads.
  - 
### session 5-DEC-2026:
- Connections on the Esp32-c3 were hotglued with a gluegun for more robust product at demo
- Debug android and esp32 commands: full loop confirmed from battery powered fpga to broker to android
- Implemented ESP32 to only publish on <topic>/session {"run": true}
- Tested with a jog around the park, noted many spikes in bmp spi readout
  - `getAVGBPM()` gets a rolling average of 8 spi given valid bpm values
    - minor bug of casting presidence resulted in wrong output
    - a 170 bmp value spike when true bpm is 130 will only show up as 135 bpm with smoothed transition
  - retested on stationary bike, with smooth BPM transition observed in graph
  - stationary bike test of HII showed smooth bmp increases and decrease when in workout vs rest mode respectively. 
- Next step is to implement case to keep pmods peripherals protected, and wires connected.
- 3d printed case created good fit found after 2nd itteration. to prevent sensor pull out, tape is wraped around the wire as a stoper so force is pushed against the case not pulled against the pluged wires. 
- Case was hotglued onto main fpga case for extra security.
- Tested to work from sensor to android and all functions preserved. 

### session 7-DEC-2026:
- @todo: local broker, testing demo videos, presentation slides.
- https://developer.espressif.com/blog/2025/05/esp-idf-mosquitto-port/ guide was used to build an esp32 mosquitto broker from esp32 developer template.
- downloaded espidf from github, made template, deleted newlib in cmakelist, used menuconfig to setup build
- ai used to change to acesspoint mode for ESP32 mqtt broker meaning the esp32 will act as its own host when device connect `example_broker.c` of espidf mosquittoport template modified. 
  - The standard official espidf softAP wifi `wifi_init_softap()` was used to replace station (STA) mode wifi
- SSID:`ESP32_MQTT_Broker` PASS:`esp32_password` brokerhost :`192.168.4.1`
- Local mqtt verified. devices connects to mqtt but cannot send message, uart report s3 broker system socket count exceeded. though connected message after
- mqtt explorer and phone app works fine so issue is with changes to mqtt on esp32, issue was a change to `mqttonEvent_handler` guard.
- confirmed working local broker on esp32 also act as wifi connection point, though esp32 softAP wifi+broker can get warm. 
- added support for optional local broker mode, tries to connect to local broker first then go on remote hivemq if wifi has internet. This way both local and wireless brokers are supported without having to go back to change `network_config.json`
- updated library globals objects with ds_<library>_t holds all shared global named after library like `wifi.isRemote` or `i2c.mutex` . This allows for consistency and easier handling of multiple libraries. 
### session 8-DEC-2026:
- Testing and video demo was performed, this involved video editing and lenthy excercise session
- Presentation preparation. 


## 9. Next Steps

- [ ] 

## 10. Appendix

### 10.1 Reference Links
- 

### 10.2 Glossary

| Term | Definition |
|---|---|
| | |

### 10.3 Environment and Setup Notes
<!-- versions, config, how to run -->
