#include <MD_MAX72xx.h>
#include <SPI.h>

// Change FC16_HW to GENERIC_HW or PAROLA_HW if your matrix orientation looks flipped
#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES 1

// DIN = 11, CLK = 13, CS = 10
#define DATA_PIN 11
#define CLK_PIN  13
#define CS_PIN   10

MD_MAX72XX mx = MD_MAX72XX(HARDWARE_TYPE, DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);

const int PULSE_PIN = A0;
int threshold = 550;
const int FINGER_MIN_SIGNAL = 300;          // Minimum reading when a finger is on the sensor
const unsigned long STEP_INTERVAL_MS = 260;  // Slow animation speed (260ms per step)

unsigned long lastBeatTime = 0;
unsigned long lastStepTime = 0;
int bpm = 0;
bool beatDetected = false;
bool animationStarted = false; // Once true after first detected BPM, stays running continuously
uint8_t animStep = 0;          // 0: Small -> 1: Medium -> 2: Large -> 3: Medium

const uint8_t HEART_SMALL[8] = {
  0b00000000,
  0b00000000,
  0b00100100,
  0b00111100,
  0b00011000,
  0b00000000,
  0b00000000,
  0b00000000
};

const uint8_t HEART_MEDIUM[8] = {
  0b00000000,
  0b00000000,
  0b01100110,
  0b01111110,
  0b01111110,
  0b00111100,
  0b00011000,
  0b00000000
};

const uint8_t HEART_LARGE[8] = {
  0b00000000,
  0b01100110,
  0b11111111,
  0b11111111,
  0b11111111,
  0b01111110,
  0b00111100,
  0b00011000
};

void drawBitmap(const uint8_t rows[8]) {
  mx.control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  mx.clear();
  for (uint8_t row = 0; row < 8; row++) {
    for (uint8_t col = 0; col < 8; col++) {
      bool on = (rows[row] >> (7 - col)) & 0x01;
      mx.setPoint(row, col, on);
    }
  }
  mx.control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
}

void clearMatrix() {
  mx.control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  mx.clear();
  mx.control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
}

void updateSlowHeartAnimation(unsigned long now) {
  mx.control(MD_MAX72XX::SHUTDOWN, MD_MAX72XX::OFF);
  mx.control(MD_MAX72XX::INTENSITY, 8);

  if (now - lastStepTime < STEP_INTERVAL_MS) {
    return;
  }
  lastStepTime = now;

  switch (animStep) {
    case 0:
      drawBitmap(HEART_SMALL);
      break;
    case 1:
      drawBitmap(HEART_MEDIUM);
      break;
    case 2:
      drawBitmap(HEART_LARGE);
      break;
    case 3:
    default:
      drawBitmap(HEART_MEDIUM);
      break;
  }

  animStep = (animStep + 1) % 4;
}

void setup() {
  Serial.begin(9600);
  mx.begin();
  mx.control(MD_MAX72XX::INTENSITY, 8);
  clearMatrix();
}

void loop() {
  int signal = analogRead(PULSE_PIN);
  unsigned long now = millis();

  bool fingerPresent = (signal >= FINGER_MIN_SIGNAL);

  // Detect a pulse beat when a finger is on the sensor
  if (fingerPresent && signal > threshold && !beatDetected && (now - lastBeatTime > 300)) {
    beatDetected = true;

    if (lastBeatTime > 0) {
      unsigned long ibi = now - lastBeatTime;
      int calculatedBpm = 60000 / ibi;
      if (calculatedBpm >= 45 && calculatedBpm <= 180) {
        bpm = calculatedBpm;
      } else if (bpm == 0) {
        bpm = 72;
      }
    } else {
      bpm = 72;
    }

    lastBeatTime = now;
    animationStarted = true;

    Serial.print("BPM:");
    Serial.println(bpm);
  }

  if (signal < threshold - 40) {
    beatDetected = false;
  }

  // Run continuously once a BPM has been detected
  if (animationStarted) {
    updateSlowHeartAnimation(now);
  }
}
