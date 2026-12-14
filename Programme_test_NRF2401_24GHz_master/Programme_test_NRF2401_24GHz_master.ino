#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>
#define LED_R 3
#define LED_G 5
#define LED_B 6
RF24 radio(9, 10);  // CE, CSN

const byte address[6] = "00001";

void setColor(bool r, bool g, bool b) {
  digitalWrite(LED_R, !r);
  digitalWrite(LED_G, !g);
  digitalWrite(LED_B, !b);
}
void setup() {
  Serial.begin(115200);

  pinMode(LED_R, OUTPUT);
  pinMode(LED_G, OUTPUT);
  pinMode(LED_B, OUTPUT);
  pinMode(4,OUTPUT);

  digitalWrite (4,HIGH);
  setColor(LOW, LOW, LOW);
  delay(1000);
  setColor(HIGH, LOW, LOW);
  delay(1000);
  setColor(LOW, HIGH, LOW);
  delay(1000);
  setColor(LOW, LOW, HIGH);
  delay(1000);
  setColor(LOW, LOW, LOW);
  delay(1000);
  

  Serial.println("Initialisation radio...");

  if (!radio.begin()) {
    Serial.println("ERREUR : NRF24 non detecte !");
    //while (1);
  }

  radio.setPALevel(RF24_PA_LOW);
  radio.setDataRate(RF24_1MBPS);
  radio.openWritingPipe(address);
  radio.stopListening();

  Serial.println("NRF24 OK - Mode EMETTEUR");
  Serial.println("Tapez un caractere (R, G, B...)");
  Serial.println("Or enter AT Commands:");
}

void loop() {
  const char message[] = "HELLO";
  bool ok = radio.write(&message, sizeof(message));

  if (ok) {
    Serial.println("Message envoye");
  } else {
    Serial.println("Echec envoi");
  }

  delay(1000);
}