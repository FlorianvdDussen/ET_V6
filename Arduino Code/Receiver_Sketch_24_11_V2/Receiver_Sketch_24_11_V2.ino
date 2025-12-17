#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// --------- PIN CONFIG ---------
#define PIN_RF_CE         7     // nRF24 CE
#define PIN_RF_CSN        8     // nRF24 CSN (CS)
#define PIN_BEAM_SENSOR   4     // SICK sensor output on receiver gate
#define PIN_BATTERY       A0    // Voltage divider output to measure battery

// --------- NRF24 CONFIG ---------
const byte RADIO_ADDRESS[6] = "00001";
RF24 radio(PIN_RF_CE, PIN_RF_CSN);

// --------- OLED CONFIG ---------
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// --------- BATTERY DIVIDER CONFIG ---------
const float VREF = 5.0;

const float R1 = 330000.0;
const float R2 = 100000.0;

const float VBAT_MIN = 3.3;
const float VBAT_MAX = 4.2;

// --------- TIMING & STATE ---------
enum RunState {
  STATE_IDLE,
  STATE_RUNNING,
  STATE_FINISHED
};

RunState runState = STATE_IDLE;

bool startSignal = false;
bool beamPrev = false;

unsigned long startTimeMicros = 0;
unsigned long endTimeMicros   = 0;

// To control how often we refresh the battery reading
unsigned long lastBatteryReadMillis = 0;
const unsigned long BATTERY_UPDATE_INTERVAL = 1000; // ms

float lastBatteryVoltage = 0.0;
int   lastBatteryPercent = 0;

// NEW: store last finished time so we can keep showing it
float lastTimeSeconds = 0.0;

// --------- FUNCTION PROTOTYPES ---------
void updateDisplayIdle();
void updateDisplayRunning();
void updateDisplayFinished(float timeSeconds);
void updateBatteryReading();
float readBatteryVoltage();
int   voltageToPercent(float v);

// ======================================================
// SETUP
// ======================================================
void setup() {
  pinMode(PIN_BEAM_SENSOR, INPUT);   // or INPUT_PULLUP if your wiring needs it
  pinMode(PIN_BATTERY, INPUT);

  Serial.begin(115200);

  // --- Radio init ---
  radio.begin();
  radio.openReadingPipe(0, RADIO_ADDRESS);
  radio.setPALevel(RF24_PA_MAX);
  radio.startListening();

  // --- OLED init ---
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    for (;;);  // hang if display init fails
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  display.println(F("Receiver Module"));
  display.display();
  delay(1000);

  updateBatteryReading();
  updateDisplayIdle();
}

// ======================================================
// MAIN LOOP
// ======================================================
void loop() {
  // --- 1. Handle radio (start signal) ---
  bool payload;
  while (radio.available()) {
    radio.read(&payload, sizeof(payload));
    if (payload) {
      // Allow new start from IDLE or FINISHED
      if (runState == STATE_IDLE || runState == STATE_FINISHED) {
        startTimeMicros = micros();
        runState = STATE_RUNNING;
        Serial.println(F("Timer started"));
        updateDisplayRunning();
      }
      // If already running, ignore extra start pulses
    }
  }

  // --- 2. Handle local sensor (stop signal) with edge detection ---
  bool beamNow = (digitalRead(PIN_BEAM_SENSOR) == HIGH);

  // Detect rising edge: LOW -> HIGH
  if (beamNow && !beamPrev) {
    if (runState == STATE_RUNNING) {
      endTimeMicros = micros();
      runState = STATE_FINISHED;

      unsigned long deltaMicros = endTimeMicros - startTimeMicros;
      float timeSeconds = deltaMicros / 1000000.0;

      lastTimeSeconds = timeSeconds;  // remember for later redraws

      Serial.print(F("Time: "));
      Serial.print(timeSeconds, 4);
      Serial.println(F(" s"));

      updateBatteryReading();
      updateDisplayFinished(timeSeconds);
    }
  }

  beamPrev = beamNow;

  // --- 3. Periodic battery update (in all states) ---
  unsigned long now = millis();
  if (now - lastBatteryReadMillis >= BATTERY_UPDATE_INTERVAL) {
    lastBatteryReadMillis = now;
    updateBatteryReading();

    if (runState == STATE_IDLE) {
      updateDisplayIdle();
    } else if (runState == STATE_RUNNING) {
      updateDisplayRunning();
    } else if (runState == STATE_FINISHED) {
      // redraw finished screen with updated battery percentage
      updateDisplayFinished(lastTimeSeconds);
    }
  }
}

// ======================================================
// DISPLAY HELPERS
// ======================================================

void updateDisplayIdle() {
  display.clearDisplay();
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.println(F("Status: Ready"));

  display.setCursor(0, 8);
  display.println(F("Waiting for start"));

  display.setCursor(0, 16);
  display.print(F("Bat: "));
  display.print(lastBatteryPercent);
  display.println(F("%"));

  display.display();
}

void updateDisplayRunning() {
  display.clearDisplay();
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.println(F("Status: Running"));

  display.setCursor(0, 8);
  display.println(F("Timing..."));

  display.setCursor(0, 16);
  display.print(F("Bat: "));
  display.print(lastBatteryPercent);
  display.println(F("%"));

  display.display();
}

void updateDisplayFinished(float timeSeconds) {
  display.clearDisplay();
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.println(F("Status: Finished"));

  display.setTextSize(2);
  display.setCursor(0, 8);
  display.print(F("t = "));
  display.print(timeSeconds, 3);  // e.g. 1.2345 s
  display.print(F("s"));

  display.setTextSize(1);
  display.setCursor(0, 24);
  display.print(F("Bat: "));
  display.print(lastBatteryPercent);
  display.println(F("%"));

  display.display();
}

// ======================================================
// BATTERY MEASUREMENT
// ======================================================

void updateBatteryReading() {
  float v = readBatteryVoltage();
  lastBatteryVoltage = v;
  lastBatteryPercent = voltageToPercent(v);
}

float readBatteryVoltage() {
  int raw = analogRead(PIN_BATTERY);
  float vPin = (raw / 1023.0) * VREF;
  float vBat = vPin * (R1 + R2) / R2;
  return vBat;
}

int voltageToPercent(float v) {
  if (v <= VBAT_MIN) return 0;
  if (v >= VBAT_MAX) return 100;

  float pct = (v - VBAT_MIN) * 100.0 / (VBAT_MAX - VBAT_MIN);
  return (int)(pct + 0.5);
}
