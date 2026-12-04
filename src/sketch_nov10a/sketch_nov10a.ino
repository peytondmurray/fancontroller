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
#include "fan.h"

#define SS_SWITCH        24
#define SS_NEOPIX        6

#define SEESAW_ADDR      0x36
#define MSGBUF_SIZE      40 // IPS display is 240px wide, and the font is 6x12, so you can fit 40 characters on a line


#ifndef IPSDISPLAY2_FONT_WIDTH
#define IPSDISPLAY2_FONT_WIDTH 6
#endif

int nCharToPx(int n) {
  // characters are 6px wide, with 1px spacing
  return n*(IPSDISPLAY2_FONT_WIDTH + IPSDISPLAY2_FONT_TEXT_SPACE);
}

class Fan {
    fan_t fan;
    fan_cfg_t cfg;
    uint8_t info[3]; // [Product ID, manufacturer ID, and revision]
    int duty;
    uint16_t speed;
    char textBuf[MSGBUF_SIZE];
    ipsdisplay2_t *ips;
    ipsdisplay2_point_t dutyCyclePos;
    ipsdisplay2_point_t tachPos;

public:
    void init(ipsdisplay2_t *ips);
    void setFan(int duty);
    void handle(int32_t encoderPos);
    int encoderPosToDuty(int32_t encoderPos);
};

void Fan::init(ipsdisplay2_t *ips) {
    fan_cfg_setup(&this->cfg);

    // This is the actual slot the fan controller sits in on the board; MIKROBUS_1 or MIKROBUS_2.
    // Need a bunch of extra parenthesis because this is a stupid macro
    FAN_MAP_MIKROBUS(this->cfg, MIKROBUS_1);

    // Initialize the fan. `fan_enable_fsc(&fan, 0)` I think disables whatever the fan speed control
    // algorithm is on the fan click and just allows us to set duty cycle directly
    if (
        fan_init(&(this->fan), &(this->cfg)) != I2C_MASTER_SUCCESS ||
        fan_device_info(&(this->fan), this->info) != I2C_MASTER_SUCCESS ||
        fan_enable_fsc(&(this->fan), 0) != I2C_MASTER_SUCCESS
    ) {
        Serial.println("Fan Click initialization failed");
        return;
    }

    this->speed = 0;
    this->duty = 0;

    int nchar = 0;
    this->ips = ips;
    this->dutyCyclePos = {.x = 10, .y = 50};
    nchar = snprintf(this->textBuf, MSGBUF_SIZE, "Fan duty cycle: ");
    ipsdisplay2_write_string(this->ips, this->dutyCyclePos, this->textBuf, IPSDISPLAY2_COLOR_RED);
    this->dutyCyclePos.x += nCharToPx(nchar);

    this->tachPos = {.x = 10, .y = 70};
    nchar = snprintf(this->textBuf, MSGBUF_SIZE, "Fan speed: ");
    ipsdisplay2_write_string(this->ips, this->tachPos, this->textBuf, IPSDISPLAY2_COLOR_RED);
    this->tachPos.x += nCharToPx(nchar);
}

void Fan::setFan(int duty) {
  if (duty < 0 || duty > 100) {
    Serial.println("Duty cycle must be between 0 and 100.");
    return;
  }
  if (fan_setting(&this->fan, duty) != I2C_MASTER_SUCCESS) {
    Serial.println(
        "Fan control set to fan speed algorithm control mode; `fan_setting()` is not allowed"
    );
  };
  return;
}

int Fan::encoderPosToDuty(int32_t encoderPos) {
  int duty = static_cast<int>(encoderPos);
  if (duty < 0) {
    return 0;
  } else if (duty > 100) {
    return 100;
  } else {
    return duty;
  }
}

void Fan::handle(int32_t encoderPos) {
  uint16_t speed;
  if (fan_get_tach(&(this->fan), &speed) != I2C_MASTER_SUCCESS) {
    Serial.println("Can't get fan speed.");
  } else {
      if (this->speed != speed) {
          // Erase the existing speed by drawing it over with the same value,
          // but in background color
          snprintf(this->textBuf, MSGBUF_SIZE, "%d", this->speed);
          ipsdisplay2_write_string(this->ips, this->tachPos, this->textBuf, IPSDISPLAY2_COLOR_BLACK);

          // Now draw the updated speed
          snprintf(this->textBuf, MSGBUF_SIZE, "%d", speed);
          ipsdisplay2_write_string(this->ips, this->tachPos, this->textBuf, IPSDISPLAY2_COLOR_RED);
          this->speed = speed;
      }


  }

  int duty = encoderPosToDuty(encoderPos);
  if (this->duty != duty) {
      // Erase the existing duty by drawing it over with the same value,
      // but in background color
      snprintf(this->textBuf, MSGBUF_SIZE, "%d", this->duty);
      ipsdisplay2_write_string(this->ips, this->dutyCyclePos, this->textBuf, IPSDISPLAY2_COLOR_BLACK);

      // Now draw the updated duty
      snprintf(this->textBuf, MSGBUF_SIZE, "%d", duty);
      ipsdisplay2_write_string(this->ips, this->dutyCyclePos, this->textBuf, IPSDISPLAY2_COLOR_RED);
      this->duty = duty;
  }
  return;
}

static ipsdisplay2_t ipsdisplay2;
ipsdisplay2_point_t titleLoc = { .x = 60, .y = 12 };

// The seesaw is the rotary encoder chip. In addition to the encoder position,
// it also has a button and an RGB LED!
// https://learn.adafruit.com/adafruit-i2c-qt-rotary-encoder/arduino
class Encoder {
    Adafruit_seesaw ss;
    seesaw_NeoPixel sspixel;
    int32_t pos;
    bool button;
    char textBuf[MSGBUF_SIZE];
    ipsdisplay2_t *ips;
    ipsdisplay2_point_t textPos;

public:
    void init(ipsdisplay2_t *ips);
    void handle();
    int32_t getPos();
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
  this->ips = ips;
  this->textPos = {.x = 10, .y = 30};
  int title_size_nchar = snprintf(this->textBuf, MSGBUF_SIZE, "Rotary encoder: ");
  ipsdisplay2_write_string(this->ips, this->textPos, this->textBuf, IPSDISPLAY2_COLOR_RED);
  this->textPos.x += nCharToPx(title_size_nchar);
}

int32_t Encoder::getPos() {
  return this->pos;
}

/*
 * Read updates to the encoder button and position and update the display.
 */
void Encoder::handle() {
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
      ipsdisplay2_write_string(this->ips, this->textPos, this->textBuf, IPSDISPLAY2_COLOR_BLACK);

      // Now draw the updated position
      snprintf(this->textBuf, MSGBUF_SIZE, "%d", pos);
      ipsdisplay2_write_string(this->ips, this->textPos, this->textBuf, IPSDISPLAY2_COLOR_RED);
      this->pos = pos;
  }
}

void setupIps() {
    // Note that SPI writes have no acknowledgment from this display.

    // Click initialization
    ipsdisplay2_cfg_t ipsdisplay2_cfg;
    ipsdisplay2_cfg_setup( &ipsdisplay2_cfg );
    IPSDISPLAY2_MAP_MIKROBUS( ipsdisplay2_cfg, MIKROBUS_2 ); // This is the actual slot the IPS display sits in on the board; MIKROBUS_1 or MIKROBUS_2.
    Serial.print("MIKROE-5739 display socket ");
    Serial.println(MIKROBUS_2);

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
Fan fan;

void setup() {
  // Initialize serial communications, which are needed to print to the serial monitor
  // in the Arduino IDE
  Serial.begin(9600);
  while (!Serial) delay(10);

  setupIps();
  encoder.init(&ipsdisplay2);
  fan.init(&ipsdisplay2);
}

void loop() {
  encoder.handle();
  fan.handle(encoder.getPos());

  // don't overwhelm serial port
  delay(10);
}
