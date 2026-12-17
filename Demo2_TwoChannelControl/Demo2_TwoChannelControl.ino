/*
  EMG Mouse - Demo 2: Two Channel Control
  Group 18 (Design Skills 2, Scenario 4)

  A3 - Biceps brachii: UP
  A4 - Triceps brachii (long head): DOWN

  As there was no dedicated up/down game in the recommended
  test programmes, we temporarily mapped UP to LEFT and
  DOWN to RIGHT to test both channels using a left/right
  game, as suggested in Section 6.2 on Moodle.

  We kept the original variable names for the final
  five DOF implementation.

  Serial Monitor: '1' to enable mouse control, '0' to disable
  Baud rate: 115200
*/

#include <Mouse.h>

const byte PIN_UP = A3, PIN_DN = A4;

// Separate thresholds for the biceps and triceps long head
// Each ON threshold must be higher than its OFF threshold
float UP_ON = 0.20, UP_OFF = 0.10;
float DN_ON = 0.20, DN_OFF = 0.05;

const int MOVE_PX = 6;                  // Cursor movement per step
const unsigned long MOVE_MS = 10, MIN_ON_MS = 20;
const float ALPHA = 0.6;                // Smoothing factor

float fUp = 0, fDn = 0;
bool upOn = false, dnOn = false, mouseOn = false;
unsigned long upSince = 0, dnSince = 0, lastMove = 0;

// Average 10 ADC readings and convert to voltage
float readVolts(byte p){ long s=0; for(int i=0;i<10;i++) s+=analogRead(p); return s/10.0*5.0/1023.0; }

// Apply hysteresis to avoid repeated switching near the threshold
// The signal must stay above the ON threshold for at least 20 ms
bool hyst(float v, bool on, unsigned long &since, float onV, float offV){
  unsigned long t = millis();
  if(!on){
    if(v > onV){ if(!since) since = t; if(t - since >= MIN_ON_MS) return true; }
    else since = 0;
    return false;
  }

  // Stop movement once the signal drops below the OFF threshold
  if(v < offV){ since = 0; return false; }
  return true;
}

void setup(){ Serial.begin(115200); Mouse.begin(); pinMode(LED_BUILTIN, OUTPUT); }

void loop(){

  // Enable or disable mouse control via Serial Monitor
  if(Serial.available()){ char c = Serial.read(); if(c=='1') mouseOn = true; if(c=='0') mouseOn = false; }

  // LED indicates whether mouse control is enabled
  digitalWrite(LED_BUILTIN, mouseOn);

  // Apply exponential smoothing to both EMG envelopes
  fUp = ALPHA*readVolts(PIN_UP) + (1-ALPHA)*fUp;
  fDn = ALPHA*readVolts(PIN_DN) + (1-ALPHA)*fDn;

  // Check muscle activation for each channel
  upOn = hyst(fUp, upOn, upSince, UP_ON, UP_OFF);
  dnOn = hyst(fDn, dnOn, dnSince, DN_ON, DN_OFF);

  // Temporarily map vertical movement to horizontal movement for testing
  int dx = 0;
  if(upOn && dnOn){
    // If both muscles are active, compare how far each signal
    // exceeds its respective ON threshold
    dx = (fUp - UP_ON > fDn - DN_ON) ? -MOVE_PX : MOVE_PX;
  } else if(upOn){
    dx = -MOVE_PX;                        // Biceps: UP mapped to LEFT
  } else if(dnOn){
    dx =  MOVE_PX;                        // Triceps long head: DOWN mapped to RIGHT
  }

  // Use the x-axis for the left/right game
  // Allow at least 10 ms between movements
  if(mouseOn && dx && millis() - lastMove >= MOVE_MS){ Mouse.move(dx, 0, 0); lastMove = millis(); }

  // Display both EMG envelopes and ON thresholds in Serial Plotter
  Serial.print("UP:"); Serial.print(fUp, 3);
  Serial.print(" DOWN:"); Serial.print(fDn, 3);
  Serial.print(" UP_ON:"); Serial.print(UP_ON, 2);
  Serial.print(" DN_ON:"); Serial.println(DN_ON, 2);

  delay(10);                              // Wait 10 ms before the next loop
}
