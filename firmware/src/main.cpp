#include <Arduino.h>
#include <Wire.h>

const uint8_t MCP_ADDR = 0x20; // I2C address of the MCP23017
const uint8_t REG_IODIRA = 0x00; // Register address for IODIRA
const uint8_t REG_IODIRB = 0x01; // Register address for IODIRB
const uint8_t REG_GPPUB = 0x0D; // B port pull-ups
const uint8_t REG_GPIOB = 0x13; // Read the columns
const uint8_t REG_OLATA = 0x14; // Output value for the rows
const uint8_t LED_PIN = PIN_PA3; // Pin for the status LED
const unsigned long BAUD = 115200; // Serial baud rate
const uint8_t STABLE_SCANS = 3; // How many reads of the same value before accepting a change
const unsigned long SCAN_INTERVAL_MS = 10; // Time between reads
const unsigned long RETRY_INTERVAL_MS = 1000; // Time between retries to find the MCP


uint8_t sent[8]; // The last sent values by the serial
uint8_t canditate[8]; // The last read row values, waiting for them to be stable
uint8_t stableCount = 0; // How many times the candidate has been read and found to be the same in a row
bool mcpOk = false; // Whether the MCP is responding to reads
unsigned long lastScan = 0; // The last time the MCP was scanned (in milliseconds)
unsigned long lastRetry = 0; // The last time the MCP was retried (in milliseconds)
unsigned long lastLed = 0; // The last time the LED was toggled (in milliseconds)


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
    return -1; // Error
  }
  Wire.requestFrom(MCP_ADDR, (uint8_t)1);
  if (Wire.available()) {
    return Wire.read();
  }
  return -1; // Error
}


bool mcpInit() {
  Wire.begin();
  mcpWrite(REG_IODIRA, 0x00); // Set all A pins as outputs
  mcpWrite(REG_IODIRB, 0xFF); // Set all B pins as inputs
  mcpWrite(REG_GPPUB, 0xFF); // Enable pull-ups on B pins
  return true;
}


uint8_t scanRow() {




