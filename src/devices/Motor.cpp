#include "Motor.h"

#include "../core/HAL.h"
#include "../core/Pins.h"

using ABOTInternal::HAL;
using ABOTInternal::RIGHT_MOTOR_A;
using ABOTInternal::RIGHT_MOTOR_B;
using ABOTInternal::LEFT_MOTOR_A;
using ABOTInternal::LEFT_MOTOR_B;

void MotorDevice::begin() {
  HAL::brake();
}

void MotorDevice::setSpeed(int left, int right) {
  left = constrain(left, -100, 100);
  right = constrain(right, -100, 100);
  int leftPwm = map(left, -100, 100, -255, 255);
  int rightPwm = map(right, -100, 100, -255, 255);
  HAL::motorWrite(LEFT_MOTOR_A, LEFT_MOTOR_B, leftPwm);
  HAL::motorWrite(RIGHT_MOTOR_A, RIGHT_MOTOR_B, rightPwm);
}

void MotorDevice::stop() {
  HAL::brake();
}
