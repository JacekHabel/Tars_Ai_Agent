#include <Arduino.h>
#include <WiFi.h>                 // wifi
#include <WebServer.h>            // http server
#include <ESPmDNS.h>              // mdns
#include "secrets.h"              // local wifi data

#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>
#include <U8g2lib.h>              // oled support

#define SDA_PIN 8
#define SCL_PIN 9

#define BME280_ADDR_1 0x76
#define BME280_ADDR_2 0x77

constexpr float TEMP_OFFSET_C = 0.0f;               // optional temp calibration offset
constexpr unsigned long DISPLAY_INTERVAL_MS = 2000; // oled and serial refresh interval
unsigned long lastDisplayUpdate = 0;

// ssd1306 128x64 oled using hardware i2c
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
    if (WiFi.status() == WL_CONNECTED) {
        u8g2.drawStr(104, 12, "WiFi");
    }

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
    float temperature = bme.readTemperature() + TEMP_OFFSET_C;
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

    // format json response
    char json[160];
    snprintf(
        json,
        sizeof(json),
        "{\"temperature_c\":%.2f,\"humidity_percent\":%.2f,\"pressure_hpa\":%.2f,\"uptime_ms\":%lu}",
        temperature,
        humidity,
        pressure,
        millis()
    );

    // send json to the client
    server.send(200, "application/json", json);
}

void handleNotFound() {
        server.send(404,
        "application/json",
        "{\"error\":\"Not found\"}"
    );
}

void setup() {
    Serial.begin(115200);
    Serial.setTxTimeoutMs(0);
    delay(1000);

    // initialize i2c
    Wire.begin(SDA_PIN, SCL_PIN);

    // initialize oled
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
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    Serial.print("Connecting to Wi-Fi");

    // wait until wifi is connected
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }

    // disable wifi sleep so http responds faster
    WiFi.setSleep(false);

    Serial.println();
    Serial.print("ESP32 IP address: ");
    Serial.println(WiFi.localIP());

    // start mdns (http://tars-sensor.local/api/sensor)
    if (MDNS.begin("tars-sensor")) {
        Serial.println("mDNS started: tars-sensor.local");
    }

    // register the json endpoint
    server.on("/api/sensor", HTTP_GET, handleSensorApi);
    server.onNotFound(handleNotFound);

    // start the http server
    server.begin();
    Serial.println("HTTP server started");
}

void loop() {
    // handle incoming http requests
    server.handleClient();

    // update oled and serial every 2 seconds without blocking
    unsigned long now = millis();
    if (now - lastDisplayUpdate >= DISPLAY_INTERVAL_MS) {
        lastDisplayUpdate = now;

        // read current sensor values
        float temperature = bme.readTemperature() + TEMP_OFFSET_C;
        float humidity = bme.readHumidity();
        float pressure = bme.readPressure() / 100.0F;

        if (Serial) {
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
        }

        // update oled
        showSensorData(temperature, humidity, pressure);
    }
}