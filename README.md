# Smart Solar Power Management System

ESP32-based low-cost solar energy management for controlled sharing of surplus power.

## About

This project helps manage a solar system where extra power is shared with others in a controlled way. A web app is used to set the usage rate, pricing, and limits so the system is easy to understand and manage.

This project is built for a simple real-world case:

- A solar system produces **2 kW**
- The local user needs only **1 kW**
- The remaining **1 kW** can be shared with others in a smart and controlled way
- A web app is used to define the **usage rate**, **price**, and **limits**

The result is a small local energy-sharing system that is easier to monitor, manage, and explain.

## What This Project Does

The system reads electrical measurements from sensors, shows live data on a display, and hosts a web interface for configuration and monitoring.

It supports two user roles:

- **Prosumer**: the solar owner who produces power and can configure pricing
- **Consumer**: the user who receives shared energy under the configured rules

## Why It Matters

In many solar setups, the total generation is greater than the local demand. Instead of wasting the extra power, this project lets the surplus be shared in a structured way.

This is useful when you want to:

- share unused solar energy with others
- set a custom rate for shared energy
- limit usage from a web app
- track power and cost in real time
- build a low-cost local microgrid style demo

## Visual Overview

### Prototype Setup

![Prototype setup photo 1](Images/IMG_0988.JPG)

![Prototype setup photo 2](Images/IMG_1005.JPG)

![Prototype setup photo 3](Images/IMG_2599.JPG)

![Prototype setup photo 4](Images/IMG_2600.JPG)

### Circuit and PCB

![PCB layout](Schematics/Circuit_PCB.png)

[Circuit diagram PDF](Schematics/Circuit_diagram.pdf)

## System Flow

```mermaid
flowchart LR
    A[Solar generation 2 kW] --> B[ESP32 + INA219 sensors]
    B --> C[Measure voltage, current, power, energy]
    C --> D[Web app dashboard]
    D --> E[Set price, rate, and limits]
    E --> F[Share surplus power]
    F --> G[Consumer side usage]
    F --> H[Prosumer side monitoring]
```

## Main Features

- Real-time voltage, current, power, and energy monitoring
- ESP32-based control and Wi-Fi connectivity
- Web app for role selection and configuration
- Prosumer login for protected settings
- Adjustable price per kWh
- User usage tracking and cost calculation
- TFT display support
- EEPROM-based storage for settings
- Low-cost and modular hardware design

## How It Works

1. The ESP32 reads data from INA219 current and voltage sensors.
2. The system separates monitoring for the prosumer and consumer sides.
3. The built-in web app shows live values and billing controls.
4. The prosumer can set the selling price and manage shared energy rules.
5. The consumer receives power according to the configured sharing policy.
6. Total units and cost are tracked continuously.

## Example Use Case

If the solar source produces 2 kW and the local load needs only 1 kW, the extra 1 kW can be allocated to another user.

In the web app, the owner can:

- define the rate for the shared energy
- limit how much energy is allowed
- monitor live consumption and billing
- update settings without changing the hardware

## Hardware Used

The prototype uses low-cost embedded and sensing hardware:

- ESP32 microcontroller
- INA219 voltage and current sensors
- TFT display
- Wi-Fi support through the ESP32
- EEPROM for persistent settings
- transistor or relay-based output control

## Software Used

- Arduino IDE
- ESP32 firmware in C++
- Web server running on the ESP32
- WiFiManager for network setup
- EEPROM for saved configuration values
- HTML/CSS/JavaScript for the dashboard pages

## Repository Structure

```text
Codes/
  smart_solar/
    smart_solar.ino
Images/
Schematics/
README.md
```

## Project Goal

The goal is to make solar energy sharing understandable and practical for low-cost environments.

This project demonstrates how one solar source can be managed so that:

- the owner keeps the power they need
- the surplus can be shared with others
- the rate can be defined from the web app
- usage can be controlled and tracked

## Future Improvements

- add better mobile UI for the web dashboard
- add energy history charts
- add cloud logging and remote access
- improve authentication and user management
- automate surplus allocation based on live demand
- add billing export or reports

## Notes

This repository is best understood as a prototype and demo platform for smart solar power sharing.

It is suitable for GitHub documentation, project submission, and demonstration purposes.
