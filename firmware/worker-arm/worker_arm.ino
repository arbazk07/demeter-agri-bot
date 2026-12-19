/*
 * DEMETER - Worker 1 (Fertilizer & Cutter)
 * Uses A* to navigate to target coordinates, then performs action.
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <vector>
#include <queue>
#include <cmath>

// WiFi and server
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "";
const char* serverUrl = "http://YOUR_SERVER_IP:5000/worker1_task";

// Motor pins (same as scout)
#define IN1 18
#define IN2 19
#define IN3 21
#define IN4 22
#define ENA 23
#define ENB 25

// Ultrasonic (front)
#define TRIG_FRONT 32
#define ECHO_FRONT 33

// Arm servos (5 DOF)
#define ARM_BASE 13
#define ARM_SHOULDER 14
#define ARM_ELBOW 15
#define ARM_WRIST 16
#define ARM_GRIP 17

// Pump relay or PWM
#define PUMP_PIN 26

// Navigation calibration
unsigned long FORWARD_TIME_60CM = 1200;
unsigned long TURN_TIME_90DEG = 800;

// Grid parameters (tile size 60cm)
const int GRID_WIDTH = 3;
const int GRID_HEIGHT = 3;
int targetX = -1, targetY = -1;
int currentX = 0, currentY = 0;
int currentDir = 0; // 0=up,1=right,2=down,3=left

// A* Node
struct Node {
  int x, y;
  float g, h;
  Node* parent;
  Node(int x=0, int y=0): x(x), y(y), g(0), h(0), parent(nullptr) {}
  float f() const { return g + h; }
  bool operator<(const Node& other) const { return f() > other.f(); }
};

// Heuristic (Manhattan)
float heuristic(int x1, int y1, int x2, int y2) {
  return abs(x1 - x2) + abs(y1 - y2);
}

// A* pathfinding
std::vector<Node*> aStar(int startX, int startY, int goalX, int goalY) {
  std::priority_queue<Node> openSet;
  std::vector<std::vector<bool>> closed(GRID_WIDTH, std::vector<bool>(GRID_HEIGHT, false));
  Node* nodes[GRID_WIDTH][GRID_HEIGHT];
  for (int i = 0; i < GRID_WIDTH; i++)
    for (int j = 0; j < GRID_HEIGHT; j++)
      nodes[i][j] = new Node(i, j);
  
  nodes[startX][startY]->g = 0;
  nodes[startX][startY]->h = heuristic(startX, startY, goalX, goalY);
  openSet.push(*nodes[startX][startY]);
  
  while (!openSet.empty()) {
    Node current = openSet.top(); openSet.pop();
    if (closed[current.x][current.y]) continue;
    closed[current.x][current.y] = true;
    if (current.x == goalX && current.y == goalY) {
      // reconstruct path
      std::vector<Node*> path;
      Node* n = nodes[current.x][current.y];
      while (n) {
        path.push_back(n);
        n = n->parent;
      }
      std::reverse(path.begin(), path.end());
      // cleanup
      for (int i=0;i<GRID_WIDTH;i++) for(int j=0;j<GRID_HEIGHT;j++) delete nodes[i][j];
      return path;
    }
    // neighbors (4-direction)
    int dx[] = {1,0,-1,0};
    int dy[] = {0,1,0,-1};
    for (int i=0;i<4;i++) {
      int nx = current.x + dx[i];
      int ny = current.y + dy[i];
      if (nx>=0 && nx<GRID_WIDTH && ny>=0 && ny<GRID_HEIGHT && !closed[nx][ny]) {
        float newG = current.g + 1; // cost 1 per step
        if (newG < nodes[nx][ny]->g) {
          nodes[nx][ny]->g = newG;
          nodes[nx][ny]->h = heuristic(nx, ny, goalX, goalY);
          nodes[nx][ny]->parent = nodes[current.x][current.y];
          openSet.push(*nodes[nx][ny]);
        }
      }
    }
  }
  // no path
  for (int i=0;i<GRID_WIDTH;i++) for(int j=0;j<GRID_HEIGHT;j++) delete nodes[i][j];
  return std::vector<Node*>();
}

// Motor and movement functions (similar to scout)
void moveForwardOneTile();
void turnTo(int targetDir);
void moveToTarget(int targetX, int targetY);

// Arm & spray actions
void performCutting();
void sprayFertilizer();

void setup() {
  Serial.begin(115200);
  // pin setup, WiFi, etc.
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println("Worker 1 ready");
  
  // Wait for command from server (target coordinates)
  // For demo, set target manually
  targetX = 2; targetY = 1;
  
  // Navigate using A*
  moveToTarget(targetX, targetY);
  // Perform action
  performCutting();
  sprayFertilizer();
}

void loop() {
  // could listen for new commands
}

void moveToTarget(int tx, int ty) {
  std::vector<Node*> path = aStar(currentX, currentY, tx, ty);
  for (Node* step : path) {
    // Determine direction to move from current to step
    int dx = step->x - currentX;
    int dy = step->y - currentY;
    int desiredDir;
    if (dx == 1) desiredDir = 1; // right
    else if (dx == -1) desiredDir = 3; // left
    else if (dy == 1) desiredDir = 0; // up
    else if (dy == -1) desiredDir = 2; // down
    turnTo(desiredDir);
    moveForwardOneTile();
    currentX = step->x;
    currentY = step->y;
    currentDir = desiredDir;
    delay(200);
  }
}

void turnTo(int targetDir) {
  int diff = targetDir - currentDir;
  if (diff < 0) diff += 4;
  if (diff == 1) turnRight();
  else if (diff == 2) { turnRight(); turnRight(); }
  else if (diff == 3) turnLeft();
  currentDir = targetDir;
}

void moveForwardOneTile() {
  moveForward(FORWARD_TIME_60CM);
}

void performCutting() {
  // Move arm to fruit position and cut (servo control)
  // ...
}

void sprayFertilizer() {
  digitalWrite(PUMP_PIN, HIGH);
  delay(2000);
  digitalWrite(PUMP_PIN, LOW);
}

// Motor functions (same as scout)