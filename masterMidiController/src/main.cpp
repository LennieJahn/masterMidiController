#include "USB.h"
#include "USBMIDI.h"
USBMIDI_CREATE_DEFAULT_INSTANCE();

// Byte für ControlChange-Befehl auf MIDI Kanal 1
constexpr uint8_t CONTROL_CHANGE = 176;

// Meine Controllernummern und arrays für zuordnung
constexpr uint8_t CONTROLLER_NUMMER[] = {3,9,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,70,71,72,73,74,75,76,77,78,79,80,81,82,83,84,85,86,87,89,90,102,103,104,105,106,107,108,109,110,111,112,113,114,115,116,117,118,119};
uint8_t ctrlNr[0];

// Midichannel
constexpr uint8_t MIDI_CHANNEL = 1;

//pins
constexpr uint8_t MUX_PIN[] = {4, 5, 6, 7, 12, 13, 15, 16} 
constexpr uint8_t MUX_S0 = 13;
constexpr uint8_t MUX_S1 = 12;
constexpr uint8_t MUX_S2 = 11;
constexpr uint8_t MUX_S3 = 10;



// Anzahl MUX festlegen, potis und buttons laufen gleich
constexpr uint8_t ANZAHL_MUX = 0;
uint8_t muxArray =  0;
uint8_t aP =           0;

//arrays für potis und buttons für max 8*16 MUX
uint16_t potiWert[128];
uint16_t controllerWert[128];
uint16_t controllerWertAlt[128];

/*
//dMux wird nichts mehr gebraucht in neuer version
// Anzahl Digital Multiplexer, digitalArray variable und digitalPin festlegung
constexpr uint8_t D_MUX = 2;
uint8_t digitalArray = 0;
uint8_t dP =           0;


//arrays für buttons
uint16_t button[64];
uint16_t buttonAlt[64];
bool buttonGedrueckt[64];
*/

/*
//erstmal nicht notwendig
//arrays für OrgelPedal
uint16_t orgelTaste[128];
uint16_t orgelTasteAlt[128];
bool orgelTasteGedrueckt[128];

//octave Taster
int octaveTaster = -1;

//start ton - "36" = C1
constexpr uint8_t START_NOTE = 36;

//Expressionpedal für Orgel - vllt velocity werte vom midi keyboard lesen?
int expPin =       A0;
uint16_t expPoti =    4095;
uint8_t expWert =     80;
uint8_t expWertAlt =  127;
*/


// 4 Bits für den Zähler der Multiplexer
uint8_t bit1 = 0;
uint8_t bit2 = 0;
uint8_t bit3 = 0;
uint8_t bit4 = 0;



// !! Arrays starten immer mit "0" --> letzter Wert ist immer eins niedriger !!

void setup() {
  //select-pins für Multiplexer als output festlegen
  pinMode(MUX_S0, OUTPUT);
  pinMode(MUX_S1, OUTPUT);
  pinMode(MUX_S2, OUTPUT);
  pinMode(MUX_S3, OUTPUT);


  //alle pins der Multiplexer als input festlegen
  for (uint8_t i = 0; i < sizeof(MUX_PINS); i++) {
    pinMode(MUX_PINS[i], INPUT);
  }

  MIDI.begin(1);
}

void loop() {
  // Schleife fragt alle Potis an den 4051 Multiplexern ab
  for (uint8_t channel = 0; channel <= 15; channel++) {
    bit1 = bitRead(channel,0);
    bit2 = bitRead(channel,1);
    bit3 = bitRead(channel,2);
    bit4 = bitRead(channel,3);

    digitalWrite(MUX_S0, bit1);
    digitalWrite(MUX_S1, bit2);
    digitalWrite(MUX_S2, bit3);
    digitalWrite(MUX_S3, bit4);
    
    //inputsAbfragen(channel);

  }
}


void inputsAbfragen(uint8_t zA) {

  //abfragen aller pins an den MUX - buttons haben PULL_UP
  for (uint8_t aP = 0; aP <= ANZAHL_MUX; aP++){
    //Formel um ein input abzufragen und die Messwerte zu glätten + maping
    potiWert[zA + aP * 16] = 0.4 * potiWert[zA + aP * 16] + 0.6 * analogRead(analogPin[aP]);
    controllerWert[zA + aP * 16] = map(potiWert[zA + aP * 16],0,4095,0,127);
    //zuweisen der werte in die analog arrays
    if (controllerWert[zA + aP * 16] != controllerWertAlt[zA + aP * 16]) {
      MIDI.sendControlChange(CONTROLLER_NUMMER[zA + aP * 16], controllerWert[zA + aP * 16], MIDI_CHANNEL);
      controllerWertAlt[zA + aP * 16] = controllerWert[zA + aP * 16];
    }
  }
}


/*

void orgelPedal(uint16_t zOp, uint8_t dP) {
  
  //expressionpedal auslesen
  expPoti = 0.4 * expPoti + 0.6 * analogRead(expPin);
  expWert = map(expWert,0,4095,0,127);
  if (expWert != expWertAlt) {
    expWertAlt = expWert;
  }
   
  //abfragen buttons
  orgelTaste[zOp + dP*8] = digitalRead(digitalPin[dP]);

  //abfragen ob gedrückt etc
  if (orgelTaste[zOp + dP*8] == LOW && orgelTasteAlt[zOp + dP*8] == HIGH) {
    if(orgelTasteGedrueckt[zOp + dP*8] == false){
      MIDI.sendNoteOn(startNote + zOp  + dP*8 + 12 * octaveTaster, expWert, MIDI_CHANNEL);
      orgelTasteGedrueckt[zOp + dP*8] = true;  
      delay(20);
    }
    orgelTasteAlt[zOp + dP*8] = orgelTaste[zOp + dP*8];
  } 
    
  if (orgelTaste[zOp + dP*8] == HIGH && orgelTasteAlt[zOp + dP*8] == LOW) {
    if(orgelTasteGedrueckt[zOp + dP*8] == true){
      MIDI.sendNoteOff(startNote + zOp  + dP*8 + 12 * octaveTaster, 0, MIDI_CHANNEL);
      orgelTasteGedrueckt[zOp + dP*8] = false;
      delay(20);
    }
    orgelTasteAlt[zOp + dP*8] = orgelTaste[zOp + dP*8];
  } 
}

void test() {


  for (uint8_t i = 0; i <= 7; i++) {
    bit1 = bitRead(i,0);
    bit2 = bitRead(i,1);
    bit3 = bitRead(i,2);
  
    digitalWrite(MUX_S0, bit1);
    digitalWrite(MUX_S1, bit2);
    digitalWrite(MUX_S2, bit3);
    digitalWrite(MUX_S3, bit4);
    
    /*if (digitalRead(5) == LOW){
      MIDI.sendNoteOn(42, 127, MIDI_CHANNEL);
      delay(100);
      MIDI.sendNoteOff(42, 127, MIDI_CHANNEL);
      delay(100);
    }*/
    
    //abfragen buttons
    orgelTaste[i] = digitalRead(5);

    //abfragen ob gedrückt etc
    if (orgelTaste[i] == LOW && orgelTasteAlt[i] == HIGH) { // && orgelTaste[i] != orgelTasteAlt[i]
      MIDI.sendNoteOn(36 + i, 127, MIDI_CHANNEL);
      orgelTasteAlt[i] = orgelTaste[i];
      //if(orgelTasteGedrueckt[i] == false){
        
        //orgelTasteGedrueckt[i] = true;
      //}
    
    }
    delay(50);

    if (orgelTaste[i] == HIGH && orgelTasteAlt[i] == LOW) { // && orgelTaste[i] != orgelTasteAlt[i]
      MIDI.sendNoteOff(36 + i, 0, MIDI_CHANNEL);
      orgelTasteAlt[i] = orgelTaste[i];
      //if(orgelTasteGedrueckt[i] == true){
        
        //orgelTasteGedrueckt[i] = false;
     // }
    } 
    
  }
  //delay(50);
}
*/

