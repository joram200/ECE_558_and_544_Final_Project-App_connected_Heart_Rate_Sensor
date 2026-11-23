---
title: "ECE 558 Project #1 Proposal"
subtitle: "Cardio Training Application"
author:
  - Jose Ramirez (joram2@pdx.edu)
  - Matthew Hardenburgh (mhardenb@pdx.edu)
  - Nhat Nguyen (gnhat@pdx.edu)
date: "Fall 2026"
---

# Description

Our project is a cardio training apparatus that assists a user to better tune their sessions to stimulate growth in their heart strength, circulatory system, aerobic, and anaerobic energy systems. It comes in two parts: The biometric monitor and Cardio Training Android App. The biometric monitor uses the MicroBlaze Wishbone System along with PMOD ESP32 and SparkFun pulse sensor connected to an ADC that runs an heart rate monitoring FreeRTOS application that notifies when the measured heart is not on target. The Cardio Training Android App controls and records Low Intensity Steady-state (LISS) and High Intensity Interval Training (HIIT) sessions initiated and tuned by the user. The monitor will be contained in a backpack with an opening for the heart sensor. We will use Vivado to add the peripheral controllers in embsys.bd as well as Vitis and Android Studio for the development of the heart monitoring and Cardio Training Apps respectively.

# Design Approach

## Workload Allocation

Matthew Hardenburgh \- The hardware development on the MBWB platform and peripheral software drivers

Nhat Nguyen \- MQTT connection with PMOD ESP32 and Monitor development on task(s) involved with communicating the App. Manage ESP32 bridge controllers.

Jose Ramirez \- Monitor development on tasks(s) for the main application and Cardio Training App development

## Success Criteria

Our main marker of success will be the ability for a user to use the [monitor and phone app]{.underline} for a training session. You can wear the monitor by equipping the backpack and be able to acquire real-time performance monitoring of your training session which it displays as a summary after the session has been stopped or completed. The metrics measured will be heart rate, el. The full apparatus then will be able to guide you to tune the appropriate parameters for your session.

## Fallback Plans

If ran out of time, we'll switch to an alternative features to replace our unfinished ones:

**Examples**

- Heart Rate: Read from the board accelerometer to give more accurate speed reading (implemented through integration)  
- MQTT Connection: Monitor data stored in file then read by app to add to the archive.

# Demo Deliverables

## Committed Goals \- Combined Apparatus

- The user sets up the session type, exercise, and duration through Cardio Training App  
  - The app can be run entirely standalone or connected to the biometric monitor which is determined by a switch on the setup screen UI  
  - For LISS, user can edit the total duration of session, type of exercise, pace (when standalone), and weight (depending on exercise)  
  - For HIIT, user can edit the duration of each interval and type of exercise  
- The Cardio App publishes the MQTT topic named “Session” that determines when the subscribed monitor starts and stops operation of the main application as well as the session type and exercise.  
- Monitor reads Heart Rate of user through a pulse sensor ported through PMOD Analog-to-Digital channel  
- The Nexys FreeRTOS App reads from the ADC through a peripheral controller, calculates the heart rate in BPM, compares it to the target with a certain tolerance, then determines if the user is keeping pace.  
- The Monitor publishes the MQTT topic named “Biometrics” which will carry the current heart rate and state of the user's pace (Too fast, too slow, on pace) with the subscribed Cardio App using the former to determine the pace of the user during a session.  
  - extra suffices will be used to identify the two different prototypes topics  
  - The monitor uses the ESP32 attached to the board to connect to the MQTT broker as well as to manage subscribing to and publishing topics.  
- During a LISS session, The App will also implement a Barometer to determine any distance taken uphill or downhill.  
- When a session is stopped, the Cardio App will have a summary screen that will have plots for heart rate over time, speed over time, and distance for that session with visual markers to add when the user deviates from the set goals alongside the total duration and user-set duration.  
  - Speed/Heat rate: Too fast, on pace, too slow  
  - Distance: Uphill, Level, Downhill (This plot maybe 3D)  
- The summary screen will also contain suggestions for what the user can change for their next session.&nbsp;  
  - For example, if a user's heart rate is too slow for a LISS Racking session on a level path, the app will suggest to increase the weight they’re carrying, increase session duration, or take more uphill routes.

## Stretch Goals \- Monitoring independent of App&nbsp;

Nhat  (esp32):&nbsp;&nbsp;&nbsp;&nbsp;

- Drive i2c ssd1306 LED display to a Monitor exclusive UI  
- Heart Rate Sensor Module MAX30102 into i2c \+ display \+ esp32-c3 wearable band

Jose & Matt (Nexys A7)

- SD card to store monitoring data locally  
- Use center push buttons to start and stop monitoring as well as to store data to SD card or to discard it.&nbsp;

# BOM

- Nexys4 Board&nbsp;  
- Diligent PMOD ESP32-32  
- Diligent PMOD AD1  
- SparkFun Pulse sensor analog  
- Optional support esp32-s3, esp32-c3  
- Optional Oled, SSD1306  
- 2 resistor 1k, pull up if using i2c lines&nbsp;

## Software Stack:

- FPGA: Vivado/vitis, system verilog, c  
- Android App: Android Studio- Jetpack Compose, kotlin  
- ESP32 : VSCode, Platform IO, c&nbsp;

# Milestones&nbsp;

&nbsp;

| \# | Milestone | Target date | Notes |
| :---- | :---- | :---- | :---- |
| 1 | Initial Setup & proposal | 22-NOV-26 | setup git repo/googledrive/proposal, also make a case for nexys since it would be in a backpack |
| 2 | MQTT setup on ESP | 29-NOV-26 | this involves the wifi drivers, mqtt drivers; (stretch): i2c driver for display successful connection with android and FPGA |
| 3 | FPGA application | 29-NOV-26 | Hook the SparkFun Pulse sensor to the ADC and to fpga , write a driver, expose this to the esp32 via i2c or spi IP |
| 4 | Android Development | 29-NOV-26 | Have android application communicate over MQTT and subscribe/ control heartbeat monitor |
| 5 | Join projects, Testing/Debug | 06-DEC-26 | allocate several days to debug, so make sure individual parts are done at the end of week 10 |
| 6 | final debug, writeup, presentation prep | 09-DEC-26 | Be ready for submission |

&nbsp;

# Diagrams

![Diagram of full system](gemini_high_level_diagram.jpg)
