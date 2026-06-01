---

### 2. File `README.md` untuk KitSat Servant (Sisi Penerima)

```markdown
# 📡 KitSat: Servant Node (Ground Station & Receiver)

This repository contains the firmware for the **Servant Node**, the ground-based receiver for the KitSat (Kite Satellite) telemetry system. It catches real-time data packets from the airborne GOD node and displays the telemetry on an OLED screen.

## 🚀 Features

* **Zero-Delay Packet Parsing:** The radio listener runs continuously in the main loop without timers, ensuring no telemetry packets are dropped.
* **OLED Dashboard:** Displays live metrics (Altitude, GPS, BME280 data, and Uptime) via an I2C OLED display.
* **Multi-Packet Decoding:** Uses `sizeof()` validation to intelligently differentiate between incoming main sensor data and system status data.
* **Remote File Manager (WIP):** Allows the user to send commands back to the kite to request SD Card file lists or format the storage remotely.

## 🛠️ Hardware Requirements

* **Microcontroller:** ESP32 (Any standard dev board)
* **Radio:** LoRa Ra-02 SX1278 (433MHz)
* **Display:** 0.96" I2C OLED Display
* **Input:** Push buttons for UI/Menu navigation (for Remote File Manager toggle)

## 📡 Signal Architecture

Unlike traditional string-based telemetry, the Servant node reconstructs raw memory blocks (structs) cast over radio frequency. This requires the `godMessages` struct to be identical in both repositories.

```cpp
// Example of the main parsing logic
int packetSize = LoRa.parsePacket();
if (packetSize == sizeof(godMessages)) {
    LoRa.readBytes((uint8_t*)&recievedMessages, sizeof(recievedMessages));
    lastPacketTime = millis();
    signalReceived = true;
}
