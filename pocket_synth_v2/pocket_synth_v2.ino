#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h> 

// Pines del Sintetizador (Mantengo tus definiciones)
#define BUZZER 2
#define BTN1 4
#define BTN2 5
#define BTN3 6
#define BTN4 7
#define BTN5 1 
#define BTN6 10
#define BTN7 20
#define BTN8 21

#define POT1 0 // Analógico
#define POT2 3 // Analógico

// Definiciones de la Pantalla OLED (128x32)
#define SCREEN_WIDTH 128   
#define SCREEN_HEIGHT 32   
#define OLED_RESET -1      
#define SCREEN_ADDRESS 0x3C 

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Variable para crear el efecto de movimiento horizontal (scrolling)
float phase_offset = 0.0;
const float SCROLL_SPEED = 2.0; // Velocidad de desplazamiento de píxeles por actualización

// Definiciones de Frecuencias (Notas Musicales)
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
const float Re6 = 1174.66;
const float Mi6 = 1318.51;
const float Fa6 = 1396.91;
const float Sol6 = 1567.98;
const float La6 = 1760.00;
const float Si6 = 1975.53;

const float octava_4[7] = {Do4,Re4,Mi4,Fa4,Sol4,La4,Si4};
const float octava_5[7] = {Do5,Re5,Mi5,Fa5,Sol5,La5,Si5};
const float octava_6[7] = {Do6,Re6,Mi6,Fa6,Sol6,La6,Si6};
int actual_octave = 0;
const float* escala[] = {octava_4, octava_5, octava_6};

float lastTone = 0;

// =========================================================================
// FUNCIONES DE DIBUJO OLED
// =========================================================================

/**
 * @brief Dibuja la frecuencia actual en la parte superior de la pantalla.
 * @param frequency Frecuencia actual emitida.
 */
void drawFrequencyInfo(float frequency) {
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0, 0); // Posición inicial

  if (frequency > 0) {
    display.print("Freq: ");
    display.print((int)frequency); 
    display.println(" Hz");
  } else {
    display.println("Silent");
  }
}

// ... (código previo sin cambios) ...

/**
 * @brief Dibuja una onda cuadrada dinámica con desplazamiento (scrolling).
 * Implementa control de densidad de píxeles para evitar que el gráfico se pise
 * en frecuencias altas, lo que causa el efecto de "pantalla blanca".
 * @param frequency Frecuencia actual emitida (baseFreq).
 */
void drawSquareWaveDynamic(float frequency) {
    // Coordenadas del área de dibujo
    const int Y_START = 10;
    const int HEIGHT_WAVE = SCREEN_HEIGHT - Y_START;
    const int HIGH_Y = Y_START + (int)(HEIGHT_WAVE * 0.1); 
    const int LOW_Y = Y_START + (int)(HEIGHT_WAVE * 0.9);
    
    // 1. Calcular el número de ciclos a dibujar (factor de zoom logarítmico)
    float log_min = log10(Do4); 
    float log_max = log10(Si6); 
    float log_freq = log10(frequency);

    // *** MODIFICACIÓN CLAVE: Reducir el ZOOM MÁXIMO (antes 600) ***
    // Escala los ciclos de 1.5 (Do4) a 4.0 (Si6). Esto reduce la compresión máxima.
    float cycles_to_draw = map(
        (long)(log_freq * 100), (long)(log_min * 100), (long)(log_max * 100), 
        150, 400 
    ) / 100.0;
    
    // 2. Calcular píxeles por ciclo
    int pixels_per_cycle = round((float)SCREEN_WIDTH / cycles_to_draw);
    
    // *** LÍMITE HARDCODEADO: Asegurarse de que el ciclo no sea demasiado pequeño ***
    const int MIN_PIXELS_PER_CYCLE = 6; 
    pixels_per_cycle = max(MIN_PIXELS_PER_CYCLE, pixels_per_cycle); 
    
    int pixels_per_half_cycle = pixels_per_cycle / 2;
    
    // 3. Aplicar desplazamiento (Fase)
    int start_offset = (int)phase_offset % pixels_per_cycle; 
    
    // 4. Dibujo
    
    // Si la onda es muy comprimida, dibujar solo un punto por segmento (menos relleno)
    bool draw_as_points = (pixels_per_cycle <= 8); 

    int prev_x = 0;
    int prev_y = (start_offset < pixels_per_half_cycle) ? HIGH_Y : LOW_Y;
    
    // Iteramos a través de todos los píxeles de la pantalla
    for (int x = 1; x < SCREEN_WIDTH; x++) {
        
        // Calculamos la posición actual dentro del ciclo con el desplazamiento aplicado
        int current_pos = (x + start_offset) % pixels_per_cycle;
        
        // Determinamos el valor Y (HIGH o LOW)
        int current_y = (current_pos < pixels_per_half_cycle) ? HIGH_Y : LOW_Y;
        
        if (draw_as_points) {
            // Si la onda es muy densa, dibujamos solo los puntos iniciales y finales de la transición
            if (current_y != prev_y) {
                display.drawPixel(x, current_y, WHITE);
            }
        } else {
            // Dibujamos el segmento del píxel actual al anterior (relleno)
            display.drawLine(prev_x, prev_y, x, current_y, WHITE);
        }
        
        prev_x = x;
        prev_y = current_y;
    }
}


// ... (resto del código loop() sin cambios) ...


// =========================================================================
// SETUP Y LOOP
// =========================================================================

void setup() {
  Serial.begin(115200);
  Wire.begin(); 
  
  // Inicialización de la Pantalla OLED
  if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for(;;); 
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0, 0);
  display.println("Synth Init");
  display.display();
  delay(1000);
  display.clearDisplay();


  // Configuración de Pines
  pinMode(BTN1, INPUT_PULLUP);
  pinMode(BTN2, INPUT_PULLUP);
  pinMode(BTN3, INPUT_PULLUP);
  pinMode(BTN4, INPUT_PULLUP);
  pinMode(BTN5, INPUT_PULLUP);
  pinMode(BTN6, INPUT_PULLUP);
  pinMode(BTN7, INPUT_PULLUP);
  pinMode(BTN8, INPUT_PULLUP);

  // Configuración del Buzzer
  ledcAttach(BUZZER, 2000, 8); 
}

void loop() {
  float baseFreq = 0.0;

  // ... (Tu lógica de botones y potenciómetros sigue aquí) ...
  long pot2Value = analogRead(POT2);
  long octave = map(pot2Value, 0, 4095, 4, 6);

  if (octave == 4) actual_octave = 0;
  else if (octave == 5) actual_octave = 1;
  else if (octave == 6) actual_octave = 2;

  // Lógica de Botones (Selección de Nota)
  if (!digitalRead(BTN1)) baseFreq = escala[actual_octave][0];
  else if (!digitalRead(BTN2)) baseFreq = escala[actual_octave][1];
  else if (!digitalRead(BTN3)) baseFreq = escala[actual_octave][2];
  else if (!digitalRead(BTN4)) baseFreq = escala[actual_octave][3];
  else if (!digitalRead(BTN5)) baseFreq = escala[actual_octave][4];
  else if (!digitalRead(BTN6)) baseFreq = escala[actual_octave][5];
  else if (!digitalRead(BTN7)) baseFreq = escala[actual_octave][6];
  else if (!digitalRead(BTN8)) {
    if (actual_octave + 1 < sizeof(escala) / sizeof(escala[0])) {
        baseFreq = escala[actual_octave + 1][0];
    } else {
        baseFreq = escala[actual_octave][6]; 
    }
  }

  // Lógica de Pitch Bend (POT1)
  long pot1Value = analogRead(POT1);
  int pitch_bend = map(pot1Value, 0, 4095, -50, 50);
  if (baseFreq != 0) baseFreq += (float)pitch_bend;
  
  // Si no hay nota, SILENCIO
  if (baseFreq == 0) {
    ledcWriteTone(BUZZER, 0);
    lastTone = 0;
    
    // **ACTUALIZAR OLED** (Pantalla de Silencio)
    display.clearDisplay();
    drawFrequencyInfo(0);
    display.display();
    
    return;
  }

  // Si hay una nota válida, avanza el desplazamiento y dibuja
  if (baseFreq != 0) {
      // **ACTUALIZAR FASE DE MOVIMIENTO**
      // Incrementa el offset, y reinicia cuando supera el ancho de un ciclo (para mantener fluidez)
      phase_offset += SCROLL_SPEED; 
      int cycle_width = round((float)SCREEN_WIDTH / (map((long)(log10(baseFreq) * 100), (long)(log10(Do4) * 100), (long)(log10(Si6) * 100), 150, 600) / 100.0));
      if (phase_offset >= cycle_width) {
          phase_offset = fmod(phase_offset, cycle_width);
      }
  }

  // Si la nota cambia o si la onda está en movimiento, redibujar.
  if (baseFreq != lastTone || baseFreq != 0) { 
    if (baseFreq != lastTone) {
      Serial.print("Tone: ");
      Serial.println(baseFreq);
      ledcWriteTone(BUZZER, baseFreq);
      lastTone = baseFreq;
      // Resetea la fase al cambiar de nota para que inicie "enganchada"
      phase_offset = 0.0; 
    }
    
    // **ACTUALIZAR OLED** display.clearDisplay();
    drawFrequencyInfo(baseFreq);            
    drawSquareWaveDynamic(baseFreq);        
    display.display();
  }
}