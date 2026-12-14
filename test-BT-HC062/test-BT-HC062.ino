#include <SoftwareSerial.h>
#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>
#define BT_RX A0  // RX Arduino (connecté au TX du HC-06)
#define BT_TX A1  // TX Arduino (connecté au RX du HC-06)
SoftwareSerial hc06(BT_TX, BT_RX);

const int ledPin = 13;

String receivedData = "";
void setup() {
  pinMode(ledPin, OUTPUT);
  Serial.begin(9600);
  Serial.println("Enter AT Commands:");

  hc06.begin(9600);
}

void loop() {
  if (hc06.available()) {
    char c = hc06.read();

    if (c == '\n') {
      processCommand(receivedData);
      receivedData = "";
    } else {
      receivedData += c;
      if (c == '1') {
        digitalWrite(ledPin, HIGH);
        Serial.println("LED ON");
      }
      if (c == '0') {
        digitalWrite(ledPin, LOW);
        Serial.println("LED OFF");
      }
    }

    Serial.write(c);
  }
  if (Serial.available()) {
    hc06.write(Serial.read());
  }
}

void processCommand(String cmd) {

  cmd.trim();  // retire espaces / \r

  Serial.print("Reçu: ");
  Serial.println(cmd);

  if (cmd == "1") {
    digitalWrite(ledPin, HIGH);
    Serial.println("LED ON");
  }

  else if (cmd == "0") {
    digitalWrite(ledPin, LOW);
    Serial.println("LED OFF");
  }
}