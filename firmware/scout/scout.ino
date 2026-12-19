/*
 * DEMETER - Scout Robot
 * Inspects orchard grid cells: captures fruit image via ESP32-CAM UART,
 * reads soil moisture, and posts structured telemetry to /scout_data.
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <ESP32Servo.h>

#if __has_include("../common/secrets.h")
#include "../common/secrets.h"
#else
#include "../common/secrets.example.h"
#endif

#include "../common/motor_control.hpp"

// Ultrasonic sensors (GPIO 4 used for TRIG_RIGHT to avoid GPIO 14 collision with ARM_SHOULDER)
#define TRIG_FRONT 32
#define ECHO_FRONT 33
#define TRIG_LEFT  26
#define ECHO_LEFT  27
#define TRIG_RIGHT 4
#define ECHO_RIGHT 12

// Soil moisture sensor (analog input-only pin)
#define SOIL_PIN 34

// Arm servos
#define ARM_BASE     13
#define ARM_SHOULDER 14
#define ARM_ELBOW    15
#define ARM_WRIST    16

// Communication with ESP32-CAM over UART2
#define CAM_SERIAL Serial2
#define CAM_BAUD   921600

const unsigned long FORWARD_TIME_60CM = 1200;
const unsigned long TURN_TIME_90DEG   = 800;
const unsigned long PAUSE_AT_PLANT    = 1500;
const int ROWS = 3;
const int COLS = 3;

Servo armBase, armShoulder, armElbow, armWrist;

void setupPins() {
    demeter::initMotors(150);
    pinMode(TRIG_FRONT, OUTPUT);
    pinMode(ECHO_FRONT, INPUT);
    pinMode(TRIG_LEFT, OUTPUT);
    pinMode(ECHO_LEFT, INPUT);
    pinMode(TRIG_RIGHT, OUTPUT);
    pinMode(ECHO_RIGHT, INPUT);
    pinMode(SOIL_PIN, INPUT);

    armBase.attach(ARM_BASE);
    armShoulder.attach(ARM_SHOULDER);
    armElbow.attach(ARM_ELBOW);
    armWrist.attach(ARM_WRIST);
}

int readSoilMoisture() {
    return analogRead(SOIL_PIN);
}

void positionArmForCapture() {
    armShoulder.write(115);
    armElbow.write(75);
    armWrist.write(90);
}

void resetArm() {
    armShoulder.write(90);
    armElbow.write(90);
    armWrist.write(90);
}

bool captureImageFlag() {
    CAM_SERIAL.write('C');  // trigger ESP32-CAM capture
    unsigned long start = millis();
    while (millis() - start < 1500) {
        if (CAM_SERIAL.available()) {
            char status = CAM_SERIAL.read();
            return status == 'R';  // 'R' = rotten/infected detected
        }
    }
    return false;
}

void sendScoutData(int x, int y, int moisture, bool infected) {
    if (WiFi.status() != WL_CONNECTED) return;
    HTTPClient http;
    http.begin(String(SERVER_BASE_URL) + "/scout_data");
    http.addHeader("Content-Type", "application/json");

    StaticJsonDocument<256> doc;
    doc["x"] = x;
    doc["y"] = y;
    doc["soil_moisture"] = moisture;
    doc["infected"] = infected;

    String payload;
    serializeJson(doc, payload);
    int code = http.POST(payload);
    Serial.printf("POST /scout_data (%d,%d) -> HTTP %d\n", x, y, code);
    http.end();
}

void setup() {
    Serial.begin(115200);
    CAM_SERIAL.begin(CAM_BAUD);
    setupPins();

    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    while (WiFi.status() != WL_CONNECTED) delay(500);
    Serial.println("Scout WiFi connected. Starting grid inspection...");

    for (int row = 0; row < ROWS; row++) {
        bool goRight = (row % 2 == 0);
        for (int col = 0; col < COLS; col++) {
            int gridX = goRight ? col : (COLS - 1 - col);
            positionArmForCapture();
            delay(400);
            bool infected = captureImageFlag();
            int moisture = readSoilMoisture();
            sendScoutData(gridX, row, moisture, infected);
            resetArm();
            delay(PAUSE_AT_PLANT);

            if (col < COLS - 1) {
                if (goRight) {
                    demeter::turnRight(TURN_TIME_90DEG);
                    demeter::moveForward(FORWARD_TIME_60CM);
                    demeter::turnLeft(TURN_TIME_90DEG);
                } else {
                    demeter::turnLeft(TURN_TIME_90DEG);
                    demeter::moveForward(FORWARD_TIME_60CM);
                    demeter::turnRight(TURN_TIME_90DEG);
                }
            }
        }
        if (row < ROWS - 1) {
            demeter::moveForward(FORWARD_TIME_60CM);
        }
    }
    Serial.println("Scout grid sweep complete.");
}

void loop() {
    delay(1000);
}
