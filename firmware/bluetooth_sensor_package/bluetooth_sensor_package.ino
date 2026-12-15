#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <BMP180I2C.h>
#include <DHT11.h>
#include <TinyGPSPlus.h>
#include <BluetoothSerial.h>

// Pins and Definitions
#define SDA_PIN 21
#define SCL_PIN 22

// Define your accelerometer pins for ESP32
#define X_AXIS_PIN 36
#define Y_AXIS_PIN 39
#define Z_AXIS_PIN 34

// OLED display width and height, in pixels
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// Define I2C address for the OLED
#define OLED_ADDRESS 0x3C

// Create instances for the sensors and display
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
BMP180I2C bmp180(0x77);
DHT11 dht11(4);
TinyGPSPlus gps;
BluetoothSerial SerialBT;

const char *gpsStream =
  "$GPRMC,045103.000,A,3014.1984,N,09749.2872,W,0.67,161.46,030913,,,A*7C\r\n"
  "$GPGGA,045104.000,3014.1985,N,09749.2873,W,1,09,1.2,211.6,M,-22.5,M,,0000*62\r\n"
  "$GPRMC,045200.000,A,3014.3820,N,09748.9514,W,36.88,65.02,030913,,,A*77\r\n"
  "$GPGGA,045201.000,3014.3864,N,09748.9411,W,1,10,1.2,200.8,M,-22.5,M,,0000*6C\r\n"
  "$GPRMC,045251.000,A,3014.4275,N,09749.0626,W,0.51,217.94,030913,,,A*7D\r\n"
  "$GPGGA,045252.000,3014.4273,N,09749.0628,W,1,09,1.3,206.9,M,-22.5,M,,0000*6F\r\n";

// Setup
void setup() {
    Serial.begin(115200);
    SerialBT.begin("ESP32_Sensor"); // Bluetooth device name
    Wire.begin(SDA_PIN, SCL_PIN);

    // Initialize the OLED display
    if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
        Serial.println(F("SSD1306 allocation failed"));
        for (;;);
    }
    display.display();
    delay(2000); // Pause for 2 seconds

    // Clear the buffer
    display.clearDisplay();

    // Initialize BMP180
    if (!bmp180.begin()) {
        Serial.println("BMP180 Initialization Failed");
        while (1);
    }
    bmp180.resetToDefaults();
    bmp180.setSamplingMode(BMP180MI::MODE_UHR);

    // Initialize accelerometer pins
    pinMode(X_AXIS_PIN, INPUT);
    pinMode(Y_AXIS_PIN, INPUT);
    pinMode(Z_AXIS_PIN, INPUT);

    while (*gpsStream)
        if (gps.encode(*gpsStream++))
            displayGpsInfo();

    Serial.println();
    Serial.println(F("Done."));
}

void loop() {
    displaySensorData();

    // Check if there's any Bluetooth data available
    if (SerialBT.available()) {
        String incoming = SerialBT.readString();
        Serial.print("Received via Bluetooth: ");
        Serial.println(incoming);
        // You can process incoming Bluetooth data here
    }

    delay(2000); // Adjust the delay as needed
}

void displaySensorData() {
    display.clearDisplay();
    
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);

    // Display title
    display.setCursor(0, 0);
    display.print("Sensor Data");

    // Read and display DHT11 data
    int temperature = dht11.readTemperature();
    int humidity = dht11.readHumidity();
    display.setCursor(0, 10);
    display.print("Temp: ");
    display.print(temperature);
    display.print(" C");
    display.setCursor(64, 10);
    display.print("Hum: ");
    display.print(humidity);
    display.print(" %");

    // Read and display BMP180 data
    int pressure = 0;
    if (bmp180.measurePressure()) {
        while (!bmp180.hasValue()) {
            delay(10);
        }
        pressure = bmp180.getPressure();
        display.setCursor(0, 20);
        display.print("Press: ");
        display.print(pressure);
        display.print(" Pa");
    } else {
        display.setCursor(0, 20);
        display.print("Press: Error");
    }

    // Read and display accelerometer data
    int16_t x = analogRead(X_AXIS_PIN);
    int16_t y = analogRead(Y_AXIS_PIN);
    int16_t z = analogRead(Z_AXIS_PIN);
    display.setCursor(0, 30);
    display.print("Acc X:");
    display.print(x);
    display.print(" Y:");
    display.print(y);
    display.print(" Z:");
    display.print(z);

    // Read and display GPS data
    display.setCursor(0, 45);
    display.print("Loc: ");
    if (gps.location.isValid()) {
        display.print(gps.location.lat(), 6);
        display.print(",");
        display.print(gps.location.lng(), 6);
    } else {
        display.print("Invalid");
    }

    display.display();

    // Send data over Bluetooth
    SerialBT.print("Temp: ");
    SerialBT.print(temperature);
    SerialBT.println(" C");
    SerialBT.print("Hum: ");
    SerialBT.print(humidity);
    SerialBT.println(" %");
    SerialBT.print("Press: ");
    SerialBT.print(pressure);
    SerialBT.println(" Pa");
    SerialBT.print("Acc X:");
    SerialBT.print(x);
    SerialBT.print(" Y:");
    SerialBT.print(y);
    SerialBT.print(" Z:");
    SerialBT.println(z);
    if (gps.location.isValid()) {
        SerialBT.print("Loc: ");
        SerialBT.print(gps.location.lat(), 6);
        SerialBT.print(",");
        SerialBT.print(gps.location.lng(), 6);
        SerialBT.println();
    } else {
        SerialBT.println("Loc: Invalid");
    }
}

void readDHT11() {
    int temperature = 0;
    int humidity = 0;
    int result = dht11.readTemperatureHumidity(temperature, humidity);

    if (result == 0) {
        Serial.print("Temperature: ");
        Serial.print(temperature);
        Serial.print(" °C\tHumidity: ");
        Serial.print(humidity);
        Serial.println(" %");
    } else {
        Serial.println(DHT11::getErrorString(result));
    }
}

void readBMP180() {
    if (!bmp180.measurePressure()) {
        Serial.println("Could not start pressure measurement.");
        return;
    }

    while (!bmp180.hasValue()) {
        delay(100);
    }

    Serial.print("Pressure: ");
    Serial.print(bmp180.getPressure());
    Serial.println(" Pa");
}

void readAccelerometer() {
    int16_t x, y, z;
    x = analogRead(X_AXIS_PIN);
    y = analogRead(Y_AXIS_PIN);
    z = analogRead(Z_AXIS_PIN);
    Serial.print("X: ");
    Serial.print(x);
    Serial.print("\tY: ");
    Serial.print(y);
    Serial.print("\tZ: ");
    Serial.println(z);

    float ax, ay, az;
    ax = (float)x / 4096.0; // Adjust as per your sensor's scale factor
    ay = (float)y / 4096.0;
    az = (float)z / 4096.0;
    Serial.print("Acc X: ");
    Serial.print(ax);
    Serial.print(" g\tAcc Y: ");
    Serial.print(ay);
    Serial.print(" g\tAcc Z: ");
    Serial.print(az);
    Serial.println(" g");
}

void readGpsLocation() {
    Serial.print(F("Location: ")); 
    if (gps.location.isValid()) {
        Serial.print(gps.location.lat(), 6);
        Serial.print(F(","));
        Serial.print(gps.location.lng(), 6);
    }
}

void displayGpsInfo() {
    Serial.print(F("Location: ")); 
    if (gps.location.isValid()) {
        Serial.print(gps.location.lat(), 6);
        Serial.print(F(","));
        Serial.print(gps.location.lng(), 6);
    }
}
