#include "main.hpp"
#include "HardwareSerial.h"
#include "TickManager.hpp"
#include "esp32-hal-gpio.h"
#include "esp32-hal-ledc.h"
#include "esp32-hal.h"
#include <Arduino.h>
#include <Blinker.h>
#include <FastLED.h>

// l298n motor control
void motor_init() {
  // Motor control init
  pinMode(MOTOR_LEFT_IN1, OUTPUT);
  pinMode(MOTOR_LEFT_IN2, OUTPUT);
  pinMode(MOTOR_LEFT_EN, OUTPUT);
  pinMode(MOTOR_RIGHT_IN1, OUTPUT);
  pinMode(MOTOR_RIGHT_IN2, OUTPUT);
  pinMode(MOTOR_RIGHT_EN, OUTPUT);
  // PWM setup
  ledcSetup(pwmChannelA, PWM_FREQ, PWM_RES);
  ledcSetup(pwmChannelB, PWM_FREQ, PWM_RES);
  ledcAttachPin(MOTOR_LEFT_EN, pwmChannelA);
  ledcAttachPin(MOTOR_RIGHT_EN, pwmChannelB);
  // Set initial motor state to stopped
  digitalWrite(MOTOR_LEFT_IN1, LOW);
  digitalWrite(MOTOR_LEFT_IN2, LOW);
  digitalWrite(MOTOR_RIGHT_IN1, LOW);
  digitalWrite(MOTOR_RIGHT_IN2, LOW);
  ledcWrite(pwmChannelA, 0);
  ledcWrite(pwmChannelB, 0);
}

void motor_control(MotorState_t state) {
  // 根据 MOTOR_REVERSE 宏确定正转和反转时的引脚状态
  const uint8_t forwardIn1 = (MOTOR_REVERSE == 0) ? HIGH : LOW;
  const uint8_t forwardIn2 = (MOTOR_REVERSE == 0) ? LOW  : HIGH;
  const uint8_t reverseIn1 = (MOTOR_REVERSE == 0) ? LOW  : HIGH;
  const uint8_t reverseIn2 = (MOTOR_REVERSE == 0) ? HIGH : LOW;

  // 记录上一轮方向，用于死区检测（-1=反转, 0=停止, 1=正转）
  static int8_t prevRightDir = 0;
  static int8_t prevLeftDir  = 0;

  int8_t rightDir = (state.right > 0) ? 1 : ((state.right < 0) ? -1 : 0);
  int8_t leftDir  = (state.left  > 0) ? 1 : ((state.left  < 0) ? -1 : 0);

  // r and l are in the range of -128 to 127
  // Map them to PWM values (0-255)
  int pwmRight = map(abs(state.right), 0, 128, 0, 255);
  int pwmLeft  = map(abs(state.left),  0, 128, 0, 255);

  // --- 右电机控制（含死区） ---
  if (rightDir != prevRightDir) {
    // 方向发生变化：先关断所有桥臂，插入死区
    digitalWrite(MOTOR_RIGHT_IN1, LOW);
    digitalWrite(MOTOR_RIGHT_IN2, LOW);
    delayMicroseconds(MOTOR_DEAD_TIME_US);
  }

  if (state.right > 0) {
    digitalWrite(MOTOR_RIGHT_IN1, forwardIn1);
    digitalWrite(MOTOR_RIGHT_IN2, forwardIn2);
    ledcWrite(pwmChannelB, pwmRight);
    Serial0.print("Right Motor Forward, PWM: ");
    Serial0.println(pwmRight);
  } else if (state.right == 0) {
    // 已在死区中设为 LOW，无需重复
    ledcWrite(pwmChannelB, 0);
    Serial0.println("Right Motor Stopped, PWM: 0");
  } else {
    digitalWrite(MOTOR_RIGHT_IN1, reverseIn1);
    digitalWrite(MOTOR_RIGHT_IN2, reverseIn2);
    ledcWrite(pwmChannelB, pwmRight);
    Serial0.print("Right Motor Reverse, PWM: ");
    Serial0.println(pwmRight);
  }
  prevRightDir = rightDir;

  // --- 左电机控制（含死区） ---
  if (leftDir != prevLeftDir) {
    digitalWrite(MOTOR_LEFT_IN1, LOW);
    digitalWrite(MOTOR_LEFT_IN2, LOW);
    delayMicroseconds(MOTOR_DEAD_TIME_US);
  }

  if (state.left > 0) {
    digitalWrite(MOTOR_LEFT_IN1, forwardIn1);
    digitalWrite(MOTOR_LEFT_IN2, forwardIn2);
    ledcWrite(pwmChannelA, pwmLeft);
    Serial0.print("Left Motor Forward, PWM: ");
    Serial0.println(pwmLeft);
  } else if (state.left == 0) {
    ledcWrite(pwmChannelA, 0);
    Serial0.println("Left Motor Stopped, PWM: 0");
  } else {
    digitalWrite(MOTOR_LEFT_IN1, reverseIn1);
    digitalWrite(MOTOR_LEFT_IN2, reverseIn2);
    ledcWrite(pwmChannelA, pwmLeft);
    Serial0.print("Left Motor Reverse, PWM: ");
    Serial0.println(pwmLeft);
  }
  prevLeftDir = leftDir;
}


void map_speed(Joy_coor_t joy, MotorState_t &motor) {
  int left = joy.y + joy.x;
  int right = joy.y - joy.x;

  int maxAbs = max(abs(left), abs(right));
  if (maxAbs > 127) {
    left = (left * 127) / maxAbs;
    right = (right * 127) / maxAbs;
  }

  motor.left = left;
  motor.right = right;
}

// blinker components define
BlinkerJoystick Joystick1("car-joy");

// FastLED setup
CRGB leds[NUM_LEDS];

bool ledBlinkState = false;
bool last_connected = false;

// joy coordinate
Joy_coor_t joy_pos;

// motor state
MotorState_t motor_state;

void joystick1_callback(uint8_t xAxis, uint8_t yAxis) {
  BLINKER_LOG("Joystick1 X axis: ", xAxis);
  BLINKER_LOG("Joystick1 Y axis: ", yAxis);
  joy_pos.x = xAxis - 128;
  joy_pos.y = yAxis - 128;
  Serial0.print("X=");
  Serial0.print(joy_pos.x);
  Serial0.print(",Y=");
  Serial0.println(joy_pos.y);
  TickMgr.semaphoreSet(DATA_ACT_F);
}

void main_task() {
  if (Blinker.connected()) {
    TickMgr.semaphoreSet(BLE_CONN_F);
    if (!last_connected) {
      leds[0] = CRGB::Black;
      FastLED.show();
    }
    last_connected = true;
  } else {
    last_connected = false;
    TickMgr.semaphoreClear(BLE_CONN_F);
    TickMgr.semaphoreClear(DATA_ACT_F);
    joy_pos = {0, 0};
    motor_control({0, 0}); // 断开连接时立即停止电机
  }
}

void data_task() {
  if (TickMgr.semaphoreCheck(DATA_ACT_F)) {
    // motor control
    map_speed(joy_pos, motor_state);
    motor_control(motor_state);
    // led activity indicator
    leds[0] = CRGB::Lime;
    FastLED.show();
    TickMgr.addDelayedTask(
        []() {
          leds[0] = CRGB::Black;
          FastLED.show();
        },
        10); // 100ms 熄灭，避免拖尾

    TickMgr.semaphoreClear(DATA_ACT_F);
  }
}

void led_blink_task() {
  if (!TickMgr.semaphoreCheck(BLE_CONN_F)) {
    // 如果 BLE 未连接，且当前没有数据活动指示（避免覆盖绿色）
    if (!TickMgr.semaphoreCheck(DATA_ACT_F)) {
      ledBlinkState = !ledBlinkState;
      if (ledBlinkState) {
        leds[0] = CRGB::Gold;
      } else {
        leds[0] = CRGB::Black;
      }
      FastLED.show();
    }
  } else {
    // 连接状态下，由 data_task 负责 LED，这里不做任何事
  }
}

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  Serial0.begin(115200);
  delay(1000);
  Serial0.println(">>>>>>>>>>>>> System setup <<<<<<<<<<<<<");

  Serial0.println("Motor control init...");
  motor_init();

  Serial0.println("TickManager init...");
  TickMgr.begin();
  TickMgr.addTask(main_task, 1);
  TickMgr.addTask(data_task, 2);
  TickMgr.addTask(led_blink_task, 30);

  Serial0.println("FastLED init...");
  FastLED.addLeds<WS2812B, WS2812_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(20);
  leds[0] = CRGB::DeepSkyBlue;
  FastLED.show();
  delay(500);
  leds[0] = CRGB::Black;
  FastLED.show();

  // BLINKER_DEBUG.stream(Serial);
  // BLINKER_DEBUG.debugAll();
  Serial0.println("Blinker SDK init...");
  Blinker.begin();
  // joy_pos init
  joy_pos = {0, 0};
  Joystick1.attach(joystick1_callback);
}

void loop() {
  // put your main code here, to run repeatedly:
  Blinker.run();
  TickMgr.update();
}