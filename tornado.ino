#include <SoftwareSerial.h>
#include <DFRobotDFPlayerMini.h>

// -------- PINS --------
const int BUTTON_PIN = 2;   // button between D2 and GND
const int MOTOR_PIN  = 9;   // D9 -> 1k -> 2N2222A base
const int LED_PIN    = 6;   // D6 -> 220 -> LED -> GND

// DFPlayer: DF TX -> D11, DF RX <- D10 (through ~1k resistor)
SoftwareSerial dfSerial(11, 10); // (RX, TX)
DFRobotDFPlayerMini dfPlayer;

bool dfOk = false;

// Debounce state
bool stableBtn = HIGH;      // stable debounced reading
bool lastStableBtn = HIGH;  // previous stable reading
bool lastRawBtn = HIGH;     // last raw reading from pin
unsigned long lastChangeMs = 0;
const unsigned long DEBOUNCE_MS = 50;

// Toggle state
bool running = false;

void setOutputs(bool on) {
  digitalWrite(MOTOR_PIN, on ? HIGH : LOW);
  digitalWrite(LED_PIN,   on ? HIGH : LOW);
}

void setup() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(MOTOR_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);

  setOutputs(false);

  // Optional debug (uncomment if you want to see what's happening)
  // Serial.begin(9600);
  // Serial.println("BOOT");

  dfSerial.begin(9600);

  // Try DFPlayer init, but don't depend on it for motor/LED toggling
  if (dfPlayer.begin(dfSerial)) {
    dfOk = true;
    dfPlayer.volume(25); // 0-30
    // Serial.println("DF OK");
  } else {
    dfOk = false;
    // Serial.println("DF FAIL (wiring/SD) - motor/LED should still toggle");
  }
}

void loop() {
  unsigned long now = millis();

  // ---- debounce button ----
  bool raw = digitalRead(BUTTON_PIN);

  if (raw != lastRawBtn) {
    lastRawBtn = raw;
    lastChangeMs = now;
  }

  if (now - lastChangeMs >= DEBOUNCE_MS) {
    stableBtn = raw;
  }

  // ---- detect a PRESS event (stable HIGH -> stable LOW) ----
  if (lastStableBtn == HIGH && stableBtn == LOW) {
    running = !running;     // toggle

    setOutputs(running);

    if (dfOk) {
      if (running) dfPlayer.loop(1);  // loops 0001.mp3
      else dfPlayer.stop();
    }

    // Serial.println(running ? "ON" : "OFF");
  }

  lastStableBtn = stableBtn;
}