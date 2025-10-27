#include "MIDIUSB.h" 

// --- Configuración de la Matriz ---
const byte ROWS = 4;
const byte COLS = 4;
const byte rowPins[ROWS] = {4, 18, 3, 2}; // 18 = A1 (Pro Micro)
const byte colPins[COLS] = {10, 15, 14, 16};

// Mapa de NOTAS MIDI (pitch) para cada botón de la matriz
// ¡Esta es la clave! El escaneo usará estas posiciones directamente.
const byte midiNotes[ROWS][COLS] = {
  {60, 61, 62, 63}, // C4, C#4, D4, D#4
  {64, 65, 66, 67}, // E4, F4, F#4, G4
  {68, 69, 70, 71}, // G#4, A4, A#4, B4
  {72, 73, 74, 75}  // C5, C#5, D5, D#5
};

// --- Variables de Estado ---
// activePitch ahora guarda el número de nota MIDI activo (0 = ninguna nota)
byte activePitch = 0; 
byte scannedPitch = 0; // Nota escaneada en el ciclo actual

int BUTTON_CH = 0; // Canal MIDI 1 (0-15)

// ******************************************************
// FUNCIÓN CRÍTICA: ESCANEO RETORNA LA NOTA MIDI
// ******************************************************

// La función ahora retorna la nota MIDI (byte) o 0 (si no hay pulsación)
byte scanKeypad() {
  for (int row = 0; row < ROWS; row++) {
    digitalWrite(rowPins[row], LOW); 
    for (int col = 0; col < COLS; col++) {
      if (digitalRead(colPins[col]) == LOW) {
        delay(5); // Debounce
        if (digitalRead(colPins[col]) == LOW) {
          digitalWrite(rowPins[row], HIGH); 
          return midiNotes[row][col]; // <-- RETORNA DIRECTAMENTE EL PITCH
        }
      }
    }
    digitalWrite(rowPins[row], HIGH); 
  }
  return 0; // Retorna 0 si no se presiona nada (0 es un pitch inválido/seguro)
}

// ******************************************************
// FUNCIONES MIDI SIMPLIFICADAS
// ******************************************************

// Función para enviar un mensaje MIDI Note-On/Note-Off
void noteOn(byte channel, byte pitch, byte velocity) {
  midiEventPacket_t event = { 0x09, 0x90 | channel, pitch, velocity };
  MidiUSB.sendMIDI(event);
}

// ******************************************************
// SETUP Y LOOP
// ******************************************************

void setup() {
  Serial.begin(9600);
  for (int i = 0; i < ROWS; i++) {
    pinMode(rowPins[i], OUTPUT);
    digitalWrite(rowPins[i], HIGH);
  }
  for (int i = 0; i < COLS; i++) {
    pinMode(colPins[i], INPUT_PULLUP);
  }
  Serial.println("--- MIDI Pro Micro Matriz (Sostenido Continuo FINAL) Iniciado ---");
}

void loop() {
  scannedPitch = scanKeypad(); // Obtiene el número de nota (pitch) o 0

  // 1. Detección de PULSACIÓN (Note-On)
  // Si hay una nota (pitch > 0) y es diferente a la nota activa
  if (scannedPitch > 0 && scannedPitch != activePitch) {
    
    // Si hay una nota activa, primero la soltamos
    if (activePitch > 0) {
        noteOn(BUTTON_CH, activePitch, 0); // Note-Off
        Serial.print("<- Note-Off (Antigua): ");
        Serial.println(activePitch);
    }
    
    // Tocamos la nueva nota
    noteOn(BUTTON_CH, scannedPitch, 127); // Note-On
    Serial.print("-> Note-On: ");
    Serial.println(scannedPitch);
    
    // Actualizamos la nota activa
    activePitch = scannedPitch;
  } 
  
  // 2. Detección de SOLTADO (Note-Off)
  // Si no se escaneó ninguna nota (scannedPitch == 0) y sí había una nota activa
  else if (scannedPitch == 0 && activePitch > 0) {
    
    // Soltamos la nota activa
    noteOn(BUTTON_CH, activePitch, 0); // Note-Off
    Serial.print("<- Note-Off: ");
    Serial.println(activePitch);
    
    // Reseteamos la nota activa
    activePitch = 0;
  }
  
  // La nota se mantiene sola, sin repetición
  
  MidiUSB.flush(); 
  delay(5);
}