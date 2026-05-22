//#include "Functions/BlinkerJoystick.h"
//#include "Functions/BlinkerText.h"
#include "main.hpp"
#include "HardwareSerial.h"
#include "esp32-hal.h"
#include <Arduino.h>
#define BLINKER_BLE  
#include <Blinker.h>
#include <FastLED.h>

// blinker components define
BlinkerJoystick Joystick1("car-joy");

// FastLED setup
CRGB leds[NUM_LEDS];

// joy coordinate
joy_coor joy_pos;

void joystick1_callback(uint8_t xAxis, uint8_t yAxis)
{
  BLINKER_LOG("Joystick1 X axis: ", xAxis);
  BLINKER_LOG("Joystick1 Y axis: ", yAxis);
  joy_pos.x = xAxis + 128;
  joy_pos.y = yAxis + 128;
  Serial0.print("X=");
  Serial0.print(joy_pos.x);
  Serial0.print(",Y=");
  Serial0.println(joy_pos.y);
}

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  delay(1000);
  FastLED.addLeds<WS2812B, WS2812_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(60);
  leds[0] = CRGB::Black;
  FastLED.show();
  BLINKER_DEBUG.stream(Serial);
  //BLINKER_DEBUG.debugAll();
  Blinker.begin();
  // Serial0.begin(115200);
  Serial0.begin(115200);
  Serial0.println(">>>>>>>>>>>>> System setup <<<<<<<<<<<<<");
  //joy_pos init
  joy_pos.x = 0;
  joy_pos.y = 0;
  Joystick1.attach(joystick1_callback);
}

void loop() {
  // put your main code here, to run repeatedly:
  Blinker.run();
}