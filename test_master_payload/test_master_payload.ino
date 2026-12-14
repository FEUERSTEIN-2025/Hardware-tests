/* Test master payload


Programme de test pour les markers

Ce programme destiné au module master envoie simplement une séqunece R, G, B, puis buzzer à l'esclave 1

*/

#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>

#define HEADER 0xAA
#define MARKER_ID 1

RF24 radio(8, 10);  // CE, CSN
const byte address[6] = "00001";

unsigned long lastSend = 0;
byte sequenceIndex = 0;

void sendSequence(byte r, byte g, byte b, byte note, uint16_t timeout)
{
  byte payload[32];
  byte index = 0;
  byte checksum = 0;

  payload[index++] = HEADER;
  checksum ^= HEADER;

  payload[index++] = 0x02; // TYPE Sequence
  checksum ^= 0x02;

  payload[index++] = 7; // LENGTH
  checksum ^= 7;

  payload[index++] = MARKER_ID;
  checksum ^= MARKER_ID;

  payload[index++] = r;
  checksum ^= r;

  payload[index++] = g;
  checksum ^= g;

  payload[index++] = b;
  checksum ^= b;

  payload[index++] = note;
  checksum ^= note;

  payload[index++] = lowByte(timeout);
  checksum ^= lowByte(timeout);

  payload[index++] = highByte(timeout);
  checksum ^= highByte(timeout);

  payload[index++] = checksum;

  // Remplissage à 32 octets
  while (index < 32)
    payload[index++] = 0;

 
  //radio.write(payload, sizeof(payload));
  int n=0;
  bool ok=false;
  n=0;
  radio.stopListening();
  //while(!ok)
  //{
    n++;
     
     ok = radio.write(payload, sizeof(payload));
     
    /*if (n>10)
    {
      ok=true;
    }*/

  //}

    if (ok)
    {
      Serial.println("--------------------------Envoi OK-----------------------");
      Serial.print(n);
      Serial.print(" sequences tried");
    }  
    else
      Serial.println("ECHEC envoi");
  //radio.startListening();

  //Serial.println("Sequence envoyee");
}

void setup()
{
  Serial.begin(115200);
  delay(1000);

  Serial.println("Init NRF24 MASTER");

  if (!radio.begin())
  {
    Serial.println("ERREUR NRF24");
    while (1);
  }

  radio.setPALevel(RF24_PA_LOW);
  radio.setDataRate(RF24_1MBPS);
  radio.openWritingPipe(address);
  radio.stopListening();

  radio.setChannel(76);            // canal fixe
  radio.setCRCLength(RF24_CRC_16); // CRC 16 bits
  radio.setAutoAck(true);
  radio.setRetries(5, 15);
  radio.setPayloadSize(32);

  Serial.println("NRF24 OK - Mode EMETTEUR");
}

void loop()
{
  if (millis() - lastSend > 2000)
  {
    lastSend = millis();

    switch(sequenceIndex)
    {
      case 0:
        Serial.println("Envoi VERT");
        sendSequence(0, 1, 0, 0, 100);

        
        break;

      case 1:
        Serial.println("Envoi ROUGE");
        sendSequence(1, 0, 0, 0, 100);
        break;

      case 2:
        Serial.println("Envoi VERT");
        sendSequence(0, 1, 0, 0, 100);
        break;

      case 3:
        Serial.println("Envoi NOTE");
        sendSequence(0, 0, 0, 60, 100);  // note 60 (exemple)
        break;
    }

    sequenceIndex++;
    if (sequenceIndex > 3)
      sequenceIndex = 0;
  }
}