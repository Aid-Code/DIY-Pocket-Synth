#include "MIDIUSB.h" 

#define BTN1 4
#define BTN2 5
#define BTN3 6
#define BTN4 7
#define BTN5 1 // Revisa si estos pines son válidos en tu ESP32/Arduino
#define BTN6 10 // Revisa si estos pines son válidos en tu ESP32/Arduino
#define BTN7 20 // Revisa si estos pines son válidos en tu ESP32/Arduino
#define BTN8 21


// --- Configuración Global MIDI ---
int BUTTON_CH = 0; // Canal MIDI 1 (0-15)
int MATX_CH = 9;

// ******************************************************
// I. CONFIGURACIÓN DE BOTONES INDIVIDUALES (3x)
// ******************************************************

const int N_BUTTONS = 7;
int buttonPin[N_BUTTONS] = { BTN1, BTN2, BTN3, BTN4, BTN5, BTN6, BTN7 };
int buttonNote[N_BUTTONS] = { 76, 77, 78, 79, 80, 81, 82 }; // Notas más altas para diferenciar de la matriz

// Arrays para manejar el estado y el debounce de los botones
int buttonState[N_BUTTONS] = { 0 };
int buttonPState[N_BUTTONS] = { 0 }; 
unsigned long lastDebounceTime[N_BUTTONS] = { 0 };
int debounceDelay = 10;

// ******************************************************
// III. FUNCIONES MIDI Y ESCANEO
// ******************************************************

void noteOn(byte channel, byte pitch, byte velocity) {
  midiEventPacket_t event = { 0x09, 0x90 | channel, pitch, velocity };
  MidiUSB.sendMIDI(event);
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
  
  // Configuración de pines de botones individuales
  for (int i = 0; i < N_BUTTONS; i++) {
    pinMode(buttonPin[i], INPUT_PULLUP);
  }

  Serial.println("--- Controlador MIDI Matriz + Botones Individuales Iniciado ---");
}

void loop() {
  // 1. Manejar botones individuales (usa la lógica original de tu código)
  handleIndividualButtons(); 
  
  // Enviar todos los mensajes MIDI de ambos subsistemas
  MidiUSB.flush(); 
  // No necesitamos delay() adicional ya que handleIndividualButtons() y scanKeypad() 
  // ya manejan el debouncing y la temporización.
}