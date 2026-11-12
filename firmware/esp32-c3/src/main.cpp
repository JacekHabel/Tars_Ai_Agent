
#include <Arduino.h>
#include <WiFi.h>                 // wifi
#include <WebServer.h>            // http server
#include "secrets.h"              // local wifi data

#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>
#include <U8g2lib.h> //oled support

#define SDA_PIN 8
#define SCL_PIN 9

#define BME280_ADDR_1 0x76
#define BME280_ADDR_2 0x77

// SSD1306 128x64 OLED using hardware I2C
U8G2_SSD1306_128X64_NONAME_F_HW_I2C
    u8g2(U8G2_R0, U8X8_PIN_NONE);

Adafruit_BME280 bme;
WebServer server(80);             // http server on port 80

bool sensorInitialized = false;

void showSensorData(float temperature, float humidity, float pressure) {
    char buffer[32];              // temporary oled text buffer

    u8g2.clearBuffer();        

    u8g2.setFont(u8g2_font_6x12_tf);
    u8g2.drawStr(0, 12, "BME280 Weather"); 

    u8g2.setFont(u8g2_font_helvB12_tf);
    snprintf(buffer, sizeof(buffer), "%.1f C", temperature);
    u8g2.drawStr(0, 30, buffer);

    u8g2.setFont(u8g2_font_6x12_tf);
    snprintf(buffer, sizeof(buffer), "Humidity: %.1f %%", humidity);
    u8g2.drawStr(0, 44, buffer);

    snprintf(buffer, sizeof(buffer), "Pressure: %.1f hPa", pressure);
    u8g2.drawStr(0, 59, buffer);

    u8g2.sendBuffer();             // send data to oled
}

void handleSensorApi() {
    // read current sensor values
    float temperature = bme.readTemperature();
    float humidity = bme.readHumidity();
    float pressure = bme.readPressure() / 100.0F;

    // check if readings are valid
    if (isnan(temperature) || isnan(humidity) || isnan(pressure)) {
        server.send(
            500,
            "application/json",
            "{\"error\":\"Sensor read failed\"}"
        );
        return;
    }
    String json = "{";
    json += "\"temperature_c\":" + String(temperature, 2) + ",";
    json += "\"humidity_percent\":" + String(humidity, 2) + ",";
    json += "\"pressure_hpa\":" + String(pressure, 2) + ",";
    json += "\"uptime_ms\":" + String(millis());
    json += "}";

    // send json to the client
    server.send(200, "application/json", json);
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    // Initialize I2C
    Wire.begin(SDA_PIN, SCL_PIN);

    // Initialize OLED
    u8g2.begin();
    u8g2.setFont(u8g2_font_6x12_tf);

    u8g2.clearBuffer();
    u8g2.drawStr(0, 15, "BME280 Weather");
    u8g2.drawStr(0, 32, "Initializing...");
    u8g2.sendBuffer();

     sensorInitialized = bme.begin(BME280_ADDR_1, &Wire);

    // try the second address if needed
    if (!sensorInitialized) {
        sensorInitialized = bme.begin(BME280_ADDR_2, &Wire);
    }
     if (!sensorInitialized) {
        Serial.println("ERROR: BME280 not detected!");

        u8g2.clearBuffer();
        u8g2.drawStr(0, 15, "BME280 ERROR!");
        u8g2.drawStr(0, 32, "Check wiring");
        u8g2.sendBuffer();

        while (true) {
            delay(1000);
        }
    }

    // configure sensor measurements
    bme.setSampling(
        Adafruit_BME280::MODE_NORMAL,
        Adafruit_BME280::SAMPLING_X2,
        Adafruit_BME280::SAMPLING_X16,
        Adafruit_BME280::SAMPLING_X1,
        Adafruit_BME280::FILTER_X16,
        Adafruit_BME280::STANDBY_MS_500
    );

    // start wifi connection
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    Serial.print("Connecting to Wi-Fi");

    // wait until wifi is connected
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }

     Serial.println();
    Serial.print("ESP32 IP address: ");
    Serial.println(WiFi.localIP());

    // register the json endpoint
    server.on("/api/sensor", HTTP_GET, handleSensorApi);

    // start the http server
    server.begin();
    Serial.println("HTTP server started");
}


void loop() {
    // handle incoming http requests
    server.handleClient();

    // read current sensor values
    float temperature = bme.readTemperature();
    float humidity = bme.readHumidity();
    float pressure = bme.readPressure() / 100.0F;

        // show wifi status and ip
    Serial.print("Wi-Fi status: ");
    Serial.println(WiFi.status());

    Serial.print("ESP32 IP address: ");
    Serial.println(WiFi.localIP());

    // print values to serial monitor
    Serial.print("Temperature: ");
    Serial.print(temperature, 2);
    Serial.println(" C");

    Serial.print("Humidity: ");
    Serial.print(humidity, 2);
    Serial.println(" % RH");

    Serial.print("Pressure: ");
    Serial.print(pressure, 2);
    Serial.println(" hPa");

    // update oled
    showSensorData(temperature, humidity, pressure);

    delay(2000);                   // wait two seconds
}