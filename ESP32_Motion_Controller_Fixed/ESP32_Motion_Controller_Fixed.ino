#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <math.h>
// ==================================================
// 1. WIFI CONFIGURATION
// ==================================================

const char* WIFI_SSID     = "";
const char* WIFI_PASSWORD = "";

// Static IP configuration
// Fill all values before using static IP.

const char* STATIC_IP    = "";
const char* GATEWAY_IP   = "";
const char* SUBNET_MASK  = "";
const char* DNS_IP       = "";

// ==================================================
// 2. PIN CONFIGURATION
// ==================================================

#define BUZZER_PIN 14

const uint8_t motorPins[2][4] = {
  {16, 17, 18, 19},  // Motor 1
  {21, 22, 23, 27}   // Motor 2
};

// ==================================================
// 3. WEB SERVER
// ==================================================

WebServer server(80);

// ==================================================
// 4. MOTOR CONFIGURATION
// ==================================================

// Half-step sequence
const uint8_t stepSequence[8][4] = {
  {1, 0, 0, 0},
  {1, 1, 0, 0},
  {0, 1, 0, 0},
  {0, 1, 1, 0},
  {0, 0, 1, 0},
  {0, 0, 1, 1},
  {0, 0, 0, 1},
  {1, 0, 0, 1}
};

// Conservative initial movement settings
const float MAX_SPEED = 160.0;
const float ACCELERATION = 60.0;
const float MIN_SPEED = 20.0;

const long MAX_STEPS_PER_COMMAND = 50000;

// Motor phase positions
int stepIndex[2] = {0, 0};

// ==================================================
// 5. COMMAND QUEUE
// ==================================================

struct MoveJob {
  long motor1;
  long motor2;
};

const uint8_t QUEUE_SIZE = 5;

MoveJob commandQueue[QUEUE_SIZE];

uint8_t queueHead = 0;
uint8_t queueTail = 0;
uint8_t queueCount = 0;

MoveJob activeJob;

bool jobActive = false;

// ==================================================
// 6. MOTION STATE
// ==================================================

enum MotionState {
  MOTION_IDLE,
  MOTION_RUNNING
};

MotionState motionState = MOTION_IDLE;

int activeMotor = -1;

long totalSteps = 0;
long completedSteps = 0;

int moveDirection = 0;

unsigned long lastStepTime = 0;

// ==================================================
// 7. BUZZER MELODIES
// ==================================================

struct BeepNote {
  uint16_t frequency;
  uint16_t duration;
};

// Successful WiFi connection: three rising notes
const BeepNote wifiMelody[] = {
  {880, 120},
  {1175, 120},
  {1568, 250}
};

// Command received: two different confirmation notes
const BeepNote commandMelody[] = {
  {1400, 90},
  {0, 60},
  {1900, 140}
};

const BeepNote* activeMelody = nullptr;

uint8_t melodyLength = 0;
uint8_t melodyIndex = 0;

bool noteStarted = false;

unsigned long noteStartTime = 0;

// ==================================================
// 8. BUZZER FUNCTIONS
// ==================================================

void playMelody(const BeepNote* melody, uint8_t length) {

  activeMelody = melody;

  melodyLength = length;

  melodyIndex = 0;

  noteStarted = false;
}

#if ESP_ARDUINO_VERSION_MAJOR >= 3

void setupBuzzer() {
  pinMode(BUZZER_PIN, OUTPUT);
  noTone(BUZZER_PIN);
  digitalWrite(BUZZER_PIN, HIGH);  // HIGH = silence for this module
}

void buzzerTone(uint32_t frequency) {
  if (frequency == 0) {
    noTone(BUZZER_PIN);
    digitalWrite(BUZZER_PIN, HIGH);  // Keep the module silent
  } else {
    tone(BUZZER_PIN, frequency);
  }
}

void updateBuzzer() {

    if (activeMelody == nullptr) {
        return;
    }

    if (melodyIndex >= melodyLength) {

        buzzerTone(0);

        activeMelody = nullptr;
        noteStarted = false;

        return;
    }

    if (!noteStarted) {

        buzzerTone(activeMelody[melodyIndex].frequency);

        noteStartTime = millis();
        noteStarted = true;
    }

    else if (
        millis() - noteStartTime >=
        activeMelody[melodyIndex].duration
    ) {

        melodyIndex++;

        noteStarted = false;
    }
}

// ==================================================
// 9. MOTOR OUTPUT FUNCTIONS
// ==================================================

void writeMotor(int motor) {

  for (int i = 0; i < 4; i++) {

    digitalWrite(
      motorPins[motor][i],
      stepSequence[stepIndex[motor]][i]
    );
  }
}

void disableMotor(int motor) {

  for (int i = 0; i < 4; i++) {

    digitalWrite(motorPins[motor][i], LOW);
  }
}

// ==================================================
// 10. MOTOR MOVEMENT
// ==================================================

void startMotor(int motor, long signedSteps) {

  if (signedSteps == 0) {
    return;
  }

  activeMotor = motor;

  moveDirection = (signedSteps > 0) ? 1 : -1;

  totalSteps = labs(signedSteps);

  completedSteps = 0;

  lastStepTime = micros();

  motionState = MOTION_RUNNING;

  Serial.println();
  Serial.println("----------------------------");

  Serial.printf(
    "MOTOR %d START\n",
    motor + 1
  );

  Serial.printf(
    "Direction: %s\n",
    moveDirection > 0 ? "FORWARD" : "BACKWARD"
  );

  Serial.printf(
    "Requested steps: %ld\n",
    totalSteps
  );
}

void runMotor() {

  if (motionState != MOTION_RUNNING) {
    return;
  }

  long remainingSteps = totalSteps - completedSteps;

  // Symmetric acceleration and deceleration
  long rampSteps = min(
    completedSteps + 1,
    remainingSteps
  );

  float speed = sqrt(
    2.0f * ACCELERATION * rampSteps
  );

  speed = constrain(
    speed,
    MIN_SPEED,
    MAX_SPEED
  );

  unsigned long stepInterval =
    (unsigned long)(1000000.0f / speed);

  unsigned long currentTime = micros();

  if (currentTime - lastStepTime < stepInterval) {
    return;
  }

  lastStepTime = currentTime;

  // Advance or reverse the motor phase
  if (moveDirection > 0) {

    stepIndex[activeMotor]++;

    if (stepIndex[activeMotor] >= 8) {
      stepIndex[activeMotor] = 0;
    }

  }

  else {

    stepIndex[activeMotor]--;

    if (stepIndex[activeMotor] < 0) {
      stepIndex[activeMotor] = 7;
    }
  }

  writeMotor(activeMotor);

  completedSteps++;

  // Check movement completion
  if (completedSteps >= totalSteps) {

    int finishedMotor = activeMotor;

    disableMotor(finishedMotor);

    Serial.printf(
      "MOTOR %d COMPLETED\n",
      finishedMotor + 1
    );

    Serial.printf(
      "Executed steps: %ld\n",
      completedSteps
    );

    activeMotor = -1;

    motionState = MOTION_IDLE;

    // Motor 1 always runs before Motor 2
    if (
      finishedMotor == 0 &&
      activeJob.motor2 != 0
    ) {

      Serial.println("Starting MOTOR 2...");

      startMotor(1, activeJob.motor2);
    }

    else {

      Serial.println("JOB COMPLETED");

      jobActive = false;

      Serial.println("----------------------------");
    }
  }
}

// ==================================================
// 11. QUEUE FUNCTIONS
// ==================================================

bool enqueueJob(MoveJob job) {

  if (queueCount >= QUEUE_SIZE) {
    return false;
  }

  commandQueue[queueTail] = job;

  queueTail = (queueTail + 1) % QUEUE_SIZE;

  queueCount++;

  return true;
}

bool dequeueJob(MoveJob &job) {

  if (queueCount == 0) {
    return false;
  }

  job = commandQueue[queueHead];

  queueHead = (queueHead + 1) % QUEUE_SIZE;

  queueCount--;

  return true;
}

void startNextJob() {

  if (jobActive || motionState != MOTION_IDLE) {
    return;
  }

  if (!dequeueJob(activeJob)) {
    return;
  }

  jobActive = true;

  Serial.println();
  Serial.println("NEW JOB STARTED");

  // First motor
  if (activeJob.motor1 != 0) {

    startMotor(0, activeJob.motor1);

  }

  // If Motor 1 has no movement, start Motor 2
  else if (activeJob.motor2 != 0) {

    startMotor(1, activeJob.motor2);

  }

  else {

    Serial.println("EMPTY JOB");

    jobActive = false;
  }
}

// ==================================================
// 12. JSON VALIDATION
// ==================================================

bool readStepValue(
  JsonDocument &doc,
  const char* key,
  long &value
) {

  JsonVariant v = doc[key];

  if (v.isNull()) {

    value = 0;

    return true;
  }

  if (!v.is<long>()) {
    return false;
  }

  value = v.as<long>();

  if (
    value < 0 ||
    value > MAX_STEPS_PER_COMMAND
  ) {
    return false;
  }

  return true;
}

// ==================================================
// 13. HTTP MOVE API
// ==================================================

void handleMove() {

  StaticJsonDocument<256> doc;

  DeserializationError error = deserializeJson(
    doc,
    server.arg("plain")
  );

  if (error) {

    server.send(
      400,
      "application/json",
      "{\"error\":\"Invalid JSON\"}"
    );

    return;
  }

  long m1Forward = 0;
  long m1Backward = 0;

  long m2Forward = 0;
  long m2Backward = 0;

  bool valid =
    readStepValue(doc, "motor1_forward", m1Forward) &&
    readStepValue(doc, "motor1_backward", m1Backward) &&
    readStepValue(doc, "motor2_forward", m2Forward) &&
    readStepValue(doc, "motor2_backward", m2Backward);

  if (!valid) {

    server.send(
      400,
      "application/json",
      "{\"error\":\"Invalid step values\"}"
    );

    return;
  }

  // A motor cannot receive forward and backward
  // movement in the same job.

  if (
    (m1Forward > 0 && m1Backward > 0) ||
    (m2Forward > 0 && m2Backward > 0)
  ) {

    server.send(
      400,
      "application/json",
      "{\"error\":\"Conflicting directions\"}"
    );

    return;
  }

  MoveJob newJob;

  newJob.motor1 = m1Forward - m1Backward;

  newJob.motor2 = m2Forward - m2Backward;

  // Add command to queue
  if (!enqueueJob(newJob)) {

    server.send(
      503,
      "application/json",
      "{\"error\":\"Command queue full\"}"
    );

    return;
  }

  // Command accepted
  playMelody(
    commandMelody,
    sizeof(commandMelody) / sizeof(commandMelody[0])
  );

  Serial.println("HTTP COMMAND RECEIVED");

  Serial.printf(
    "Motor 1: %ld steps\n",
    newJob.motor1
  );

  Serial.printf(
    "Motor 2: %ld steps\n",
    newJob.motor2
  );

  String response = "{\"status\":\"accepted\",\"queue_size\":";

  response += String(queueCount);

  response += "}";

  server.send(
    202,
    "application/json",
    response
  );
}

// ==================================================
// 14. STATUS API
// ==================================================

void handleStatus() {

  String response = "{";

  response += "\"wifi\":\"connected\",";

  response += "\"ip\":\"";
  response += WiFi.localIP().toString();
  response += "\",";

  response += "\"busy\":";
  response += jobActive ? "true" : "false";
  response += ",";

  response += "\"active_motor\":";
  response += String(activeMotor + 1);
  response += ",";

  response += "\"queue_size\":";
  response += String(queueCount);

  response += "}";

  server.send(
    200,
    "application/json",
    response
  );
}

// ==================================================
// 15. WIFI CONNECTION
// ==================================================

void connectWiFi() {

  WiFi.mode(WIFI_STA);

  bool staticConfigured =
    strlen(STATIC_IP) > 0 &&
    strlen(GATEWAY_IP) > 0 &&
    strlen(SUBNET_MASK) > 0;

  if (staticConfigured) {

    IPAddress localIP;
    IPAddress gateway;
    IPAddress subnet;
    IPAddress dns;

    bool valid =
      localIP.fromString(STATIC_IP) &&
      gateway.fromString(GATEWAY_IP) &&
      subnet.fromString(SUBNET_MASK);

    if (strlen(DNS_IP) > 0) {
      valid = valid && dns.fromString(DNS_IP);
    }
    else {
      dns = gateway;
    }

    if (valid) {

      if (WiFi.config(localIP, gateway, subnet, dns)) {

        Serial.println("Static IP configured");

      } else {

        Serial.println("Static IP configuration failed");
      }

    } else {

      Serial.println("Invalid static IP settings");
    }

  }

  else {

    Serial.println("Static IP not configured; using DHCP");
  }

  Serial.println("Connecting to WiFi...");

  WiFi.begin(
    WIFI_SSID,
    WIFI_PASSWORD
  );

  while (WiFi.status() != WL_CONNECTED) {

    delay(250);

    Serial.print(".");
  }

  Serial.println();
  Serial.println("WIFI CONNECTED");

  Serial.print("IP ADDRESS: ");
  Serial.println(WiFi.localIP());

  Serial.print("SERVER PORT: ");
  Serial.println(80);

  playMelody(
    wifiMelody,
    sizeof(wifiMelody) / sizeof(wifiMelody[0])
  );
}

// ==================================================
// 16. SETUP
// ==================================================

void setup() {

  Serial.begin(115200);

  Serial.println();
  Serial.println("ESP32 MOTION CONTROLLER");

  // Initialize buzzer. HIGH keeps this module silent.
  setupBuzzer();

  // Initialize motor pins
  for (int m = 0; m < 2; m++) {

    for (int p = 0; p < 4; p++) {

      pinMode(motorPins[m][p], OUTPUT);

      digitalWrite(motorPins[m][p], LOW);
    }
  }

  // Connect WiFi
  connectWiFi();

  // HTTP endpoints
  server.on(
    "/api/move",
    HTTP_POST,
    handleMove
  );

  server.on(
    "/api/status",
    HTTP_GET,
    handleStatus
  );

  server.onNotFound([]() {

    server.send(
      404,
      "application/json",
      "{\"error\":\"Endpoint not found\"}"
    );

  });

  server.begin();

  Serial.println("HTTP SERVER STARTED");
  Serial.println("PORT: 80");

  Serial.println("SYSTEM READY");
}

// ==================================================
// 17. MAIN LOOP
// ==================================================

void loop() {

  // Keep HTTP server responsive
  server.handleClient();

  // Update buzzer without blocking
  updateBuzzer();

  // Execute only one motor at a time
  runMotor();

  // Start next queued job when available
  startNextJob();
}
