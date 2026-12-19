#ifndef DEMETER_MOTOR_CONTROL_HPP
#define DEMETER_MOTOR_CONTROL_HPP

#include <Arduino.h>

// Shared L298N motor driver pin assignments
#ifndef MOTOR_IN1
#define MOTOR_IN1 18
#define MOTOR_IN2 19
#define MOTOR_IN3 21
#define MOTOR_IN4 22
#define MOTOR_ENA 23
#define MOTOR_ENB 25
#endif

namespace demeter {

inline void initMotors(int defaultSpeed = 160) {
    pinMode(MOTOR_IN1, OUTPUT);
    pinMode(MOTOR_IN2, OUTPUT);
    pinMode(MOTOR_IN3, OUTPUT);
    pinMode(MOTOR_IN4, OUTPUT);
    pinMode(MOTOR_ENA, OUTPUT);
    pinMode(MOTOR_ENB, OUTPUT);
    analogWrite(MOTOR_ENA, defaultSpeed);
    analogWrite(MOTOR_ENB, defaultSpeed);
}

inline void stopMotors() {
    digitalWrite(MOTOR_IN1, LOW);
    digitalWrite(MOTOR_IN2, LOW);
    digitalWrite(MOTOR_IN3, LOW);
    digitalWrite(MOTOR_IN4, LOW);
}

inline void moveForward(unsigned long durationMs) {
    digitalWrite(MOTOR_IN1, HIGH);
    digitalWrite(MOTOR_IN2, LOW);
    digitalWrite(MOTOR_IN3, HIGH);
    digitalWrite(MOTOR_IN4, LOW);
    delay(durationMs);
    stopMotors();
}

inline void turnLeft(unsigned long durationMs) {
    digitalWrite(MOTOR_IN1, LOW);
    digitalWrite(MOTOR_IN2, HIGH);
    digitalWrite(MOTOR_IN3, HIGH);
    digitalWrite(MOTOR_IN4, LOW);
    delay(durationMs);
    stopMotors();
}

inline void turnRight(unsigned long durationMs) {
    digitalWrite(MOTOR_IN1, HIGH);
    digitalWrite(MOTOR_IN2, LOW);
    digitalWrite(MOTOR_IN3, LOW);
    digitalWrite(MOTOR_IN4, HIGH);
    delay(durationMs);
    stopMotors();
}

}  // namespace demeter

#endif  // DEMETER_MOTOR_CONTROL_HPP
