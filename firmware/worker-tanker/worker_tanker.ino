/*
 * DEMETER - Worker 2 (Water Tanker)
 * Polls /worker2_task for low-moisture grid cells, navigates via A*,
 * and activates the water pump relay.
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

#if __has_include("../common/secrets.h")
#include "../common/secrets.h"
#else
#include "../common/secrets.example.h"
#endif

#include "../common/astar.hpp"
#include "../common/motor_control.hpp"

#define WATER_PUMP_PIN 26
const unsigned long FORWARD_TIME_60CM = 1200;
const unsigned long TURN_TIME_90DEG   = 800;
const unsigned long POLL_INTERVAL_MS  = 5000;
const int GRID_WIDTH  = 3;
const int GRID_HEIGHT = 3;

int currentX   = 0;
int currentY   = 0;
int currentDir = 0;
unsigned long lastPollMs = 0;

void turnTo(int targetDir) {
    int diff = (targetDir - currentDir + 4) % 4;
    if (diff == 1) demeter::turnRight(TURN_TIME_90DEG);
    else if (diff == 2) { demeter::turnRight(TURN_TIME_90DEG); demeter::turnRight(TURN_TIME_90DEG); }
    else if (diff == 3) demeter::turnLeft(TURN_TIME_90DEG);
    currentDir = targetDir;
}

void moveToTarget(int tx, int ty) {
    auto path = demeter::findPathAStar(GRID_WIDTH, GRID_HEIGHT, {currentX, currentY}, {tx, ty});
    for (size_t i = 1; i < path.size(); i++) {
        int dx = path[i].x - currentX;
        int dy = path[i].y - currentY;
        int desiredDir = (dx == 1) ? 1 : (dx == -1) ? 3 : (dy == 1) ? 0 : 2;
        turnTo(desiredDir);
        demeter::moveForward(FORWARD_TIME_60CM);
        currentX = path[i].x;
        currentY = path[i].y;
        delay(200);
    }
}

void waterPlant(unsigned long durationMs = 2500) {
    digitalWrite(WATER_PUMP_PIN, HIGH);
    delay(durationMs);
    digitalWrite(WATER_PUMP_PIN, LOW);
}

void setup() {
    Serial.begin(115200);
    demeter::initMotors(160);
    pinMode(WATER_PUMP_PIN, OUTPUT);
    digitalWrite(WATER_PUMP_PIN, LOW);

    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    while (WiFi.status() != WL_CONNECTED) delay(500);
    Serial.println("Worker 2 (Tanker) ready.");
}

void loop() {
    if (millis() - lastPollMs < POLL_INTERVAL_MS) return;
    lastPollMs = millis();

    if (WiFi.status() != WL_CONNECTED) return;
    HTTPClient http;
    http.begin(String(SERVER_BASE_URL) + "/worker2_task");
    if (http.GET() == 200) {
        StaticJsonDocument<512> doc;
        if (!deserializeJson(doc, http.getString()) && doc["has_task"] == true) {
            moveToTarget(doc["x"] | currentX, doc["y"] | currentY);
            waterPlant();
        }
    }
    http.end();
}
