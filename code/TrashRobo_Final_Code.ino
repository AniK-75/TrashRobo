#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <Servo.h>

// --- The 100% Safe Pin Map ---
const int TRASH_IR_PIN_A0 = A0; // Ground IR sensor
const int IN1 = 5;              // D1 - Left Fwd & Brush Motor
const int IN2 = 4;              // D2 - Left Rev
const int IN3 = 14;             // D5 - Right Fwd
const int BASKET_IR_PIN = 0;    // D3 - Basket IR
const int SERVO_PIN = 2;        // D4 - Servo Pin
const int BUZZER_LED_PIN = 12;  // D6 - Buzzer & LED combo
const int ECHO_PIN = 13;        // D7 - Ultrasonic Echo
const int IN4 = 15;             // D8 - Right Rev
const int TRIG_PIN = 16;        // D0 - Ultrasonic Trig

// --- Tunable timings (adjust these on your robot) ---
const int BACK_TIME    = 350;   // ms moving backward before the charge
const int CHARGE_TIME  = 700;   // ms driving forward fast (keep a bit longer than BACK_TIME)
const int STOP_DIST_CM = 8;     // abort charge if a wall is this close

Servo scoopServo;
ESP8266WebServer server(80);

const char* ssid = "TrashRobot_AP";
const char* password = "12345678password";

// START IN AUTO MODE BY DEFAULT
bool autoMode = true;
unsigned long basketFullStartTime = 0;
bool isBasketFull = false;

// --- Web Page HTML ---
const char MAIN_page[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
  <title>Trash Robot Control</title>
  <style>
    body { font-family: Arial, sans-serif; text-align: center; background-color: #1a1a1a; color: #fff; margin:0; padding:15px; user-select: none; }
    h2 { color: #00e676; margin-bottom: 10px; }

    .mode-container { display: flex; justify-content: center; gap: 10px; margin-bottom: 15px; }
    .btn-mode { width: 125px; height: 50px; font-size: 16px; border-radius: 8px; border: none; font-weight: bold; color: white; outline: none; }
    .btn-auto { background-color: #ff9800; }
    .btn-manual { background-color: #4caf50; }
    .btn-mode:active { transform: scale(0.95); }

    .grid { display: grid; grid-template-columns: repeat(3, 80px); gap: 12px; justify-content: center; margin: 15px auto; }

    .drive-btn { width: 80px; height: 80px; font-size: 26px; font-weight: bold; border: none; border-radius: 12px; background-color: #29b6f6; color: white; touch-action: none; outline: none; }
    .drive-btn:active { background-color: #0288d1; transform: scale(0.95); }

    .btn-action { width: 264px; height: 50px; font-size: 18px; margin-top: 10px; border-radius: 12px; background-color: #ab47bc; color: white; border: none; font-weight: bold; }
  </style>
</head>
<body>
  <h2>Robot Controller</h2>

  <div class="mode-container">
    <button class="btn-mode btn-auto" onclick="sendCmd('/setAuto')">AUTO</button>
    <button class="btn-mode btn-manual" onclick="sendCmd('/setManual')">MANUAL</button>
  </div>

  <div class="grid">
    <div></div>
    <button class="drive-btn" ontouchstart="press(event, '/forward')" ontouchend="press(event, '/stop')" onmousedown="press(event, '/forward')" onmouseup="press(event, '/stop')">&#9650;</button>
    <div></div>
    <button class="drive-btn" ontouchstart="press(event, '/left')" ontouchend="press(event, '/stop')" onmousedown="press(event, '/left')" onmouseup="press(event, '/stop')">&#9664;</button>
    <div></div>
    <button class="drive-btn" ontouchstart="press(event, '/right')" ontouchend="press(event, '/stop')" onmousedown="press(event, '/right')" onmouseup="press(event, '/stop')">&#9654;</button>
    <div></div>
    <button class="drive-btn" ontouchstart="press(event, '/backward')" ontouchend="press(event, '/stop')" onmousedown="press(event, '/backward')" onmouseup="press(event, '/stop')">&#9660;</button>
    <div></div>
  </div>
  <button class="btn-action" onclick="sendCmd('/scoop')">MANUAL SCOOP</button>

  <script>
    function sendCmd(path) {
      fetch(path).catch(err => console.log(err));
    }
    function press(e, path) {
      e.preventDefault();
      fetch(path).catch(err => console.log(err));
    }
  </script>
</body>
</html>
)rawliteral";

void moveForward();
void moveBackward();
void turnLeft();
void turnRight();
void stopMotors();
void scoopAction();
void evadeWall();
void rushAndScoop();
void runAutonomousLogic();
void checkBasketFull();
void safeScoopCheck();
int getDistance();
bool isTrashDetected();

void setup() {
  pinMode(TRIG_PIN, OUTPUT);
  digitalWrite(TRIG_PIN, LOW);

  pinMode(ECHO_PIN, INPUT);
  pinMode(BASKET_IR_PIN, INPUT);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(BUZZER_LED_PIN, OUTPUT);

  digitalWrite(BUZZER_LED_PIN, LOW); // Buzzer OFF

  scoopServo.attach(SERVO_PIN, 500, 2500);

  // Start with scoop at 180 degrees (up) for Auto Mode default
  scoopServo.write(180);
  stopMotors();

  WiFi.softAP(ssid, password);

  server.on("/", []() { server.send(200, "text/html", MAIN_page); });

  server.on("/setAuto", []() {
    autoMode = true;
    stopMotors();
    scoopServo.write(180); // Move to Auto default (up)
    server.send(200, "text/plain", "AUTO");
  });

  server.on("/setManual", []() {
    autoMode = false;
    stopMotors();
    scoopServo.write(0);   // Move to Manual default (ground)
    server.send(200, "text/plain", "MANUAL");
  });

  server.on("/forward", []() { if(!autoMode) moveForward(); server.send(200, "text/plain", "OK"); });
  server.on("/backward", []() { if(!autoMode) moveBackward(); server.send(200, "text/plain", "OK"); });
  server.on("/left", []() { if(!autoMode) turnLeft(); server.send(200, "text/plain", "OK"); });
  server.on("/right", []() { if(!autoMode) turnRight(); server.send(200, "text/plain", "OK"); });
  server.on("/stop", []() { if(!autoMode) stopMotors(); server.send(200, "text/plain", "OK"); });
  server.on("/scoop", []() { if(!autoMode) safeScoopCheck(); server.send(200, "text/plain", "OK"); });

  server.begin();
}

void loop() {
  server.handleClient();
  checkBasketFull();

  if (autoMode) {
    runAutonomousLogic();
  }
}

bool isTrashDetected() {
  return (analogRead(TRASH_IR_PIN_A0) < 500);
}

void checkBasketFull() {
  if (digitalRead(BASKET_IR_PIN) == LOW) {
    if (basketFullStartTime == 0) {
      basketFullStartTime = millis();
    } else if (millis() - basketFullStartTime > 5000) {
      isBasketFull = true;
      digitalWrite(BUZZER_LED_PIN, LOW);
      if (autoMode) stopMotors();
    }
  } else {
    basketFullStartTime = 0;
    isBasketFull = false;
    digitalWrite(BUZZER_LED_PIN, HIGH);
  }
}

void runAutonomousLogic() {
  if (isBasketFull) return;

  int distance = getDistance();
  bool objectAtBase = isTrashDetected();
  bool wallAhead = (distance > 0 && distance <= 20);

  if (wallAhead && objectAtBase) {
    evadeWall();
  }
  else if (!wallAhead && objectAtBase) {
    rushAndScoop();
  }
  else if (wallAhead) {
    evadeWall();
  }
  else {
    // Normal slow search: stop-and-go
    moveForward();
    delay(150);  // Short burst forward
    stopMotors();
    delay(350);  // Longer pause to move slowly
  }
}

// Trash detected: back up -> lower scoop -> charge forward -> stop -> scoop up
void rushAndScoop() {
  stopMotors();
  delay(200);

  // 1. Move back a short distance first
  moveBackward();
  delay(BACK_TIME);
  stopMotors();
  delay(200);

  // 2. Lower scoop to ground (180 -> 0)
  for (int pos = 180; pos >= 0; pos -= 2) {
    scoopServo.write(pos);
    delay(10);
  }
  delay(200);   // let the servo settle

  // 3. Run forward fast to push trash into the scoop
  moveForward();
  unsigned long startTime = millis();
  while (millis() - startTime < CHARGE_TIME) {
    int d = getDistance();
    if (d > 0 && d <= STOP_DIST_CM) break;   // safety: stop before hitting a wall
    delay(10);
  }

  // 4. Stop
  stopMotors();
  delay(200);

  // 5. Scoop up and dump into the basket (0 -> 180)
  for (int pos = 0; pos <= 180; pos += 2) {
    scoopServo.write(pos);
    delay(15);
  }
  delay(800);   // let the trash fall into the basket
}

void evadeWall() {
  stopMotors();
  delay(200);
  moveBackward();
  delay(400);

  if (millis() % 2 == 0) turnRight();
  else turnLeft();

  delay(600);
  stopMotors();
  delay(200);
}

void safeScoopCheck() {
  stopMotors();
  if (getDistance() > 20) {
    scoopAction();
  }
}

void scoopAction() {
  // Manual scoop cycle: starts at 0, sweeps to 180, returns to 0
  for (int pos = 0; pos <= 180; pos += 2) {
    scoopServo.write(pos);
    delay(15);
  }
  delay(1000);
  for (int pos = 180; pos >= 0; pos -= 2) {
    scoopServo.write(pos);
    delay(15);
  }
}

int getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) return 999;
  return duration * 0.034 / 2;
}

void moveForward() { digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW); digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW); }
void moveBackward() { digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH); digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH); }
void turnLeft() { digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH); digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW); }
void turnRight() { digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW); digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH); }
void stopMotors() { digitalWrite(IN1, LOW); digitalWrite(IN2, LOW); digitalWrite(IN3, LOW); digitalWrite(IN4, LOW); }
