#include <FastLED.h>
#include <Arduino.h>
#include <cstdint>

#define WS2812_PIN 48
#define NUM_LEDS 1

struct joy_coor
{
    int8_t x;
    int8_t y;
};