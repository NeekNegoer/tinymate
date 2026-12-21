#include <Arduino.h>
#include <Wire.h>

const uint8_t MCP_ADDR = 0x20; // I2C address of the MCP23017
const uint8_t REG_IODIRA = 0x00; // Direction of port A (rows), 1 = input
const uint8_t REG_IODIRB = 0x01; // Direction of port B (columns), 1 = input
const uint8_t REG_GPPUB = 0x0D; // B port pull-ups
const uint8_t REG_GPIOB = 0x13; // Read the columns
const uint8_t REG_OLATA = 0x14; // Output value for the rows
const uint8_t LED_PIN = PIN_PA3; // Pin for the status LED
const unsigned long BAUD = 115200; // Serial baud rate
const uint8_t STABLE_SCANS = 3; // How many reads of the same value before accepting a change
const unsigned long SCAN_INTERVAL_MS = 10; // Time between reads
const unsigned long RETRY_INTERVAL_MS = 1000; // Time between retries to find the MCP


uint8_t sent[8]; // The last board state sent over serial (1 bit per square, 1 = piece)
uint8_t candidate[8]; // The last read board state, waiting to be stable
uint8_t stableCount = 0; // How many scans in a row matched the candidate
bool mcpOk = false; // Whether the MCP is responding
unsigned long lastScan = 0; // The last time the board was scanned (in milliseconds)
unsigned long lastRetry = 0; // The last time we tried to find the MCP (in milliseconds)
unsigned long lastLed = 0; // The last time the LED changed (in milliseconds)


void mcpWrite(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(MCP_ADDR);
  Wire.write(reg);
  Wire.write(value);
  Wire.endTransmission();
}


uint8_t mcpRead(uint8_t reg) {
  Wire.beginTransmission(MCP_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission() != 0) {
    return 0xFF; // Error: reads as "no pieces"
  }
  Wire.requestFrom(MCP_ADDR, (uint8_t)1);
  if (Wire.available()) {
    return Wire.read();
  }
  return 0xFF; // Error: reads as "no pieces"
}


bool mcpInit() {
  Wire.beginTransmission(MCP_ADDR);
  if (Wire.endTransmission() != 0) {
    return false; // MCP didn't answer
  }
  mcpWrite(REG_IODIRB, 0xFF); // All B pins (columns) as inputs
  mcpWrite(REG_GPPUB, 0xFF); // Pull-ups on the columns
  mcpWrite(REG_OLATA, 0x00); // Rows output LOW when they are enabled
  mcpWrite(REG_IODIRA, 0xFF); // All rows as inputs (disabled) for now
  return true;
}


// Returns one byte for the row: bit c = 1 means there is a piece on column c.
// Only the scanned row is an output (LOW). The others stay as inputs, so two
// rows never short each other through the reed switches.
uint8_t scanRow(uint8_t row) {
  mcpWrite(REG_IODIRA, (uint8_t)~(1 << row)); // Enable only this row
  delayMicroseconds(50); // Wait for the signals to settle
  uint8_t cols = mcpRead(REG_GPIOB); // Read the columns (piece = 0)
  mcpWrite(REG_IODIRA, 0xFF); // Disable all rows again
  return (uint8_t)~cols; // Invert so piece = 1
}

void scanBoard(uint8_t result[8]) {
  for (uint8_t row = 0; row < 8; row++) {
    result[row] = scanRow(row);
  }
}

bool sameBoard(const uint8_t a[8], const uint8_t b[8]) {
  for (uint8_t i = 0; i < 8; i++) {
    if (a[i] != b[i]) {
      return false;
    }
  }
  return true;
}

void copyBoard(uint8_t dst[8], const uint8_t src[8]) {
  for (uint8_t i = 0; i < 8; i++) {
    dst[i] = src[i];
  }
}

// Turns a number from 0 to 15 into its hex character ('0'-'9', 'A'-'F').
char hexDigit(uint8_t nibble) {
  if (nibble < 10) {
    return '0' + nibble;
  }
  return 'A' + (nibble - 10);
}

// Sends "B" + 16 hex characters (row 0 first) + newline.
// Example with rows 0, 1, 6 and 7 full: BFFFF00000000FFFF
void sendBoard(const uint8_t board[8]) {
  Serial.write('B');
  for (uint8_t i = 0; i < 8; i++) {
    Serial.write(hexDigit(board[i] >> 4));
    Serial.write(hexDigit(board[i] & 0x0F));
  }
  Serial.write('\n');
}

void sendError() {
  Serial.write('E');
  Serial.write('\n');
}

// Commands: '?' = send the current board. Everything else is ignored.
void handleSerial() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '?') {
      if (mcpOk) {
        sendBoard(sent);
      } else {
        sendError();
      }
    }
  }
}

// MCP ok: short blink every second. MCP error: fast blinking.
void updateLed() {
  unsigned long now = millis();
  if (mcpOk) {
    unsigned long phase = now % 1000;
    digitalWrite(LED_PIN, phase < 50 ? HIGH : LOW);
  } else if (now - lastLed >= 100) {
    lastLed = now;
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));
  }
}

void setup() {
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  Serial.begin(BAUD);
  Wire.begin();
  mcpOk = mcpInit();
  if (mcpOk) {
    scanBoard(sent);
    copyBoard(candidate, sent);
    sendBoard(sent);
  } else {
    sendError();
  }
  lastScan = millis();
  lastRetry = millis();
}


void loop() {
  handleSerial();
  updateLed();

  unsigned long now = millis();

  if (!mcpOk) {
    if (now - lastRetry >= RETRY_INTERVAL_MS) {
      lastRetry = now;
      mcpOk = mcpInit();
      if (mcpOk) {
        scanBoard(sent);
        copyBoard(candidate, sent);
        stableCount = 0;
        sendBoard(sent);
      }
    }
    return;
  }

  if (now - lastScan < SCAN_INTERVAL_MS) {
    return;
  }
  lastScan = now;

  uint8_t current[8];
  scanBoard(current);

  // Debounce: only accept a new board after it reads the same STABLE_SCANS times in a row
  if (sameBoard(current, candidate)) {
    if (stableCount < 255) {
      stableCount++;
    }
  } else {
    copyBoard(candidate, current);
    stableCount = 0;
  }

  if (stableCount >= STABLE_SCANS && !sameBoard(candidate, sent)) {
    copyBoard(sent, candidate);
    sendBoard(sent);
  }
}
