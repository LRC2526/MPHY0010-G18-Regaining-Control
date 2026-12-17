/*
  EMG Mouse - Final Demo (Stage 1): Click and Up/Down
  Group 18 (Design Skills 2, Scenario 4)

  We combined the click control from Demo 1 with the two
  movement channels from Demo 2.

  In Demo 2, we temporarily mapped up/down to left/right
  for game testing. Here we changed it back to the y-axis.

  A0 - Upper trapezius (pars descendens): Left click
  A3 - Biceps brachii: UP
  A4 - Triceps brachii (long head): DOWN

  The remaining two channels (A1 and A2) will be added
  after testing their individual circuit outputs.

  Connections:
  TP6 from each circuit -> corresponding Arduino analogue pin
  Circuit COM -> Arduino GND

  Serial Monitor: '1' to enable mouse control, '0' to disable
  Baud rate: 115200
*/

#include <Mouse.h>

// Click thresholds and timing kept from Demo 1
const byte  CLICK_PIN = A0;
const float CLICK_ON = 0.08, CLICK_OFF = 0.055;
const unsigned long CLICK_MIN_ON_MS = 40;   // Ignore short spikes
const unsigned long REFRACT_MS      = 300;  // Minimum interval between clicks
const unsigned long RELAX_MS        = 400;  // Relaxation time before the next click

// Same activation thresholds as Demo 2
const byte  PIN_UP = A3, PIN_DN = A4;
const float UP_ON = 0.20, UP_OFF = 0.10;
const float DN_ON = 0.20, DN_OFF = 0.05;
const unsigned long MOVE_MIN_ON_MS = 20;

const int   MOVE_PX = 6;            // Cursor movement per step
const unsigned long MOVE_MS = 10;   // Minimum interval between movements
const float ALPHA = 0.6;            // Smoothing factor

float clickV = 0, fUp = 0, fDn = 0;
bool  mouseOn = false;              // Mouse control disabled by default
bool  clickActive = false, armed = true;
bool  upOn = false, dnOn = false;
unsigned long clickSince = 0, lastClick = 0, belowSince = 0;
unsigned long upSince = 0, dnSince = 0, lastMove = 0;

// Average 10 ADC readings and convert to voltage
float readVolts(byte p){ long s=0; for(int i=0;i<10;i++) s+=analogRead(p); return s/10.0*5.0/1023.0; }

// Use separate ON and OFF thresholds to reduce unwanted switching
// The signal needs to stay above the ON threshold for at least 20 ms
bool hyst(float v, bool on, unsigned long &since, float onV, float offV){
  unsigned long t = millis();
  if(!on){
    if(v > onV){ if(!since) since = t; if(t - since >= MOVE_MIN_ON_MS) return true; }
    else since = 0;
    return false;
  }
  if(v < offV){ since = 0; return false; }
  return true;
}

void setup(){ Serial.begin(115200); Mouse.begin(); pinMode(LED_BUILTIN, OUTPUT); }

void loop(){
  unsigned long now = millis();

  // Enable or disable mouse control via Serial Monitor
  while(Serial.available()){ char c = Serial.read(); if(c=='1') mouseOn = true; if(c=='0') mouseOn = false; }
  digitalWrite(LED_BUILTIN, mouseOn);   // LED on when mouse control is enabled

  // Apply exponential smoothing to all three EMG envelopes
  clickV = ALPHA*readVolts(CLICK_PIN) + (1-ALPHA)*clickV;
  fUp    = ALPHA*readVolts(PIN_UP)    + (1-ALPHA)*fUp;
  fDn    = ALPHA*readVolts(PIN_DN)    + (1-ALPHA)*fDn;

  // Check whether the shoulder has relaxed for long enough
  // This prevents multiple clicks from one sustained shrug
  if(clickV < CLICK_OFF){ if(belowSince == 0) belowSince = now; }
  else belowSince = 0;
  if(!armed && belowSince && now - belowSince >= RELAX_MS) armed = true;

  // Detect shoulder activation
  if(!clickActive && clickV > CLICK_ON)  { clickActive = true; clickSince = now; }
  if(clickActive  && clickV < CLICK_OFF) { clickActive = false; }

  // Register a left click once the timing conditions are met
  if(clickActive && armed && now - clickSince >= CLICK_MIN_ON_MS && now - lastClick >= REFRACT_MS){
    if(mouseOn) Mouse.click(MOUSE_LEFT);
    armed = false;
    lastClick = now;
  }

  // Check activation of the biceps and triceps
  upOn = hyst(fUp, upOn, upSince, UP_ON, UP_OFF);
  dnOn = hyst(fDn, dnOn, dnSince, DN_ON, DN_OFF);

  // If both muscles are active, compare their signals relative to the ON thresholds
  int dy = 0;
  if(upOn && dnOn) dy = (fUp - UP_ON > fDn - DN_ON) ? -MOVE_PX : MOVE_PX;
  else if(upOn)    dy = -MOVE_PX;   // Biceps: UP
  else if(dnOn)    dy =  MOVE_PX;   // Triceps long head: DOWN

  // Changed from x-axis to y-axis after Demo 2
  if(mouseOn && dy && now - lastMove >= MOVE_MS){ Mouse.move(0, dy, 0); lastMove = now; }

  // Monitor all three channels together in Serial Plotter
  Serial.print("CLICK:"); Serial.print(clickV, 3);
  Serial.print(" UP:");   Serial.print(fUp, 3);
  Serial.print(" DOWN:"); Serial.println(fDn, 3);

  delay(5);
}
