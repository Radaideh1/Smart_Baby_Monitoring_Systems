## 📖 Overview

**Smart Baby Monitor** is a low-cost, privacy-friendly IoT system that watches over a baby during daytime naps, so parents can carry on with their day without leaving the baby unattended.

### 🧩 The Problem
Daytime naps usually fall during the busiest and noisiest hours at home. To sleep well, the baby is put down in a quiet bedroom away from the family, which means the baby is **alone**. When the nap ends and the baby wakes up crying, nobody may hear it in time.

### 💡 The Solution
The system is built from two ESP nodes that talk to each other over Wi-Fi:

- **Sensor Node** (in the baby's room) measures temperature and humidity, listens for sound, and sends the readings to the Monitor Node.
- **Monitor Node** (near the mother, e.g. in the living room or kitchen) receives the readings, analyzes them, shows the baby's status and the room climate on an LCD, and alerts the mother as soon as the baby starts crying.

If the crying goes on and nobody responds (for example, the mother has stepped out of the house), the alert is escalated beyond the home devices to a second contact, such as the father at work.

### 🔒 Why Sound Only?
The system uses a sound sensor instead of a camera. This keeps the cost low and protects the family's privacy, since no images or video are ever recorded or sent.


## 🧰 Hardware Components

### 🧠 Microcontrollers

The system is built on **ESP** microcontrollers from Espressif. They have built-in Wi-Fi, are cheap and easy to find, and can be programmed with the Arduino framework, which makes them a good fit for small IoT projects like this one.

The ESP family has several boards that could do the job, such as the **ESP32**, **ESP8266**, ESP32-S3 and ESP32-C3. This project uses the two boards I had on hand:

| Photo | Role | Board | Why it fits this role |
|:-----:|------|-------|------------------------|
| <img src="docs/images/esp32.png" width="90"> | **Main Controller**<br>(Monitor Node — near the parents) | ESP32 DevKit V1 | Runs the TCP server, analyzes the data and drives the LCD, keypad and alerts; its many GPIO pins handle all these peripherals |
| <img src="docs/images/esp8266.png" width="90"> | **Secondary Controller**<br>(Sensor Node — baby's room) | ESP8266 NodeMCU | Collects the sensor readings and executes AC commands; few components, so its smaller pin count is enough |

> 💡 Any other Wi-Fi ESP board can replace these with small changes to the pin mapping.

### 🔌 Sensors, Actuators & I/O

| Photo | Component | Model | Type | Function |
|:-----:|-----------|-------|------|----------|
| <img src="docs/images/ky-038.png" width="80"> | Sound Sensor | KY-038 | Sensor | Detects sounds around the baby (crying) |
| <img src="docs/images/ky-015.png" width="80"> | Temperature & Humidity Sensor | KY-015 (DHT11) | Sensor | Measures room temperature and humidity |
| <img src="docs/images/ky-006.png" width="80"> | Passive Buzzer | KY-006 | Actuator | Plays alert sounds |
| <img src="docs/images/ky-009.png" width="80"> | RGB LED | KY-009 | Actuator | Shows visual alerts and AC status (🟢 on / 🔴 off) |
| <img src="docs/images/ky-005.png" width="80"> | IR Emitter | KY-005 | Actuator |Sends infrared control commands to the AC |
| <img src="docs/images/button.png" width="80"> | Push Buttons | — (×2 or more) | Input | Run commands and silence alerts |
| <img src="docs/images/keypad.png" width="80"> | Keypad | 4×4 Membrane | Input | Adjusts the AC settings (temperature, mode, etc.) |
| <img src="docs/images/lcd.png" width="80"> | LCD with I2C module | 16×2 | Output | Shows temperature, humidity and the baby's status |

**Other:** breadboard, jumper wires, and USB cables / 5V power supply for both boards.

## 1️⃣ Sensing Layer

The system is split into two nodes, each with its own role.

### 🟩 Sensor Node — ESP8266 (Baby's Room)

| | |
|---|---|
| **Board** | ESP8266 NodeMCU |
| **Datasheet** | [ESP8266EX Datasheet](https://www.espressif.com/sites/default/files/documentation/0a-esp8266ex_datasheet_en.pdf) |
| **Location** | In the baby's room, close to the bed and the AC |

**Responsibilities**
- Collects the sound level, temperature and humidity in the room
- Sends the readings to the Monitor Node
- Receives AC commands from the Monitor Node and sends them to the AC through the IR emitter

**Components**

| Component | Model | Role on this node |
|-----------|-------|-------------------|
| Sound Sensor | KY-038 | Picks up the sound around the baby |
| Temperature & Humidity Sensor | KY-015 (DHT11) | Measures the room climate |
| IR Emitter | KY-005 | Sends control commands to the AC |

### 🟦 Monitor Node — ESP32 (Near the Parents)

| | |
|---|---|
| **Board** | ESP32 DevKit V1 |
| **Datasheet** | [ESP32 Datasheet](https://www.espressif.com/sites/default/files/documentation/esp32_datasheet_en.pdf) |
| **Location** | Where the mother spends her time, e.g. the living room or kitchen |

**Responsibilities**
- Receives the readings from the Sensor Node
- Analyzes the sound data to decide whether the baby is crying
- Shows the temperature, humidity and the baby's status on the LCD
- Alerts the mother with sound and light when the baby cries
- Lets the parents adjust the AC and sends the commands to the Sensor Node

**Components**

| Component | Model | Role on this node |
|-----------|-------|-------------------|
| LCD with I2C | 16×2 | Displays `TEMP`, `HUMI` and the baby's status |
| Passive Buzzer | KY-006 | Plays an alert sound when the baby cries |
| RGB LED | KY-009 | Shows the AC status (🟢 on / 🔴 off) |
| Keypad | 4×4 Membrane | Adjusts the AC settings |
| Push Buttons | ×2 or more | Turns monitoring on/off and silences alerts |



## 2️⃣ Network Layer

### 📡 Connectivity

| Item | Details |
|------|---------|
| **Medium** | Wi-Fi 802.11 b/g/n (2.4 GHz) |
| **Topology** | Both nodes join the home Wi-Fi router (Station mode) |
| **Transport** | TCP sockets |
| **Server** | ESP32 — Monitor Node |
| **Client** | ESP8266 — Sensor Node |

```
┌───────────────────┐         Home Wi-Fi Router         ┌───────────────────┐
│  ESP8266          │  ◄──────────── TCP ────────────►  │  ESP32            │
│  Sensor Node      │      sensor data  ──────────►     │  Monitor Node     │
│  (TCP Client)     │      ◄──────────  AC commands     │  (TCP Server)     │
└───────────────────┘                                   └───────────────────┘
```

### 📦 Custom Bit-Packed Protocol

Instead of sending readings as text or JSON, the data is packed into a single binary value, with a fixed group of bits reserved for each field. This keeps every message very small and fast to send and parse.

**Sensor data packet (ESP32 → ESP8266)**

| Bits | Field | Range / Values |
|------|-------|----------------|
| <!-- 0–? --> | Temperature | <!-- --> |
| <!-- --> | Humidity | <!-- --> |
| <!-- --> | Sound level / Crying flag | <!-- --> |
| <!-- --> | <!-- AC status? --> | <!-- --> |

**AC command packet (ESP8266 → ESP32)**

| Bits | Field | Range / Values |
|------|-------|----------------|
| <!-- --> | Power | 0 = off, 1 = on |
| <!-- --> | Temperature | <!-- --> |
| <!-- --> | Mode | <!-- --> |

### 🔮 Planned
- Email alerts (e.g. via an SMTP service such as Gmail) for escalating notifications when the crying continues with no response.
