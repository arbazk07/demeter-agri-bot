
/*
 * DEMETER - Scout Robot
 * Inspects plants: captures image with arm-mounted camera, reads soil moisture.
 * Uses snake pattern navigation.
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// WiFi credentials
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "";

// Server URL
const char* serverUrl = "http://YOUR_SERVER_IP:5000/scout_data";

// Motor pins (L298N)
#define IN1 18
#define IN2 19
#define IN3 21
#define IN4 22
#define ENA 23
#define ENB 25

// Ultrasonic sensors
#define TRIG_FRONT 32
#define ECHO_FRONT 33
#define TRIG_LEFT 26
#define ECHO_LEFT 27
#define TRIG_RIGHT 14
#define ECHO_RIGHT 12

// Soil moisture sensor (analog)
#define SOIL_PIN 34

// Arm servos (example using PWM)
#define ARM_BASE 13
#define ARM_SHOULDER 14
#define ARM_ELBOW 15
#define ARM_WRIST 16

// Communication with ESP32-CAM over UART
#define CAM_SERIAL Serial2
#define CAM_BAUD 921600

// Navigation calibration
unsigned long FORWARD_TIME_60CM = 1200;
unsigned long TURN_TIME_90DEG = 800;
unsigned long PAUSE_AT_PLANT = 3000;

// Grid settings
const int ROWS = 3;
const int COLS = 3;

// Motor speed
int motorSpeed = 150;

// Forward declarations
void setupPins();
void moveForward(unsigned long duration);
void turnLeft();
void turnRight();
void stopMotors();
void setMotorSpeed(int spd);
float readUltrasonic(int trig, int echo);
int readSoilMoisture();
void captureImage();
void sendData(float moisture, String imageBase64);
void positionArmForCapture();
void resetArm();

void setup() {
  Serial.begin(115200);
  CAM_SERIAL.begin(CAM_BAUD);
  setupPins();
  setMotorSpeed(motorSpeed);
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println("WiFi connected");
  
  Serial.println("Scout starting grid inspection...");
  delay(2000);
  
  // Snake navigation
  for (int row = 0; row < ROWS; row++) {
    bool goRight = (row % 2 == 0);
    int steps = (row == 0) ? COLS : COLS; // simplified, adjust as needed
    for (int col = 0; col < steps; col++) {
      // At each plant
      positionArmForCapture();
      delay(500);
      captureImage();  // commands ESP32-CAM to take photo and send back
      int moisture = readSoilMoisture();
      sendData(moisture, ""); // image would be sent separately
      resetArm();
      delay(PAUSE_AT_PLANT);
      
      // Move to next tile (except last col)
      if (col < steps - 1) {
        if (goRight) {
          // face right
          // assuming facing up initially; implement turn logic
          turnRight();
          moveForward(FORWARD_TIME_60CM);
          turnLeft(); // back to up?
        } else {
          turnLeft();
          moveForward(FORWARD_TIME_60CM);
          turnRight();
        }
      }
    }
    // Move up to next row if not last
    if (row < ROWS - 1) {
      // at end of row, face up and move
      // ... orientation handling
    }
  }
  Serial.println("Inspection complete");
}

void loop() {
  // nothing
}

// ========== Motor Functions ==========
void setMotorSpeed(int spd) {
  analogWrite(ENA, spd);
  analogWrite(ENB, spd);
}
void moveForward(unsigned long duration) {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  delay(duration);
  stopMotors();
}
void turnLeft() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  delay(TURN_TIME_90DEG);
  stopMotors();
}
void turnRight() {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH);
  delay(TURN_TIME_90DEG);
  stopMotors();
}
void stopMotors() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
}

// ========== Sensors ==========
float readUltrasonic(int trig, int echo) {
  digitalWrite(trig, LOW); delayMicroseconds(2);
  digitalWrite(trig, HIGH); delayMicroseconds(10);
  digitalWrite(trig, LOW);
  long duration = pulseIn(echo, HIGH);
  return duration * 0.034 / 2;
}
int readSoilMoisture() {
  return analogRead(SOIL_PIN);
}

// ========== Arm Control ==========
void positionArmForCapture() {
  // Move arm to preset angle for plant viewing
  // Use servo library or ESP32 ledc
  // Example: write angle to servos
}
void resetArm() {
  // Return to stowed position
}

// ========== Image Capture via UART ==========
void captureImage() {
  CAM_SERIAL.println("CAPTURE");
  // Wait for image data (similar to previous code)
  // Receive JPEG and forward to server
}

// ========== Data Transmission ==========
void sendData(float moisture, String imageBase64) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(serverUrl);
    http.addHeader("Content-Type", "application/json");
    StaticJsonDocument<2000> doc;
    doc["moisture"] = moisture;
    // doc["image"] = imageBase64; // might be too large, send separately
    String json;
    serializeJson(doc, json);
    int httpCode = http.POST(json);
    http.end();
  }
}