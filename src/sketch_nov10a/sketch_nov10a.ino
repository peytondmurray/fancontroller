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

// The seesaw is the rotary encoder chip. In addition to the encoder position,
// it also has a button and an RGB LED!
// https://learn.adafruit.com/adafruit-i2c-qt-rotary-encoder/arduino
Adafruit_seesaw ss;
seesaw_NeoPixel sspixel = seesaw_NeoPixel(1, SS_NEOPIX, NEO_GRB + NEO_KHZ800);

int32_t drawn_encoder_position;
int32_t encoder_position;
bool button_position = true;
char msgbuf[MSGBUF_SIZE];

void setupRotaryEncoder() {
  if (! ss.begin(SEESAW_ADDR) || ! sspixel.begin(SEESAW_ADDR)) {
    Serial.println("Couldn't find seesaw on default address");
    while(1) delay(10);
  }
  uint32_t version = ((ss.getVersion() >> 16) & 0xFFFF);
  if (version  != 4991){
    Serial.print("Wrong firmware loaded? Firmware: ");
    Serial.println(version);
    while(1) delay(10);
  }
  encoder_position = ss.getEncoderPosition();  // Initialize position

  sspixel.setBrightness(20);
  sspixel.show();
  ss.pinMode(SS_SWITCH, INPUT_PULLUP);

  delay(10);
  ss.setGPIOInterrupts((uint32_t)1 << SS_SWITCH, 1);
  ss.enableEncoderInterrupt();
  Serial.println("Seesaw initialized");
}

void handleRotaryEncoder() {
  bool new_button_position = ss.digitalRead(SS_SWITCH);
  if (new_button_position != button_position) {
    button_position = new_button_position;
    if (button_position) {
      Serial.println("Button released");
    } else {
      Serial.println("Button pushed");
    }
  }

  int32_t new_position = ss.getEncoderPosition();
  if (encoder_position != new_position) {
    // Encoder positions are 32-bit; AVR printf's %d would truncate them.
    // Serial.print("Encoder moved: ");
    // Serial.println(new_position);
    encoder_position = new_position;
  }
}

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

int pxToNChar(int val) {
  return val / 6;
}

int nCharToPx(int val) {
  return val * 6;
}

static ipsdisplay2_t ipsdisplay2;
ipsdisplay2_point_t title_pt = { .x = 60, .y = 12 };

#ifndef IPSDISPLAY2_FONT_WIDTH
#define IPSDISPLAY2_FONT_WIDTH 6
#endif

int title_size_x;
ipsdisplay2_point_t encoder_pt;

char encoderBuf[MSGBUF_SIZE];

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
    ipsdisplay2_write_string(&ipsdisplay2, title_pt, "Fan controller", IPSDISPLAY2_COLOR_RED);

    int title_size_nchar = snprintf(encoderBuf, MSGBUF_SIZE, "Rotary encoder: ");
    encoder_pt.x = 10;
    encoder_pt.y = 30;
    drawn_encoder_position = encoder_position;
    ipsdisplay2_write_string(&ipsdisplay2, encoder_pt, encoderBuf, IPSDISPLAY2_COLOR_RED);
    
    encoder_pt.x = 10+title_size_nchar*(IPSDISPLAY2_FONT_WIDTH + IPSDISPLAY2_FONT_TEXT_SPACE); // characters are 6px wide, with 1px spacing
    snprintf(encoderBuf, MSGBUF_SIZE, "%d", encoder_position);
    ipsdisplay2_write_string(&ipsdisplay2, encoder_pt, encoderBuf, IPSDISPLAY2_COLOR_RED);
}

// Keep polling the encoder during the display demo's viewing pauses.
void displayPause(unsigned long ms) {
    unsigned long started = millis();
    while (millis() - started < ms) {
        handleRotaryEncoder();
        delay(10);
    }
}

void handleIps() {

    if (drawn_encoder_position != encoder_position) {
        // Erase the existing encoder position by drawing it over with the same value,
        // but in background color
        snprintf(encoderBuf, MSGBUF_SIZE, "%d", drawn_encoder_position);
        ipsdisplay2_write_string(&ipsdisplay2, encoder_pt, encoderBuf, IPSDISPLAY2_COLOR_BLACK);

        // Now draw the updated position
        snprintf(encoderBuf, MSGBUF_SIZE, "%d", encoder_position);
        ipsdisplay2_write_string(&ipsdisplay2, encoder_pt, encoderBuf, IPSDISPLAY2_COLOR_RED);
        drawn_encoder_position = encoder_position;  
    }
    
    // Serial.println("Display test: BLUE");
    // ipsdisplay2_write_string(&ipsdisplay2, start_pt, "MIKROE", IPSDISPLAY2_COLOR_WHITE);
    // ipsdisplay2_fill_screen ( &ipsdisplay2, IPSDISPLAY2_COLOR_BLACK );
    // displayPause(1000);
    // start_pt.x = 60;
    // start_pt.y = 70;
    // ipsdisplay2_write_string ( &ipsdisplay2, start_pt, "      MIKROE      ", IPSDISPLAY2_COLOR_RED );
    // start_pt.y += 20;
    // ipsdisplay2_write_string ( &ipsdisplay2, start_pt, " IPS display Click", IPSDISPLAY2_COLOR_RED );
    // start_pt.y += 20;
    // ipsdisplay2_write_string ( &ipsdisplay2, start_pt, "     240x240px    ", IPSDISPLAY2_COLOR_RED );
    // start_pt.y += 20;
    // ipsdisplay2_write_string ( &ipsdisplay2, start_pt, "ST7789V controller", IPSDISPLAY2_COLOR_RED );
    // start_pt.y += 20;
    // ipsdisplay2_write_string ( &ipsdisplay2, start_pt, "   TEST EXAMPLE   ", IPSDISPLAY2_COLOR_RED );
    // displayPause(3000);

    // Serial.print(" RGB fill screen example\r\n\n");
    // ipsdisplay2_fill_screen ( &ipsdisplay2, IPSDISPLAY2_COLOR_RED );
    // displayPause(1000);
    // ipsdisplay2_fill_screen ( &ipsdisplay2, IPSDISPLAY2_COLOR_LIME );
    // displayPause(1000);
    // ipsdisplay2_fill_screen ( &ipsdisplay2, IPSDISPLAY2_COLOR_BLUE );
    // displayPause(1000);

    // Serial.print(" Drawing objects example\r\n\n");
    // ipsdisplay2_fill_screen ( &ipsdisplay2, IPSDISPLAY2_COLOR_BLACK );
    // displayPause(1000);
    // start_pt.x = IPSDISPLAY2_POS_WIDTH_MIN;
    // start_pt.y = IPSDISPLAY2_POS_HEIGHT_MIN;
    // end_pt.x = IPSDISPLAY2_POS_WIDTH_MAX;
    // end_pt.y = IPSDISPLAY2_POS_HEIGHT_MAX;
    // ipsdisplay2_draw_line ( &ipsdisplay2, start_pt, end_pt, IPSDISPLAY2_COLOR_BLUE );
    // displayPause(1000);
    // start_pt.x = IPSDISPLAY2_POS_WIDTH_MAX;
    // start_pt.y = IPSDISPLAY2_POS_HEIGHT_MIN;
    // end_pt.x = IPSDISPLAY2_POS_WIDTH_MIN;
    // end_pt.y = IPSDISPLAY2_POS_HEIGHT_MAX;
    // ipsdisplay2_draw_line ( &ipsdisplay2, start_pt, end_pt, IPSDISPLAY2_COLOR_BLUE );
    // displayPause(1000);
    // start_pt.x = 60;
    // start_pt.y = 40;
    // end_pt.x = 180;
    // end_pt.y = 100;
    // ipsdisplay2_draw_rectangle ( &ipsdisplay2, start_pt, end_pt, IPSDISPLAY2_COLOR_CYAN );
    // displayPause(1000);
    // start_pt.y += 100;
    // end_pt.y += 100;
    // ipsdisplay2_draw_rectangle ( &ipsdisplay2, start_pt, end_pt, IPSDISPLAY2_COLOR_CYAN );
    // displayPause(1000);
    // start_pt.x = 120;
    // start_pt.y = 120;
    // ipsdisplay2_draw_circle ( &ipsdisplay2, start_pt, 119, IPSDISPLAY2_COLOR_MAGENTA );
    // displayPause(2000);
}

void setup() {

  // Initialize the message buffer
  for (int i = 0; i<MSGBUF_SIZE; i++) {
    msgbuf[i] = '\0';
  }

  // Initialize serial communications, which are needed to print to the serial monitor
  // in the Arduino IDE
  Serial.begin(9600);
  while (!Serial) delay(10);

  setupRotaryEncoder();
  setupIps();
}

void loop() {
  handleRotaryEncoder();
  handleIps();

  // don't overwhelm serial port
  delay(10);
}
