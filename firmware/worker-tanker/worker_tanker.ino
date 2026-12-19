/*
 * DEMETER - Worker 2 (Tanker)
 * Uses ESP32-S3 CAM for navigation (camera not used in this code, but for visual odometry optionally).
 * A* pathfinding.
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <WebServer.h>
#include <ESP32Servo.h>

// WiFi
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "";

// Server for task commands
const char* serverUrl = "http://YOUR_SERVER_IP:5000/worker2_task";

// Motor pins (same as others)
#define IN1 18
#define IN2 19
#define IN3 21
#define IN4 22
#define ENA 23
#define ENB 25

// Ultrasonic front
#define TRIG_FRONT 32
#define ECHO_FRONT 33

// Servo for spray pipe
#define SPRAY_SERVO_PIN 14
Servo sprayServo;

// Pump relay
#define PUMP_PIN 26

// Navigation calibration (same)
unsigned long FORWARD_TIME_60CM = 1200;
unsigned long TURN_TIME_90DEG = 800;

// Grid and A* (same as Worker 1)
const int GRID_WIDTH = 3;
const int GRID_HEIGHT = 3;
int currentX = 0, currentY = 0;
int currentDir = 0;
int targetX = -1, targetY = -1;

// Include A* functions (same as Worker 1) - omitted for brevity

void setup() {
  Serial.begin(115200);
  sprayServo.attach(SPRAY_SERVO_PIN);
  pinMode(PUMP_PIN, OUTPUT);
  // motor pins, etc.
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println("Worker 2 ready");
  
  // Get target from server
  // For demo: targetX=1, targetY=2
  targetX = 1; targetY = 2;
  
  moveToTarget(targetX, targetY);
  spray();
}

void loop() {}

void moveToTarget(int tx, int ty) {
  // A* pathfinding same as Worker 1
  // Use turnTo(), moveForwardOneTile()
}

void spray() {
  // Move servo to spray angle
  sprayServo.write(90); // center
  delay(500);
  digitalWrite(PUMP_PIN, HIGH);
  delay(3000);
  digitalWrite(PUMP_PIN, LOW);
  sprayServo.write(0); // retract
}

// motor functions (same as before)