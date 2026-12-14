# Lockey: a smart parking lock, from HTTP to MQTT

Lockey is a parking barrier that keeps a space free until the driver who booked it arrives. I worked on it in 2021 as an intern at PT Astra Graphia Information Technology (AGIT), through the BINUS University Enrichment Program.

My task was to move Lockey from HTTP to MQTT, because the HTTP version used a lot of mobile data. This repo has both versions, so you can compare them.

## How Lockey works

1. A driver books a space in the Cari Parkir app.
2. The server tells Lockey, and the motor lowers the barrier.
3. An ultrasonic sensor checks if a car is there. After the car leaves, the barrier goes up again.
4. If someone pushes the barrier out of position, Lockey sounds a buzzer, moves it back and sends an alert.

## The two versions

| | `lockey_http` | `lockey_mqtt` |
|---|---|---|
| Gets a booking | Asks the server again about every 5 seconds | Waits, and the server sends the booking when there is one |
| Sends its status | HTTP request with a long access token each time | Short MQTT message |
| Connection lost | Restarts after several failed tries | Switches to HTTP until MQTT is back |

**HTTP version**

![Lockey with HTTP](docs/http.png)

**MQTT version, with HTTP as a backup**

![Lockey with MQTT](docs/mqtt.png)

## What I measured

These results are from my internship report, July 2021.

| | HTTP | MQTT |
|---|---|---|
| One status message, calculated | 374 bytes | 112 bytes |
| Data in one day | About 333 MB | About 0.29 MB |

- **Message size:** one MQTT message is about 3 times smaller.
- **Daily data:** the MQTT version used about 1,167 times less. Much of this gap likely comes from the HTTP version asking for bookings all day, which MQTT does not need to do.
- **How I got the daily numbers:** I measured MQTT for one hour on a phone hotspot and multiplied by 24. The HTTP number is the operations team's figure of 10 GB a month, divided by 30. They were not measured in the same test, so the ratio is an estimate.
- **Reliability:** in a 24-hour test with a booking every 20 minutes, Lockey lost its connection a few times and reconnected by itself each time.
- **Features:** all 11 test scenarios worked the same as before, including bookings, vandalism alerts and reconnecting.

## Adding HTTP as a backup

In October 2021 my mentor and I tested the HTTP backup at four parking locations. It worked well at three. At the fourth, some devices sent the same data over both protocols until they were restarted.

## Parts

- ESP32
- JSN-SR04T ultrasonic sensor
- DC motor with an H-bridge driver
- Limit switches, to read the barrier position
- DS1307 clock module, buzzer and a 10,000 mAh power bank

## Build it

1. Install the libraries: **ArduinoJson** and **RTClib**, plus **AsyncMqttClient** and **AsyncTCP** for the MQTT version.
2. In the sketch folder, copy `secrets.example.h` to `secrets.h` and fill in your own values. Git ignores `secrets.h`.
3. You need your own server. The company's server addresses, access tokens and locations have been removed.

The login on the firmware update page runs in the browser, so it does not really protect the device. Use it only on a private network.

## Rights

Lockey was an AGIT product, and the HTTP version existed before my task. This code is shown as part of my portfolio. It has no open-source license, so please do not reuse it.
