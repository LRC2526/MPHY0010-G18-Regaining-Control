/*
  EMG Mouse - Final: Five Channel Control
  Group 18 (Design Skills 2, Scenario 4)

  A0 - Upper trapezius (pars descendens):        LEFT CLICK (shrug)
  A1 - Flexor carpi radialis (FCR):              LEFT  (wrist flexion)
  A2 - Extensor carpi radialis longus (ECRL):    RIGHT (wrist extension)
  A3 - Biceps brachii:                           UP
  A4 - Triceps brachii (long head):              DOWN

  Built from our tested sketches:
    click.ino     (Demo 1) -> A0 click logic and thresholds
    upanddown.ino (Demo 2) -> A3/A4 thresholds, now on the real y-axis
    leftright.ino          -> A1/A2 thresholds

  Connections: each board TP6 -> its pin, all board COM -> Arduino GND
  Serial Monitor (115200): '1' to enable mouse control, '0' to disable
  Mouse control is disabled by default (LED on = enabled).
*/

#include <Mouse.h>0


// ---- Click channel (Demo 1 logic, thresholds re-measured 18 Dec) ----
const byte  CLICK_PIN = A0;
const float CLICK_ON = 0.42, CLICK_OFF = 0.35;   // rest 0.3, shrug 0.5
const unsigned long CLICK_MIN_ON_MS = 40;   // reject short spikes
const unsigned long REFRACT_MS      = 300;  // min time between clicks
const unsigned long RELAX_MS        = 400;  // must relax before next click

// ---- Movement channels: LEFT, RIGHT, UP, DOWN ----
const byte  MOVE_PIN[4] = {A1,   A2,   A3,   A4  };
const float MOVE_ON[4]  = {0.16, 0.19, 0.50, 0.20};   // L, R, UP, DOWN
const float MOVE_OFF[4] = {0.14, 0.15, 0.42, 0.1};   // rest: 0.12, 0.12, 0.3, 0
// Left/right were tuned with light smoothing (3 reads, no EMA);
// click and up/down were tuned with 10 reads + EMA 0.6. Keep each as tested.
const byte  MOVE_READS[4] = {3,   3,   10,  10 };
const float MOVE_ALPHA[4] = {1.0, 1.0, 0.6, 0.6};
const unsigned long MOVE_MIN_ON_MS = 20;

const float CLICK_ALPHA = 0.6;              // click smoothing (Demo 1)
const float RAIL_V = 4.5;                   // above this = wiring fault, ignored
const int   MOVE_PX = 6;                    // cursor movement per step
const unsigned long MOVE_MS  = 10;          // min time between movements
const unsigned long PRINT_MS = 50;          // Serial Plotter update (20 Hz)
const unsigned long START_DELAY_MS = 3000;  // time to grab the port after reset

float clickV = 0;
bool  mouseOn = false;
bool  clickActive = false, armed = true;
unsigned long clickSince = 0, lastClick = 0, belowSince = 0;

float moveV[4] = {0, 0, 0, 0};
bool  moveOn[4] = {false, false, false, false};
unsigned long moveSince[4] = {0, 0, 0, 0};
unsigned long lastMove = 0, lastPrint = 0;

// Average n ADC readings and convert to voltage
float readVolts(byte p, byte n){ long s=0; for(byte i=0;i<n;i++) s+=analogRead(p); return (float)s/n*5.0/1023.0; }

// Hysteresis: must stay above ON for MOVE_MIN_ON_MS, stops below OFF
bool hyst(float v, bool on, unsigned long &since, float onV, float offV){
  unsigned long t = millis();
  if(v > RAIL_V){ since = 0; return false; }   // stuck at 5 V: never move
  if(!on){
    if(v > onV){ if(!since) since = t; if(t - since >= MOVE_MIN_ON_MS) return true; }
    else since = 0;
    return false;
  }
  if(v < offV){ since = 0; return false; }
  return true;
}

void setup(){
  pinMode(LED_BUILTIN, OUTPUT);
  // Blink during the start-up delay so the board can be re-programmed easily
  for(unsigned long t0 = millis(); millis() - t0 < START_DELAY_MS; ){
    digitalWrite(LED_BUILTIN, (millis() / 250) % 2);
  }
  digitalWrite(LED_BUILTIN, LOW);
  Serial.begin(115200);
  Mouse.begin();
}

void loop(){
  unsigned long now = millis();

  // 1. Enable or disable mouse control via Serial Monitor
  while(Serial.available()){
    char c = Serial.read();
    if(c == '1') mouseOn = true;
    if(c == '0') mouseOn = false;
  }
  digitalWrite(LED_BUILTIN, mouseOn);

  // 2. Read and smooth all five channels
  clickV = CLICK_ALPHA*readVolts(CLICK_PIN, 10) + (1-CLICK_ALPHA)*clickV;
  for(int i=0;i<4;i++){
    moveV[i]  = MOVE_ALPHA[i]*readVolts(MOVE_PIN[i], MOVE_READS[i]) + (1-MOVE_ALPHA[i])*moveV[i];
    moveOn[i] = hyst(moveV[i], moveOn[i], moveSince[i], MOVE_ON[i], MOVE_OFF[i]);
  }

  // 3. Click logic (Demo 1): one click per shrug, must relax before the next
  if(clickV < CLICK_OFF){ if(belowSince == 0) belowSince = now; }
  else belowSince = 0;
  if(!armed && belowSince && now - belowSince >= RELAX_MS) armed = true;

  if(!clickActive && clickV > CLICK_ON && clickV < RAIL_V) { clickActive = true; clickSince = now; }
  if(clickActive  && (clickV < CLICK_OFF || clickV > RAIL_V)) { clickActive = false; }

  if(clickActive && armed && now - clickSince >= CLICK_MIN_ON_MS && now - lastClick >= REFRACT_MS){
    if(mouseOn) Mouse.click(MOUSE_LEFT);
    armed = false;
    lastClick = now;
  }

  // 4. Movement: on each axis the muscle further above its ON threshold wins
  int dx = 0, dy = 0;
  if(moveOn[0] && moveOn[1]) dx = (moveV[0]-MOVE_ON[0] > moveV[1]-MOVE_ON[1]) ? -MOVE_PX : MOVE_PX;
  else if(moveOn[0]) dx = -MOVE_PX;   // FCR: LEFT
  else if(moveOn[1]) dx =  MOVE_PX;   // ECRL: RIGHT

  if(moveOn[2] && moveOn[3]) dy = (moveV[2]-MOVE_ON[2] > moveV[3]-MOVE_ON[3]) ? -MOVE_PX : MOVE_PX;
  else if(moveOn[2]) dy = -MOVE_PX;   // Biceps: UP (screen y is negative upwards)
  else if(moveOn[3]) dy =  MOVE_PX;   // Triceps: DOWN

  if(mouseOn && (dx || dy) && now - lastMove >= MOVE_MS){ Mouse.move(dx, dy, 0); lastMove = now; }

  // 5. Serial Plotter: all five envelopes, every PRINT_MS
  if(now - lastPrint >= PRINT_MS){
    lastPrint = now;
    Serial.print("CLICK:");  Serial.print(clickV, 3);
    Serial.print(" LEFT:");  Serial.print(moveV[0], 3);
    Serial.print(" RIGHT:"); Serial.print(moveV[1], 3);
    Serial.print(" UP:");    Serial.print(moveV[2], 3);
    Serial.print(" DOWN:");  Serial.print(moveV[3], 3);
    Serial.print(" mouse:"); Serial.println(mouseOn ? 1 : 0);
  }

  delay(2);
}
