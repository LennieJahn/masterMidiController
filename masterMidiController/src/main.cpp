#include "USB.h"
#include "USBMIDI.h"
USBMIDI_CREATE_DEFAULT_INSTANCE();

// Byte für ControlChange-Befehl auf MIDI Kanal 1
constexpr uint8_t CONTROL_CHANGE = 176;

// Meine Controllernummern und arrays für zuordnung
constexpr uint8_t CONTROLLER_NUMMER[] = {3,9,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,70,71,72,73,74,75,76,77,78,79,80,81,82,83,84,85,86,87,89,90,102,103,104,105,106,107,108,109,110,111,112,113,114,115,116,117,118,119};
uint8_t dCtrlNr[0];
uint8_t aCtrlNr[0];

// Midichannel
constexpr uint8_t MIDI_CHANNEL = 1;

//pins
constexpr uint8_t MUX_PIN[] = {32, 33, 34, 35, 36, 37, 38, 39} 

// Anzahl Analog Multiplexer, analogArray variable und analogPin festlegung
constexpr uint8_t A_MUX = 0;
uint8_t analogArray =  0;
uint8_t aP =           0;

//arrays für potis
uint16_t potiWert[64];
uint16_t controllerWert[64];
uint16_t controllerWertAlt[64];

// Anzahl Digital Multiplexer, digitalArray variable und digitalPin festlegung
constexpr uint8_t D_MUX = 2;
uint8_t digitalArray = 0;
uint8_t dP =           0;

//arrays für buttons
uint16_t button[64];
uint16_t buttonAlt[64];
bool buttonGedrueckt[64];

//arrays für OrgelPedal
uint16_t orgelTaste[64];
uint16_t orgelTasteAlt[64];
bool orgelTasteGedrueckt[64];

//octave Taster
int octaveTaster = -1;

//start ton - "36" = C1
constexpr uint8_t START_NOTE = 36;

//Expressionpedal für Orgel - vllt velocity werte vom midi keyboard lesen?
int expPin =       A0;
uint16_t expPoti =    4095;
uint8_t expWert =     80;
uint8_t expWertAlt =  127;

// 4 Bits für den Zähler der Multiplexer
uint8_t bit1 = 0;
uint8_t bit2 = 0;
uint8_t bit3 = 0;
uint8_t bit4 = 0;



// !! Arrays starten immer mit "0" --> letzter Wert ist immer eins niedriger !!

void setup() {
  //Select-Pins 4051s
  pinMode(2, OUTPUT);
  pinMode(3, OUTPUT);
  pinMode(4, OUTPUT);
  pinMode(5, OUTPUT);
  //pinMode(5, INPUT_PULLUP);
  //pinMode(6, INPUT_PULLUP);
  

  //set digital Arrays entsprechend dMux
  if (dMux > 0){
    //set alles in den arrays auf LOW entsprechend dMux
    for (uint8_t iHigh = 0; iHigh < dMux * 8; iHigh++){
      button[iHigh] =          HIGH;
      buttonAlt[iHigh] =       HIGH;
      buttonGedrueckt[iHigh] = false;

      orgelTaste[iHigh] =          HIGH;
      orgelTasteAlt[iHigh] =       HIGH;
      orgelTasteGedrueckt[iHigh] = false;
    }
  }
  
  MIDI.begin(1);
}

void loop() {
  // Schleife fragt alle Potis an den 4051 Multiplexern ab
  for (uint8_t i = 0; i <= 15; i++) {
    bit1 = bitRead(i,0);
    bit2 = bitRead(i,1);
    bit3 = bitRead(i,2);
    bit4 = bitRead(i,3);

    digitalWrite(2, bit1);
    digitalWrite(3, bit2);
    digitalWrite(4, bit3);
    digitalWrite(5, bit4);
    
    //alles abfragen
    //potisAbfragen(i);
    //buttonsAbfragen(i);

    //orgelpedalabfragen, sendet zähler vom multiplexern und digitalread pin
    for (uint8_t a = 0; a < dMux; a++) {
      //orgelPedal(i, a);
    }
  }
}


void potisAbfragen(uint8_t zA) {

  //abfragen aller analogPins an den aMux
  for (uint8_t aP = 0; aP <= A_MUX; aP++){
    //Formel um ein Poti abzufragen und die Messwerte zu glätten + maping
    potiWert[zA + aP * 16] = 0.4 * potiWert[zA + aP * 16] + 0.6 * analogRead(analogPin[aP]);
    controllerWert[zA + aP * 16] = map(potiWert[zA + aP * 16],0,4095,0,127);
    //zuweisen der werte in die analog arrays
    if (controllerWert[zA + aP * 16] != controllerWertAlt[zA + aP * 16]) {
      MIDI.sendControlChange(CONTROLLER_NUMMER[zA + aP * 16], controllerWert[zA + aP * 16], MIDI_CHANNEL);
      controllerWertAlt[zA + aP * 16] = controllerWert[zA + aP * 16];
    }
  }
}


void buttonsAbfragen(uint8_t zD) {
    
  for (uint8_t dP = 0; dP <= D_MUX; dP++){
    
    //abfragen buttons
    button[zD + dP * 16] = digitalRead(digitalPin[dP]);

    //abfragen ob gedrückt etc    !! Brauch ich noch abfrage für note off? mit umgedrehten high low und bool abfrage? !!
    if (button[zD + dP * 16] == LOW && buttonAlt[zD + dP * 16] == HIGH) {
      if(buttonGedrueckt[zD + dP * 16] == false){
        MIDI.sendControlChange(CONTROLLER_NUMMER[zD + dP * 16], 127, MIDI_CHANNEL);
        buttonGedrueckt[zD + dP * 16] = true;
      }
      else {
        MIDI.sendControlChange(CONTROLLER_NUMMER[zD + dP * 16], 0, MIDI_CHANNEL);
        buttonGedrueckt[zD + dP * 16] = false;
     }
    } 
    buttonAlt[zD + dP * 16] = button[zD + dP * 16]; 
  } 
}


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
  
    digitalWrite(2, bit1);
    digitalWrite(3, bit2);
    digitalWrite(4, bit3);
    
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

