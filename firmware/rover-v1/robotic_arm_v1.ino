#include <ESP32Servo.h>

// --- SERVO PINS ---
#define PIN_BASE     4
#define PIN_SHOULDER 16
#define PIN_ELBOW    17
#define PIN_GRIPPER  18

// --- COMMS PINS ---
#define CAR_TRIGGER_PIN 5   // Reads HIGH when Car stops
#define CAM_RX_PIN      33  // Reads 'R' from Camera (Remapped from 16/17)
#define CAM_TX_PIN      32  // Not used

Servo base; Servo shoulder; Servo elbow; Servo gripper;

void setup() {
  Serial.begin(115200);
  
  // Listen to Camera on specific pins to avoid Servo conflict
  Serial2.begin(115200, SERIAL_8N1, CAM_RX_PIN, CAM_TX_PIN);

  pinMode(CAR_TRIGGER_PIN, INPUT_PULLDOWN);

  ESP32PWM::allocateTimer(0); ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2); ESP32PWM::allocateTimer(3);

  base.attach(PIN_BASE, 500, 2400);
  shoulder.attach(PIN_SHOULDER, 500, 2400);
  elbow.attach(PIN_ELBOW, 500, 2400);
  gripper.attach(PIN_GRIPPER, 500, 2400);

  moveToHome();
  Serial.println("Arm Ready. Waiting for Car Signal...");
}

void loop() {
  // 1. WAIT FOR CAR TRIGGER
  if (digitalRead(CAR_TRIGGER_PIN) == HIGH) {
    Serial.println(">>> Car Signal Received! Scanning...");
    
    // Move to Scan Position
    base.write(90); shoulder.write(120); elbow.write(120); gripper.write(90);
    delay(2000); // Wait for cam to stabilize

    // 2. LISTEN TO CAMERA (3 Second Window)
    unsigned long startTime = millis();
    bool rottenFound = false;
    
    // Flush buffer
    while(Serial2.available()) Serial2.read();

    while (millis() - startTime < 3000) {
      if (Serial2.available()) {
        char c = Serial2.read();
        if (c == 'R') { rottenFound = true; break; }
      }
    }

    // 3. EXECUTE CUT IF ROTTEN
    if (rottenFound) {
      Serial.println(">>> ROTTEN FRUIT! Cutting...");
      executeCut();
    } else {
      Serial.println(">>> No Rotten Fruit.");
    }

    moveToHome();
    
    // Wait until Car signal stops
    while(digitalRead(CAR_TRIGGER_PIN) == HIGH) delay(100);
  }
}

void moveToHome() {
  base.write(90); shoulder.write(90); elbow.write(90); gripper.write(90);
}

void executeCut() {
  gripper.write(40);  delay(500);  // Open
  shoulder.write(140); elbow.write(150); delay(1000); // Reach
  gripper.write(140); delay(1000); // SNIP
  shoulder.write(120); elbow.write(120); delay(1000); // Retract
}