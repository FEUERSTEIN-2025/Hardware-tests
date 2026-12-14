#define IR_LED_PIN 9
#define IR_RECEIVER_PIN 3

volatile unsigned long lastPulseTime = 0;
bool beamDetected = false;

void irInterrupt();

void setup() {
  Serial.begin(9600);

  pinMode(IR_LED_PIN, OUTPUT);
  pinMode(IR_RECEIVER_PIN, INPUT);

  // Timer1 configuré
  TCCR1A = 0;
  TCCR1B = _BV(WGM12) | _BV(CS10);
  OCR1A = 210;

  attachInterrupt(digitalPinToInterrupt(IR_RECEIVER_PIN), irInterrupt, FALLING);

  Serial.println("Systeme pret");
}

void loop() {

  // 🔴 BURST IR (court)
  TCCR1A = _BV(COM1A0);   // ON (38 kHz)
  delayMicroseconds(600); // ~0.6 ms

  TCCR1A = 0;             // OFF
  digitalWrite(IR_LED_PIN, LOW);
  delay(20);              // pause longue

  // 🧠 Analyse plus robuste
  if (millis() - lastPulseTime < 200) {   // tolérance ↑
    if (!beamDetected) {
      Serial.println("🟢 Faisceau DETECTÉ");
      beamDetected = true;
    }
  } else {
    if (beamDetected) {
      Serial.println("🔴 Faisceau COUPÉ");
      beamDetected = false;
    }
  }
}

void irInterrupt() {
  lastPulseTime = millis();
}