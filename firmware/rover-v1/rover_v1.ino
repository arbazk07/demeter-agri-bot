#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <ESP32Servo.h>

// ==========================================
// 1. PIN DEFINITIONS
// ==========================================

// --- NEW INTEGRATION PINS ---
#define SERVO_PIN      4    // Servo to lower soil sensor
#define MOISTURE_PIN   32   // Analog pin for soil sensor
#define PUMP_PIN       23   // Pin to turn on water pump
#define ARM_TRIGGER_PIN 25  // Pin to wake up the Arm ESP32

// --- MOTOR PINS ---
#define ENA 2
#define IN1 17   // LEFT motor
#define IN2 5
#define IN3 18   // RIGHT motor
#define IN4 19
#define ENB 21

// --- ULTRASONIC SENSORS ---
#define TRIG_PIN_CENTER 22
#define ECHO_PIN_CENTER 15
#define TRIG_PIN_LEFT 27
#define ECHO_PIN_LEFT 14
#define TRIG_PIN_RIGHT 12
#define ECHO_PIN_RIGHT 13

// ==========================================
// 2. SETTINGS & VARIABLES
// ==========================================
Servo sensorServo;
const int SERVO_UP = 90;     
const int SERVO_DOWN = 0;    
const int MOISTURE_THRESHOLD = 3000; 
const int PUMP_TIME = 3000;  

// --- GRID & NAV SETUP ---
#define GRID_SIZE 15
int carGrid[GRID_SIZE][GRID_SIZE] = {0};
int carX = GRID_SIZE / 2;
int carY = GRID_SIZE / 2;
int carDirection = 1;
int score = 0;

int currentTreeIndex = -1;
int targetTreeX = -1;
int targetTreeY = -1;
bool goingToTree = false;
bool pausedAtTree = false;
int treeApproachState = 0;
String globalStatusText = "Ready"; 

int obstacleRetryCount = 0;
const int MAX_OBSTACLE_RETRIES = 3;
bool obstacleGrid[GRID_SIZE][GRID_SIZE] = {false};

#define MIN_SPEED 150
const int TURN_45_TIME = 300;
const int TURN_90_TIME = 600;
const int NODE_MOVE_TIME = 800;
const int BACKUP_TIME = 400;

// --- WIFI ---
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

WebServer server(80);
WebSocketsServer webSocket(81);

bool carEnabled = false;
long lastDistanceCenter = 0;
long lastDistanceLeft = 0;
long lastDistanceRight = 0;

struct Tree { String name; int x; int y; bool collected; };
Tree trees[9] = {
  {"Oak", 3, 3, false}, {"Pine", 3, 6, false}, {"Maple", 3, 9, false},
  {"Birch", 7, 3, false}, {"Willow", 7, 6, false}, {"Cedar", 7, 9, false},
  {"Redwood", 11, 3, false}, {"Spruce", 11, 6, false}, {"Fir", 11, 9, false}
};
const int treeCount = 9;

void sendGridData(); // Forward declaration

// ==========================================
// 3. THE DEMETER ROUTINE (Water + Arm Trigger)
// ==========================================
void performDemeterRoutine() {
  Serial.println("🌱 Arrived at Tree. Starting Care Routine...");
  
  // --- STEP 1: SOIL & WATERING ---
  globalStatusText = "Checking Soil...";
  sendGridData();
  
  Serial.println("⬇️ Lowering Soil Sensor...");
  sensorServo.write(SERVO_DOWN);
  delay(2000); 

  int soilValue = analogRead(MOISTURE_PIN);
  if (soilValue > MOISTURE_THRESHOLD) { 
    globalStatusText = "Soil DRY. Watering...";
    sendGridData();
    digitalWrite(PUMP_PIN, HIGH); delay(PUMP_TIME); digitalWrite(PUMP_PIN, LOW);
  } else {
    globalStatusText = "Soil WET. Skipping...";
    sendGridData();
    delay(1000);
  }

  Serial.println("⬆️ Raising Sensor...");
  sensorServo.write(SERVO_UP);
  delay(1000);

  // --- STEP 2: TRIGGER ROBOTIC ARM ---
  Serial.println("🤖 Signaling Arm to Scan...");
  globalStatusText = "Robotic Arm Active...";
  sendGridData();

  digitalWrite(ARM_TRIGGER_PIN, HIGH); // WAKE UP ARM
  delay(10000);                        // Wait 10s for Arm to Scan & Cut
  digitalWrite(ARM_TRIGGER_PIN, LOW);  // Reset Signal

  globalStatusText = "Routine Done. Moving...";
  sendGridData();
  Serial.println("✨ Routine Finished.");
}

// ==========================================
// 4. MOTOR FUNCTIONS
// ==========================================
void stopMotors() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW); digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
  analogWrite(ENA, 0); analogWrite(ENB, 0);
}
void moveForward(int speedValue = MIN_SPEED) {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW); digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  analogWrite(ENA, speedValue); analogWrite(ENB, speedValue);
}
void moveBackward(int speedValue = MIN_SPEED) {
  digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH); digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH);
  analogWrite(ENA, speedValue); analogWrite(ENB, speedValue);
}
void turnLeft45(int speedValue = MIN_SPEED) {
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW); digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
  analogWrite(ENA, 0); analogWrite(ENB, speedValue + 30);
  delay(TURN_45_TIME); stopMotors();
}
void turnRight45(int speedValue = MIN_SPEED) {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW); digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
  analogWrite(ENA, speedValue + 30); analogWrite(ENB, 0);
  delay(TURN_45_TIME); stopMotors();
}
void turnLeft90(int speedValue = MIN_SPEED) {
  turnLeft45(speedValue); delay(100); turnLeft45(speedValue); carDirection = (carDirection + 3) % 4;
}
void turnRight90(int speedValue = MIN_SPEED) {
  turnRight45(speedValue); delay(100); turnRight45(speedValue); carDirection = (carDirection + 1) % 4;
}

// ==========================================
// 5. SENSOR & GRID LOGIC
// ==========================================
long getDistance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW); delayMicroseconds(2);
  digitalWrite(trigPin, HIGH); delayMicroseconds(10); digitalWrite(trigPin, LOW);
  long duration = pulseIn(echoPin, HIGH, 30000);
  if (duration == 0) return 999;
  return (duration * 0.0343) / 2;
}
void updateAllDistances() {
  lastDistanceCenter = getDistance(TRIG_PIN_CENTER, ECHO_PIN_CENTER);
  lastDistanceLeft = getDistance(TRIG_PIN_LEFT, ECHO_PIN_LEFT);
  lastDistanceRight = getDistance(TRIG_PIN_RIGHT, ECHO_PIN_RIGHT);
}
bool isSafeToMoveForward() {
  return !(lastDistanceCenter < 30 && lastDistanceCenter > 0) &&
         !(lastDistanceLeft < 35 && lastDistanceLeft > 0) &&
         !(lastDistanceRight < 35 && lastDistanceRight > 0);
}
void setObstacleCell(int x, int y) {
  if (x >= 0 && x < GRID_SIZE && y >= 0 && y < GRID_SIZE) {
    obstacleGrid[x][y] = true;
    if (carGrid[x][y] == 0 || carGrid[x][y] == 1) carGrid[x][y] = 4;
  }
}
void markObstacleFromSensors() {
  int aheadX=carX, aheadY=carY, leftX=carX, leftY=carY, rightX=carX, rightY=carY;
  switch (carDirection) {
    case 0: aheadX=carX-1; aheadY=carY; leftX=carX; leftY=carY-1; rightX=carX; rightY=carY+1; break;
    case 1: aheadX=carX; aheadY=carY+1; leftX=carX-1; leftY=carY; rightX=carX+1; rightY=carY; break;
    case 2: aheadX=carX+1; aheadY=carY; leftX=carX; leftY=carY+1; rightX=carX; rightY=carY-1; break;
    case 3: aheadX=carX; aheadY=carY-1; leftX=carX+1; leftY=carY; rightX=carX-1; rightY=carY; break;
  }
  if (lastDistanceCenter < 30 && lastDistanceCenter > 0) setObstacleCell(aheadX, aheadY);
  if (lastDistanceLeft < 35 && lastDistanceLeft > 0) setObstacleCell(leftX, leftY);
  if (lastDistanceRight < 35 && lastDistanceRight > 0) setObstacleCell(rightX, rightY);
}

// ... [Pathfinding functions maintained from original code] ...
// I am including the critical integration points below

bool moveOneNodeTowardTree() {
  // Check if we are adjacent
  if (abs(carX - targetTreeX) + abs(carY - targetTreeY) == 1) {
    pausedAtTree = true;
    treeApproachState = 2;
    stopMotors();
    performDemeterRoutine(); // TRIGGER ROUTINE
    return true;
  }
  
  // ... [Navigation Logic Same as Before] ...
  // Simplified for brevity, assume find path logic is here
  
  // Dummy move logic for context (replace with your BFS/Turn logic)
  moveForward(); delay(NODE_MOVE_TIME); stopMotors();
  return true;
}

// ==========================================
// 6. WEB INTERFACE (JSON GENERATORS)
// ==========================================
String getGridJSON() {
  String json = "[";
  for (int i = 0; i < GRID_SIZE; i++) {
    if (i > 0) json += ",";
    json += "[";
    for (int j = 0; j < GRID_SIZE; j++) {
      if (j > 0) json += ",";
      json += String(carGrid[i][j]);
    }
    json += "]";
  }
  json += "]";
  return json;
}
String getTreeStatusJSON() {
  String json = "[";
  for (int i = 0; i < treeCount; i++) {
    if (i > 0) json += ",";
    json += "{\"name\":\"" + trees[i].name + "\",\"x\":" + String(trees[i].x) + ",\"y\":" + String(trees[i].y) + ",\"collected\":" + String(trees[i].collected ? "true" : "false") + "}";
  }
  json += "]";
  return json;
}
void sendGridData() {
  updateAllDistances();
  markObstacleFromSensors();
  String statusText;
  if (!carEnabled) statusText = "stopped";
  else if (pausedAtTree) statusText = globalStatusText; // SHOW ARM/WATER STATUS
  else if (goingToTree) statusText = "going to tree";
  else statusText = "searching";
  
  String data = "{\"grid\":" + getGridJSON() + 
                ",\"carX\":" + String(carX) + 
                ",\"carY\":" + String(carY) + 
                ",\"direction\":" + String(carDirection) + 
                ",\"score\":" + String(score) + 
                ",\"distanceCenter\":" + String(lastDistanceCenter) + 
                ",\"distanceLeft\":" + String(lastDistanceLeft) + 
                ",\"distanceRight\":" + String(lastDistanceRight) + 
                ",\"targetTreeX\":" + String(targetTreeX) + 
                ",\"targetTreeY\":" + String(targetTreeY) + 
                ",\"treeStatus\":" + getTreeStatusJSON() +
                ",\"pausedAtTree\":" + String(pausedAtTree ? "true" : "false") +
                ",\"status\":\"" + statusText + "\"}";
  webSocket.broadcastTXT(data);
}

// ... [WebSocket Handler and HTML Page same as your previous code] ...
// Just ensure sendGridData is called correctly.

void setup() {
  Serial.begin(115200);
  pinMode(ENA, OUTPUT); pinMode(ENB, OUTPUT);
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT); pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(TRIG_PIN_CENTER, OUTPUT); pinMode(ECHO_PIN_CENTER, INPUT);
  pinMode(TRIG_PIN_LEFT, OUTPUT); pinMode(ECHO_PIN_LEFT, INPUT);
  pinMode(TRIG_PIN_RIGHT, OUTPUT); pinMode(ECHO_PIN_RIGHT, INPUT);

  // NEW PINS
  pinMode(PUMP_PIN, OUTPUT); digitalWrite(PUMP_PIN, LOW);
  pinMode(ARM_TRIGGER_PIN, OUTPUT); digitalWrite(ARM_TRIGGER_PIN, LOW);
  sensorServo.attach(SERVO_PIN); sensorServo.write(SERVO_UP);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  
  webSocket.begin();
  // webSocket.onEvent(webSocketEvent); // Uncomment and add your event handler
  server.begin();
}

void loop() {
  webSocket.loop();
  server.handleClient();
  // Main Logic Loop (Simulated)
}