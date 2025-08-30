# AQI Monitoring System

An Arduino-based air quality monitoring system that measures temperature, humidity, TVOC, and eCO2 levels, calculates an Indoor Air Quality Index (IAQI), and uploads the data to a cloud API.

## Features

- 🌡️ Temperature and humidity sensing using DHT22
- 🌬️ TVOC and eCO2 monitoring with SGP30 sensor
- 📊 Calculates Indoor Air Quality Index (IAQI)
- 🌐 WiFi connectivity for data transmission
- ⏰ Automatic NTP time synchronization
- 📡 Data upload to cloud API

## Hardware Requirements

- ESP32 or compatible board
- DHT22 temperature and humidity sensor
- SGP30 TVOC and eCO2 sensor
- Jumper wires
- Micro-USB cable for power

## Pin Configuration

- DHT22: Connected to GPIO 4
- SGP30: Connected via I2C (SDA/SCL)

## Installation

1. Clone this repository
2. Open `sketch_aug30a.ino` in Arduino IDE
3. Install required libraries:
   - DHT sensor library
   - Adafruit SGP30
   - NTPClient
   - ArduinoJson
   - HTTPClient (included with ESP32 board package)
4. Update WiFi credentials in the sketch
5. Upload the sketch to your board

## Data Collection

The system collects the following metrics every minute:
- Temperature (°C)
- Humidity (%)
- TVOC (ppb)
- eCO2 (ppm)
- Calculated IAQI

## API Integration

Data is sent to `https://api.aqi.co.in/insert` as a JSON payload with the following structure:

```json
{
  "device_id": "WTFxZo",
  "latitude": 12.97247,
  "longitude": 77.74626,
  "timestamp": 1234567890,
  "temp_c": 25.5,
  "humidity": 45.2,
  "tvoc_ppb": 123,
  "eco2_ppm": 456,
  "aqi": 78,
  "is_public": true
}
```

A HTTP 200 Response from the server looks as follows:
```json
{
   "status":200,
   "data":
   {
       "cid":"QmTxNtjoRDkx5oA721yNXKEHQtmnzRDC6oUnfv816iCti1",
       "txHash":"0xf99ebf6f6f65b0d4c7c9d8051e410d3b41859a04cb96cfcc8b9b016dea75de23"
   }
}
```

## IAQI Calculation

The Indoor Air Quality Index is calculated based on:
- Temperature deviation from 22°C
- Humidity levels
- TVOC concentration
- eCO2 levels

## License

Dual licensed under MIT and Apache-2.0

## Support

For support, please open an issue in the repository.
