#include <SoftwareSerial.h>
#include <DFRobotDFPlayerMini.h>

// ---- Pins ----
const int SWITCH_PIN = 2;   // jumper/switch to GND = ON
const int LED_PIN    = 6;   // D6 -> 220Ω -> LED -> GND
const int MOTOR_PIN  = 9;   // PWM pin; D9 -> 1k -> 2N2222A base

// DFPlayer: DF TX -> D11, DF RX <- D10 (through ~1k resistor)
SoftwareSerial dfSerial(11, 10); // (RX, TX)
DFRobotDFPlayerMini df;
bool dfOk = false;

// ---- TURNED UP SETTINGS ----
const int DF_VOLUME = 30;                 // MAX (0–30)
const unsigned long DF_BOOT_MS = 700;     // faster boot wait (was 1200)

const unsigned long MOTOR_START_DELAY_MS = 80; // start motor sooner (was 250)

// Ramp fast then full power
const unsigned long RAMP_STEP_MS = 10;    // faster ramp
const int RAMP_STEP = 20;                 // bigger steps
const int RAMP_TARGET_PWM = 255;          // ramp all the way up
const int MOTOR_RUN_PWM = 255;            // full power

bool lastOn = false;
unsigned long motorStartAt = 0;
unsigned long lastRampAt = 0;
int motorPwm = 0;

void motorOff() {
  motorPwm = 0;
  analogWrite(MOTOR_PIN, 0);
}

void setup() {
  pinMode(SWITCH_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  pinMode(MOTOR_PIN, OUTPUT);

  digitalWrite(LED_PIN, LOW);
  motorOff();

  dfSerial.begin(9600);
  delay(DF_BOOT_MS);

  if (df.begin(dfSerial)) {
    dfOk = true;
    df.volume(DF_VOLUME);
    df.loop(1); // loop 0001.mp3 forever on boot
  }
}

void loop() {
  unsigned long now = millis();
  bool on = (digitalRead(SWITCH_PIN) == LOW); // ON when grounded

  if (on && !lastOn) {
    // turned ON
    digitalWrite(LED_PIN, HIGH);
    motorStartAt = now + MOTOR_START_DELAY_MS;
    motorPwm = 0;
    analogWrite(MOTOR_PIN, 0);
    lastRampAt = now;
  }

  if (!on && lastOn) {
    // turned OFF
    digitalWrite(LED_PIN, LOW);
    motorOff();
  }

  if (on) {
    if (now < motorStartAt) {
      analogWrite(MOTOR_PIN, 0);
    } else {
      // ramp quickly to full
      if (motorPwm < RAMP_TARGET_PWM && (now - lastRampAt >= RAMP_STEP_MS)) {
        lastRampAt = now;
        motorPwm += RAMP_STEP;
        if (motorPwm > RAMP_TARGET_PWM) motorPwm = RAMP_TARGET_PWM;
        analogWrite(MOTOR_PIN, motorPwm);
      } else {
        // hold full
        analogWrite(MOTOR_PIN, MOTOR_RUN_PWM);
      }
    }
  }

  lastOn = on;
}