// Pines del Sintetizador
#define BUZZER 2
#define BTN1 4
#define BTN2 5
#define BTN3 6
#define BTN4 7
#define BTN5 1 // Revisa si estos pines son válidos en tu ESP32/Arduino
#define BTN6 10 // Revisa si estos pines son válidos en tu ESP32/Arduino
#define BTN7 20 // Revisa si estos pines son válidos en tu ESP32/Arduino
#define BTN8 21

#define POT1 0 // Analógico
#define POT2 3 // Analógico



/*struct Notas {
  int octava;
  char alteracion;
  const unsigned float Do;
  const unsigned float Re;
  const unsigned float Mi;
  const unsigned float Fa;
  const unsigned float Sol;
  const unsigned float La;
  const unsigned float Si;
};*/

const float Do4 = 261.626;
const float Re4 = 293.665;
const float Mi4 = 329.628;
const float Fa4 = 349.228;
const float Sol4 = 391.995;
const float La4 = 440.000;
const float Si4 = 493.883;

const float Do5 = 523.251;
const float Re5 = 587.330;
const float Mi5 = 659.255;
const float Fa5 = 698.456;
const float Sol5 = 783.991;
const float La5 = 880.000;
const float Si5 = 987.767;

const float Do6 = 1046.50;
const float Re6 = 587.330;
const float Mi6 = 659.255;
const float Fa6 = 698.456;
const float Sol6 = 783.991;
const float La6 = 880.000;
const float Si6 = 987.767;

const float octava_4[7] = {Do4,Re4,Mi4,Fa4,Sol4,La4,Si4};
const float octava_5[7] = {Do5,Re5,Mi5,Fa5,Sol5,La5,Si5};
const float octava_6[7] = {Do6,Re6,Mi6,Fa6,Sol6,La6,Si6};
int actual_octave = 0;
const float* escala[] = {octava_4, octava_5, octava_6};

float lastTone = 0;

void setup() {
  Serial.begin(115200);
  pinMode(BTN1, INPUT_PULLUP);
  pinMode(BTN2, INPUT_PULLUP);
  pinMode(BTN3, INPUT_PULLUP);
  pinMode(BTN4, INPUT_PULLUP);
  pinMode(BTN5, INPUT_PULLUP);
  pinMode(BTN6, INPUT_PULLUP);
  pinMode(BTN7, INPUT_PULLUP);
  pinMode(BTN8, INPUT_PULLUP);

  ledcAttach(BUZZER, 4000, 12);
}

void loop() {
  float baseFreq = 0.0;

  long pot2Value = analogRead(POT2);
  long octave = map(pot2Value, 0, 4095, 4, 5);

  if (octave == 4) actual_octave = 0;
  else if (octave == 5) actual_octave = 1;

  if (!digitalRead(BTN1)) baseFreq = escala[actual_octave][0];
  else if (!digitalRead(BTN2)) baseFreq = escala[actual_octave][1];
  else if (!digitalRead(BTN3)) baseFreq = escala[actual_octave][2];
  else if (!digitalRead(BTN4)) baseFreq = escala[actual_octave][3];
  else if (!digitalRead(BTN5)) baseFreq = escala[actual_octave][4];
  else if (!digitalRead(BTN6)) baseFreq = escala[actual_octave][5];
  else if (!digitalRead(BTN7)) baseFreq = escala[actual_octave][6];
  else if (!digitalRead(BTN8)) baseFreq = escala[actual_octave+1][0];


  //long pot1Value = analogRead(POT1);
  //int pitch_bend = map(pot1Value, 0, 4095, 0, 50);
  //if (baseFreq != 0) baseFreq += (float)pitch_bend;
  

  if (baseFreq == 0) {
    // Si no hay nota, paramos el buzzer y reseteamos lastTone
    ledcWriteTone(BUZZER, 0);
    lastTone = 0;
    return; // volvemos al loop
  }

  //if (!digitalRead(PUL1)) baseFreq *= 2;
  //else if (!digitalRead(PUL2)) baseFreq /= 2;

  
    /*for (int i = 0; i < 50; i++) {
      //int potValue = analogRead(POT1); // 0-4095
      //float depth = map(potValue, 0, 4095, 0, 20); // Hz
      //float speed = map(potValue, 0, 4095, 1, 50); // ajusta velocidad
      float vibrato = sin(i*0.02) * 6;
      ledcWriteTone(BUZZER, baseFreq + vibrato);
      delay(5);
    }
    lastTone = baseFreq; // guardamos la base actual*/
  
    // Sin vibrato: solo escribimos si cambió la nota
    if (baseFreq != lastTone) {
      //Serial.println(baseFreq);
      ledcWriteTone(BUZZER, baseFreq);
      lastTone = baseFreq;
    }

    Serial.println(ledcReadFreq(BUZZER));
  
}
