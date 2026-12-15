#include "thingProperties.h"
#include <Wire.h>
#include <Adafruit_SSD1306.h>
#include <BMP180I2C.h>
#include <DHT11.h>
#include <TinyGPSPlus.h>
#include <SoftwareSerial.h>
#include <WiFi.h>

// ----Pins-----
// I2C
#define SDA_PIN 21
#define SCL_PIN 22

// OLED display width and height, in pixels
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// I2C address for the OLED
#define OLED_ADDRESS 0x3C

// ADXL pins
#define X_AXIS_PIN 36
#define Y_AXIS_PIN 39
#define Z_AXIS_PIN 34

// GPS
static const int RXPin = 16, TXPin = 17;

// -----Variables-----
static const uint32_t GPSBaud = 9600;

// ADXL335
float accelerometerX = 0.0, accelerometerY = 0.0, accelerometerZ = 0.0;

// GPS Update
unsigned long lastGPSUpdate = 0;
const long gpsUpdateInterval = 10000; // 10 seconds
float lastLat = 0.0, lastLon = 0.0, lat = 0.0, lon = 0.0;

// Connection Update
unsigned long lastConnectionCheck = 0;
const unsigned long connectionCheckInterval = 15000; // Check every 15 seconds (adjust as needed)

// Loop Update
unsigned long previousMillis = 0;
const long interval = 2000; // milliseconds

// -----Constructors-----
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
BMP180I2C bmp180(0x77);
DHT11 dht11(4);
SoftwareSerial ss(RXPin, TXPin);
TinyGPSPlus gps;

// Function declarations
void updateDisplay();
void checkCloudConnection();
void onGPSChange(float lat, float lon);
void onHumidityChange();
void onTempChange();
void onBarometricPressureChange();
void updateCloudProperties();
void updateSensors();
void readAccelerometer();
void onAccelerationChange();

void setup() {
  Serial.begin(115200);
  ss.begin(GPSBaud);
  Wire.begin(SDA_PIN, SCL_PIN);

  // Defined in thingProperties.h
  initProperties();

  // Connect to Arduino IoT Cloud
  ArduinoCloud.begin(ArduinoIoTPreferredConnection);

  // Initialize the OLED display
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
      while (1); // Loop forever if OLED allocation fails
  }
  display.display();
  display.clearDisplay();

  // Initialize BMP180
  if (!bmp180.begin()) {
      while (1); // Loop forever if BMP180 initialization fails
  }
  bmp180.resetToDefaults();
  bmp180.setSamplingMode(BMP180MI::MODE_UHR);

  pinMode(X_AXIS_PIN, INPUT);
  pinMode(Y_AXIS_PIN, INPUT);
  pinMode(Z_AXIS_PIN, INPUT);
  
  // Initial display update
  updateDisplay();

  // Initial connection check 
  checkCloudConnection();
}

void loop() {
  // Update to Arduino Cloud
  ArduinoCloud.update();

  // Timers
  unsigned long currentMillis = millis();

  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;
    updateSensors();
    updateDisplay();
    checkCloudConnection();
    readAccelerometer();
  }

  if (currentMillis - lastConnectionCheck >= connectionCheckInterval) {
    lastConnectionCheck = currentMillis;
    checkCloudConnection();
  }

  // Process GPS data
  while (ss.available() > 0) {
    char c = ss.read();
    Serial.write(c); // Debugging output to see raw GPS data
    if (gps.encode(c)) {
      if (gps.location.isUpdated()) {
        lat = gps.location.lat();
        lon = gps.location.lng();
        Serial.print("Lat: "); Serial.println(lat, 6);
        onGPSChange(lat, lon);
      } else {
        Serial.println("Location not updated");
      }

      if (gps.date.isUpdated()) {
        Serial.print("Date: ");
        Serial.print(gps.date.month());
        Serial.print("/");
        Serial.print(gps.date.day());
        Serial.print("/");
        Serial.println(gps.date.year());
      }

      if (gps.time.isUpdated()) {
        Serial.print("Time: ");
        Serial.print(gps.time.hour());
        Serial.print(":");
        Serial.print(gps.time.minute());
        Serial.print(":");
        Serial.println(gps.time.second());
      }
    }
  }
}

// ----- Functions -----

void updateDisplay() {
  display.clearDisplay();
  
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.setCursor(0, 0);
  if (WiFi.status() == WL_CONNECTED) {
    display.print(F("WiFi: Connected"));
  } else {
    display.print(F("WiFi: Not Connected"));
  }

  display.setCursor(0, 10);
  if (ArduinoCloud.connected()) {
    display.print(F("Cloud: Connected"));
  } else {
    display.print(F("Cloud: Not Connected"));
  }

  display.setCursor(0, 20);
  display.print(F("Lat: "));
  display.println(lat, 6);

  display.setCursor(0, 30);
  display.print(F("Lon: "));
  display.println(lon, 6);

  display.setCursor(0, 40);
  display.print(F("Date: "));
  display.print(gps.date.month());
  display.print("/");
  display.print(gps.date.day());
  display.print("/");
  display.println(gps.date.year());

  display.setCursor(0, 50);
  display.print(F("Time: "));
  display.print(gps.time.hour());
  display.print(":");
  display.print(gps.time.minute());
  display.print(":");
  display.println(gps.time.second());

  display.display();
}


void checkCloudConnection() {
  if (!ArduinoCloud.connected()) {
    Serial.println("Trying to connect to Arduino Cloud...");
    ArduinoCloud.begin(ArduinoIoTPreferredConnection);
  } else {
    Serial.println("Connected to Arduino Cloud");
  }
}

void updateSensors() {
  float currentTemp = dht11.readTemperature();
  if (temp != currentTemp) {
    temp = round(currentTemp * 10) / 10.0;
  }

  float currentHumidity = dht11.readHumidity();
  if (humidity != currentHumidity) {
    humidity = round(currentHumidity * 10) / 10.0;
  }

  float currentPressure = 0;
  if (bmp180.measurePressure()) {
    while (!bmp180.hasValue()) {
      // Wait until the value is ready
    }
    currentPressure = bmp180.getPressure() / 100.0;
  }
  if (barometric_pressure != currentPressure) {
    barometric_pressure = round(currentPressure * 100) / 100.0;
  }
}

void readAccelerometer() {
  int16_t x = analogRead(X_AXIS_PIN);
  int16_t y = analogRead(Y_AXIS_PIN);
  int16_t z = analogRead(Z_AXIS_PIN);

  float ax = (float)x / 4096.0; // Adjust as per your sensor's scale factor
  float ay = (float)y / 4096.0;
  float az = (float)z / 4096.0;

  Serial.print("Acc X: "); Serial.print(ax);
  Serial.print(" g\tAcc Y: "); Serial.print(ay);
  Serial.print(" g\tAcc Z: "); Serial.println(az);
  Serial.println(" g");

  if (ax != accelerometerX || ay != accelerometerY || az != accelerometerZ) {
    accelerometerX = ax;
    accelerometerY = ay;
    accelerometerZ = az;
    onAccelerationChange();
  }
}

void onGPSChange(float lat, float lon) {
  Location coordinates(lat, lon);
  gPS = coordinates;
  Serial.print("Pushed new location to Arduino Cloud: ");
  Serial.print("Lat: "); Serial.print(lat, 6);
  Serial.print(", Lon: "); Serial.println(lon, 6);
}

void onHumidityChange() {
  humidity = round(dht11.readHumidity() * 10) / 10.0;
}

void onTempChange() {
  temp = round(dht11.readTemperature() * 10) / 10.0;
}

void onBarometricPressureChange() {
  if (bmp180.measurePressure()) {
    while (!bmp180.hasValue()) {
      // Wait until the value is ready
    }
    barometric_pressure = round((bmp180.getPressure() / 100.0) * 100) / 100.0;
  }
}

void updateCloudProperties() {
  if (ArduinoCloud.connected()) {
    // These calls update the cloud properties
    onTempChange();
    onHumidityChange();
    onBarometricPressureChange();
    // Accelerometer values are already set in updateSensors function
  }
}

void onAccelerationChange() {
  // Assuming CloudAcceleration is updated using some function
  // acceleration.setValues(accelerometerX, accelerometerY, accelerometerZ);
  Serial.print("Acceleration Change -> X: "); Serial.print(accelerometerX);
  Serial.print(", Y: "); Serial.print(accelerometerY);
  Serial.print(", Z: "); Serial.println(accelerometerZ);
}
