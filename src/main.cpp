#include <Arduino.h>

const uint8_t relayPin = 6;
const uint8_t feedbackPin = 7;

volatile unsigned long startTime = 0;
volatile unsigned long endTime = 0;
volatile bool testActive = false;
volatile bool measurementDone = false;
volatile unsigned long interruptTriggerCount = 0;

void IRAM_ATTR handleInterrupt() {
  interruptTriggerCount++;
  if (testActive && !measurementDone) {
    endTime = millis();
    measurementDone = true;
  }
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  
  Serial.println("\n==================================================");
  Serial.println("[ІНІЦІАЛІЗАЦІЯ] Налаштування для реле з LOW-тригером...");
  
  // ВАЖЛИВО: спочатку виставляємо HIGH, щоб реле НЕ спрацьовувало при старті
  digitalWrite(relayPin, HIGH); 
  pinMode(relayPin, OUTPUT);
  Serial.printf("[ІНІЦІАЛІЗАЦІЯ] Пін керування (%d) -> HIGH (Реле вимкнено)\n", relayPin);
  
  pinMode(feedbackPin, INPUT_PULLUP);
  Serial.printf("[ІНІЦІАЛІЗАЦІЯ] Пін зчитування (%d) -> INPUT_PULLUP\n", feedbackPin);
  
  attachInterrupt(digitalPinToInterrupt(feedbackPin), handleInterrupt, FALLING);
  Serial.println("[ІНІЦІАЛІЗАЦІЯ] Переривання FALLING активовано.");
  Serial.println("==================================================\n");
}

void loop() {
  static int count = 0;
  static unsigned long totalTime = 0;
  const int maxMeasurements = 10;

  if (count < maxMeasurements) {
    Serial.printf("---------- [ТЕСТ №%d з %d] ----------\n", count + 1, maxMeasurements);
    
    // Даємо реле час розімкнутися, якщо воно було замкнене
    digitalWrite(relayPin, HIGH); 
    delay(200); 

    int initialLineState = digitalRead(feedbackPin);
    Serial.printf("[ДІАГНОСТИКА] Стан піна перед тестом: %s\n", 
                  (initialLineState == HIGH) ? "HIGH (Контакти розімкнуті - ОК)" : "LOW (Контакт все одно замкнутий!)");
    
    if (initialLineState == LOW) {
      Serial.println("[ПОМИЛКА] Лінія зворотного зв'язку затиснута в LOW. Перевірте, чи не переплутані клеми NO та NC.");
      delay(3000);
      return; 
    }

    measurementDone = false;
    interruptTriggerCount = 0;
    testActive = true;
    
    Serial.println("[КРОК 2] Подача активного сигналу на реле (digitalWrite -> LOW)...");
    startTime = millis();
    digitalWrite(relayPin, LOW); // Для інверсного реле LOW — це ВКЛЮЧИТИ
    
    unsigned long wait = millis();
    const unsigned long timeoutLimit = 200;
    bool isTimeout = false;
    
    while (!measurementDone) {
      if (millis() - wait >= timeoutLimit) {
        isTimeout = true;
        break;
      }
      yield();
    }
    
    testActive = false;
    
    Serial.println("[КРОК 3] Вимкнення реле (digitalWrite -> HIGH)...");
    digitalWrite(relayPin, HIGH); // Для інверсного реле HIGH — це ВЫКЛЮЧИТИ
    
    if (isTimeout) {
      Serial.println("[ГІЛКА: ПОМИЛКА] Таймаут 200 мс. Реле клацнуло, але ESP32 не побачила імпульсу на піні.");
    } 
    else if (measurementDone) {
      unsigned long result = endTime - startTime;
      totalTime += result;
      count++;
      
      Serial.println("[ГІЛКА: УСПІХ] Переривання успішно оброблено!");
      Serial.printf("[РЕЗУЛЬТАТ] Час спрацьовування: %lu мс\n", result);
    }
    
    Serial.println("[КРОК 4] Очікування 1.5 секунди...");
    delay(1500); 
    Serial.println();

    if (count == maxMeasurements) {
      float average = (float)totalTime / (float)maxMeasurements;
      Serial.println("==================================================");
      Serial.printf("СЕРЕДНІЙ ЧАС СПРАЦЬОВУВАННЯ: %.2f мс\n", average);
      Serial.println("==================================================");
      while (true) { delay(1000); }
    }
  }
}