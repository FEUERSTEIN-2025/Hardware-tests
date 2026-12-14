#define MARKER_ID 1
#define DEBUG 1

#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>

#define LED_R 3
#define LED_G 5
#define LED_B 6

#define TRIG_PIN 7
#define ECHO_PIN 2

#define HEADER 0xAA


#define DIST_THRESHOLD 10   // cm

#define MSG_SYNC 0x10
#define MSG_SYNC_RESP 0x11
#define MSG_ANS 0x12



#if DEBUG
  #define DBG_PRINT(...) Serial.print(__VA_ARGS__)
  #define DBG_PRINTLN(...) Serial.println(__VA_ARGS__)
#else
  #define //DBG_PRINT(...)
  #define //DBG_PRINTLN(...)
#endif


long t_sync=0;
enum RxState {
  WAIT_HEADER,
  WAIT_TYPE,
  WAIT_LENGTH,
  WAIT_DATA,
  WAIT_CHECKSUM
};

RxState state = WAIT_HEADER;

byte rxType;
byte rxLength;
byte rxBuffer[32];
byte rxIndex = 0;
byte checksum;

RF24 radio(9, 10);  // CE, CSN
const byte address[6] = "00001";
const byte address_tx[6] = "00001"; // master -> slave
const byte address_rx[6] = "00002"; // slave -> master

typedef struct {
  uint8_t R;
  uint8_t G;
  uint8_t B;
  uint8_t buzzerNote;
} MarkerState;

typedef struct {
  uint8_t markerState;
  bool goodAnswer;
  uint16_t timeout;
} Sequence;

MarkerState myMarkerState;
Sequence mySequence;

unsigned long lastHeartbeat = 0;
unsigned long lastReactionTime=0;

/// Données sur la séquence

unsigned long sequenceStartTime = 0;
uint16_t currentTimeout = 0;
bool sequenceActive = false;

long time_offset = 0;// Décalage pour démarrage des séquences 
unsigned long scheduledStartTime = 0;
uint8_t scheduledR = 0;
uint8_t scheduledG = 0;
uint8_t scheduledB = 0;
bool sequenceScheduled=false;

unsigned long t_header=0;

bool sync=false;
uint8_t sequence_num=-1;

enum GameState {INITIALIZATION, STARTED, PAUSE, END};
GameState gameState = INITIALIZATION;

inline void setColor_RGB_chars(uint8_t r, uint8_t g, uint8_t b) {
  analogWrite(LED_R,255-r);
  analogWrite(LED_G,255-g);
  analogWrite(LED_B,255-b);
}

inline void setColor(bool r, bool g, bool b) {
  digitalWrite(LED_R, !r);
  digitalWrite(LED_G, !g);
  digitalWrite(LED_B, !b);
}

inline void handleByte(byte b)
{
  #if DEBUG
  // //DBG_PRINT("RX Byte: 0x");
  // //DBG_PRINTLN(b, HEX);
  #endif

  switch(state)
  {
    case WAIT_HEADER:
      //t_sync=millis();
      t_header=millis();
      if (b == HEADER)
      {
        ////DBG_PRINTLN("HEADER detecte");
        state = WAIT_TYPE;
        checksum = b;
      }
      break;

    case WAIT_TYPE:
      rxType = b;
      checksum ^= b;
      ////DBG_PRINT("TYPE: 0x");
      ////DBG_PRINTLN(rxType, HEX);
      state = WAIT_LENGTH;
      break;

    case WAIT_LENGTH:
      rxLength = b;
      checksum ^= b;
      rxIndex = 0;

      ////DBG_PRINT("LONGUEUR: ");
      ////DBG_PRINTLN(rxLength);

      if (rxLength > 32) {
        //DBG_PRINTLN("ERREUR: longueur invalide");
        state = WAIT_HEADER;
      } else {
        state = WAIT_DATA;
      }
      break;

    case WAIT_DATA:
      rxBuffer[rxIndex++] = b;
      checksum ^= b;

      if (rxIndex >= rxLength)
      {
        ////DBG_PRINTLN("DATA recue");
        state = WAIT_CHECKSUM;
      }
      break;

    case WAIT_CHECKSUM:
      ////DBG_PRINT("CHECKSUM recu: 0x");
      ////DBG_PRINTLN(b, HEX);

      if (checksum == b)
      {
        ////DBG_PRINTLN("CHECKSUM OK");
        processPacket(rxType, rxBuffer, rxLength);

      }
      else
      {
        //DBG_PRINTLN("CHECKSUM ERREUR");
      }

      state = WAIT_HEADER;
      break;
    
  }
}

inline void processPacket(byte type, byte* data, byte length)
{
  ////DBG_PRINT("processPacket type: 0x");
  ////DBG_PRINTLN(type, HEX);

  if (type == 0x01)   // MarkerState
  { 
    byte id = data[0];

    //DBG_PRINT("MarkerState ID: ");
    //DBG_PRINTLN(id);

    if (id != MARKER_ID) {
      //DBG_PRINTLN("ID non correspondant");
      return;
    }

    myMarkerState.R = data[1];
    myMarkerState.G = data[2];
    myMarkerState.B = data[3];
    myMarkerState.buzzerNote = data[4];

    //DBG_PRINT("LED R:");
    //DBG_PRINT(myMarkerState.R);
    //DBG_PRINT(" G:");
    //DBG_PRINT(myMarkerState.G);
    //DBG_PRINT(" B:");
    //DBG_PRINTLN(myMarkerState.B);

    setColor(myMarkerState.R, myMarkerState.G, myMarkerState.B);
  }

  else if (type == 0x02)  // Sequence
  {
    byte id = data[0];

    //DBG_PRINT("MarkerState ID: ");
    //DBG_PRINTLN(id);

    if (id != MARKER_ID) return;

    byte r = data[1];
    byte g = data[2];
    byte b = data[3];
    byte note = data[4];
    uint16_t timeout = data[5] | (data[6] << 8);

    currentTimeout = timeout;
    
    unsigned long start_time;
    memcpy(&start_time, &data[7], 4);

    sequence_num = data[12]; // ❌ faux maintenant

    bool expectedAnswer = data[12];
    mySequence.goodAnswer = expectedAnswer;

    unsigned long local_target = start_time;

    scheduledStartTime = local_target;
    scheduledR = r;
    scheduledG = g;
    scheduledB = b;
    sequenceScheduled = true;
    lastReactionTime=0;
    gameState=STARTED;
    DBG_PRINTLN("=== Nouvelle Sequence ===");
    DBG_PRINTLN(sequence_num);
    /*
    DBG_PRINT("r=");
    DBG_PRINTLN(r);
    DBG_PRINT("g=");
    DBG_PRINTLN(g);
    DBG_PRINT("b=");
    DBG_PRINTLN(b);
*/
    //DBG_PRINT("Scheduled start time: ");
    //DBG_PRINTLN(scheduledStartTime);
    
    //DBG_PRINT("start time");
    //DBG_PRINTLN(start_time);
    
    //DBG_PRINT("Offset: ");
    //DBG_PRINTLN(time_offset);

    unsigned long t=millis();
    if (t>scheduledStartTime-t_sync)
    {
         //DBG_PRINT("t=");
         //DBG_PRINTLN(t);
         //DBG_PRINT("t_sync=");
         //DBG_PRINTLN(t_sync);
         
        //DBG_PRINTLN("Error: scheduled time too short");
    }
    
  }
  else if (type == MSG_ANS)
  {
    byte seq = data[0];

    //DBG_PRINT("REQ received for seq=");
    //DBG_PRINTLN(seq);

    // 👉 si la séquence correspond et qu'on a une réponse
    if (seq == sequence_num && !sequenceActive)
    {
      unsigned long reactionTime = lastReactionTime; // à stocker lors de la détection

      byte payload[32];
      byte index = 0;
      byte checksum = 0;

      payload[index++] = 0xAA; checksum ^= 0xAA;
      payload[index++] = 0xA1; checksum ^= 0xA1; // type réponse

      payload[index++] = MARKER_ID; checksum ^= MARKER_ID;
      payload[index++] = sequence_num; checksum ^= sequence_num;

      memcpy(&payload[index], &reactionTime, 4);
      for (int i = 0; i < 4; i++) checksum ^= payload[index + i];
      index += 4;

      payload[index++] = checksum;

      radio.stopListening();
      radio.write(payload, index);
      radio.startListening();
      if (reactionTime>0)
      {
        DBG_PRINTLN("Response sent for sequence ");
        DBG_PRINTLN(sequence_num);
      }
      
    }
  }
  else if (type == MSG_SYNC)
  {
    unsigned long t_master;
    memcpy(&t_master, data, 4);

    unsigned long t_slave = t_header;
    t_sync=t_master-t_header;

    unsigned long t_diff=millis();
    time_offset=t_master-t_header;
    //DBG_PRINT("t_diff= ");
    //DBG_PRINTLN(t_diff);
    //DBG_PRINT("t_header= ");
    //DBG_PRINTLN(t_header);
    
    /*
    //DBG_PRINTLN("SYNC reçu");
    //DBG_PRINT("offset= ");
    //DBG_PRINTLN(time_offset);
    //DBG_PRINT("tMaster= ");
    //DBG_PRINTLN(t_master);
    //DBG_PRINT("tSlave= ");
    //DBG_PRINTLN(t_slave);
*/
    byte payload[9];
    payload[0] = 0xAA;
    memcpy(&payload[1], &t_master, 4);
    memcpy(&payload[5], &t_slave, 4);

    uint8_t pipe;
    radio.available(&pipe); // 🔥 récupère le pipe
    bool ok=true;
    while(!ok)
    {
      ////DBG_PRINT("send ACK");
      //ok=radio.writeAckPayload(pipe, payload, 9); // 🔥 ACK payload direct
      delay(50);
    }
    Serial.println("SYNC REPONSE PREPAREE (ACK)");
    sync=true;
  }
  /*else if (type == 0x02)  // Sequence
  {
    byte id = data[0];

    //DBG_PRINT("Sequence ID: ");
    //DBG_PRINTLN(id);

    if (id != MARKER_ID) {
      //DBG_PRINTLN("ID non correspondant");
      return;
    }

    mySequence.markerState = data[1];
    mySequence.goodAnswer  = data[2];
    mySequence.timeout     = data[3] | (data[4] << 8);

    //DBG_PRINT("markerState: ");
    //DBG_PRINTLN(mySequence.markerState);

    //DBG_PRINT("goodAnswer: ");
    //DBG_PRINTLN(mySequence.goodAnswer);

    //DBG_PRINT("timeout: ");
    //DBG_PRINTLN(mySequence.timeout);
  }*/
}

inline void getColorFromState(byte state, byte &r, byte &g, byte &b)
{
  switch(state)
  {
    case 0: r=0; g=1; b=0; break; // vert
    case 1: r=1; g=0; b=0; break; // rouge
    case 2: r=0; g=0; b=1; break; // bleu
    case 3: r=1; g=1; b=1; break; // blanc
    default: r=0; g=0; b=0; break;
  }
}



inline void stopSequence() {
  setColor_RGB_chars(0,0,0);

  noTone(8);   // si buzzer sur 8
  sequenceActive = false;
  gameState=PAUSE;
}

long readDistanceCM() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 20000); // timeout 20ms
  long distance = duration * 0.034 / 2;

  return distance;
}

inline void checkProximity() {
  static unsigned long lastMeasure = 0;

  if (millis() - lastMeasure < 30) return; // 30ms entre mesures
  lastMeasure = millis();

  long dist = readDistanceCM();

  ////DBG_PRINT("DISTANCE =");
    ////DBG_PRINTLN(dist);
  if (sequenceActive && dist > 0 && dist < DIST_THRESHOLD) {
    
    lastReactionTime= millis() - sequenceStartTime;
    //unsigned long reactionTime = millis() - sequenceStartTime;

  //  //DBG_PRINT("BUTTON PRESSED");
  //  //DBG_PRINT(reactionTime);

    stopSequence();

    //sendReactionTime(reactionTime);  // à implémenter NRF

    ;
    
  }
}

void sendReactionTime(unsigned long t) {

  radio.stopListening();

  byte payload[8];

  payload[0] = 0xA1;              // type
  payload[1] = MARKER_ID;         // qui répond
  payload[2] = sequence_num;      // quelle séquence

  memcpy(&payload[3], &t, 4);     // reaction time

  payload[7] = payload[0] ^ payload[1] ^ payload[2] ^
              payload[3] ^ payload[4] ^ payload[5] ^ payload[6]; // checksum

  radio.flush_tx();

  bool ok = radio.write(payload, sizeof(payload));  // 🔥 MANQUANT

  
  #if DEBUG
    //if (ok) //DBG_PRINTLN("ReactionTime envoyé");
    //else //DBG_PRINTLN("Erreur envoi ReactionTime");
  #endif
  
  radio.startListening();
  //DBG_PRINTLN("radio details");
  radio.printDetails();
}



void setup() {
  Serial.begin(115200);
  delay(1000);

  //DBG_PRINTLN("Boot Nano Every");

  
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(LED_R, OUTPUT);
  pinMode(LED_G, OUTPUT);
  pinMode(LED_B, OUTPUT);
  pinMode(4, OUTPUT);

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

  //DBG_PRINTLN("Initialisation radio...");

  if (!radio.begin()) {
    //DBG_PRINTLN("ERREUR : NRF24 non detecte !");
    while (1);
  }

  radio.setPALevel(RF24_PA_LOW);
  radio.setDataRate(RF24_1MBPS);
      radio.openWritingPipe(address_rx); // 👉 répondre au master
  radio.openReadingPipe(0, address_tx);
  radio.startListening();


  radio.setChannel(76);            // canal fixe
  radio.setCRCLength(RF24_CRC_16); // CRC 16 bits
  radio.setAutoAck(true);
  radio.setRetries(5, 15);
  //radio.setPayloadSize(32);
  
  //radio.setAutoAck(true);
  radio.setRetries(5, 15);
  //radio.setPayloadSize(32);

  radio.enableAckPayload();        // 🔥 AJOUT
  radio.enableDynamicPayloads();   // 🔥 AJOUT
  //radio.setAutoAck(false);

  //DBG_PRINTLN("NRF24 OK - Mode RECEPTEUR");
}

void loop()
{
  unsigned long t=millis();
  /*
  //DBG_PRINTLN("t=");
  //DBG_PRINTLN(t);
  
  //DBG_PRINTLN("radio details");
  radio.printDetails();
*/
  if (radio.available())
  {
    ////DBG_PRINTLN("Radio disponible");

    byte payload[32];
    radio.read(payload, sizeof(payload));

    ////DBG_PRINTLN("Payload recu:");

    for (int i = 0; i < 32; i++)
    {
      handleByte(payload[i]);
    }
  }
  /*
  if (sequenceScheduled)
  {
    if (millis() >= scheduledStartTime)
    {
      setColor_RGB_chars(scheduledR, scheduledG, scheduledB);
      sequenceScheduled = false;

      sequenceActive = true;
    }
  }
  */
  // Gestion fin de séquence
  if (gameState==STARTED)
  {
    
    if (sequenceActive)
    {
      checkProximity();
      if (t >= currentTimeout + scheduledStartTime-t_sync)
      {
        if (!sync ) return;
        //DBG_PRINT("Fin de sequence @ t=");
        //DBG_PRINTLN(t);
        //DBG_PRINT("Timeout=");
        //DBG_PRINTLN(currentTimeout);
        //DBG_PRINT("scheduledStartTime=");
        //DBG_PRINTLN(scheduledStartTime);

        setColor(0, 0, 0);
        //noTone(BUZZER_PIN);

        sequenceActive = false;
        gameState=PAUSE;
      }
    }else
    {
        
      if ((t>scheduledStartTime-t_sync)&&(!sequenceActive))
      {
        //DBG_PRINT("Début de sequence @ t=");
        //DBG_PRINTLN(t);
        setColor_RGB_chars(scheduledR, scheduledG, scheduledB);
      
        sequenceStartTime = millis();
        sequenceActive = true;

      }
    }

  }
 


    // Sauvegarder timeout
    
    
  // Heartbeat toutes les 2 secondes
  /*
  if (millis() - lastHeartbeat > 2000)
  {
    lastHeartbeat = millis();
    ////DBG_PRINTLN("Heartbeat OK - loop active");
  }
  */
}