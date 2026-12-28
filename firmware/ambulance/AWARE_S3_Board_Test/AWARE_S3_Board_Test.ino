// AWARE — ESP32-S3 board test
// Proves: board + IDE settings + USB-UART upload + Serial Monitor all work.
// Blinks the IO2 LED (GPIO 2) once a second and prints to Serial at 115200.

void setup() {
  Serial.begin(115200);
  pinMode(2, OUTPUT);          // IO2 LED on this board
  delay(500);
  Serial.println("AWARE S3 board test - board is alive");
}

void loop() {
  digitalWrite(2, HIGH);
  Serial.println("LED ON");
  delay(1000);
  digitalWrite(2, LOW);
  Serial.println("LED OFF");
  delay(1000);
}
