/*
 * DEMETER - Worker 1 (Fertilizer & Cutter)
 * Uses value-safe A* pathfinding to navigate to infected plant coordinates,
 * then executes cutting and fertilizer spraying routines.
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

#include "../common/astar.hpp"
#include "../common/motor_control.hpp"

// Ultrasonic (front)
#define TRIG_FRONT 32
#define ECHO_FRONT 33

// Arm servos (5 DOF)
#define ARM_BASE     13
#define ARM_SHOULDER 14
#define ARM_ELBOW    15
#define ARM_WRIST    16
#define ARM_GRIP     17

// Fertilizer pump relay
#define PUMP_PIN 26

const unsigned long FORWARD_TIME_60CM = 1200;
const unsigned long TURN_TIME_90DEG   = 800;
const unsigned long POLL_INTERVAL_MS  = 5000;

const int GRID_WIDTH  = 3;
const int GRID_HEIGHT = 3;

int currentX   = 0;
int currentY   = 0;
int currentDir = 0;  // 0=up(+y), 1=right(+x), 2=down(-y), 3=left(-x)
unsigned long lastPollMs = 0;

Servo servoBase, servoShoulder, servoElbow, servoWrist, servoGrip;

void turnTo(int targetDir) {
    int diff = (targetDir - currentDir + 4) % 4;
    if (diff == 1) {
        demeter::turnRight(TURN_TIME_90DEG);
    } else if (diff == 2) {
        demeter::turnRight(TURN_TIME_90DEG);
        demeter::turnRight(TURN_TIME_90DEG);
    } else if (diff == 3) {
        demeter::turnLeft(TURN_TIME_90DEG);
    }
    currentDir = targetDir;
}

void moveToTarget(int tx, int ty) {
    std::vector<demeter::GridPoint> path =
        demeter::findPathAStar(GRID_WIDTH, GRID_HEIGHT, {currentX, currentY}, {tx, ty});
    for (size_t i = 1; i < path.size(); i++) {
        int dx = path[i].x - currentX;
        int dy = path[i].y - currentY;
        int desiredDir = currentDir;
        if (dx == 1) desiredDir = 1;
        else if (dx == -1) desiredDir = 3;
        else if (dy == 1) desiredDir = 0;
        else if (dy == -1) desiredDir = 2;

        turnTo(desiredDir);
        demeter::moveForward(FORWARD_TIME_60CM);
        currentX = path[i].x;
        currentY = path[i].y;
        delay(200);
    }
}

void performCutting() {
    servoShoulder.write(120);
    servoElbow.write(60);
    delay(400);
    servoGrip.write(160);  // close cutter
    delay(400);
    servoGrip.write(40);   // release
    servoShoulder.write(90);
    servoElbow.write(90);
}

void sprayFertilizer() {
    digitalWrite(PUMP_PIN, HIGH);
    delay(1500);
    digitalWrite(PUMP_PIN, LOW);
}

void setup() {
    Serial.begin(115200);
    demeter::initMotors(160);
    pinMode(TRIG_FRONT, OUTPUT);
    pinMode(ECHO_FRONT, INPUT);
    pinMode(PUMP_PIN, OUTPUT);
    digitalWrite(PUMP_PIN, LOW);

    servoBase.attach(ARM_BASE);
    servoShoulder.attach(ARM_SHOULDER);
    servoElbow.attach(ARM_ELBOW);
    servoWrist.attach(ARM_WRIST);
    servoGrip.attach(ARM_GRIP);

    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    while (WiFi.status() != WL_CONNECTED) delay(500);
    Serial.println("Worker 1 connected and ready.");
}

void loop() {
    if (millis() - lastPollMs < POLL_INTERVAL_MS) return;
    lastPollMs = millis();

    if (WiFi.status() != WL_CONNECTED) return;
    HTTPClient http;
    String url = String(SERVER_BASE_URL) + "/worker1_task";
    http.begin(url);
    int code = http.GET();
    if (code == 200) {
        StaticJsonDocument<512> doc;
        if (!deserializeJson(doc, http.getString()) && doc["has_task"] == true) {
            int tx = doc["x"] | currentX;
            int ty = doc["y"] | currentY;
            moveToTarget(tx, ty);
            if (doc["action"] == "cut_and_fertilize" || doc["action"] == "cut") {
                performCutting();
            }
            sprayFertilizer();
        }
    }
    http.end();
}
