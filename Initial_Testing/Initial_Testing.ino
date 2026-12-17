/*
  Initial EMG Signal Testing
  Group 18 (Design Skills 2, Scenario 4)

  Used to check the circuit output through A0 and observe
  changes in the signal during muscle contraction and
  relaxation using the Arduino Serial Plotter.

  Baud rate: 115200
*/

void setup() {
  Serial.begin(115200);
}

void loop() {
  Serial.println(analogRead(A0));  // Display raw ADC readings
  delay(10);                      // Wait 10 ms between readings
}
