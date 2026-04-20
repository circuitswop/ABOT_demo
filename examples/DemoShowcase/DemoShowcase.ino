#include <ABOT.h>
#include <vector>
#include "driver/i2s.h"
#include "core/HAL.h"

static const int SCREEN_WIDTH = 128;
static const int SCREEN_HEIGHT = 64;

static int Mode = 0;
static const int ModeMax = 9;

static bool dashToggle = false;
static unsigned long lastDashUpdate = 0;

// Music player state
static const int R_LABEL = 8;
static const int R_HOLE = 2;
static const int R_OUT = 20;
static const int CY = 30;
static const int CX = 64;

static String songTitle = "track";
static int songX = 0;
static int songWidth = 0;
static float angleDeg = 0.0f;
static bool prevPressed = false;
static bool nextPressed = false;
static bool isPlaying = true;
static unsigned long prevPressTime = 0;
static unsigned long nextPressTime = 0;
static const uint16_t PRESS_FLASH_MS = 120;
static const uint16_t FRAME_INTERVAL_MS = 40;
static unsigned long lastFrameMs = 0;
static unsigned long musicStartMs = 0;
static bool musicInit = true;
static std::vector<String> tracks;
static int musicIndex = 0;

static bool obstacleActive = false;
static bool lineFollowActive = false;
static bool altitudeResetPending = false;
static bool instructionShown = false;
static unsigned long instructionStartMs = 0;

static const int STATUS_LED_GPIO = 2;
static bool statusLedState = false;
static unsigned long lastStatusLedMs = 0;

// Mic monitor state (SPH0645LM4H-B on I2S)
static const int MIC_BUF_LEN = 512;
static int32_t micSamples[MIC_BUF_LEN];
static bool micInitDone = false;
static unsigned long micLastReadMs = 0;
static unsigned long micLastDrawMs = 0;
static int micVolume = 0;
static float micSmoothed = 0.0f;
static int micPeak = 100;
static bool micChannelRight = false;
static unsigned long micLastSignalMs = 0;
static const int MIC_HISTORY = 64;
static uint16_t micHistory[MIC_HISTORY] = {0};
static int micHistIndex = 0;
static bool micHistoryFilled = false;

// DIP switch display state
static unsigned long dipLastFrameMs = 0;

static int clamp100(int v)
{
  if (v < -100)
    return -100;
  if (v > 100)
    return 100;
  return v;
}

static void updateLdrInvert()
{
  static bool screenInverted = false;
  bool shouldInvert = (LightSensor.percent() > 90);
  if (shouldInvert != screenInverted)
  {
    ABOTInternal::HAL::display().invertDisplay(shouldInvert);
    screenInverted = shouldInvert;
  }
}

static void updateStatusLed()
{
  unsigned long now = millis();
  if (now - lastStatusLedMs >= 300)
  {
    lastStatusLedMs = now;
    statusLedState = !statusLedState;
    digitalWrite(STATUS_LED_GPIO, statusLedState ? HIGH : LOW);
  }
}

static void printInt3(int value)
{
  if (value >= 0)
    Display.print("+");
  if (abs(value) < 10)
    Display.print("00");
  else if (abs(value) < 100)
    Display.print("0");
  Display.print(value);
}

static void driveAngleSpeed(int angleDeg, int speed255)
{
  if (speed255 <= 0)
  {
    Motor.stop();
    return;
  }
  float s = constrain(speed255, 0, 255) / 255.0f;
  float theta = angleDeg * (PI / 180.0f);
  float forward = cos(theta) * s;
  float rot = sin(theta) * s;
  float left = forward + rot;
  float right = forward - rot;
  float absLeft = (left >= 0) ? left : -left;
  float absRight = (right >= 0) ? right : -right;
  float maxv = (absLeft > absRight) ? absLeft : absRight;
  if (maxv > 1.0f)
  {
    left /= maxv;
    right /= maxv;
  }
  int leftOut = (int)(left * 100.0f);
  int rightOut = (int)(right * 100.0f);
  if (abs(leftOut) < 4)
    leftOut = 0;
  if (abs(rightOut) < 4)
    rightOut = 0;
  Motor.setSpeed(clamp100(leftOut), clamp100(rightOut));
}

static void driveAngleSpeedAuto(int angleDeg, int speed255)
{
  if (speed255 <= 0)
  {
    Motor.stop();
    return;
  }
  float s = constrain(speed255, 0, 255) / 255.0f;
  float theta = angleDeg * (PI / 180.0f);
  float forward = cos(theta) * s;
  float rot = sin(theta) * s;
  float left = forward + rot;
  float right = forward - rot;
  float absLeft = (left >= 0) ? left : -left;
  float absRight = (right >= 0) ? right : -right;
  float maxv = (absLeft > absRight) ? absLeft : absRight;
  if (maxv > 1.0f)
  {
    left /= maxv;
    right /= maxv;
  }
  int leftOut = (int)(left * 100.0f);
  int rightOut = (int)(right * 100.0f);
  if (abs(leftOut) < 4)
    leftOut = 0;
  if (abs(rightOut) < 4)
    rightOut = 0;
  // Autonomous modes: invert right wheel to match chassis wiring.
  Motor.setSpeed(clamp100(leftOut), clamp100(-rightOut));
}

static void displayObstacleAvoidance(const char *label, int angleDeg, float obstacleCm, int speed)
{
  Display.clear();
  Display.setTextSize(1);
  Display.setTextColor(DisplayWhite);
  Display.setCursor(10, 0);
  Display.print(label);
  Display.print(" ");
  if (obstacleCm >= 200.0f)
  {
    Display.print("___cm");
  }
  else
  {
    Display.print((int)obstacleCm);
    Display.print("cm");
  }

  int cx = 64;
  int cy = 40;
  int carW = 27;
  int carH = 20;
  int wheelW = 6;
  int wheelH = 8;
  float a = radians((float)angleDeg);
  float hx = sin(a);
  float hy = -cos(a);
  float px = -hy;
  float py = hx;

  if (speed > 0)
  {
    unsigned long now = millis();
    int interval = map(speed * speed / 255, 0, 255, 500, 25);
    if (interval < 10)
      interval = 10;
    if (now - lastDashUpdate >= interval)
    {
      lastDashUpdate = now;
      dashToggle = !dashToggle;
    }
  }

  int dashLen = 4;
  int gapLen = 4;
  int offsetY = 10;
  int lineHeight = SCREEN_HEIGHT - offsetY;
  int numDashes = (lineHeight + dashLen + gapLen) / (dashLen + gapLen);
  int sideDist = carW / 2 + 10;
  for (int i = 0; i < numDashes; i++)
  {
    bool drawWhite = ((i + dashToggle) % 2 == 0);
    int lineOffset = i * (dashLen + gapLen) - lineHeight / 2;
    int lx1 = cx - sideDist * px + (int)(hx * lineOffset);
    int ly1 = cy - sideDist * py + (int)(hy * lineOffset);
    int lx2 = lx1 + (int)(hx * dashLen);
    int ly2 = ly1 + (int)(hy * dashLen);
    if (ly1 >= offsetY && ly2 >= offsetY && drawWhite)
    {
      Display.drawLine(lx1, ly1, lx2, ly2, DisplayWhite);
    }
    int rx1 = cx + sideDist * px + (int)(hx * lineOffset);
    int ry1 = cy + sideDist * py + (int)(hy * lineOffset);
    int rx2 = rx1 + (int)(hx * dashLen);
    int ry2 = ry1 + (int)(hy * dashLen);
    if (ry1 >= offsetY && ry2 >= offsetY && drawWhite)
    {
      Display.drawLine(rx1, ry1, rx2, ry2, DisplayWhite);
    }
  }

  for (int x = -carW / 2; x <= carW / 2; x++)
  {
    for (int y = -carH / 2; y <= carH / 2; y++)
    {
      int xr = cx + (int)(x * cos(a) - y * sin(a));
      int yr = cy + (int)(x * sin(a) + y * cos(a));
      Display.drawPixel(xr, yr, DisplayWhite);
    }
  }

  int wx[4] = {-carW / 2 - wheelW, carW / 2, carW / 2, -carW / 2 - wheelW};
  int wy[4] = {-carH / 2 - wheelH, -carH / 2 - wheelH, carH / 2, carH / 2};
  for (int i = 0; i < 4; i++)
  {
    for (int x = 0; x < wheelW; x++)
    {
      for (int y = 0; y < wheelH; y++)
      {
        int xr = cx + (int)((wx[i] + x) * cos(a) - (wy[i] + y) * sin(a));
        int yr = cy + (int)((wx[i] + x) * sin(a) + (wy[i] + y) * cos(a));
        Display.drawPixel(xr, yr, DisplayWhite);
      }
    }
  }

  int tipX = cx + (int)(hx * (carH / 4.0f));
  int tipY = cy + (int)(hy * (carH / 4.0f));
  int baseMidX = cx - (int)(hx * (carH / 6.0f));
  int baseMidY = cy - (int)(hy * (carH / 6.0f));
  int halfWidth = carW / 6;
  int baseLeftX = baseMidX + (int)(px * halfWidth);
  int baseLeftY = baseMidY + (int)(py * halfWidth);
  int baseRightX = baseMidX - (int)(px * halfWidth);
  int baseRightY = baseMidY - (int)(py * halfWidth);
  Display.fillTriangle(tipX, tipY, baseLeftX, baseLeftY, baseRightX, baseRightY, DisplayBlack);

  int noseX = cx + (int)(hx * (carH / 2 + 2));
  int noseY = cy + (int)(hy * (carH / 2 + 2));
  Display.drawLine(cx, cy, noseX, noseY, DisplayWhite);

  float barLen = map((int)obstacleCm, 0, 100, 0, 40);
  int x1 = noseX;
  int y1 = noseY;
  int x2 = x1 + (int)(hx * barLen);
  int y2 = y1 + (int)(hy * barLen);
  Display.drawLine(x1, y1, x2, y2, DisplayWhite);

  Display.display();
}

static void remoteDrive()
{
  int angle = BLE.getRemoteAngle();
  int speed = BLE.getRemoteSpeed();
  int remapped = speed ? (450 - angle) % 360 : angle;
  displayObstacleAvoidance("Remote Drive:", remapped, DistanceSensor.getRange() / 10.0f, speed);
  driveAngleSpeed(angle, speed);
}

static void lineFollowWithOLED()
{
  JoystickAction joy = Joystick.action();
  static bool adjustActive = false;
  static int lineThreshold = 1000;
  static bool lineHigh = true;
  if (!lineFollowActive && !adjustActive)
  {
    Motor.stop();
    Display.clear();
    Display.setTextSize(1);
    Display.setTextColor(DisplayWhite);
    const char *title = "LINE FOLLOW";
    const char *line1 = "PLACE SENSOR 2 & 3";
    const char *line2 = "ON LINE; USE JOY";
    const char *line3 = "ADJUST THRESHOLD";
    const char *line4 = "PRESS CENTER TO START";
    int xt = (SCREEN_WIDTH - (int)strlen(title) * 6) / 2;
    int x1 = (SCREEN_WIDTH - (int)strlen(line1) * 6) / 2;
    int x2 = (SCREEN_WIDTH - (int)strlen(line2) * 6) / 2;
    int x3 = (SCREEN_WIDTH - (int)strlen(line3) * 6) / 2;
    int x4 = (SCREEN_WIDTH - (int)strlen(line4) * 6) / 2;
    Display.setCursor(xt, 6);
    Display.print(title);
    Display.setCursor(x1, 16);
    Display.print(line1);
    Display.setCursor(x2, 28);
    Display.print(line2);
    Display.setCursor(x3, 40);
    Display.print(line3);
    Display.setCursor(x4, 52);
    Display.print(line4);
    Display.display();
    if (joy == JoyCenter)
    {
      int raw[4] = {0, 0, 0, 0};
      LineSensor.readAnalog(raw);
      int avgLine = (raw[1] + raw[2]) / 2;
      int avgBg = (raw[0] + raw[3]) / 2;
      lineHigh = (avgLine >= avgBg);
      lineThreshold = (avgLine + avgBg) / 2;
      adjustActive = true;
    }
    return;
  }

  if (adjustActive)
  {
    Motor.stop();
    if (joy == JoyUp || joy == JoyRight)
      lineThreshold += 25;
    else if (joy == JoyDown || joy == JoyLeft)
      lineThreshold -= 25;

    if (lineThreshold < 0)
      lineThreshold = 0;
    if (lineThreshold > 4095)
      lineThreshold = 4095;

    int raw[4] = {0, 0, 0, 0};
    LineSensor.readAnalog(raw);
    bool s[4] = {false, false, false, false};
    for (int i = 0; i < 4; i++)
    {
      if (lineHigh)
        s[i] = (raw[i] >= lineThreshold);
      else
        s[i] = (raw[i] <= lineThreshold);
    }

    Display.clear();
    Display.setTextSize(1);
    Display.setTextColor(DisplayWhite);
    Display.setTextWrap(false);
    Display.setCursor(0, 0);
    Display.print("THRESH ");
    Display.print(lineThreshold);
    int top = 8;
    int height = SCREEN_HEIGHT - top;
    int barWidth = SCREEN_WIDTH / 4;
    for (int i = 0; i < 4; i++)
    {
      int idx = 3 - i; // reverse display order to match sensor positions
      int xPos = i * barWidth;
      if (!s[idx])
        Display.fillRect(xPos, top, barWidth, height, DisplayWhite);
      else
        Display.fillRect(xPos, top, barWidth, height, DisplayBlack);
    }
    for (int i = 1; i < 4; i++)
    {
      int xPos = i * barWidth;
      Display.drawLine(xPos, top, xPos, top + height - 1, DisplayBlack);
    }
    // Show analog values under each segment (IR1..IR4).
    int valueY = SCREEN_HEIGHT - 6;
    for (int i = 0; i < 4; i++)
    {
      int idx = 3 - i; // reverse display order to match sensor positions
      int xPos = i * barWidth + 2;
      Display.setTextColor(s[idx] ? DisplayWhite : DisplayBlack);
      Display.setCursor(xPos, valueY);
      int v = raw[idx];
      if (v < 0) v = 0;
      if (v > 4095) v = 4095;
      if (v < 10) Display.print("   ");
      else if (v < 100) Display.print("  ");
      else if (v < 1000) Display.print(" ");
      Display.print(v);
    }
    Display.display();

    if (joy == JoyCenter)
    {
      adjustActive = false;
      lineFollowActive = true;
    }
    return;
  }

  bool s[4] = {false, false, false, false};
  int raw[4] = {0, 0, 0, 0};
  LineSensor.readAnalog(raw);
  for (int i = 0; i < 4; i++)
  {
    if (lineHigh)
      s[i] = (raw[i] >= lineThreshold);
    else
      s[i] = (raw[i] <= lineThreshold);
  }
  int baseSpeed = 160;
  int maxTurn = 45;
  static int lastAngle = 0;
  int error = 0;
  if (s[0])
    error -= 3;
  if (s[1])
    error -= 1;
  if (s[2])
    error += 1;
  if (s[3])
    error += 3;
  int turnAngle = map(error, -6, 6, -maxTurn, maxTurn);
  static float smoothedAngle = 0;
  smoothedAngle = 0.7f * smoothedAngle + 0.3f * turnAngle;
  int driveAngle = (int)smoothedAngle;
  if (driveAngle < 0)
    driveAngle += 360;
  if (driveAngle >= 360)
    driveAngle -= 360;
  bool lineLost = (!s[0] && !s[1] && !s[2] && !s[3]);
  if (lineLost)
  {
    driveAngleSpeed(lastAngle, baseSpeed / 2);
  }
  else
  {
    driveAngleSpeed(driveAngle, baseSpeed);
    lastAngle = driveAngle;
  }

  Display.clear();
  Display.setTextSize(1);
  Display.setTextColor(DisplayWhite);
  int16_t x, y;
  uint16_t w, h;
  Display.setTextWrap(false);
  Display.setCursor(0, 0);
  Display.print("Line Follow");
  int top = 8;
  int height = SCREEN_HEIGHT - top;
  int barWidth = SCREEN_WIDTH / 4;
  for (int i = 0; i < 4; i++)
  {
    int idx = 3 - i; // reverse display order to match sensor positions
    int xPos = i * barWidth;
    if (!s[idx])
      Display.fillRect(xPos, top, barWidth, height, DisplayWhite);
    else
      Display.fillRect(xPos, top, barWidth, height, DisplayBlack);
  }
  for (int i = 1; i < 4; i++)
  {
    int xPos = i * barWidth;
    Display.drawLine(xPos, top, xPos, top + height - 1, DisplayBlack);
  }
  // Show analog values under each segment (IR1..IR4).
  int valueY = SCREEN_HEIGHT - 6;
  for (int i = 0; i < 4; i++)
  {
    int idx = 3 - i; // reverse display order to match sensor positions
    int xPos = i * barWidth + 2;
    // Ensure contrast: black text on white segment, white text on black segment.
    Display.setTextColor(s[idx] ? DisplayWhite : DisplayBlack);
    Display.setCursor(xPos, valueY);
    int v = raw[idx];
    if (v < 0) v = 0;
    if (v > 4095) v = 4095;
    if (v < 10) Display.print("   ");
    else if (v < 100) Display.print("  ");
    else if (v < 1000) Display.print(" ");
    Display.print(v);
  }
  Display.display();
}

static void obstacleAvoidance()
{
  JoystickAction joy = Joystick.action();
  if (!obstacleActive)
  {
    Motor.stop();
    Display.clear();
    Display.setTextSize(1);
    Display.setTextColor(DisplayWhite);
    const char *title = "OBSTACLE AVOID";
    const char *line1 = "PRESS CENTER";
    const char *line2 = "BUTTON TO START";
    int xt = (SCREEN_WIDTH - (int)strlen(title) * 6) / 2;
    int x1 = (SCREEN_WIDTH - (int)strlen(line1) * 6) / 2;
    int x2 = (SCREEN_WIDTH - (int)strlen(line2) * 6) / 2;
    Display.setCursor(xt, 6);
    Display.print(title);
    Display.setCursor(x1, 26);
    Display.print(line1);
    Display.setCursor(x2, 40);
    Display.print(line2);
    Display.display();
    if (joy == JoyCenter)
    {
      obstacleActive = true;
    }
    return;
  }

  enum AvoidState
  {
    OA_NORMAL = 0,
    OA_CRIT_REV,
    OA_CRIT_TURN,
    OA_SCAN_LEFT,
    OA_SCAN_RIGHT
  };
  static AvoidState state = OA_NORMAL;
  static unsigned long stateStart = 0;
  static float leftDist = 0;
  static float rightDist = 0;
  static int critTurnAngle = 0;
  static float distFiltered = 60.0f;
  static float distSamples[5] = {60.0f, 60.0f, 60.0f, 60.0f, 60.0f};
  static int distIdx = 0;
  static int distCount = 0;
  static bool safeNow = true;
  static unsigned long commitUntil = 0;
  static int commitAngle = 0;
  static int commitSpeed = 0;
  static float steerSmooth = 0.0f;
  static unsigned long lastLeftMs = 0;
  static unsigned long lastRightMs = 0;

  const float safeEnter = 50.0f;
  const float safeExit = 60.0f;
  const float criticalZone = 10.0f;
  const int baseSpeed = 180;
  const int slowSpeed = 100;
  const int scanSpeed = slowSpeed;
  const unsigned long scanLeftMs = 700;
  const unsigned long scanRightMs = 700;

  float distRaw = DistanceSensor.getRange() / 10.0f;
  distSamples[distIdx] = distRaw;
  distIdx = (distIdx + 1) % 5;
  if (distCount < 5)
    distCount++;
  float temp[5];
  for (int i = 0; i < distCount; i++)
    temp[i] = distSamples[i];
  for (int i = 1; i < distCount; i++)
  {
    float key = temp[i];
    int j = i - 1;
    while (j >= 0 && temp[j] > key)
    {
      temp[j + 1] = temp[j];
      j--;
    }
    temp[j + 1] = key;
  }
  float distMedian = temp[distCount / 2];
  distFiltered = 0.7f * distFiltered + 0.3f * distMedian;
  float dist = distFiltered;
  unsigned long now = millis();
  int steerAngle = 0;
  int speed = baseSpeed;

  if (safeNow)
  {
    if (dist < safeEnter)
      safeNow = false;
  }
  else
  {
    if (dist > safeExit)
      safeNow = true;
  }

  if (safeNow)
  {
    state = OA_NORMAL;
    leftDist = dist;
    rightDist = dist;
    driveAngleSpeedAuto(0, baseSpeed);
    displayObstacleAvoidance("Obstacle:", 0, dist, baseSpeed);
    return;
  }

  if (dist < criticalZone)
  {
    if (state != OA_CRIT_REV && state != OA_CRIT_TURN)
    {
      state = OA_CRIT_REV;
      stateStart = now;
      critTurnAngle = (random(0, 2) == 0) ? 45 : 315;
    }
  }

  if (state == OA_CRIT_REV)
  {
    speed = (int)(baseSpeed * 0.7f);
    steerAngle = 180;
    driveAngleSpeedAuto(steerAngle, speed);
    if (now - stateStart >= 300)
    {
      state = OA_CRIT_TURN;
      stateStart = now;
      steerAngle = (random(0, 2) == 0) ? 45 : 315;
    }
    displayObstacleAvoidance("Obstacle:", steerAngle, dist, speed);
    return;
  }

  if (state == OA_CRIT_TURN)
  {
    speed = (int)(baseSpeed * 0.8f);
    steerAngle = critTurnAngle;
    driveAngleSpeedAuto(steerAngle, speed);
    if (now - stateStart >= 400)
    {
      state = OA_NORMAL;
      stateStart = now;
    }
    displayObstacleAvoidance("Obstacle:", steerAngle, dist, speed);
    return;
  }

  if (state == OA_NORMAL)
  {
    if (now < commitUntil)
    {
      driveAngleSpeedAuto(commitAngle, commitSpeed);
      displayObstacleAvoidance("Obstacle:", commitAngle, dist, commitSpeed);
      return;
    }
    // Scan the side with the stalest data first.
    bool scanLeftFirst = (now - lastLeftMs) >= (now - lastRightMs);
    state = scanLeftFirst ? OA_SCAN_LEFT : OA_SCAN_RIGHT;
    stateStart = now;
    leftDist = dist;
    rightDist = dist;
  }
  if (state == OA_SCAN_LEFT)
  {
    speed = scanSpeed;
    steerAngle = 25;
    driveAngleSpeedAuto(steerAngle, speed);
    if (dist > leftDist)
      leftDist = dist;
    lastLeftMs = now;
    if (dist > safeExit)
    {
      state = OA_NORMAL;
      driveAngleSpeedAuto(0, baseSpeed);
      displayObstacleAvoidance("Obstacle:", 0, dist, baseSpeed);
      return;
    }
    if (now - stateStart >= scanLeftMs)
    {
      state = OA_SCAN_RIGHT;
      stateStart = now;
    }
  }
  else if (state == OA_SCAN_RIGHT)
  {
    speed = scanSpeed;
    steerAngle = 335;
    driveAngleSpeedAuto(steerAngle, speed);
    if (dist > rightDist)
      rightDist = dist;
    lastRightMs = now;
    if (dist > safeExit)
    {
      state = OA_NORMAL;
      driveAngleSpeedAuto(0, baseSpeed);
      displayObstacleAvoidance("Obstacle:", 0, dist, baseSpeed);
      return;
    }
    if (now - stateStart >= scanRightMs)
    {
      state = OA_NORMAL;
      stateStart = now;
    }
  }

  if (state == OA_NORMAL)
  {
    if (leftDist <= 0 && rightDist <= 0)
    {
      leftDist = dist;
      rightDist = dist;
    }
    float diff = leftDist - rightDist;
    const float deadband = 10.0f;
    const float maxDiff = 120.0f;
    const float maxAngle = 18.0f;
    float target = 0.0f;
    if (diff > deadband)
    {
      float t = diff / maxDiff;
      if (t > 1.0f) t = 1.0f;
      target = maxAngle * t;
    }
    else if (diff < -deadband)
    {
      float t = (-diff) / maxDiff;
      if (t > 1.0f) t = 1.0f;
      target = -maxAngle * t;
    }
    if (dist < 25.0f)
    {
      float closeT = (25.0f - dist) / 15.0f;
      if (closeT < 0.0f) closeT = 0.0f;
      if (closeT > 1.0f) closeT = 1.0f;
      target = target * (1.0f + closeT);
    }
    steerSmooth = 0.9f * steerSmooth + 0.1f * target;
    if (steerSmooth < 0)
      steerAngle = 360 + (int)steerSmooth;
    else
      steerAngle = (int)steerSmooth;
    speed = slowSpeed;
    driveAngleSpeedAuto(steerAngle, speed);
    commitAngle = steerAngle;
    commitSpeed = speed;
    commitUntil = now + 500;
  }

  displayObstacleAvoidance("Obstacle:", steerAngle, dist, speed);
}

static void homePage()
{
  int accR, accP, accY;
  int gyroR, gyroP, gyroY;
  IMU.getAccelAngles(accR, accP, accY);
  IMU.getEuler(gyroR, gyroP, gyroY);
  bool ir[4] = {false, false, false, false};
  LineSensor.readRaw(ir);
  GPSFix fix = GPS.getFix();

  Display.clear();
  Display.setTextSize(1);
  Display.setTextColor(DisplayWhite);
  Display.setCursor(0, 0);
  Display.print("B:");
  Display.print(Battery.voltage(), 1);
  Display.print("V ");
  Display.print("L:");
  Display.print(LightSensor.percent());
  Display.print("%");
  Display.setCursor(85, 0);
  Display.print("D:");
  int ultra_cm = DistanceSensor.getRange() / 10;
  if (ultra_cm >= 200)
  {
    Display.print("___cm");
  }
  else
  {
    if (ultra_cm < 10)
      Display.print("00");
    else if (ultra_cm < 100)
      Display.print("0");
    Display.print(ultra_cm);
    Display.print("cm");
  }

  Display.setCursor(0, 10);
  Display.print("Lat:");
  Display.print(fix.valid ? fix.lat : 0.0f, 3);
  Display.setCursor(64, 10);
  Display.print("Lon:");
  Display.print(fix.valid ? fix.lon : 0.0f, 3);

  Display.setCursor(0, 20);
  Display.print("Acc:");
  Display.print("X:");
  Display.print(accR);
  Display.print(",");
  Display.print("Y:");
  Display.print(accP);
  Display.print(",");
  Display.print("Z:");
  Display.print(accY);

  Display.setCursor(0, 30);
  Display.print("Gyro:");
  Display.print("R:");
  Display.print(gyroR);
  Display.print(",");
  Display.print("P:");
  Display.print(gyroP);
  Display.print(",");
  Display.print("Y:");
  Display.print(gyroY);

  Display.setCursor(0, 40);
  Display.print("Tmp:");
  Display.print(IMU.temperatureC(), 1);
  Display.print("C ");
  Display.print("Cmp:");
  Display.print((int)(Compass.available() ? Compass.headingDeg() : 0));
  Display.setCursor(0, 50);
  Display.print("Pot:");
  Display.print(Potentiometer.percent());
  Display.print("% IR:[");
  for (int i = 0; i < 4; i++)
  {
    if (i)
      Display.print(" ");
    Display.print(ir[i] ? 1 : 0);
  }
  Display.print("]");

  Display.setCursor(0, 58);
  if (fix.dateTimeValid)
  {
    Display.print("T:");
    if (fix.day < 10)
      Display.print("0");
    Display.print(fix.day);
    Display.print("/");
    if (fix.month < 10)
      Display.print("0");
    Display.print(fix.month);
    Display.print("/");
    Display.print(fix.year);
    Display.print(" ");
    if (fix.hour < 10)
      Display.print("0");
    Display.print(fix.hour);
    Display.print(":");
    if (fix.minute < 10)
      Display.print("0");
    Display.print(fix.minute);
    Display.print(":");
    if (fix.second < 10)
      Display.print("0");
    Display.print(fix.second);
  }
  else
  {
    Display.print("T: 00/00/0000 00:00:00");
  }

  Display.display();
}

static void drawThickLine(int x0, int y0, int x1, int y1, int thickness)
{
  float dx = x1 - x0;
  float dy = y1 - y0;
  float len = sqrt(dx * dx + dy * dy);
  if (len == 0)
    return;
  float nx = -dy / len;
  float ny = dx / len;
  int half = thickness / 2;
  for (int i = -half; i <= half; i++)
  {
    int ox = round(nx * i);
    int oy = round(ny * i);
    Display.drawLine(x0 + ox, y0 + oy, x1 + ox, y1 + oy, DisplayWhite);
  }
}

static void drawTonearm()
{
  int knobX = 106, knobY = 18, knobR = 11;
  Display.drawCircle(knobX, knobY, knobR, DisplayWhite);
  Display.drawCircle(knobX, knobY, knobR - 3, DisplayWhite);
  Display.drawRect(knobX + 6, knobY - 9, 8, 8, DisplayWhite);
  int stylusTipX = CX + 15;
  int stylusTipY = CY + 13;
  int stylusBaseX = stylusTipX - 2;
  int stylusBaseY = stylusTipY - 5;
  const int cartW = 11, cartH = 7;
  int cartX = stylusBaseX - (cartW - 3);
  int cartY = stylusBaseY - cartH / 2;
  int armEndX = cartX + 1;
  int armEndY = cartY + cartH / 2;
  int pivotX = knobX;
  int pivotY = knobY + knobR - 1;
  drawThickLine(pivotX, pivotY, armEndX, armEndY, 4);
  Display.drawRect(cartX, cartY, cartW, cartH, DisplayWhite);
  drawThickLine(cartX + 1, cartY, cartX + cartW - 2, cartY - 2, 2);
  drawThickLine(stylusBaseX, stylusBaseY, stylusTipX, stylusTipY, 2);
}

static void drawRotatingHighlight(float aStartDeg, float aWidthDeg)
{
  float a0 = aStartDeg * M_PI / 180.0f;
  float a1 = (aStartDeg + aWidthDeg) * M_PI / 180.0f;
  for (float a = a0; a < a1; a += 0.02f)
  {
    float ca = cos(a), sa = sin(a);
    for (int r = 0; r <= R_OUT; r++)
    {
      int x = CX + r * ca;
      int y = CY + r * sa;
      if (x >= 0 && x < SCREEN_WIDTH && y >= 0 && y < SCREEN_HEIGHT)
        Display.drawPixel(x, y, DisplayBlack);
    }
  }
}

static void drawRecord(float phaseDeg)
{
  Display.fillCircle(CX, CY, R_OUT, DisplayWhite);
  drawRotatingHighlight(phaseDeg, 70);
  for (int r = R_OUT - 2; r > R_LABEL + 2; r -= 3)
    Display.drawCircle(CX, CY, r, DisplayBlack);
  Display.fillCircle(CX, CY, R_LABEL, DisplayBlack);
  Display.fillCircle(CX, CY, R_HOLE, DisplayWhite);
}

static void drawVolumeBar()
{
  int volumePercent = Audio.getVolume();
  int barX = 4, barY0 = 8, barY1 = SCREEN_HEIGHT - 16;
  int barW = 8, barH = barY1 - barY0;
  Display.drawRect(barX, barY0, barW, barH, DisplayWhite);
  int fillH = (barH * volumePercent) / 100;
  int fillY = barY1 - fillH;
  Display.fillRect(barX + 1, fillY, barW - 2, fillH, DisplayWhite);
  Display.setTextSize(1);
  Display.setTextColor(DisplayWhite);
  Display.setCursor(barX + barW + 3, barY0 + (barH / 2) - 3);
  Display.print("VOL");
  Display.setCursor(barX - 1, barY1 + 2);
  Display.print(volumePercent);
  Display.print("%");
}

static void drawPrevIcon(int xc, int yc, bool pressed)
{
  if (!pressed)
  {
    Display.drawLine(xc - 4, yc - 3, xc - 4, yc + 2, DisplayWhite);
    Display.fillTriangle(xc + 2, yc - 3, xc + 2, yc + 3, xc - 1, yc, DisplayWhite);
  }
  else
  {
    Display.fillRect(xc - 5, yc - 4, 10, 8, DisplayWhite);
    Display.fillTriangle(xc + 2, yc - 3, xc + 2, yc + 3, xc - 1, yc, DisplayBlack);
  }
}

static void drawPlayIcon(int xc, int yc)
{
  Display.fillTriangle(xc - 1, yc - 3, xc - 1, yc + 3, xc + 3, yc, DisplayWhite);
}

static void drawPauseIcon(int xc, int yc)
{
  Display.fillRect(xc - 3, yc - 3, 2, 6, DisplayWhite);
  Display.fillRect(xc + 1, yc - 3, 2, 6, DisplayWhite);
}

static void drawNextIcon(int xc, int yc, bool pressed)
{
  if (!pressed)
  {
    Display.drawLine(xc + 4, yc - 3, xc + 4, yc + 2, DisplayWhite);
    Display.fillTriangle(xc - 2, yc - 3, xc - 2, yc + 3, xc + 1, yc, DisplayWhite);
  }
  else
  {
    Display.fillRect(xc - 5, yc - 4, 10, 8, DisplayWhite);
    Display.fillTriangle(xc - 2, yc - 3, xc - 2, yc + 3, xc + 1, yc, DisplayBlack);
  }
}

static void drawTransportButtons()
{
  int cy = SCREEN_HEIGHT - 7;
  int spacing = 22;
  int totalW = 2 * spacing;
  int startX = (SCREEN_WIDTH - totalW) / 2;
  int cxPrev = startX;
  int cxPlay = startX + spacing;
  int cxNext = startX + 2 * spacing;
  drawPrevIcon(cxPrev, cy, prevPressed);
  if (!isPlaying)
    drawPlayIcon(cxPlay, cy);
  else
    drawPauseIcon(cxPlay, cy);
  drawNextIcon(cxNext, cy, nextPressed);
}

static void drawSongTitle()
{
  Display.setCursor(songX, 0);
  Display.print(songTitle);
}

static void drawFrame()
{
  Display.clear();
  drawRecord(angleDeg);
  drawTonearm();
  drawVolumeBar();
  drawTransportButtons();
  drawSongTitle();
  Display.display();
}

static void musicPlayer()
{
  JoystickAction joy = Joystick.action();
  if (musicInit)
  {
    Display.setTextWrap(false);
    tracks = Storage.listWavFiles("/Music");
    if (tracks.size() > 0)
    {
      songTitle = tracks[musicIndex];
      Audio.play(String("/Music/") + tracks[musicIndex]);
    }
    else
    {
      songTitle = "No tracks";
    }
    songWidth = songTitle.length() * 6;
    songX = SCREEN_WIDTH;
    lastFrameMs = millis();
    musicStartMs = millis();
    musicInit = false;
    isPlaying = true;
  }

  if (!Audio.isPlaying() && millis() - musicStartMs > 1000 && tracks.size() > 0)
  {
    musicIndex++;
    if (musicIndex >= (int)tracks.size())
      musicIndex = 0;
    songTitle = tracks[musicIndex];
    songWidth = songTitle.length() * 6;
    songX = SCREEN_WIDTH;
    Audio.play(String("/Music/") + tracks[musicIndex]);
    musicStartMs = millis();
  }

  if ((BLE.isButtonPressed(BLESquare) || joy == JoyLeft) && tracks.size() > 0)
  {
    musicIndex--;
    if (musicIndex < 0)
      musicIndex = (int)tracks.size() - 1;
    songTitle = tracks[musicIndex];
    songWidth = songTitle.length() * 6;
    songX = SCREEN_WIDTH;
    Audio.play(String("/Music/") + tracks[musicIndex]);
    prevPressed = true;
    prevPressTime = millis();
  }
  else if ((BLE.isButtonPressed(BLECircle) || joy == JoyRight) && tracks.size() > 0)
  {
    musicIndex++;
    if (musicIndex >= (int)tracks.size())
      musicIndex = 0;
    songTitle = tracks[musicIndex];
    songWidth = songTitle.length() * 6;
    songX = SCREEN_WIDTH;
    Audio.play(String("/Music/") + tracks[musicIndex]);
    nextPressed = true;
    nextPressTime = millis();
  }
  else if (BLE.isButtonPressed(BLEStart) || joy == JoyCenter)
  {
    isPlaying = !isPlaying;
    Audio.pause(!isPlaying);
  }
  else if (BLE.isButtonPressed(BLETriangle) || joy == JoyUp)
  {
    Audio.setVolume(Audio.getVolume() + 5);
  }
  else if (BLE.isButtonPressed(BLECross) || joy == JoyDown)
  {
    Audio.setVolume(Audio.getVolume() - 5);
  }

  unsigned long now = millis();
  if (prevPressed && now - prevPressTime >= PRESS_FLASH_MS)
    prevPressed = false;
  if (nextPressed && now - nextPressTime >= PRESS_FLASH_MS)
    nextPressed = false;
  if (now - lastFrameMs >= FRAME_INTERVAL_MS)
  {
    lastFrameMs += FRAME_INTERVAL_MS;
    if (isPlaying)
    {
      angleDeg += 8;
      if (angleDeg >= 360)
        angleDeg -= 360;
    }
    songX -= 1;
    if (songX < -songWidth)
      songX = SCREEN_WIDTH;
    drawFrame();
  }
}

static void micInit()
{
  if (micInitDone)
    return;
  Audio.stop();
  if (Audio.isPlaying())
    return;
  i2s_driver_uninstall(I2S_NUM_0);
  i2s_config_t i2s_config = {
      .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
      .sample_rate = 16000,
      .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
      .channel_format = micChannelRight ? I2S_CHANNEL_FMT_ONLY_RIGHT : I2S_CHANNEL_FMT_ONLY_LEFT,
      .communication_format = I2S_COMM_FORMAT_STAND_I2S,
      .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
      .dma_buf_count = 8,
      .dma_buf_len = 64,
      .use_apll = false,
      .tx_desc_auto_clear = false,
      .fixed_mclk = 0};

  i2s_pin_config_t pin_config = {
      .bck_io_num = 27,
      .ws_io_num = 26,
      .data_out_num = -1,
      .data_in_num = 32};

  i2s_driver_install(I2S_NUM_0, &i2s_config, 0, NULL);
  i2s_set_pin(I2S_NUM_0, &pin_config);
  i2s_set_clk(I2S_NUM_0, 16000, I2S_BITS_PER_SAMPLE_32BIT, I2S_CHANNEL_MONO);
  i2s_start(I2S_NUM_0);
  i2s_zero_dma_buffer(I2S_NUM_0);

  micInitDone = true;
  micLastReadMs = millis();
  micLastDrawMs = millis();
  micSmoothed = 0.0f;
  micPeak = 100;
  micLastSignalMs = millis();
  micHistIndex = 0;
  micHistoryFilled = false;
}

static void micDeinit()
{
  if (!micInitDone)
    return;
  i2s_stop(I2S_NUM_0);
  i2s_driver_uninstall(I2S_NUM_0);
  micInitDone = false;
}

static void micStoreVolume(int v)
{
  micHistory[micHistIndex] = (uint16_t)v;
  micHistIndex++;
  if (micHistIndex >= MIC_HISTORY)
  {
    micHistIndex = 0;
    micHistoryFilled = true;
  }
}

static void micDrawGraph()
{
  const int top = 10;
  const int left = 2;
  const int graphW = 124;
  const int graphH = 50;
  const int bottom = top + graphH - 1;
  const int mid = top + graphH / 2;

  Display.clear();
  Display.setTextSize(1);
  Display.setTextColor(DisplayWhite);
  Display.setCursor(0, 0);
  Display.print("Mic Level");
  Display.setCursor(80, 0);
  Display.print(micVolume);
  Display.setCursor(112, 0);
  Display.print(micChannelRight ? "R" : "L");

  for (int x = left; x < left + graphW; x += 2)
  {
    Display.drawPixel(x, mid, DisplayWhite);
  }
  for (int x = left + 7; x < left + graphW; x += 16)
  {
    Display.drawPixel(x, bottom, DisplayWhite);
    Display.drawPixel(x, bottom - 1, DisplayWhite);
  }

  int count = micHistoryFilled ? MIC_HISTORY : micHistIndex;
  if (count <= 0)
  {
    Display.display();
    return;
  }

  int peak = micPeak;
  if (peak < 50)
    peak = 50;

  int lastX = left;
  int lastY = bottom;
  for (int i = 0; i < count; i++)
  {
    int idx = micHistoryFilled ? (micHistIndex + i) % MIC_HISTORY : i;
    int v = micHistory[idx];
    int h = (v * (graphH - 1)) / peak;
    if (h < 0)
      h = 0;
    if (h > graphH - 1)
      h = graphH - 1;
    int x = left + (i * (graphW - 1)) / (MIC_HISTORY - 1);
    int y = bottom - h;
    if (i > 0)
      Display.drawLine(lastX, lastY, x, y, DisplayWhite);
    lastX = x;
    lastY = y;
  }
  Display.drawPixel(lastX, lastY, DisplayWhite);

  Display.display();
}

static void micMonitor()
{
  if (!micInitDone)
  {
    micInit();
    if (!micInitDone)
    {
      Display.clear();
      Display.setTextSize(1);
      Display.setTextColor(DisplayWhite);
      const char *line1 = "STOPPING AUDIO";
      const char *line2 = "PLEASE WAIT";
      int x1 = (SCREEN_WIDTH - (int)strlen(line1) * 6) / 2;
      int x2 = (SCREEN_WIDTH - (int)strlen(line2) * 6) / 2;
      Display.setCursor(x1, 20);
      Display.print(line1);
      Display.setCursor(x2, 36);
      Display.print(line2);
      Display.display();
      return;
    }
  }

  unsigned long now = millis();
  if (now - micLastReadMs >= 20)
  {
    micLastReadMs = now;
    size_t bytes_read = 0;
    i2s_read(I2S_NUM_0, micSamples, sizeof(micSamples), &bytes_read, pdMS_TO_TICKS(10));
    int sample_count = bytes_read / 4;
    if (sample_count > 0)
    {
      long sum = 0;
      for (int i = 0; i < sample_count; i++)
      {
        int32_t sample = micSamples[i] >> 14;
        sum += abs(sample);
      }
      int volume = (int)(sum / sample_count);
      micSmoothed = 0.8f * micSmoothed + 0.2f * volume;
      micVolume = (int)micSmoothed;
      if (micVolume > 2)
        micLastSignalMs = now;
      if (micVolume > micPeak)
        micPeak = micVolume;
      else if (micPeak > 50)
        micPeak -= 2;
      micStoreVolume(micVolume);
    }
  }

  if (now - micLastSignalMs > 2000)
  {
    micChannelRight = !micChannelRight;
    micDeinit();
    micInit();
    micLastSignalMs = now;
  }

  if (now - micLastDrawMs >= 40)
  {
    micLastDrawMs = now;
    micDrawGraph();
  }
}

static void dipSwitchView()
{
  const unsigned long now = millis();
  const unsigned long frameMs = 120;
  if (now - dipLastFrameMs < frameMs)
    return;
  dipLastFrameMs = now;

  // Use only S11 and S13 (Switches index 1 and 3), inverted.
  bool sw[2] = {!Switches.get(1), !Switches.get(3)};

  const int top = 16;
  const int boxH = 20;
  const int gap = 4;
  const int boxW = (SCREEN_WIDTH - (gap * 3)) / 2;
  const int labelY = 38;
  int highlight = (now / 400) % 2;

  Display.clear();
  Display.setTextSize(1);
  Display.setTextColor(DisplayWhite);
  Display.setTextWrap(false);
  const char *title = "DIP SWITCHES";
  int titleX = (SCREEN_WIDTH - (int)strlen(title) * 6) / 2;
  Display.setCursor(titleX, 4);
  Display.print(title);

  for (int i = 0; i < 2; i++)
  {
    int x = gap + i * (boxW + gap);
    int y = top;
    if (sw[i])
      Display.fillRect(x, y, boxW, boxH, DisplayWhite);
    else
      Display.drawRect(x, y, boxW, boxH, DisplayWhite);

    // Animation: moving highlight frame
    if (i == highlight)
      Display.drawRect(x - 2, y - 2, boxW + 4, boxH + 4, DisplayWhite);

    // State text inside each box
    Display.setTextColor(sw[i] ? DisplayBlack : DisplayWhite);
    Display.setCursor(x + 5, y + 10);
    Display.print(sw[i] ? "ON" : "OFF");
    Display.setTextColor(DisplayWhite);

    Display.setCursor(x + 2, labelY);
    Display.print("Dip");
    Display.print(i + 1);
  }

  // Potentiometer (S0) animation bar
  int pot = Potentiometer.percent();
  if (pot < 0) pot = 0;
  if (pot > 100) pot = 100;
  const int barX = 6;
  const int barY = 46;
  const int barW = SCREEN_WIDTH - 12;
  const int barH = 8;
  int fillW = (barW * pot) / 100;
  Display.drawRect(barX, barY, barW, barH, DisplayWhite);
  if (fillW > 0)
    Display.fillRect(barX + 1, barY + 1, fillW - 2, barH - 2, DisplayWhite);
  const char *potLabel = "Potentiometer value";
  int potX = (SCREEN_WIDTH - (int)strlen(potLabel) * 6) / 2;
  Display.setCursor(potX, 56);
  Display.print(potLabel);

  Display.display();
}

static void draw3DLine(int x0, int y0, int x1, int y1)
{
  Display.drawLine(x0, y0, x1, y1, DisplayWhite);
}

static void imu3DView()
{
  static bool prevCenter = false;
  JoystickAction joy = Joystick.action();
  bool centerNow = (joy == JoyCenter);
  if (centerNow && !prevCenter && !IMU.calibrationActive())
    IMU.startCalibration();
  prevCenter = centerNow;

  if (!IMU.isCalibrated() && !IMU.calibrationActive())
  {
    Display.clear();
    Display.setTextSize(1);
    Display.setTextColor(DisplayWhite);
    auto centerText = [&](const char *txt, int y) {
      int w = (int)strlen(txt) * 6;
      int x = (SCREEN_WIDTH - w) / 2;
      if (x < 0) x = 0;
      Display.setCursor(x, y);
      Display.print(txt);
    };
    centerText("IMU NOT CAL", 16);
    centerText("PRESS CENTER", 28);
    centerText("KEEP STILL", 40);
    Display.display();
    return;
  }

  if (IMU.calibrationActive())
  {
    Display.clear();
    Display.setTextSize(1);
    Display.setTextColor(DisplayWhite);
    Display.setCursor(0, 8);
    Display.print("IMU CALIBRATION");
    Display.setCursor(0, 22);
    Display.print("KEEP STILL");
    Display.setCursor(0, 36);
    Display.print("PROGRESS ");
    Display.print(IMU.calibrationProgress());
    Display.print("%");
    Display.setCursor(0, 50);
    Display.print("CENTER=RESTART");
    Display.display();
    return;
  }

  int roll, pitch, yaw;
  IMU.getEuler(roll, pitch, yaw);
  static float fRoll = 0.0f;
  static float fPitch = 0.0f;
  static float fYaw = 0.0f;
  const float deadband = 2.0f;
  float rIn = (abs(pitch) < deadband) ? 0.0f : (float)pitch;
  float pIn = (abs(roll) < deadband) ? 0.0f : (float)roll;
  float yIn = (abs(yaw) < deadband) ? 0.0f : (float)yaw;
  fRoll = 0.92f * fRoll + 0.08f * rIn;
  fPitch = 0.92f * fPitch + 0.08f * pIn;
  fYaw = 0.92f * fYaw + 0.08f * yIn;

  const float gain = 0.7f;
  float r = fRoll * gain * (PI / 180.0f);
  float p = fPitch * gain * (PI / 180.0f);
  float y = fYaw * gain * (PI / 180.0f);

  float cr = cos(r), sr = sin(r);
  float cp = cos(p), sp = sin(p);
  float cosy = cos(y), syaw = sin(y);

  auto rotate = [&](float x, float yv, float z, float &ox, float &oy, float &oz) {
    float x1 = x;
    float y1 = yv * cr - z * sr;
    float z1 = yv * sr + z * cr;
    float x2 = x1 * cp + z1 * sp;
    float y2 = y1;
    float z2 = -x1 * sp + z1 * cp;
    float x3 = x2 * cosy - y2 * syaw;
    float y3 = x2 * syaw + y2 * cosy;
    float z3 = z2;
    ox = x3; oy = y3; oz = z3;
  };

  auto project = [&](float x, float yv, float z, int &px, int &py, float &pz) {
    float ox, oy, oz;
    rotate(x, yv, z, ox, oy, oz);
    pz = oz;
    float zz = oz + 60.0f;
    float sx = (ox * 40.0f) / zz;
    float sy = (oy * 40.0f) / zz;
    px = (int)(SCREEN_WIDTH / 2 + sx);
    py = (int)(SCREEN_HEIGHT / 2 + sy);
  };

  const float size = 18.0f;
  float pts[8][3] = {
    {-size, -size, -size}, { size, -size, -size},
    { size,  size, -size}, {-size,  size, -size},
    {-size, -size,  size}, { size, -size,  size},
    { size,  size,  size}, {-size,  size,  size}
  };

  int sx[8], sy[8];
  float sz[8];
  for (int i = 0; i < 8; i++)
    project(pts[i][0], pts[i][1], pts[i][2], sx[i], sy[i], sz[i]);

  Display.clear();
  Display.setTextSize(1);
  Display.setTextColor(DisplayWhite);
  Display.setCursor(0, 0);
  Display.print("IMU CUBE");

  // Faces: each has 4 vertices.
  int faces[3][4] = {
    {0,1,2,3}, // back
    {4,5,6,7}, // front
    {0,1,5,4}  // bottom
  };
  float faceZ[3];
  for (int i = 0; i < 3; i++)
  {
    faceZ[i] = (sz[faces[i][0]] + sz[faces[i][1]] + sz[faces[i][2]] + sz[faces[i][3]]) / 4.0f;
  }

  // Draw far faces with dashed edges, near faces with solid edges.
  for (int pass = 0; pass < 2; pass++)
  {
    for (int i = 0; i < 3; i++)
    {
      bool nearFace = faceZ[i] > 0.0f;
      if ((pass == 0 && nearFace) || (pass == 1 && !nearFace))
        continue;
      int a = faces[i][0], b = faces[i][1], c2 = faces[i][2], d = faces[i][3];
      if (!nearFace)
      {
        Display.drawLine(sx[a], sy[a], sx[b], sy[b], DisplayWhite);
        Display.drawLine(sx[b], sy[b], sx[c2], sy[c2], DisplayWhite);
        Display.drawLine(sx[c2], sy[c2], sx[d], sy[d], DisplayWhite);
        Display.drawLine(sx[d], sy[d], sx[a], sy[a], DisplayWhite);
      }
      else
      {
        Display.drawLine(sx[a], sy[a], sx[b], sy[b], DisplayWhite);
        Display.drawLine(sx[b], sy[b], sx[c2], sy[c2], DisplayWhite);
        Display.drawLine(sx[c2], sy[c2], sx[d], sy[d], DisplayWhite);
        Display.drawLine(sx[d], sy[d], sx[a], sy[a], DisplayWhite);
      }
    }
  }

  // Full cube edges.
  int edges[12][2] = {
    {0,1},{1,2},{2,3},{3,0},
    {4,5},{5,6},{6,7},{7,4},
    {0,4},{1,5},{2,6},{3,7}
  };
  for (int i = 0; i < 12; i++)
  {
    int a = edges[i][0];
    int b = edges[i][1];
    Display.drawLine(sx[a], sy[a], sx[b], sy[b], DisplayWhite);
  }

  // Shade the face most facing the viewer with hatch lines.
  int bestFace = 0;
  float bestZ = faceZ[0];
  for (int i = 1; i < 3; i++)
  {
    if (faceZ[i] > bestZ)
    {
      bestZ = faceZ[i];
      bestFace = i;
    }
  }
  int a = faces[bestFace][0];
  int b = faces[bestFace][1];
  int c2 = faces[bestFace][2];
  int d = faces[bestFace][3];
  for (int t = 0; t <= 5; t++)
  {
    float k = t / 5.0f;
    int x0 = (int)(sx[a] + (sx[b] - sx[a]) * k);
    int y0 = (int)(sy[a] + (sy[b] - sy[a]) * k);
    int x1 = (int)(sx[d] + (sx[c2] - sx[d]) * k);
    int y1 = (int)(sy[d] + (sy[c2] - sy[d]) * k);
    Display.drawLine(x0, y0, x1, y1, DisplayWhite);
  }

  Display.display();
}

static void compassView()
{
  static float headingSmooth = 0.0f;
  static bool headingInit = false;
  static bool calValid = false;
  static bool calActive = false;
  static unsigned long calStartMs = 0;
  static unsigned long calDoneMs = 0;
  static int16_t calMinX = 0, calMaxX = 0;
  static int16_t calMinY = 0, calMaxY = 0;
  static int16_t calMinZ = 0, calMaxZ = 0;
  static float calOffX = 0.0f, calOffY = 0.0f, calOffZ = 0.0f;
  static float calScaleX = 1.0f, calScaleY = 1.0f, calScaleZ = 1.0f;

  const unsigned long CAL_DURATION_MS = 20000;
  const unsigned long CAL_DONE_MS = 1200;

  JoystickAction joy = Joystick.action();
  if (joy == JoyCenter)
  {
    calValid = false;
    calActive = false;
    calDoneMs = 0;
    headingInit = false;
  }

  if (!Compass.available())
  {
    Display.clear();
    Display.setTextSize(1);
    Display.setTextColor(DisplayWhite);
    Display.setCursor(0, 0);
    Display.print("COMPASS");
    Display.setCursor(0, 12);
    Display.print("NOT AVAILABLE");
    Display.display();
    return;
  }

  if (!calValid)
  {
    int16_t x = 0, y = 0, z = 0;
    if (!calActive)
    {
      if (Compass.readRaw(x, y, z))
      {
        calMinX = calMaxX = x;
        calMinY = calMaxY = y;
        calMinZ = calMaxZ = z;
        calStartMs = millis();
        calActive = true;
      }
    }
    else
    {
      if (Compass.readRaw(x, y, z))
      {
        if (x < calMinX) calMinX = x;
        if (x > calMaxX) calMaxX = x;
        if (y < calMinY) calMinY = y;
        if (y > calMaxY) calMaxY = y;
        if (z < calMinZ) calMinZ = z;
        if (z > calMaxZ) calMaxZ = z;
      }

      unsigned long elapsed = millis() - calStartMs;
      if (elapsed >= CAL_DURATION_MS)
      {
        float rx = (calMaxX - calMinX) * 0.5f;
        float ry = (calMaxY - calMinY) * 0.5f;
        float rz = (calMaxZ - calMinZ) * 0.5f;
        float avg = (rx + ry + rz) / 3.0f;
        if (rx <= 0.001f) rx = 1.0f;
        if (ry <= 0.001f) ry = 1.0f;
        if (rz <= 0.001f) rz = 1.0f;
        calOffX = (calMaxX + calMinX) * 0.5f;
        calOffY = (calMaxY + calMinY) * 0.5f;
        calOffZ = (calMaxZ + calMinZ) * 0.5f;
        calScaleX = avg / rx;
        calScaleY = avg / ry;
        calScaleZ = avg / rz;
        calValid = true;
        calActive = false;
        calDoneMs = millis();
        headingInit = false;
      }
    }

    Display.clear();
    Display.setTextSize(1);
    Display.setTextColor(DisplayWhite);

    // Sideways "8" (infinity) cue, larger and centered.
    int infCy = SCREEN_HEIGHT / 2 + 2;
    int infR = 14;
    int infGap = 10;
    int infCx1 = SCREEN_WIDTH / 2 - (infR + infGap);
    int infCx2 = SCREEN_WIDTH / 2 + (infR + infGap);
    // Thicken by drawing double-stroke.
    Display.drawCircle(infCx1, infCy, infR, DisplayWhite);
    Display.drawCircle(infCx2, infCy, infR, DisplayWhite);
    Display.drawCircle(infCx1, infCy, infR - 1, DisplayWhite);
    Display.drawCircle(infCx2, infCy, infR - 1, DisplayWhite);
    Display.drawLine(infCx1 + infR - 1, infCy, infCx2 - infR + 1, infCy, DisplayWhite);
    Display.drawLine(infCx1 + infR - 1, infCy + 1, infCx2 - infR + 1, infCy + 1, DisplayWhite);
    auto centerText = [&](const char *txt, int y) {
      int w = (int)strlen(txt) * 6;
      int x = (SCREEN_WIDTH - w) / 2;
      if (x < 0) x = 0;
      Display.setCursor(x, y);
      Display.print(txt);
    };
    centerText("MOVE IN FIG 8", 0);
    centerText("TO CAL COMPASS", 10);
    if (calActive)
    {
      unsigned long elapsed = millis() - calStartMs;
      int remain = (int)((CAL_DURATION_MS - elapsed + 999) / 1000);
      if (remain < 0) remain = 0;
      char buf[16];
      snprintf(buf, sizeof(buf), "TIME %ds", remain);
      centerText(buf, 48);
    }
    centerText("CENTER TO RESTART", 56);
    Display.display();
    return;
  }

  if (calDoneMs != 0 && (millis() - calDoneMs) < CAL_DONE_MS)
  {
    Display.clear();
    Display.setTextSize(1);
    Display.setTextColor(DisplayWhite);
    Display.setCursor(0, 16);
    Display.print("CALIBRATION DONE");
    Display.setCursor(0, 32);
    Display.print("CENTER=RECAL");
    Display.display();
    return;
  }

  int16_t x = 0, y = 0, z = 0;
  if (!Compass.readRaw(x, y, z))
    return;

  float calX = (x - calOffX) * calScaleX;
  float calY = (y - calOffY) * calScaleY;
  float heading = atan2(calY, calX);
  if (heading < 0.0f) heading += 2.0f * PI;
  heading = heading * 180.0f / PI;

  if (!headingInit)
  {
    headingSmooth = heading;
    headingInit = true;
  }
  else
  {
    float diff = heading - headingSmooth;
    while (diff > 180.0f) diff -= 360.0f;
    while (diff < -180.0f) diff += 360.0f;
    headingSmooth += diff * 0.15f;
    if (headingSmooth < 0.0f) headingSmooth += 360.0f;
    if (headingSmooth >= 360.0f) headingSmooth -= 360.0f;
  }

  const int cx = SCREEN_WIDTH / 2;
  const int cy = SCREEN_HEIGHT / 2 + 4;
  const int r = 24;

  Display.clear();
  Display.setTextSize(1);
  Display.setTextColor(DisplayWhite);
  Display.setCursor(0, 0);
  Display.print("COMPASS");

  Display.drawCircle(cx, cy, r, DisplayWhite);
  Display.drawCircle(cx, cy, r - 2, DisplayWhite);

  // Fixed top pointer (triangle)
  Display.drawLine(cx, cy - r - 4, cx - 3, cy - r + 2, DisplayWhite);
  Display.drawLine(cx, cy - r - 4, cx + 3, cy - r + 2, DisplayWhite);
  Display.drawLine(cx - 3, cy - r + 2, cx + 3, cy - r + 2, DisplayWhite);

  // Rotating dial: ticks every 10 degrees, longer at 30/90.
  float dial = headingSmooth;
  for (int deg = 0; deg < 360; deg += 10)
  {
    float a = (deg - dial - 90.0f) * (PI / 180.0f);
    int len = (deg % 90 == 0) ? 6 : (deg % 30 == 0 ? 4 : 2);
    int x0 = cx + (int)(cos(a) * (r - 1));
    int y0 = cy + (int)(sin(a) * (r - 1));
    int x1 = cx + (int)(cos(a) * (r - 1 - len));
    int y1 = cy + (int)(sin(a) * (r - 1 - len));
    Display.drawLine(x0, y0, x1, y1, DisplayWhite);
  }

  // Cardinal letters (rotating with dial)
  auto drawLabel = [&](const char *txt, float deg, int off) {
    float a = (deg - dial - 90.0f) * (PI / 180.0f);
    int x = cx + (int)(cos(a) * (r - off));
    int y = cy + (int)(sin(a) * (r - off));
    Display.setCursor(x - 3, y - 3);
    Display.print(txt);
  };
  drawLabel("N", 0.0f, 10);
  drawLabel("E", 90.0f, 10);
  drawLabel("S", 180.0f, 10);
  drawLabel("W", 270.0f, 10);

  // Degree numbers at 0/90/180/270
  auto drawNum = [&](const char *txt, float deg) {
    float a = (deg - dial - 90.0f) * (PI / 180.0f);
    int x = cx + (int)(cos(a) * (r + 6));
    int y = cy + (int)(sin(a) * (r + 6));
    Display.setCursor(x - 6, y - 3);
    Display.print(txt);
  };
  drawNum("0", 0.0f);
  drawNum("90", 90.0f);
  drawNum("180", 180.0f);
  drawNum("270", 270.0f);

  // Center crosshair
  Display.drawLine(cx - 6, cy, cx + 6, cy, DisplayWhite);
  Display.drawLine(cx, cy - 6, cx, cy + 6, DisplayWhite);
  Display.fillCircle(cx, cy, 2, DisplayWhite);

  Display.display();
}

static void instructionPage()
{
  Display.clear();
  Display.setTextSize(1);
  Display.setTextColor(DisplayWhite);
  Display.setTextWrap(false);
  const char *line1 = "MODE SWITCH";
  const char *line2 = "HOLD JOYSTICK";
  const char *line3 = "UP/DOWN OR";
  const char *line4 = "LEFT/RIGHT";
  const char *line5 = "TO CHANGE MODE";

  auto drawCentered = [&](const char *txt, int y) {
    int x = (SCREEN_WIDTH - (int)strlen(txt) * 6) / 2;
    if (x < 0) x = 0;
    Display.setCursor(x, y);
    Display.print(txt);
  };

  drawCentered(line1, 0);
  drawCentered(line2, 12);
  drawCentered(line3, 24);
  drawCentered(line4, 36);
  drawCentered(line5, 48);
  Display.display();
}

static void altitudeView()
{
  static float altHist[64] = {0.0f};
  static int altIdx = 0;
  static int altCount = 0;
  static unsigned long lastSampleMs = 0;
  static bool baseSet = false;
  static float baseAlt = 0.0f;
  static bool blink = false;
  static unsigned long lastBlinkMs = 0;

  unsigned long now = millis();
  GPSFix fix = GPS.getFix();
  if (altitudeResetPending)
  {
    altitudeResetPending = false;
    baseSet = false;
    baseAlt = 0.0f;
    altIdx = 0;
    altCount = 0;
  }
  if (now - lastSampleMs >= 500)
  {
    lastSampleMs = now;
    if (fix.valid)
    {
      if (!baseSet)
      {
        baseAlt = fix.altitude;
        baseSet = true;
      }
      altHist[altIdx] = fix.altitude;
      altIdx = (altIdx + 1) % 64;
      if (altCount < 64)
        altCount++;
    }
  }
  if (now - lastBlinkMs >= 400)
  {
    lastBlinkMs = now;
    blink = !blink;
  }

  Display.clear();
  Display.setTextSize(1);
  Display.setTextColor(DisplayWhite);
  Display.setCursor(0, 0);
  Display.print("ALTITUDE");

  Display.setCursor(0, 10);
  if (fix.valid)
  {
    Display.print("Alt:");
    Display.print((int)fix.altitude);
    Display.print("m");
  }
  else
  {
    Display.print("Alt: NO FIX");
  }

  // Floor animation (relative to baseline).
  int floorLevel = -1;
  if (fix.valid && baseSet)
  {
    float rel = fix.altitude - baseAlt;
    if (rel < 2.0f) floorLevel = 0;      // Ground
    else if (rel < 5.0f) floorLevel = 1; // Floor 1
    else if (rel < 8.0f) floorLevel = 2; // Floor 2
    else floorLevel = 3;                 // Above 2
  }
  const char *floorLabel = "Floor:--";
  if (floorLevel == 0) floorLabel = "Floor:ground";
  else if (floorLevel == 1) floorLabel = "Floor:1ST";
  else if (floorLevel == 2) floorLabel = "Floor:2ND";
  else if (floorLevel == 3) floorLabel = "Floor:>2";
  Display.setCursor(54, 10);
  Display.print(floorLabel);

  // Draw a simple 4-floor building indicator on the right.
  const int bw = 48;
  const int bx = (SCREEN_WIDTH - bw) / 2;
  const int by = 22;
  const int bh = 38;
  const int floorH = 9;
  Display.drawRect(bx, by, bw, bh, DisplayWhite);
  for (int i = 1; i < 4; i++)
    Display.drawLine(bx, by + i * floorH, bx + bw - 1, by + i * floorH, DisplayWhite);
  if (floorLevel >= 0)
  {
    int fy = by + (3 - floorLevel) * floorH + 1;
    if (blink)
      Display.fillRect(bx + 1, fy, bw - 2, floorH - 1, DisplayWhite);
    else
      Display.drawRect(bx + 1, fy, bw - 2, floorH - 1, DisplayWhite);
  }

  const int graphTop = 20;
  const int graphH = SCREEN_HEIGHT - graphTop;
  const int graphW = SCREEN_WIDTH;
  const int graphBottom = graphTop + graphH - 1;

  if (altCount >= 2)
  {
    float minAlt = altHist[0];
    float maxAlt = altHist[0];
    for (int i = 1; i < altCount; i++)
    {
      float v = altHist[i];
      if (v < minAlt) minAlt = v;
      if (v > maxAlt) maxAlt = v;
    }
    float range = maxAlt - minAlt;
    if (range < 1.0f) range = 1.0f;

    int lastX = 0;
    int lastY = graphBottom - (int)(((altHist[(altIdx + 64 - altCount) % 64] - minAlt) * (graphH - 1)) / range);
    for (int i = 1; i < altCount; i++)
    {
      int idx = (altIdx + 64 - altCount + i) % 64;
      float v = altHist[idx];
      int x = (i * (graphW - 1)) / (altCount - 1);
      int y = graphBottom - (int)(((v - minAlt) * (graphH - 1)) / range);
      Display.drawLine(lastX, lastY, x, y, DisplayWhite);
      lastX = x;
      lastY = y;
    }
    Display.drawPixel(lastX, lastY, DisplayWhite);
  }

  Display.display();
}

static void updateMode(){
  JoystickAction action = Joystick.action();
  static bool prevSelect = false;
  static int prevMode = Mode;
  bool selectPressed = BLE.isButtonPressed(BLESelect);
  if (action == JoyRightLong || action == JoyUpLong){
    Mode++;
    if (Mode > ModeMax) Mode = 0;
    Motor.stop();
    musicInit = true;
  }
  else if (action == JoyLeftLong || action == JoyDownLong){
    Mode--;
    if (Mode < 0) Mode = ModeMax;
    Motor.stop();
    musicInit = true;
  }
  else if (selectPressed && !prevSelect){
    Mode++;
    if (Mode > ModeMax) Mode = 0;
    Motor.stop();
    musicInit = true;
  }
  prevSelect = selectPressed;
  if (prevMode == 4 && Mode != 4){
    Audio.stop();
    isPlaying = false;
    musicInit = true;
  }
  if (prevMode == 2 && Mode != 2){lineFollowActive = false;}
  if (prevMode == 3 && Mode != 3){obstacleActive = false;}
  if (prevMode == 5 && Mode != 5){micDeinit();}
  if (prevMode != 5 && Mode == 5){micInit();}
  if (prevMode != 9 && Mode == 9){altitudeResetPending = true;}
  prevMode = Mode;
}

void setup(){
  ABOT.begin();
  pinMode(STATUS_LED_GPIO, OUTPUT);
  digitalWrite(STATUS_LED_GPIO, LOW);
}

void loop(){
  ABOT.update();
  updateStatusLed();
  updateLdrInvert();//invert oled screen with ldr values
  if (!instructionShown){
    if (instructionStartMs == 0) instructionStartMs = millis();
    instructionPage();
    if (millis() - instructionStartMs > 12000) instructionShown = true;
    return;
  }
  updateMode();
  if (Mode == 0) homePage();
  else if (Mode == 1) remoteDrive();
  else if (Mode == 2) lineFollowWithOLED();
  else if (Mode == 3) obstacleAvoidance();
  else if (Mode == 4) musicPlayer();
  else if (Mode == 5) micMonitor();
  else if (Mode == 6) imu3DView();
  else if (Mode == 7) compassView();
  else if (Mode == 8) dipSwitchView();
  else if (Mode == 9) altitudeView();
}
