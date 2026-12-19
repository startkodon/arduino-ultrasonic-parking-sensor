// ECHO = D2, TRIG = D3, Zelena LED = D4, Crvena LED = D5, Zujalica = D6

const uint8_t ECHO_PIN   = 2;
const uint8_t TRIG_PIN   = 3;
const uint8_t LED_GREEN  = 4;
const uint8_t LED_RED    = 5;
const uint8_t BUZZER_PIN = 6;

// Parametri merenja i filtriranja
const unsigned long MEASURE_INTERVAL_MS  = 65;      // Bezbedan razmak između merenja (> 60 ms)
const unsigned long ECHO_TIMEOUT_US      = 30000UL; // Timeout do ~5 m umesto podrazumevane 1 s
const uint8_t SAMPLE_COUNT               = 5;
const uint8_t MAX_CONSECUTIVE_MISSES     = 3;
const float MIN_VALID_CM                 = 2.0f;
const float MAX_VALID_CM                 = 400.0f;
const float SPEED_OF_SOUND_CM_PER_US     = 0.0343f; // ~343 m/s na sobnoj temperaturi

// Pragovi zona (cm)
const float ZONE_SAFE_CM     = 100.0f;
const float ZONE_CAUTION_CM  = 50.0f;
const float ZONE_CRITICAL_CM = 20.0f;

// Parametri zvučnog signala
const unsigned int  BEEP_FREQ_HZ     = 2000;
const unsigned long BEEP_DURATION_MS = 60;

// Kružni bafer za medijanu
float samples[SAMPLE_COUNT];
uint8_t bufIndex     = 0;
uint8_t validSamples = 0;
uint8_t missCount    = 0;

// Stanje sistema i neblokirajući tajmeri
float lastRawCm               = -1.0f;
float filteredCm              = -1.0f;
bool buzzerOn                 = false;
unsigned long lastMeasureMs   = 0;
unsigned long lastBeepStartMs = 0;

void setup() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(TRIG_PIN, LOW);
  Serial.begin(9600);
  Serial.println(F("raw_cm,median_cm"));
}

void loop() {
  unsigned long now = millis();

  if (now - lastMeasureMs >= MEASURE_INTERVAL_MS) {
    lastMeasureMs = now;
    lastRawCm = readRawDistanceCm();

    if (lastRawCm >= MIN_VALID_CM && lastRawCm <= MAX_VALID_CM) {
      missCount = 0;
      samples[bufIndex] = lastRawCm;
      bufIndex = (bufIndex + 1) % SAMPLE_COUNT;
      if (validSamples < SAMPLE_COUNT) {
        validSamples++;
      }
      filteredCm = computeMedian(samples, validSamples);
    } else {
      missCount++;
      if (missCount >= MAX_CONSECUTIVE_MISSES) {
        validSamples = 0;
        bufIndex = 0;
        filteredCm = -1.0f;
      }
    }

    updateLeds(filteredCm);
    logTelemetry(lastRawCm, filteredCm);
  }

  updateBuzzer(now, filteredCm);
}

float readRawDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long durationUs = pulseIn(ECHO_PIN, HIGH, ECHO_TIMEOUT_US);
  if (durationUs == 0) {
    return -1.0f;
  }
  return (durationUs * SPEED_OF_SOUND_CM_PER_US) / 2.0f;
}

float computeMedian(const float *data, uint8_t count) {
  float sorted[SAMPLE_COUNT];
  for (uint8_t i = 0; i < count; i++) {
    sorted[i] = data[i];
  }
  // Insertion sort bez dinamičke alokacije memorije
  for (uint8_t i = 1; i < count; i++) {
    float key = sorted[i];
    int8_t j = (int8_t)i - 1;
    while (j >= 0 && sorted[j] > key) {
      sorted[j + 1] = sorted[j];
      j--;
    }
    sorted[j + 1] = key;
  }
  if (count % 2 == 1) {
    return sorted[count / 2];
  }
  return (sorted[count / 2 - 1] + sorted[count / 2]) / 2.0f;
}

void updateLeds(float distCm) {
  if (distCm < 0.0f) {
    digitalWrite(LED_GREEN, LOW);
    digitalWrite(LED_RED, LOW);
  } else if (distCm > ZONE_SAFE_CM) {
    digitalWrite(LED_GREEN, HIGH);
    digitalWrite(LED_RED, LOW);
  } else if (distCm > ZONE_CAUTION_CM) {
    digitalWrite(LED_GREEN, HIGH);
    digitalWrite(LED_RED, HIGH);
  } else {
    digitalWrite(LED_GREEN, LOW);
    digitalWrite(LED_RED, HIGH);
  }
}

void updateBuzzer(unsigned long now, float distCm) {
  if (distCm < 0.0f || distCm > ZONE_SAFE_CM) {
    if (buzzerOn) {
      noTone(BUZZER_PIN);
      buzzerOn = false;
    }
    return;
  }

  if (distCm < ZONE_CRITICAL_CM) {
    if (!buzzerOn) {
      tone(BUZZER_PIN, BEEP_FREQ_HZ);
      buzzerOn = true;
      lastBeepStartMs = now;
    }
    return;
  }

  // Zona 20–100 cm: perioda se skraćuje sa 800 ms na 150 ms kako prepreka prilazi
  unsigned long periodMs = (unsigned long)map(
    (long)distCm,
    (long)ZONE_CRITICAL_CM,
    (long)ZONE_SAFE_CM,
    150,
    800
  );

  if (buzzerOn) {
    if (now - lastBeepStartMs >= BEEP_DURATION_MS) {
      noTone(BUZZER_PIN);
      buzzerOn = false;
    }
  } else {
    if (now - lastBeepStartMs >= periodMs) {
      tone(BUZZER_PIN, BEEP_FREQ_HZ);
      buzzerOn = true;
      lastBeepStartMs = now;
    }
  }
}

void logTelemetry(float rawCm, float medCm) {
  if (rawCm < 0.0f) {
    Serial.print(F("OOR"));
  } else {
    Serial.print(rawCm, 1);
  }
  Serial.print(',');
  if (medCm < 0.0f) {
    Serial.println(F("OOR"));
  } else {
    Serial.println(medCm, 1);
  }
}