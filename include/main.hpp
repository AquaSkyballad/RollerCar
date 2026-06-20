#include <FastLED.h>
#include <Arduino.h>
#include <cstdint>

// Blinker BLE
#define BLINKER_BLE
// define ticktime
#define TICKTIME 10
// on broad ws2812
#define WS2812_PIN 48
#define NUM_LEDS 1
// Motor control pin definitions
#define MOTOR_LEFT_IN1 4 // IN3
#define MOTOR_LEFT_IN2 5 // IN5
#define MOTOR_LEFT_EN 6 // EN2
#define MOTOR_RIGHT_IN1 7 // IN1
#define MOTOR_RIGHT_IN2 8 // IN2
#define MOTOR_RIGHT_EN 15 //EN1

#define MOTOR_REVERSE 0
#define MOTOR_DEAD_TIME_US 500  // H桥死区时间（微秒），方向切换时两臂全关的等待时间

// PWM cfg
#define PWM_FREQ 1000
#define PWM_RES  8
const int pwmChannelA = 0;
const int pwmChannelB = 1;


// flag def
#define BLE_CONN_F 0x01
#define DATA_ACT_F 0x02


struct Joy_coor_t
{
    int8_t x;
    int8_t y;
};

struct MotorState_t
{
    int8_t left;
    int8_t right;
};

struct Tick_t
{
    uint32_t step;
    uint32_t lastTick;
    uint32_t counter;
};