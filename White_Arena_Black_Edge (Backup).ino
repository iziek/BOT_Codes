// ==== Motor Pins (Verified) ====
// Logical LEFT motor -> Physical RIGHT motor driver
const int pwmLeft = 6;
const int motorLeftForward = 13;
const int motorLeftBackward = 12;

// Logical RIGHT motor -> Physical LEFT motor driver
const int pwmRight = 5;
const int motorRightForward = 11;
const int motorRightBackward = 10;

// ==== Ultrasonic Sensor Pins ====
const int trigPin = 3;
const int echoPin = 2;

// ==== IR Sensor Pins for Edge Detection ====
const int sensorPins[5] = {A0, A1, A2, A3, A4};

// Arena mode: WHITE = arena (safe), BLACK = edge (trigger retreat)
// Set to false if black edge = LOW, true if black edge = HIGH
const bool BLACK_IS_HIGH = false;

// ==== Motor Speed Settings ====
const int baseSpeed = 100;        // Speed for turning in place during oscillation
const int attackSpeed = 255;      // Full speed attack
const int retreatSpeed = 150;     // Speed for retreating on black edge detection

// ==== Ultrasonic Detection Distance (cm) ====
const int opponentDistanceThreshold = 35; // Attack within 35 cm

// ==== Oscillation Variables ====
bool turnLeft = true;
unsigned long lastTurnTime = 0;
const unsigned long leftTurnInterval = 5000;   // 5000 ms (5s) turn left duration
const unsigned long rightTurnInterval = 5000;  // 5000 ms (5s) turn right duration

// ==== State Machine Definition ====
enum RobotState { SEARCHING, RETREATING, ATTACKING };
RobotState currentState = SEARCHING;

unsigned long retreatStartTime = 0;
const unsigned long retreatDuration = 1000;  // 1000 ms (1s) retreat backward duration
const unsigned long turnDuration = 800;      // 800 ms (0.8s) retreat turn duration

void setup() {
  pinMode(motorLeftForward, OUTPUT);
  pinMode(motorLeftBackward, OUTPUT);
  pinMode(motorRightForward, OUTPUT);
  pinMode(motorRightBackward, OUTPUT);
  pinMode(pwmLeft, OUTPUT);
  pinMode(pwmRight, OUTPUT);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  for (int i = 0; i < 5; i++) {
    pinMode(sensorPins[i], INPUT);
  }

  Serial.begin(9600);

  lastTurnTime = millis(); // Ensure full initial turn interval
}

void setLeftMotor(int speed) {
  if (speed > 0) {
    analogWrite(pwmLeft, speed);
    digitalWrite(motorLeftForward, HIGH);
    digitalWrite(motorLeftBackward, LOW);
  } else if (speed < 0) {
    analogWrite(pwmLeft, -speed);
    digitalWrite(motorLeftForward, LOW);
    digitalWrite(motorLeftBackward, HIGH);
  } else {
    analogWrite(pwmLeft, 0);
    digitalWrite(motorLeftForward, LOW);
    digitalWrite(motorLeftBackward, LOW);
  }
}

void setRightMotor(int speed) {
  if (speed > 0) {
    analogWrite(pwmRight, speed);
    digitalWrite(motorRightForward, HIGH);
    digitalWrite(motorRightBackward, LOW);
  } else if (speed < 0) {
    analogWrite(pwmRight, -speed);
    digitalWrite(motorRightForward, LOW);
    digitalWrite(motorRightBackward, HIGH);
  } else {
    analogWrite(pwmRight, 0);
    digitalWrite(motorRightForward, LOW);
    digitalWrite(motorRightBackward, LOW);
  }
}

// Returns true when IR sensor detects BLACK edge
bool isBlackEdgeTriggered(int pin) {
  int val = digitalRead(pin);
  return BLACK_IS_HIGH ? (val == HIGH) : (val == LOW);
}

// Ultrasonic read function (cm)
long readUltrasonicDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long duration = pulseIn(echoPin, HIGH, 30000); // 30ms timeout
  long distance = duration * 0.034 / 2; // cm
  return distance;
}

void loop() {
  long distance = readUltrasonicDistance();

  // Check for black border across all 5 IR sensors; white surface = safe
  bool edgeDetected = false;
  for (int i = 0; i < 5; i++) {
    if (isBlackEdgeTriggered(sensorPins[i])) {
      edgeDetected = true;
      break;
    }
  }

  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.print(" cm, BlackEdge: ");
  Serial.print(edgeDetected);
  Serial.print(", State: ");
  Serial.println(currentState);

  unsigned long currentTime = millis();

  switch (currentState) {
    case SEARCHING:
      if (edgeDetected) {
        currentState = RETREATING;
        retreatStartTime = currentTime;
        setLeftMotor(-retreatSpeed);
        setRightMotor(-retreatSpeed);
      }
      else if (distance > 0 && distance <= opponentDistanceThreshold) {
        currentState = ATTACKING;
        setLeftMotor(attackSpeed);
        setRightMotor(attackSpeed);
      }
      else {
        unsigned long interval = turnLeft ? leftTurnInterval : rightTurnInterval;
        if (currentTime - lastTurnTime >= interval) {
          turnLeft = !turnLeft;
          lastTurnTime = currentTime;
        }
        if (turnLeft) {
          setLeftMotor(baseSpeed);
          setRightMotor(-baseSpeed);
        } else {
          setLeftMotor(-baseSpeed);
          setRightMotor(baseSpeed);
        }
      }
      break;

    case RETREATING:
      if (currentTime - retreatStartTime < retreatDuration) {
        setLeftMotor(-retreatSpeed);
        setRightMotor(-retreatSpeed);
      }
      else if (currentTime - retreatStartTime < retreatDuration + turnDuration) {
        setLeftMotor(-retreatSpeed);
        setRightMotor(retreatSpeed);
      }
      else {
        setLeftMotor(0);
        setRightMotor(0);
        currentState = SEARCHING;
        turnLeft = true;
        lastTurnTime = currentTime;
      }
      break;

    case ATTACKING:
      if (edgeDetected) {
        currentState = RETREATING;
        retreatStartTime = currentTime;
        setLeftMotor(-retreatSpeed);
        setRightMotor(-retreatSpeed);
      }
      else if (distance == 0 || distance > opponentDistanceThreshold) {
        currentState = SEARCHING;
        turnLeft = true;
        lastTurnTime = currentTime;
      }
      else {
        setLeftMotor(attackSpeed);
        setRightMotor(attackSpeed);
      }
      break;
  }

  delay(20);
}