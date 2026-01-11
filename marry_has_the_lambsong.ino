#define BUZZER_PIN  33
#define BUTTON_PIN  23

/* ---------- NOTE FREQUENCY (OCTAVE 5) ---------- */
#define NOTE_C5  523
#define NOTE_D5  587
#define NOTE_E5  659
#define NOTE_F5  698
#define NOTE_G5  784
#define NOTE_A5  880
#define NOTE_B5  987
#define REST     0

/* ---------- SPEED LEVEL ---------- */
const float speedFactor[5] = {
  2.0,   // Very Slow
  1.5,   // Slow
  1.0,   // Normal
  0.7,   // Fast
  0.4    // Very Fast
};

volatile int speedIndex = 2; // Start at Normal

/* ---------- MARY HAD A LITTLE LAMB MELODY ---------- */
int melody[] = {
  NOTE_E5, NOTE_D5, NOTE_C5, NOTE_D5, NOTE_E5, NOTE_E5, NOTE_E5, REST, // Mary had a little lamb
  NOTE_D5, NOTE_D5, NOTE_D5, REST,                                     // Little lamb
  NOTE_E5, NOTE_G5, NOTE_G5, REST,                                     // Little lamb
  
  NOTE_E5, NOTE_D5, NOTE_C5, NOTE_D5, NOTE_E5, NOTE_E5, NOTE_E5, NOTE_E5, // Mary had a little lamb
  NOTE_D5, NOTE_D5, NOTE_E5, NOTE_D5, NOTE_C5, REST                      // Its fleece was white as snow
};

int noteDuration[] = {
  400, 400, 400, 400, 400, 400, 400, 50, 
  400, 400, 400, 50,                     
  400, 400, 400, 50,                     
  
  400, 400, 400, 400, 400, 400, 400, 400, 
  400, 400, 400, 400, 800, 400            
};

const int songLength = sizeof(melody) / sizeof(melody[0]);

/* ---------- TIMER & INTERRUPT LOGIC ---------- */
hw_timer_t *toneTimer = NULL;
volatile bool buzzerState = false;

/* ---------- BUTTON DEBOUNCE ---------- */
volatile unsigned long lastButtonTime = 0;
const unsigned long debounceDelay = 200;

/* ---------- TIMER ISR (SQUARE WAVE GENERATION) ---------- */
void IRAM_ATTR onToneTimer() {
  buzzerState = !buzzerState;
  digitalWrite(BUZZER_PIN, buzzerState);
}

/* ---------- FREQUENCY CONTROLLER ---------- */
void setFrequency(int freq) {
  timerStop(toneTimer); 
  digitalWrite(BUZZER_PIN, LOW);
  buzzerState = false;

  if (freq == REST) {
    return; 
  }

  // Calculate toggle interval: 1,000,000us / (freq * 2)
  uint32_t alarmValue = 1000000 / (freq * 2);

  timerWrite(toneTimer, 0); // Reset counter
  timerAlarm(toneTimer, alarmValue, true, 0); // Auto-reload enabled
  timerStart(toneTimer);
}

/* ---------- BUTTON ISR ---------- */
void IRAM_ATTR buttonISR() {
  unsigned long now = millis();
  if (now - lastButtonTime > debounceDelay) {
    speedIndex++;
    if (speedIndex >= 5) speedIndex = 0;
    lastButtonTime = now;
  }
}

/* ---------- SETUP ---------- */
int noteIndex = 0;
unsigned long noteStartTime = 0;

void setup() {
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  // Initialize Timer (1 MHz frequency)
  toneTimer = timerBegin(1000000);
  timerAttachInterrupt(toneTimer, &onToneTimer);
  
  // Attach Button Interrupt (Internal Pullup expects RISING/FALLING logic)
  attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), buttonISR, FALLING);

  // Start the first note
  setFrequency(melody[0]);
  noteStartTime = millis();
}

/* ---------- MAIN LOOP ---------- */
void loop() {
  unsigned long now = millis();
  
  // Update note based on duration and speed multiplier
  if (now - noteStartTime >= (noteDuration[noteIndex] * speedFactor[speedIndex])) {
    noteStartTime = now;
    noteIndex++;

    if (noteIndex >= songLength) {
      noteIndex = 0; // Loop song
    }

    setFrequency(melody[noteIndex]);
  }
}