#include <Arduino.h>

const uint8_t relayPin = 6;
const uint8_t feedbackPin = 16;

volatile unsigned long startTime = 0;
volatile unsigned long endTime = 0;
volatile bool testActive = false;
volatile bool measurementDone = false;

// Обробка переривання
void IRAM_ATTR handleInterrupt() {
  // Фіксуємо лише перший сигнал після активації тесту
  if (testActive && !measurementDone) {
    endTime = millis();
    measurementDone = true;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(relayPin, OUTPUT);
  digitalWrite(relayPin, LOW);
  
  pinMode(feedbackPin, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(feedbackPin), handleInterrupt, FALLING);
}

void loop() {
  static int count = 0;
  static unsigned long totalTime = 0;

  if (count < 10) {
    delay(1000); // Пауза між тестами
    
    measurementDone = false;
    testActive = true;
    startTime = millis();
    
    digitalWrite(relayPin, HIGH); // Вмикаємо реле
    
    // Чекаємо спрацювання (макс 200 мс)
    unsigned long wait = millis();
    while (!measurementDone && (millis() - wait < 200)) {
      yield();
    }
    
    if (measurementDone) {
      unsigned long result = endTime - startTime;
      totalTime += result;
      count++;
      Serial.printf("Тест %d: %lu мс\n", count, result);
    }
    
    testActive = false;
    digitalWrite(relayPin, LOW); // Вимикаємо для наступного циклу
    
    if (count == 10) {
      Serial.printf("--- Середнє значення: %.2f мс ---\n", (float)totalTime / 10.0);
    }
  }
}