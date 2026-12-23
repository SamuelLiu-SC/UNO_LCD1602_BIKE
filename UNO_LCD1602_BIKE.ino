#include <Wire.h>
#include <EEPROM.h>
#include <LiquidCrystal_I2C.h>

// I2C address 0x27, 16 columns, 2 rows
LiquidCrystal_I2C lcd(0x27, 16, 2);

const uint8_t SENSOR_PIN = 2;                        // D2 = INT0 on UNO
const uint8_t PULSES_PER_REV = 1;                    // sensor pulses per wheel/crank revolution
const uint16_t MAX_RPM = 1000;                       // cap displayed and recorded RPM
const unsigned long MIN_PULSE_INTERVAL_US = 2000UL;  // debounce guard, ignore pulses closer than this
const unsigned long ZERO_TIMEOUT_US = 2000000UL;     // show 0 RPM if no pulse for this long
const unsigned long IDLE_RESET_TIMEOUT_US = 60000000UL;
// const unsigned long DISPLAY_UPDATE_MS = 250UL;       // LCD refresh rate
const unsigned long DISPLAY_UPDATE_MS = 1000UL;       // LCD refresh rate

struct TotalTimeRecord {
  uint32_t sequence;
  uint32_t totalMinutes;
  uint8_t checksum;
};

volatile unsigned long lastPulseMicros = 0;
volatile unsigned long lastActivityMicros = 0;
volatile unsigned long pulseIntervalMicros = 0;
volatile bool hasReceivedPulse = false;

unsigned long lastDisplayMs = 0;
unsigned long lastTimeUpdateMs = 0;
uint32_t runElapsedSeconds = 0;
uint16_t runElapsedRemainderMs = 0;
uint32_t totalElapsedSeconds = 0;
uint16_t totalElapsedRemainderMs = 0;
uint32_t totalMinutesAtStart = 0;
uint32_t lastPersistedTotalMinutes = 0;
uint32_t nextRecordSequence = 1;
uint16_t nextRecordSlot = 0;
int lastShownRpm = -1;
bool backlightOn = true;
uint16_t rpmRecord = 0;

uint8_t recordChecksum(uint32_t sequence, uint32_t totalMinutes) {
  uint8_t checksum = 0xA5;
  for (uint8_t i = 0; i < 4; ++i) {
    checksum = (checksum << 1) | (checksum >> 7);
    checksum ^= static_cast<uint8_t>(sequence >> (i * 8));
    checksum = (checksum << 1) | (checksum >> 7);
    checksum ^= static_cast<uint8_t>(totalMinutes >> (i * 8));
  }
  return checksum;
}

void loadTotalTime() {
  const uint16_t slotCount = EEPROM.length() / sizeof(TotalTimeRecord);
  bool foundRecord = false;
  TotalTimeRecord latestRecord;

  for (uint16_t slot = 0; slot < slotCount; ++slot) {
    TotalTimeRecord record;
    EEPROM.get(slot * sizeof(TotalTimeRecord), record);
    if (record.checksum != recordChecksum(record.sequence, record.totalMinutes)) {
      continue;
    }

    if (!foundRecord ||
        static_cast<int32_t>(record.sequence - latestRecord.sequence) > 0) {
      latestRecord = record;
      nextRecordSlot = (slot + 1) % slotCount;
      foundRecord = true;
    }
  }

  if (foundRecord) {
    totalMinutesAtStart = latestRecord.totalMinutes;
    lastPersistedTotalMinutes = latestRecord.totalMinutes;
    nextRecordSequence = latestRecord.sequence + 1;
  }
}

void persistTotalTime(uint32_t totalMinutes) {
  const uint16_t slotCount = EEPROM.length() / sizeof(TotalTimeRecord);
  TotalTimeRecord record = {
    nextRecordSequence,
    totalMinutes,
    recordChecksum(nextRecordSequence, totalMinutes)
  };

  EEPROM.put(nextRecordSlot * sizeof(TotalTimeRecord), record);
  nextRecordSlot = (nextRecordSlot + 1) % slotCount;
  ++nextRecordSequence;
  lastPersistedTotalMinutes = totalMinutes;
}

void onPulse() {
  unsigned long now = micros();
  unsigned long interval = now - lastPulseMicros;
  if (interval >= MIN_PULSE_INTERVAL_US) {
    pulseIntervalMicros = interval;
    lastPulseMicros = now;
    lastActivityMicros = now;
    hasReceivedPulse = true;
  }
}

void setup() {
  pinMode(SENSOR_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(SENSOR_PIN), onPulse, RISING);

  loadTotalTime();
  lcd.init();
  lcd.backlight();
  lastActivityMicros = micros();
  lastTimeUpdateMs = millis();
}

void loop() {
  unsigned long nowMs = millis();
  unsigned long elapsedMs = nowMs - lastTimeUpdateMs;
  lastTimeUpdateMs = nowMs;
  bool updateDisplay = nowMs - lastDisplayMs >= DISPLAY_UPDATE_MS;
  if (updateDisplay) {
    lastDisplayMs = nowMs;
  }

  unsigned long interval, sinceLastPulse, sinceLastActivity;
  bool running;
  noInterrupts();
  interval = pulseIntervalMicros;
  sinceLastPulse = micros() - lastPulseMicros;
  sinceLastActivity = micros() - lastActivityMicros;
  running = hasReceivedPulse && sinceLastPulse <= ZERO_TIMEOUT_US;
  interrupts();

  if (sinceLastActivity >= IDLE_RESET_TIMEOUT_US && backlightOn) {
    lcd.noBacklight();
    backlightOn = false;
  } else if (sinceLastActivity < IDLE_RESET_TIMEOUT_US && !backlightOn) {
    lcd.backlight();
    backlightOn = true;
  }

  if (running) {
    unsigned long runElapsedMs = elapsedMs + runElapsedRemainderMs;
    runElapsedSeconds += runElapsedMs / 1000;
    runElapsedRemainderMs = runElapsedMs % 1000;

    unsigned long totalElapsedMs = elapsedMs + totalElapsedRemainderMs;
    totalElapsedSeconds += totalElapsedMs / 1000;
    totalElapsedRemainderMs = totalElapsedMs % 1000;
  } else if (hasReceivedPulse && sinceLastPulse >= IDLE_RESET_TIMEOUT_US) {
    runElapsedSeconds = 0;
    runElapsedRemainderMs = 0;
  }

  if (!updateDisplay) {
    return;
  }

  uint32_t totalMinutes = totalMinutesAtStart + totalElapsedSeconds / 60;
  if (totalMinutes > lastPersistedTotalMinutes) {
    persistTotalTime(totalMinutes);
  }

  int rpm = 0;
  if (interval > 0 && sinceLastPulse <= ZERO_TIMEOUT_US) {
    rpm = (int)(60000000UL / (interval * PULSES_PER_REV));
    if (rpm > MAX_RPM) {
      rpm = MAX_RPM;
    }
  }
  if (rpm > rpmRecord) {
    rpmRecord = rpm;
  }

  uint32_t runMinutes = runElapsedSeconds / 60;
  uint32_t runSeconds = runElapsedSeconds % 60;
  char timeLine[17];
  snprintf(timeLine, sizeof(timeLine), "t: %02lu:%02lu T: %lu",
           static_cast<unsigned long>(runMinutes),
           static_cast<unsigned long>(runSeconds),
           static_cast<unsigned long>(totalMinutes));
  lcd.setCursor(0, 0);
  lcd.print(timeLine);

  if (rpm != lastShownRpm) {
    lastShownRpm = rpm;
    char buf[17];
    snprintf(buf, sizeof(buf), "RPM:%4d R:%4u", rpm,
             static_cast<unsigned int>(rpmRecord));
    lcd.setCursor(0, 1);
    lcd.print(buf);
  }
}
