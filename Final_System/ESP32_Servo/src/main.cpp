// O.D.E.E.R. ESP32 servo controller
//
// The Pico sends 4-byte messages over I2C (this ESP32 is the slave at 0x55):
//   [pos1 hi, pos1 lo, pos2 hi, pos2 lo]  move servo 1 and servo 2 (0-1023)
//   [0xFF, 0xFF, 0xFF, 0xFF]              torque off (calibration starts)
//   [0xFA, 0xFF, 0xFF, 0xFF]              torque on  (calibration ends)
//   [0xFB, 0xFF, 0xFF, 0xFF]              laser off (only if LASER_PIN is set)
//   [0xFC, 0xFF, 0xFF, 0xFF]              keep-alive, does nothing
// When the Pico reads 4 bytes it gets the current positions of servo 1 and
// servo 2 (big-endian); 0xFFFF means that servo did not answer.
//
// Design notes:
// - The I2C callbacks only copy messages into a queue. All servo (UART)
//   traffic happens in loop(), so a slow or silent servo can never block I2C.
// - The original ESP32 cannot stretch the I2C clock, so a reply written in
//   onRequest() is sent one request late. Instead, loop() reads the servo
//   positions every 50 ms and preloads them with Wire.slaveWrite().
// - The Pico sends a message every camera frame. If nothing arrives for
//   I2C_SILENCE_RESET_MS, the I2C peripheral is restarted in case it is stuck.
// - A status line is printed on Serial (115200) once per second.

#include <Arduino.h>
#include <Wire.h>
#include <SCSCL.h>

// ---------------- Settings ----------------
#define I2C_DEV_ADDR 0x55
#define SDA_PIN 21
#define SCL_PIN 22
#define ACTIVITY_LED_PIN 23     // on for ~1 s after each move command
#define LASER_PIN -1            // laser is wired to 5 V for now; set to a GPIO
                                // (through a transistor) to switch it from code

#define SERVO_RX_PIN 16
#define SERVO_TX_PIN 17
#define SERVO_BAUD 115200
#define SERVO_REPLY_TIMEOUT_MS 10   // library default is 100 ms per reply
#define SERVO_1_ID 2
#define SERVO_2_ID 1
#define SERVO_POS_MIN 0
#define SERVO_POS_MAX 1023
#define SERVO_MOVE_TIME 150         // "Time" argument of WritePos, as before

#define POSITION_READ_PERIOD_MS 50
#define I2C_SILENCE_RESET_MS 1000
#define STATUS_PRINT_PERIOD_MS 1000

#define CMD_TORQUE_OFF 0xFF
#define CMD_TORQUE_ON  0xFA
#define CMD_LASER_OFF  0xFB
#define CMD_KEEPALIVE  0xFC

// ---------------- State ----------------
HardwareSerial SerialServo(2);
SCSCL servos;

struct Message { uint8_t b[4]; };
static QueueHandle_t messageQueue;

static volatile uint32_t lastMessageMs = 0;
static volatile uint32_t messagesReceived = 0;
static volatile uint32_t badMessages = 0;
static volatile uint32_t messagesDropped = 0;

static uint32_t moves = 0;
static uint32_t moveFailures = 0;
static uint32_t readFailures = 0;
static uint32_t wireResets = 0;
static int lastPos1 = -1;
static int lastPos2 = -1;
static bool torqueOn = true;
static uint32_t activityLedOffMs = 0;

// ---------------- I2C callbacks (keep these short) ----------------
static void onReceive(int len) {
  lastMessageMs = millis();
  if (len != 4) {
    while (Wire.available()) Wire.read();
    badMessages++;
    return;
  }
  Message m;
  for (int i = 0; i < 4; i++) m.b[i] = Wire.read();
  messagesReceived++;
  if (xQueueSend(messageQueue, &m, 0) != pdTRUE) messagesDropped++;
}

static void startI2C() {
  Wire.onReceive(onReceive);
  Wire.begin((uint8_t)I2C_DEV_ADDR, SDA_PIN, SCL_PIN, 100000);
  uint8_t none[4] = {0xFF, 0xFF, 0xFF, 0xFF};
  Wire.slaveWrite(none, sizeof(none));
}

// ---------------- Servo helpers (called from loop only) ----------------
static void setLaser(bool on) {
#if LASER_PIN >= 0
  digitalWrite(LASER_PIN, on ? HIGH : LOW);
#else
  (void)on;
#endif
}

static uint16_t clampPos(uint16_t p) {
  if (p < SERVO_POS_MIN) return SERVO_POS_MIN;
  if (p > SERVO_POS_MAX) return SERVO_POS_MAX;
  return p;
}

static void moveServos(uint16_t p1, uint16_t p2) {
  p1 = clampPos(p1);
  p2 = clampPos(p2);
  if (!servos.WritePos(SERVO_1_ID, p1, SERVO_MOVE_TIME, 0)) moveFailures++;
  if (!servos.WritePos(SERVO_2_ID, p2, SERVO_MOVE_TIME, 0)) moveFailures++;
  moves++;
  setLaser(true);
  digitalWrite(ACTIVITY_LED_PIN, HIGH);
  activityLedOffMs = millis() + 1000;
}

static void setTorque(bool on) {
  servos.EnableTorque(0xFE, on ? 1 : 0);  // broadcast: servos do not reply
  torqueOn = on;
}

// Read both positions and preload them as the reply to the Pico's next read.
static void refreshPositionReply() {
  int p1 = servos.ReadPos(SERVO_1_ID);
  int p2 = servos.ReadPos(SERVO_2_ID);
  if (p1 < 0) readFailures++;
  if (p2 < 0) readFailures++;
  lastPos1 = p1;
  lastPos2 = p2;
  uint16_t r1 = p1 < 0 ? 0xFFFF : (uint16_t)p1;
  uint16_t r2 = p2 < 0 ? 0xFFFF : (uint16_t)p2;
  uint8_t reply[4] = {(uint8_t)(r1 >> 8), (uint8_t)r1, (uint8_t)(r2 >> 8), (uint8_t)r2};
  Wire.slaveWrite(reply, sizeof(reply));
}

// ---------------- Arduino ----------------
void setup() {
  Serial.begin(115200);
  pinMode(ACTIVITY_LED_PIN, OUTPUT);
#if LASER_PIN >= 0
  pinMode(LASER_PIN, OUTPUT);
  digitalWrite(LASER_PIN, LOW);
#endif

  SerialServo.begin(SERVO_BAUD, SERIAL_8N1, SERVO_RX_PIN, SERVO_TX_PIN);
  servos.pSerial = &SerialServo;
  servos.IOTimeOut = SERVO_REPLY_TIMEOUT_MS;

  messageQueue = xQueueCreate(16, sizeof(Message));
  startI2C();
  lastMessageMs = millis();
  Serial.println("ODEER ESP32 servo controller started");
}

void loop() {
  // 1. Handle everything the Pico sent. Consecutive moves are merged so that
  //    only the newest position is sent to the servos.
  Message m;
  bool havePos = false;
  uint16_t p1 = 0, p2 = 0;
  while (xQueueReceive(messageQueue, &m, 0) == pdTRUE) {
    uint8_t c = m.b[0];
    if (c == CMD_KEEPALIVE) continue;
    if (c == CMD_TORQUE_OFF || c == CMD_TORQUE_ON || c == CMD_LASER_OFF) {
      if (havePos) { moveServos(p1, p2); havePos = false; }
      if (c == CMD_TORQUE_OFF) setTorque(false);
      else if (c == CMD_TORQUE_ON) setTorque(true);
      else setLaser(false);
      continue;
    }
    p1 = (uint16_t)(m.b[0] << 8 | m.b[1]);
    p2 = (uint16_t)(m.b[2] << 8 | m.b[3]);
    havePos = true;
  }
  if (havePos) moveServos(p1, p2);

  uint32_t now = millis();

  // 2. Keep the position reply fresh for the Pico's calibration reads.
  static uint32_t lastRead = 0;
  if (now - lastRead >= POSITION_READ_PERIOD_MS) {
    lastRead = now;
    refreshPositionReply();
  }

  // 3. Restart I2C if the Pico has been silent (it normally sends every frame).
  if (now - lastMessageMs > I2C_SILENCE_RESET_MS) {
    Wire.end();
    startI2C();
    wireResets++;
    lastMessageMs = now;
  }

  if (activityLedOffMs && (int32_t)(now - activityLedOffMs) >= 0) {
    digitalWrite(ACTIVITY_LED_PIN, LOW);
    activityLedOffMs = 0;
  }

 

  delay(1);
}
