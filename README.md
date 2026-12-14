# Lockey: a smart parking lock, from HTTP to MQTT to mobile network

Lockey is a parking barrier that keeps a space free until the driver who booked it arrives. I worked on it in 2021 and 2022 as an intern at PT Astra Graphia Information Technology (AGIT), through the BINUS University Enrichment Program.

This repo has three versions. Each one solves a problem of the one before:

1. **HTTP on an ESP32** worked, but used a lot of mobile data.
2. **MQTT on an ESP32** used far less data, but still needed WiFi and a router at every site. Changing the electronics also ended the factory warranty.
3. **Arduino Nano with a Teltonika FMB130** uses the mobile network directly, and keeps the warranty.

## How Lockey works

1. A driver books a space in the Cari Parkir app.
2. The server tells Lockey, and the motor lowers the barrier.
3. An ultrasonic sensor checks if a car is there. After the car leaves, the barrier goes up again.
4. If someone pushes the barrier out of position, Lockey sounds a buzzer, moves it back and sends an alert.

## The three versions

| Folder | Hardware | Connection | Code from |
|---|---|---|---|
| `lockey_http` | ESP32 | WiFi, HTTP | July 2021 |
| `lockey_mqtt` | ESP32 | WiFi, MQTT with HTTP as a backup | January 2022 |
| `lockey_nano_fmb130` | Arduino Nano and Teltonika FMB130 | Mobile network, TCP with SMS as a backup | January 2022 |

## Step 1: from HTTP to MQTT

| | `lockey_http` | `lockey_mqtt` |
|---|---|---|
| Gets a booking | Asks the server again about every 5 seconds | Waits, and the server sends the booking when there is one |
| Sends its status | HTTP request with a long access token each time | Short MQTT message |
| Connection lost | Restarts after several failed tries | Switches to HTTP until MQTT is back |

**HTTP version**

![Lockey with HTTP](docs/http.png)

**MQTT version, with HTTP as a backup**

![Lockey with MQTT](docs/mqtt.png)

### What I measured

These results are from my first internship report, July 2021. They were measured with an earlier MQTT version than the one in this repo.

| | HTTP | MQTT |
|---|---|---|
| One status message, calculated | 374 bytes | 112 bytes |
| Data in one day | About 333 MB | About 0.29 MB |

- **Message size:** one MQTT message is about 3 times smaller.
- **Daily data:** the MQTT version used about 1,167 times less. Much of this gap likely comes from the HTTP version asking for bookings all day, which MQTT does not need to do.
- **How I got the daily numbers:** I measured MQTT for one hour on a phone hotspot and multiplied by 24. The HTTP number is the operations team's figure of 10 GB a month, divided by 30. They were not measured in the same test, so the ratio is an estimate.
- **Reliability:** in a 24-hour test with a booking every 20 minutes, Lockey lost its connection a few times and reconnected by itself each time.
- **Features:** all 11 test scenarios worked the same as before, including bookings, vandalism alerts and reconnecting.

### Adding HTTP as a backup

In October 2021 my mentor and I tested the HTTP backup at four parking locations. It worked well at three. At the fourth, some devices sent the same data over both protocols until they were restarted.

### What the January 2022 version added

- Remote commands to close the barrier and to put Lockey to sleep
- A message before and after each opening or closing
- A check for a booking over HTTP after a restart
- 25 tries to connect before it restarts, instead of 5

## Step 2: from ESP32 to Arduino Nano and FMB130

Drivers often hit the barriers, and the ESP32 version had lost the factory warranty. Our research team looked for a way to connect Lockey without taking out its original parts.

The FMB130 is a GPS tracker normally used in vehicles. Here it talks to the server, so the Arduino Nano only has to handle the sensors and close the barrier. The relay presses the button on Lockey's original remote control.

![Lockey with Arduino Nano and FMB130](docs/nano-fmb130.png)

### How the Nano code works

1. It reads the limit switch. If the barrier is already up, it waits.
2. If the barrier is down, it measures the distance above it. Less than 100 cm means a car is there.
3. If there is no car, it waits 10 seconds and closes the barrier through the relay.
4. A signal from the FMB130 on pin D2 interrupts this, so the barrier stays down while a driver arrives.

This sketch only closes the barrier. The command to open it comes through the FMB130.

| Nano pin | Use |
|---|---|
| D2 | Signal from the FMB130 |
| D3 | Limit switch |
| D4 | Close relay |
| D5 | Output: barrier is up |
| D6 | Output: car detected (LOW means a car) |
| D11, D12 | Ultrasonic sensor, trigger and echo |

### What I compared

These results are from my second internship report, early 2022.

| | ESP32 | Nano and FMB130 |
|---|---|---|
| Availability over 22 hours | 60% to 89% | 96% to 100% |
| Assembly time, estimated | 70 minutes | 41 minutes |
| Needs a WiFi router | Yes | No |
| Keeps the factory warranty | No | Yes |
| Change the buzzer, delay and location remotely | Yes | No |

- **Availability** is the share of the regular status messages that reached the server.
- **The trade-off:** the Nano version has fewer remote settings. Opening and closing, the most important ones, still work.

## Parts

**ESP32 versions**

- ESP32
- JSN-SR04T ultrasonic sensor
- DC motor with an H-bridge driver
- Limit switches, to read the barrier position
- DS1307 clock module, buzzer and a 10,000 mAh power bank

**Nano version**

- Arduino Nano
- Teltonika FMB130 with a SIM card
- JSN-SR04T ultrasonic sensor
- Relay, connected to Lockey's original remote control
- Limit switch and a power bank

## Build it

**ESP32 versions**

1. Install the libraries: **ArduinoJson** and **RTClib**, plus **AsyncMqttClient** (0.9.0) and **AsyncTCP** (1.1.4, by dvarrel) for the MQTT version. Older AsyncMqttClient copies do not compile with the current ESP32 boards package.
2. In the sketch folder, copy `secrets.example.h` to `secrets.h` and fill in your own values. Git ignores `secrets.h`.
3. You need your own server. The company's server addresses, access tokens and locations have been removed.

The login on the firmware update page runs in the browser, so it does not really protect the device. Use it only on a private network.

**Nano version**

Open `lockey_nano_fmb130` in the Arduino IDE, choose **Arduino Nano** and upload. It needs no extra libraries. The FMB130 is set up separately with the Teltonika Configurator, and its settings are not in this repo.

## About the commit history

The commits from 2021 are from my original repository, with their original dates. I replaced the passwords, access tokens, server addresses, device IDs and locations in them. The original January 2022 code was added later, when I organized the project.

## Rights

Lockey was an AGIT product that has been discontinued, and the HTTP version existed before my task. AGIT allowed me to show this code as part of my portfolio. It has no open-source license, so please do not reuse it.
