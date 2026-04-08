#include <Arduino.h>
#include <FastLED.h>
#include <EEPROM.h> // Libreria per il salvataggio permanente

// --- CONFIGURAZIONE HARDWARE ---
#define LEDS_PER_SEGMENT 5      
#define NUM_DIGITS       2      // Solo 2 cifre
#define LED_PIN          6
#define COLOR_BUTTON_PIN 5      
#define BRIGHTNESS       255    // Massima luminosità

#define LED_TYPE         WS2812B
#define COLOR_ORDER      GRB

#define LEDS_PER_DIGIT (7 * LEDS_PER_SEGMENT)
#define TOTAL_LEDS (LEDS_PER_DIGIT * NUM_DIGITS)

CRGB leds[TOTAL_LEDS];

// Lista colori ciclabili
CRGB palette[] = {CRGB::Red, CRGB::Green, CRGB::Blue, CRGB::Yellow, CRGB::Orange, CRGB::White, CRGB::Cyan, CRGB::Purple};
const int numColors = 8;
int currentColorIndex = 0;

// Indirizzo EEPROM dove salvare il colore
const int EEPROM_ADDR = 0;

// Variabili per il Countdown
int countdownValue = 59;
unsigned long lastTickTime = 0;

// --- VARIABILI PULSANTE ---
bool lastButtonState = HIGH;         // Memorizza l'ultima lettura
unsigned long lastDebounceTime = 0;  // Memorizza l'ultimo scatto valido
unsigned long debounceDelay = 50;    // Tempo di "sordità" ai rimbalzi

const byte digits[10][7] = {
  {1, 1, 1, 1, 1, 1, 0}, // 0
  {0, 1, 1, 0, 0, 0, 0}, // 1
  {1, 1, 0, 1, 1, 0, 1}, // 2
  {1, 1, 1, 1, 0, 0, 1}, // 3
  {0, 1, 1, 0, 0, 1, 1}, // 4
  {1, 0, 1, 1, 0, 1, 1}, // 5
  {1, 0, 1, 1, 1, 1, 1}, // 6
  {1, 1, 1, 0, 0, 0, 0}, // 7
  {1, 1, 1, 1, 1, 1, 1}, // 8
  {1, 1, 1, 1, 0, 1, 1}  // 9
};

const byte segmentOrder[] = {3, 2, 1, 0, 5, 6, 4};

// --- FUNZIONI ---

void showDigit(int digitPos, int number) {
  int digitStart = (digitPos * LEDS_PER_DIGIT);
  for (int i = 0; i < 7; i++) {
    int segmentIndex = segmentOrder[i]; 
    bool isOn = digits[number][segmentIndex];
    CRGB color = isOn ? palette[currentColorIndex] : CRGB::Black; 

    int segmentStart = i * LEDS_PER_SEGMENT;
    for (int led = 0; led < LEDS_PER_SEGMENT; led++) {
      leds[digitStart + segmentStart + led] = color;
    }
  }
}

void displayCountdown(int value) {
  int d1 = value / 10;
  int d2 = value % 10;
  showDigit(0, d1);
  showDigit(1, d2);
  FastLED.show();
}

// --- FUNZIONE CON LOCKOUT DEBOUNCE ---
void handleColorButton() {
  bool reading = digitalRead(COLOR_BUTTON_PIN);

  // 1. Controlla se il pulsante è stato premuto (transizione da HIGH a LOW)
  if (reading == LOW && lastButtonState == HIGH) {
    
    // 2. Controlla se è passato il tempo di blocco dall'ultimo tocco valido
    if ((millis() - lastDebounceTime) > debounceDelay) {
      
      // 3. Valorizza subito il tempo
      lastDebounceTime = millis();
      
      // --- ESEGUI L'AZIONE ISTANTANEAMENTE ---
      currentColorIndex = (currentColorIndex + 1) % numColors;
      EEPROM.update(EEPROM_ADDR, currentColorIndex);
      displayCountdown(countdownValue); 
    }
  }

  // 4. Aggiorna sempre lo stato per il prossimo ciclo
  lastButtonState = reading;
}


void setup() {
  pinMode(COLOR_BUTTON_PIN, INPUT_PULLUP);
  
  // LETTURA DALLA MEMORIA PERMANENTE ALL'ACCENSIONE
  int savedColor = EEPROM.read(EEPROM_ADDR);
  // Controllo se il valore letto è valido (non deve superare il numero di colori)
  if (savedColor >= 0 && savedColor < numColors) {
    currentColorIndex = savedColor;
  } else {
    currentColorIndex = 0; // Default se la memoria è vuota o corrotta
  }

  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, TOTAL_LEDS);
  FastLED.setBrightness(BRIGHTNESS);
  FastLED.clear();
  FastLED.show();
}

void loop() {
  handleColorButton();

  // Gestione del tempo (Countdown)
  if (millis() - lastTickTime >= 1000) {
    lastTickTime = millis();
    displayCountdown(countdownValue);
    
    countdownValue--;
    if (countdownValue < 0) {
      countdownValue = 59;
    }
  }
}