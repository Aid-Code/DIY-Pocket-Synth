#include "MIDIUSB.h" 

// --- Configuración Global MIDI ---
int BUTTON_CH = 0; // Canal MIDI 1 (0-15)
int MATX_CH = 9;

// ******************************************************
// I. CONFIGURACIÓN DE BOTONES INDIVIDUALES (3x)
// ******************************************************

const int N_BUTTONS = 5;
int buttonPin[N_BUTTONS] = { 5, 6, 7, 8, 9 };
int buttonNote[N_BUTTONS] = { 76, 77, 78, 79, 80 }; // Notas más altas para diferenciar de la matriz

// Arrays para manejar el estado y el debounce de los botones
int buttonState[N_BUTTONS] = { 0 };
int buttonPState[N_BUTTONS] = { 0 }; 
unsigned long lastDebounceTime[N_BUTTONS] = { 0 };
int debounceDelay = 10;

// ******************************************************
// II. CONFIGURACIÓN DE LA MATRIZ 4x4 (16x)
// ******************************************************

const byte ROWS = 4;
const byte COLS = 4;
const byte rowPins[ROWS] = {4, A1, 3, 2}; // 18 = A1 (Pro Micro)
const byte colPins[COLS] = {10, 15, 14, 16};

// Mapa de NOTAS MIDI (pitch) para la matriz
const byte midiNotes[ROWS][COLS] = {
  {35, 36, 37, 38}, 
  {39, 40, 41, 42}, 
  {43, 44, 45, 46}, 
  {47, 48, 49, 50}  
};

// Variable de estado para el escaneo de la matriz
byte activePitch = 0; 
byte scannedPitch = 0; 

// ******************************************************
// III. FUNCIONES MIDI Y ESCANEO
// ******************************************************

void noteOn(byte channel, byte pitch, byte velocity) {
  midiEventPacket_t event = { 0x09, 0x90 | channel, pitch, velocity };
  MidiUSB.sendMIDI(event);
}

// Función de escaneo de la matriz (retorna Pitch o 0)
byte scanKeypad() {
  for (int row = 0; row < ROWS; row++) {
    digitalWrite(rowPins[row], LOW); 
    for (int col = 0; col < COLS; col++) {
      if (digitalRead(colPins[col]) == LOW) {
        delay(5); // Debounce simple para la matriz
        if (digitalRead(colPins[col]) == LOW) {
          digitalWrite(rowPins[row], HIGH); 
          return midiNotes[row][col]; 
        }
      }
    }
    digitalWrite(rowPins[row], HIGH); 
  }
  return 0; 
}

// Función para manejar los 3 botones individuales (basada en tu código original)
void handleIndividualButtons() {
  for (int i = 0; i < N_BUTTONS; i++) {
    int currentState = digitalRead(buttonPin[i]);

    if ((millis() - lastDebounceTime[i]) > debounceDelay) {
      if (currentState != buttonPState[i]) { 
        lastDebounceTime[i] = millis(); 

        if (currentState == LOW) { // Botón Presionado
          noteOn(BUTTON_CH, buttonNote[i], 127);
          Serial.print("Button "); Serial.print(i); Serial.println(" on");
        } else { // Botón Soltado
          noteOn(BUTTON_CH, buttonNote[i], 0);
          Serial.print("Button "); Serial.print(i); Serial.println(" off");
        }

        buttonPState[i] = currentState;
      }
    }
  }
}

// ******************************************************
// IV. SETUP Y LOOP PRINCIPAL
// ******************************************************

void setup() {
  Serial.begin(9600);
  
  // Configuración de pines de la matriz
  for (int i = 0; i < ROWS; i++) {
    pinMode(rowPins[i], OUTPUT);
    digitalWrite(rowPins[i], HIGH);
  }
  for (int i = 0; i < COLS; i++) {
    pinMode(colPins[i], INPUT_PULLUP);
  }
  
  // Configuración de pines de botones individuales
  for (int i = 0; i < N_BUTTONS; i++) {
    pinMode(buttonPin[i], INPUT_PULLUP);
  }

  Serial.println("--- Controlador MIDI Matriz + Botones Individuales Iniciado ---");
}

void loop() {
  // 1. Manejar botones individuales (usa la lógica original de tu código)
  handleIndividualButtons(); 

  // 2. Manejar la matriz (usa la lógica de sostenido continuo)
  scannedPitch = scanKeypad(); 

  // Detección de PULSACIÓN (Note-On) en la matriz
  if (scannedPitch > 0 && scannedPitch != activePitch) {
    if (activePitch > 0) {
        noteOn(MATX_CH, activePitch, 0); // Note-Off si otra nota estaba sonando
    }
    
    noteOn(MATX_CH, scannedPitch, 127); // Note-On
    activePitch = scannedPitch;
    // Serial.print("Matriz Note-On: "); Serial.println(scannedPitch);
  } 
  
  // Detección de SOLTADO (Note-Off) en la matriz
  else if (scannedPitch == 0 && activePitch > 0) {
    noteOn(MATX_CH, activePitch, 0); // Note-Off
    activePitch = 0;
    // Serial.print("Matriz Note-Off: "); Serial.println(activePitch);
  }
  
  // Enviar todos los mensajes MIDI de ambos subsistemas
  MidiUSB.flush(); 
  // No necesitamos delay() adicional ya que handleIndividualButtons() y scanKeypad() 
  // ya manejan el debouncing y la temporización.
}