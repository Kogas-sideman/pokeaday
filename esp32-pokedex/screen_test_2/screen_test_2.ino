/*
  Screen test 2 for the Waveshare ESP32-S3-Touch-LCD-3.5

  A stricter test that uses no screen libraries. Every couple of seconds it resets the
  screen, starts it from scratch, listens for any reply, and fills it with one color:
  RED, GREEN, BLUE, WHITE, over and over. Leave it running while you reseat or gently
  press the ribbon cable connector. (Unplug USB before taking the ribbon out.)

  "Wire readings" are taken once at power-on, using the ESP32's touch-sensor hardware.
  A wire with the ribbon attached reads differently from one with nothing on the end,
  so compare the numbers with the ribbon in and with the ribbon out.
*/

#include <Wire.h>

const int LCD_MOSI = 1;
const int LCD_MISO = 2;
const int LCD_DC = 3;
const int LCD_SCLK = 5;
const int LCD_BACKLIGHT = 6;
const int I2C_SDA = 8;
const int I2C_SCL = 7;

const int RESET_CHIP = 0x20;   // TCA9554; its pin 1 is the screen's reset line

String wireReadings;
int attempt = 0;

// ===================== RESET LINE =====================

bool writeResetChip(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(RESET_CHIP);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

bool resetScreen() {
  bool ok = writeResetChip(1, 0xFF);        // outputs high
  ok = writeResetChip(3, 0xFD) && ok;       // only pin 1 is an output
  delay(20);
  ok = writeResetChip(1, 0xFD) && ok;       // pin 1 low: hold in reset
  delay(50);
  ok = writeResetChip(1, 0xFF) && ok;       // pin 1 high: run
  delay(150);
  return ok;
}

// ===================== TALKING TO THE SCREEN =====================

void sendByte(uint8_t value) {
  for (int bit = 7; bit >= 0; bit--) {
    digitalWrite(LCD_MOSI, (value >> bit) & 1);
    digitalWrite(LCD_SCLK, HIGH);
    digitalWrite(LCD_SCLK, LOW);
  }
}

void sendCommand(uint8_t command) {
  digitalWrite(LCD_DC, LOW);
  sendByte(command);
  digitalWrite(LCD_DC, HIGH);
}

// Sends a command, then listens for 32 bits on one wire.
// Some panels reply on MISO, others reply on the same wire they listen on (MOSI).
uint32_t listen(uint8_t command, int wire, int pullMode) {
  pinMode(LCD_MOSI, OUTPUT);
  sendCommand(command);
  pinMode(wire, pullMode);
  uint32_t bits = 0;
  for (int i = 0; i < 32; i++) {
    delayMicroseconds(3);
    bits = (bits << 1) | (uint32_t)digitalRead(wire);
    digitalWrite(LCD_SCLK, HIGH);
    delayMicroseconds(3);
    digitalWrite(LCD_SCLK, LOW);
  }
  pinMode(LCD_MOSI, OUTPUT);
  return bits;
}

// If nothing is driving the wire, it just follows the pull resistor:
// all 1s when pulled up and all 0s when pulled down. Anything else is a reply.
bool gotReply(const char* name, uint8_t command, int wire) {
  uint32_t up = listen(command, wire, INPUT_PULLUP);
  uint32_t down = listen(command, wire, INPUT_PULLDOWN);
  bool reply = (up != 0xFFFFFFFF) || (down != 0);
  Serial.printf("   %s, command %02X: %08lX / %08lX %s\n", name, command,
                (unsigned long)up, (unsigned long)down, reply ? "<-- REPLY" : "silent");
  return reply;
}

void startScreen() {
  sendCommand(0x01);                   // software reset
  delay(150);
  sendCommand(0x11);                   // wake up
  delay(150);
  sendCommand(0x3A); sendByte(0x55);   // 16-bit color
  sendCommand(0x36); sendByte(0x48);   // portrait
  sendCommand(0x21);                   // this panel uses inverted colors
  sendCommand(0x29);                   // display on
  delay(50);
}

void fillScreen(uint16_t color) {
  sendCommand(0x2A);
  sendByte(0x00); sendByte(0x00); sendByte(0x01); sendByte(0x3F);
  sendCommand(0x2B);
  sendByte(0x00); sendByte(0x00); sendByte(0x01); sendByte(0xDF);
  sendCommand(0x2C);
  for (long i = 0; i < 320L * 480L; i++) {
    sendByte(color >> 8);
    sendByte(color & 0xFF);
  }
}

// ===================== SETUP AND LOOP =====================

void measureWires() {
  const int pins[] = { LCD_MOSI, LCD_MISO, LCD_DC, LCD_SCLK };
  const char* names[] = { "MOSI", "MISO", "DC", "SCLK" };
  for (int i = 0; i < 4; i++) {
    unsigned long total = 0;
    touchRead(pins[i]);                // throw away the first reading
    for (int n = 0; n < 8; n++) total += touchRead(pins[i]);
    wireReadings += String(names[i]) + "=" + String(total / 8) + "  ";
  }
}

void setup() {
  Serial.begin(115200);
  measureWires();                      // must happen before the pins are used for anything else

  pinMode(LCD_BACKLIGHT, OUTPUT);
  digitalWrite(LCD_BACKLIGHT, HIGH);
  pinMode(LCD_SCLK, OUTPUT);
  pinMode(LCD_MOSI, OUTPUT);
  pinMode(LCD_DC, OUTPUT);
  digitalWrite(LCD_SCLK, LOW);
  Wire.begin(I2C_SDA, I2C_SCL);
}

void loop() {
  const char* names[] = { "RED", "GREEN", "BLUE", "WHITE" };
  const uint16_t colors[] = { 0xF800, 0x07E0, 0x001F, 0xFFFF };
  int which = attempt % 4;
  attempt++;

  bool resetOk = resetScreen();
  Serial.printf("\nAttempt %d, should be %s. Reset line %s\n", attempt, names[which],
                resetOk ? "OK" : "FAILED");
  Serial.println("   Wire readings at power-on: " + wireReadings);

  int replies = 0;
  replies += gotReply("MISO", 0xD3, LCD_MISO);
  replies += gotReply("MISO", 0x04, LCD_MISO);
  resetScreen();                       // clean start before trying the other wire
  replies += gotReply("MOSI", 0xD3, LCD_MOSI);
  replies += gotReply("MOSI", 0x04, LCD_MOSI);
  Serial.println(replies ? "   RESULT: the screen is answering!" : "   RESULT: no answer from the screen");

  resetScreen();
  startScreen();
  fillScreen(colors[which]);
  delay(1500);
}
