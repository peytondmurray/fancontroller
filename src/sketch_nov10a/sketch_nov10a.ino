/*
 * This example shows how to read from a seesaw encoder module.
 * The available encoder API is:
 *      int32_t getEncoderPosition();
        int32_t getEncoderDelta();
        void enableEncoderInterrupt();
        void disableEncoderInterrupt();
        void setEncoderPosition(int32_t pos);
 */
#include "Adafruit_seesaw.h"
#include <seesaw_neopixel.h>
#include "board.h"
#include "ipsdisplay2.h"
#include "ipsdisplay2_resources.h"

#define SS_SWITCH        24
#define SS_NEOPIX        6

#define SEESAW_ADDR      0x36
#define MSGBUF_SIZE      40 // IPS display is 240px wide, and the font is 6x12, so you can fit 40 characters on a line


// MIKROE-5739 socket containing the IPS Display 2 Click. IPS_SOCKET should be set to the socket number printed on the shield, either 1 or 2
#define IPS_SOCKET 2

#ifndef IPSDISPLAY2_FONT_WIDTH
#define IPSDISPLAY2_FONT_WIDTH 6
#endif

// #include "fan.h"

// static fan_t fan;

// void setupFan() {
//     fan_cfg_t cfg;
//     fan_cfg_setup(&cfg);
//     FAN_MAP_MIKROBUS(cfg, MIKROBUS_2); // Use MIKROBUS_1 if the fan is in slot 1.
//     uint8_t info[3];
//     if (fan_init(&fan, &cfg) != I2C_MASTER_SUCCESS ||
//         fan_device_info(&fan, info) != I2C_MASTER_SUCCESS ||
//         fan_enable_fsc(&fan, 0) != I2C_MASTER_SUCCESS ||
//         fan_setting(&fan, 50) != I2C_MASTER_SUCCESS) {
//         Serial.println(F("Fan Click initialization failed"));
//         return;
//     }
//     Serial.println(F("Fan Click set to 50% duty"));
// }

static ipsdisplay2_t ipsdisplay2;
ipsdisplay2_point_t titleLoc = { .x = 60, .y = 12 };

int nCharToPx(int n) {
  // characters are 6px wide, with 1px spacing
  return n*(IPSDISPLAY2_FONT_WIDTH + IPSDISPLAY2_FONT_TEXT_SPACE);
}

// The seesaw is the rotary encoder chip. In addition to the encoder position,
// it also has a button and an RGB LED!
// https://learn.adafruit.com/adafruit-i2c-qt-rotary-encoder/arduino
class Encoder {
    Adafruit_seesaw ss;
    seesaw_NeoPixel sspixel;
    ipsdisplay2_point_t encoderLoc;
    int32_t pos;
    bool button;
    char textBuf[MSGBUF_SIZE];

    ipsdisplay2_point_t textPos;

public:
    void init(ipsdisplay2_t *ips);
    void handle(ipsdisplay2_t *ips);
};

void Encoder::init(ipsdisplay2_t *ips) {

  // Initialize the hardware
  this->sspixel = seesaw_NeoPixel(1, SS_NEOPIX, NEO_GRB + NEO_KHZ800);

  if (! this->ss.begin(SEESAW_ADDR) || ! this->sspixel.begin(SEESAW_ADDR)) {
    Serial.println("Couldn't find seesaw on default address");
    while(1) delay(10);
  }
  uint32_t version = ((this->ss.getVersion() >> 16) & 0xFFFF);
  if (version  != 4991){
    Serial.print("Wrong firmware loaded? Firmware: ");
    Serial.println(version);
    while(1) delay(10);
  }

  this->button = this->ss.digitalRead(SS_SWITCH);
  this->pos = this->ss.getEncoderPosition();
  this->sspixel.setBrightness(20);
  this->sspixel.show();
  this->ss.pinMode(SS_SWITCH, INPUT_PULLUP);

  delay(10);
  this->ss.setGPIOInterrupts((uint32_t)1 << SS_SWITCH, 1);
  this->ss.enableEncoderInterrupt();
  Serial.println("Seesaw initialized");

  // Draw the label which never changes; should only be needed during initialization
  this->textPos = {.x = 10, .y = 30};
  int title_size_nchar = snprintf(this->textBuf, MSGBUF_SIZE, "Rotary encoder: ");
  ipsdisplay2_write_string(ips, this->textPos, this->textBuf, IPSDISPLAY2_COLOR_RED);
  this->textPos.x += nCharToPx(title_size_nchar);
}

/*
 * Read updates to the encoder button and position and update the display.
 */
void Encoder::handle(ipsdisplay2_t *ips) {
  // Get the latest button state. If it's changed, update the position and emit a message to the
  // log.
  bool button = this->ss.digitalRead(SS_SWITCH);
  if (button != this->button) {
    this->button = button;
    if (button) {
      Serial.println("Button released");
    } else {
      Serial.println("Button pushed");
    }
  }

  // Get the latest position. If it has changed, overwrite the position shown on the IPS display
  // and draw the new one.
  int32_t pos = this->ss.getEncoderPosition();
  if (this->pos != pos) {
      // Erase the existing encoder position by drawing it over with the same value,
      // but in background color
      snprintf(this->textBuf, MSGBUF_SIZE, "%d", this->pos);
      ipsdisplay2_write_string(ips, this->textPos, this->textBuf, IPSDISPLAY2_COLOR_BLACK);

      // Now draw the updated position
      snprintf(this->textBuf, MSGBUF_SIZE, "%d", pos);
      ipsdisplay2_write_string(ips, this->textPos, this->textBuf, IPSDISPLAY2_COLOR_RED);
      this->pos = pos;
  }
}

void setupIps() {
    // Note that SPI writes have no acknowledgment from this display.

    // Click initialization
    ipsdisplay2_cfg_t ipsdisplay2_cfg;
    ipsdisplay2_cfg_setup( &ipsdisplay2_cfg );
    IPSDISPLAY2_MAP_MIKROBUS( ipsdisplay2_cfg, IPS_SOCKET );
    Serial.print("MIKROE-5739 display socket ");
    Serial.println(IPS_SOCKET);

    // Arduino digital pin numbers: 14=A0, 15=A1, 16=A2, 17=A3.
    Serial.print("CS=");
    Serial.print(ipsdisplay2_cfg.cs);
    Serial.print(" RST=");
    Serial.print(ipsdisplay2_cfg.rst);
    Serial.print(" DC=");
    Serial.print(ipsdisplay2_cfg.dc);
    Serial.print(" BCK=");
    Serial.println(ipsdisplay2_cfg.bck);

    // Handle errors
    if (SPI_MASTER_ERROR == ipsdisplay2_init(&ipsdisplay2, &ipsdisplay2_cfg)) {
        Serial.println("Display communication init failed");
        for ( ; ; );
    }

    if (IPSDISPLAY2_ERROR == ipsdisplay2_default_cfg(&ipsdisplay2)) {
        Serial.println("Display default configuration failed");
        for ( ; ; );
    }

    // Background and static text that never changes
    ipsdisplay2_fill_screen(&ipsdisplay2, IPSDISPLAY2_COLOR_BLACK);
    ipsdisplay2_write_string(&ipsdisplay2, titleLoc, "Fan controller", IPSDISPLAY2_COLOR_RED);
}

Encoder encoder;

void setup() {
  // Initialize serial communications, which are needed to print to the serial monitor
  // in the Arduino IDE
  Serial.begin(9600);
  while (!Serial) delay(10);

  setupIps();
  encoder.init(&ipsdisplay2);
}

void loop() {
  encoder.handle(&ipsdisplay2);

  // don't overwhelm serial port
  delay(10);
}
