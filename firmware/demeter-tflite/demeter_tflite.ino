/*
 * Motor Test for ESP32 + L298N
 * Pins: IN1=18, IN2=19, IN3=21, IN4=22, ENA=23, ENB=25
 */

#define IN1 18
#define IN2 19
#define IN3 21
#define IN4 22
#define ENA 23
#define ENB 25

// Motor speed (0-255). Start at 150 – adjust if too fast/slow
int motorSpeed = 100;

void setup() {
  Serial.begin(115200);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);

  // Enable motors with PWM speed
  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);

  Serial.println("Motor test starting...");
  delay(1000);
}

void loop() {
  forward();
  delay(1500);
  stopMotors();
  delay(1500);

  forward();
  delay(1500);
  stopMotors();
  delay(1500);

  turnLeft();
  delay(2000);
  stopMotors();
  delay(1500);

  forward();
  delay(1500);
  stopMotors();
  delay(500);

  forward();
  delay(1500);
  stopMotors();
  delay(500);

  turnLeft();
  delay(2000);
  stopMotors();
  delay(1000);

}

void forward() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void backward() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void turnLeft() {
  // Left motor backward, right motor forward -> pivot left
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void turnRight() {
  // Left motor forward, right motor backward -> pivot right
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void stopMotors() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}