// ===== Test Capteur Ultrason HC-SR04 =====

#define TRIG_PIN 7
#define ECHO_PIN 2

void setup() {
  Serial.begin(9600);
  
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  Serial.println("Test capteur ultrason...");
}

void loop() {

  long duration;
  float distance;

  // Assure TRIG à LOW
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  // Envoi impulsion 10µs
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // Lecture durée écho
  duration = pulseIn(ECHO_PIN, HIGH);

  // Conversion en distance (cm)
  distance = duration * 0.0343 / 2;

  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  delay(500);
}