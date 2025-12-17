#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// --------- PIN CONFIG (SAME PCB AS RECEIVER) ---------
#define PIN_RF_CE         7     // nRF24 CE
#define PIN_RF_CSN        8     // nRF24 CSN (CS)
#define PIN_BEAM_SENSOR   4     // SICK sensor output on start gate
#define PIN_BATTERY       A0    // Voltage divider output to measure battery

// --------- NRF24 CONFIG ---------
const byte RADIO_ADDRESS[6] = "00001";
RF24 radio(PIN_RF_CE, PIN_RF_CSN);

// --------- OLED CONFIG ---------
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// --------- BATTERY DIVIDER CONFIG ---------
// Vbat --- R1 ---+--- R2 --- GND
//                |
//              A0 (PIN_BATTERY)
const float VREF = 5.0;          // Arduino Nano reference (approx 5.0 V via USB or regulator)

// Use the same values as your receiver
const float R1 = 330000.0;       // Top resistor (from battery+ to A0)
const float R2 = 100000.0;       // Bottom resistor (from A0 to GND)

// Approx battery voltage range for 1S Li-ion/LiPo (change if needed)
const float VBAT_MIN = 3.3;      // 0% (pretty empty)
const float VBAT_MAX = 4.2;      // 100% (full)

// --------- STATE / TIMERS ---------
bool beamPrev = false;             // previous state of local sensor
bool triggered = false;            // whether we are currently showing "Triggered"
unsigned long triggerDisplayUntil = 0;  // time until which we show "Triggered" status

// To control how often we refresh the battery reading
unsigned long lastBatteryReadMillis = 0;
const unsigned long BATTERY_UPDATE_INTERVAL = 1000; // ms

float lastBatteryVoltage = 0.0;
int   lastBatteryPercent = 0;

// --------- FUNCTION PROTOTYPES ---------
void updateDisplayReady();
void updateDisplayTriggered(bool txOk);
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

  // --- Radio init as TRANSMITTER ---
  radio.begin();
  radio.openWritingPipe(RADIO_ADDRESS);
  radio.setPALevel(RF24_PA_MAX);
  radio.stopListening();   // IMPORTANT: this is the transmitter

  // --- OLED init ---
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { // 0x3C is common for 128x32
    // If it fails, stay here
    for (;;);
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  display.println(F("Transmitter Module"));
  display.display();
  delay(1000);

  // First battery read
  updateBatteryReading();

  // Show ready screen
  updateDisplayReady();
}

// ======================================================
// MAIN LOOP
// ======================================================
void loop() {
  // --- 1. Read sensor and detect rising edge ---
  bool beamNow = (digitalRead(PIN_BEAM_SENSOR) == HIGH);  // change to == LOW if active low

  // Rising edge: LOW -> HIGH
  if (beamNow && !beamPrev) {
    // Beam just went high -> send start signal
    bool payload = true;
    bool txOk = radio.write(&payload, sizeof(payload));

    Serial.print(F("TX start signal: "));
    Serial.println(txOk ? F("OK") : F("FAIL"));

    triggered = true;
    triggerDisplayUntil = millis() + 1000;  // show "Triggered" for 1 second
    updateBatteryReading();                 // refresh battery when we trigger
    updateDisplayTriggered(txOk);
  }

  beamPrev = beamNow;

  // --- 2. After timeout, go back to ready display ---
  if (triggered && (millis() > triggerDisplayUntil)) {
    triggered = false;
    updateDisplayReady();
  }

  // --- 3. Periodic battery update ---
  unsigned long now = millis();
  if (now - lastBatteryReadMillis >= BATTERY_UPDATE_INTERVAL) {
    lastBatteryReadMillis = now;
    updateBatteryReading();

    // Refresh current screen with latest battery %
    if (!triggered) {
      updateDisplayReady();
    } else {
      // keep showing "Triggered" text but with updated battery
      updateDisplayTriggered(true); // we don't know txOk anymore; just show generic
    }
  }
}

// ======================================================
// DISPLAY HELPERS
// ======================================================

void updateDisplayReady() {
  display.clearDisplay();
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.println(F("Status: Ready"));

  display.setCursor(0, 8);
  display.println(F("Waiting beam"));

  display.setCursor(0, 16);
  display.print(F("Bat: "));
  display.print(lastBatteryPercent);
  display.println(F("%"));

  display.display();
}

void updateDisplayTriggered(bool txOk) {
  display.clearDisplay();
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.println(F("Status: Triggered"));

  display.setCursor(0, 8);
  if (txOk) {
    display.println(F("Start sent"));
  } else {
    display.println(F("TX error!"));
  }

  display.setCursor(0, 16);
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

  Serial.print(F("Battery: "));
  Serial.print(lastBatteryVoltage, 2);
  Serial.print(F(" V ("));
  Serial.print(lastBatteryPercent);
  Serial.println(F("%)"));
}

float readBatteryVoltage() {
  // Read ADC
  int raw = analogRead(PIN_BATTERY);
  float vPin = (raw / 1023.0) * VREF;      // voltage at A0
  float vBat = vPin * (R1 + R2) / R2;      // undo divider

  return vBat;
}

int voltageToPercent(float v) {
  // Clamp v to [VBAT_MIN, VBAT_MAX]
  if (v <= VBAT_MIN) return 0;
  if (v >= VBAT_MAX) return 100;

  float pct = (v - VBAT_MIN) * 100.0 / (VBAT_MAX - VBAT_MIN);
  return (int)(pct + 0.5); // rounded integer
}
