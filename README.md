# ESP32 mobile sensor package

The final project for CDA 6316 (Embedded Systems) at Florida Atlantic University, summer 2024. This was graduate coursework at FAU.

![Breadboard prototype](docs/prototype_breadboard.jpg)

## Problem

Build a small, portable device that reports where it is and what its surroundings are like in real time. The motivating use is environmental monitoring for weather tracking and for emergency workers, where separate single-purpose sensors are hard to combine.

## Method

An ESP32 (NodeMCU-32S) reads four sensors, shows status on a small OLED screen and publishes readings to an Arduino IoT Cloud dashboard over Wi-Fi.

| Part | Role | Connection |
|---|---|---|
| ESP32-WROOM-32 | Controller and Wi-Fi | |
| GT-U7 GPS module | Position, date and time | Serial at 9600 baud, pins 16 and 17 |
| ADXL335 accelerometer | Motion on three axes | Analogue pins 36, 39 and 34 |
| DHT11 | Temperature and humidity | Pin 4 |
| BMP180 (GY-68) | Barometric pressure | I2C, address 0x77 |
| SSD1306 OLED, 128x64 | Local display | I2C, address 0x3C |

The firmware in `firmware/mobile_sensor_package/` runs one loop:

- Every 2 seconds it reads temperature, humidity and pressure, redraws the display and reads the accelerometer.
- Every 15 seconds it checks the cloud connection and reconnects if needed.
- GPS characters are parsed with TinyGPS++ as they arrive, and each new fix is pushed to the cloud.
- Five cloud properties are declared: temperature, humidity, pressure, location and acceleration.

`docs/final_report.pdf` is the submitted report. `docs/circuit_diagram.pdf` is the wiring, and `diagrams/` holds the editable block diagram and flowchart (draw.io).

## Results

The device worked as built. It was bound to Arduino IoT Cloud, connected over Wi-Fi and published live readings, which were viewed on a phone in two ways:

| Cloud dashboard on the phone | Device status screen | Android app |
|---|---|---|
| ![Cloud dashboard](docs/cloud_dashboard.png) | ![Device connected](docs/device_cloud_connected.jpg) | ![Android app](docs/android_app_screenshot.png) |

- **Cloud dashboard:** a frame from the submission video of the "Remote Sensor Package" dashboard in Arduino's IoT Remote app, showing live temperature, humidity and pressure.
- **Device status screen:** a frame from the submission video of the running device, with Wi-Fi and cloud both connected and a GPS fix.
- **Android app:** a simple app I built that connects to the device (named `ESP32_Sensor`) and shows temperature, humidity, pressure, acceleration and location.

The report states that the prototype met all of its requirements, and gives these figures. They are the report's own; no measurement logs survive to check them against.

- Wi-Fi connection in 4.5 seconds on average.
- Cloud updates every 10 seconds.
- Temperature within 0.5 °C, humidity within 2% RH and pressure within 1 hPa of reference instruments.
- 24 hours of running without a failure, at about 150 mA.

## How to run

1. Install the Arduino IDE and the `esp32` board package, and select the board NodeMCU-32S.
2. Install the libraries the sketch includes: ArduinoIoTCloud, Arduino_ConnectionHandler, Adafruit SSD1306 (with Adafruit GFX), BMP180MI (for `BMP180I2C.h`), DHT11, TinyGPSPlus and EspSoftwareSerial.
3. In Arduino IoT Cloud, create a device and a Thing with the five properties in `thingProperties.h`. Put the device ID in place of `YOUR_DEVICE_ID` in that file.
4. Copy `arduino_secrets.h.example` to `arduino_secrets.h`, fill in the Wi-Fi name, Wi-Fi password and device secret key, and add `#include "arduino_secrets.h"` as the first line of `thingProperties.h`. The Arduino Cloud web editor did this step itself, which is why the include is not in the submitted file.
5. Wire the parts as in `docs/circuit_diagram.pdf` and upload.
To run the Bluetooth build instead, upload `firmware/bluetooth_sensor_package/`. It needs no Arduino Cloud setup or secrets: it uses `BluetoothSerial` from the ESP32 core plus the same display and sensor libraries, and appears to a phone as `ESP32_Sensor`. Any Bluetooth serial terminal app shows the readings.

## Provenance and known issues

- The sketch is the one exported from the Arduino Cloud editor on the day the project was submitted (6 June 2024). The only change is in `thingProperties.h`, where the real device ID was replaced with `YOUR_DEVICE_ID`. No Wi-Fi or device credentials were in the export.
- **Two firmware builds.** `firmware/mobile_sensor_package/` is the submitted Wi-Fi and Arduino IoT Cloud build. `firmware/bluetooth_sensor_package/` is the earlier build that the Android app talked to: it shows all readings on the OLED and sends them as text lines over Bluetooth serial under the device name `ESP32_Sensor`, as the proposal, block diagram and flowchart describe. It was recovered unchanged from the Arduino Cloud account (sketch `CDA6316_Final_Project`, last modified 4 June 2024). The breadboard photo at the top shows this build. Its location does not come from the GPS module: `setup()` feeds TinyGPS++ the library's sample NMEA sentences, so the position it reports is the sample's. The app screenshot shows exactly that sample position, which confirms this is the build the app was reading. The Android app's source is not in this repository; no copy of it was found.
- **Images edited.** GPS coordinates were blanked out in the breadboard photo and the device status frame. The Android app screenshot is unedited; the position on it is the TinyGPS++ sample's, not a real one. The dashboard frame was cropped to leave out the map.
- **Accelerometer never reaches the cloud.** `onAccelerationChange()` only prints to serial; the `acceleration` property is never assigned, and the dashboard's acceleration panel shows no data. The values are raw ADC readings divided by 4096, not g.
- **Display shows less than the report says (cloud build).** The OLED shows Wi-Fi and cloud status, position, date and time. Temperature, humidity, pressure and acceleration go to the cloud or serial only.
- `updateCloudProperties()` is defined but never called, and the 2-second block calls `checkCloudConnection()` on top of the 15-second check.
- If the OLED or the BMP180 is missing at start-up, the sketch stops in an endless loop with no message.
- The report was written on the course's report template. A few of the template's own prompts and two broken table-of-contents entries are still in it.
- Neither sketch has been rebuilt or flashed for this repository.
- The mid-term sketch from the same course is not included because most of it is the instructor's starter code.

## Licence

MIT, see `LICENSE`. `thingProperties.h` was generated by Arduino IoT Cloud. The third-party libraries are not included and have their own licences.
