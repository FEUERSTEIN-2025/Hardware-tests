#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>
#include <SoftwareSerial.h>


#define CE 8
#define CSN 10

#define BT_RX A0  // RX Arduino (connecté au TX du HC-06)
#define BT_TX A1  // TX Arduino (connecté au RX du HC-06)
SoftwareSerial hc06(BT_TX, BT_RX);

RF24 radio(CE, CSN);

const byte address[6] = "00001";

String receivedData = "";

#define LED_R 3
#define LED_G 5
#define LED_B 6
#define BUZZER 9

void setColor(bool r, bool g, bool b) {
  digitalWrite(LED_R, !r);
  digitalWrite(LED_G, !g);
  digitalWrite(LED_B, !b);
}

void setup()
{
  Serial.begin(9600);

pinMode(BUZZER, OUTPUT);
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
  tone(9, 262, 1000);  // DO (C4) = 262 Hz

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

  hc06.begin(9600);
}

void loop()
{
  if (Serial.available())
  {
    char c = Serial.read();

    if (c == '\n') 
    {
      processCommand(receivedData);
      receivedData = "";
    } 
    else 
    {
      receivedData += c;
      switch (c)
      {
        case '1':
          setColor(HIGH,HIGH,HIGH);
          Serial.println("LED ON");
          break;
        case '0':
          setColor(0,0,0);
          Serial.println("LED W ON");
          break;
        case 'R':
          setColor(1,0,0);
          Serial.println("LED R ON");
          break;
        case 'G':
          setColor(0,1,0);
          Serial.println("LED G ON");
          break;
        case 'B':
          setColor(0,0,1);
          Serial.println("LED B ON");
          break;
      }
      
    }
    
    bool radioOk = radio.write(&c, sizeof(c));

    Serial.print("Envoye : ");
    Serial.print(c);

    if (radioOk) {
      Serial.println("  OK");
    } else {
      Serial.println("  ECHEC");
    }
  }


  if (hc06.available()) {
    char c = hc06.read();

    if (c == '\n') 
    {
      processCommand(receivedData);
      receivedData = "";
    } 
    else 
    {
      receivedData += c;
      switch (c)
      {
        case '1':
          setColor(HIGH,HIGH,HIGH);
          Serial.println("LED ON");
          break;
        case '0':
          setColor(0,0,0);
          Serial.println("LED W ON");
          break;
        case 'R':
          setColor(1,0,0);
          Serial.println("LED R ON");
          break;
        case 'G':
          setColor(0,1,0);
          Serial.println("LED G ON");
          break;
        case 'B':
          setColor(0,0,1);
          Serial.println("LED B ON");
          break;
      }
      
    }

    Serial.write(c);

    bool radioOk = radio.write(&c, sizeof(c));

    Serial.print("Envoye : ");
    Serial.print(c);

    if (radioOk) {
      Serial.println("  OK");
    } else {
      Serial.println("  ECHEC");
    }
  }



}


void processCommand(String cmd) {

  cmd.trim();  // retire espaces / \r

  Serial.print("Reçu: ");
  Serial.println(cmd);

  if (cmd == "1") {
    setColor(HIGH,HIGH,HIGH);
    Serial.println("LED ON");
  }

  else if (cmd == "0") {
    setColor(LOW,LOW,LOW);
    Serial.println("LED OFF");
  }
}