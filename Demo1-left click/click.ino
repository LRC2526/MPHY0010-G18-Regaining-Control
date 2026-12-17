/*
  EMG Mouse - Demo 1: Shrug to Click
  Group 18 (Design Skills 2, Scenario 4)

  Electrode placement: Upper trapezius (M. trapezius pars descendens)

  A shoulder shrug is used to trigger a left mouse click.
  The muscle needs to relax before another click can be registered.

  Connections:
  TP6 (envelope output) -> A0
  Circuit COM -> Arduino GND

  Serial Monitor: '1' to enable mouse control, '0' to disable
  Mouse control is disabled by default.
*/

#include <Mouse.h>

const byte EMG_PIN = A0;

// Thresholds based on our Serial Plotter readings
// Resting: 0.04-0.05 V
// Shrugging: approx. 0.10-0.18 V
// Two separate thresholds to avoid repeated switching near the threshold
const float ON_V  = 0.08;
const float OFF_V = 0.055;

const bool DOUBLE_CLICK = false;        // Set to true for double click

// Timing values adjusted during testing
const unsigned long MIN_ON_MS  = 40;    // Minimum activation time to reject short spikes
const unsigned long REFRACT_MS = 300;   // Minimum interval between clicks
const unsigned long RELAX_MS   = 400;   // Relaxation time required before the next click

const float ALPHA = 0.6;                // Smoothing factor

float emgV = 0;
bool  mouseOn = false;                  // Enable/disable mouse control
bool  active = false;                   // Muscle activation detected
bool  armed  = true;                    // Ready for the next click
unsigned long onSince = 0, lastClick = 0, belowSince = 0;

// Average 10 ADC readings to reduce noise
float readVolts() {
  long s = 0;
  for (int i = 0; i < 10; i++) s += analogRead(EMG_PIN);
  return (s / 10.0) * 5.0 / 1023.0;     // Convert ADC reading to voltage
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(9600);
  Mouse.begin();
  emgV = readVolts();                   // Initialise with the first measured voltage
}

void loop() {
  unsigned long now = millis();

  // Enable or disable mouse control via Serial Monitor
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '1') mouseOn = true;
    if (c == '0') mouseOn = false;
  }

  // Exponential smoothing of the EMG envelope
  emgV = ALPHA * readVolts() + (1 - ALPHA) * emgV;

  // Check how long the signal stays below the OFF threshold
  // This prevents multiple clicks from a single sustained shrug
  if (emgV < OFF_V) { if (belowSince == 0) belowSince = now; }
  else belowSince = 0;
  if (!armed && belowSince && now - belowSince >= RELAX_MS) armed = true;

  // Detect muscle activation using hysteresis
  if (!active && emgV > ON_V)  { active = true; onSince = now; }
  if (active  && emgV < OFF_V) { active = false; }

  // Register a click once the activation and timing conditions are met
  if (active && armed && now - onSince >= MIN_ON_MS && now - lastClick >= REFRACT_MS) {
    if (mouseOn) {
      Mouse.click(MOUSE_LEFT);
      if (DOUBLE_CLICK) { delay(60); Mouse.click(MOUSE_LEFT); }
    }
    armed = false;
    lastClick = now;
  }

  // LED indicates muscle activation even when mouse control is disabled
  digitalWrite(LED_BUILTIN, active ? HIGH : LOW);

  // Display the EMG envelope and thresholds in Serial Plotter
  Serial.print("A0:");     Serial.print(emgV, 3);
  Serial.print(" ON:");    Serial.print(ON_V);
  Serial.print(" OFF:");   Serial.print(OFF_V);
  Serial.print(" mouse:"); Serial.println(mouseOn ? 1 : 0);

  delay(5);
}