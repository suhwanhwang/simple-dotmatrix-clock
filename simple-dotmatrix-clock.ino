#include <DS3231.h>
#include <Wire.h>
#include <LedControl.h>
#include <Button.h>
/*

   DS3231
   https://github.com/NorthernWidget/DS3231

    VCC - 5V
    GND - GND
    SDA - A4
    SCL - A5

   2 x DotMatrix(MAX7219)
   http://playground.arduino.cc/Main/LedControl

    VCC - 5V
    GND - GND
    DIN - D12
    CS  - D10
    CLK - D11

   Buttons
   MODE - 3 (PD3)
   UP   - 4 (PD4)
   DOWN - 5 (PD5)

   Photo Resistor
   PHOTO - A0
*/
#define MODE_BUTTON  3
#define UP_BUTTON    4
#define DOWN_BUTTON  5
#define PHOTO_RESISTOR A0

#define BLINK_DURATION 500
#define BRIGHTNESS_UPDATE_INTERVAL 500  // Brightness update interval (ms)

// Setting mode definitions
enum SetMode {
  MODE_NORMAL,     // 0: Normal time display
  MODE_SET_HOUR,   // 1: Hour setting
  MODE_SET_MIN,    // 2: Minute setting
  MODE_SET_YEAR,   // 3: Year setting
  MODE_SET_MONTH,  // 4: Month setting
  MODE_SET_DATE,   // 5: Date setting
  MODE_SET_DOW     // 6: Day of week setting
};

DS3231 Clock;
LedControl DotMatrix = LedControl(12, 11, 10, 2);

SetMode currentMode = MODE_NORMAL;

Button modeButton(MODE_BUTTON);  // Use internal pull-up resistor (button connected to GND)
Button upButton(UP_BUTTON);
Button downButton(DOWN_BUTTON);

bool h12;
bool PM;
bool century;
byte year;
byte month;
byte dow;
byte date;
byte hour;
byte minute;
byte sec;

unsigned long blinkMillis;
bool isBlinkOn;

unsigned long brightnessMillis;
int currentBrightness = -1;  // -1 forces setIntensity() on first call

// Number bitmaps
const byte kNumber[][8] = {
  {
    B00000110,
    B00001001,
    B00001001,
    B00001001,
    B00001001,
    B00001001,
    B00001001,
    B00000110
  },
  {
    B00000010,
    B00000010,
    B00000010,
    B00000010,
    B00000010,
    B00000010,
    B00000010,
    B00000010
  },
  {
    B00000110,
    B00001001,
    B00000001,
    B00000010,
    B00000100,
    B00001000,
    B00001000,
    B00001111
  },
  {
    B00000110,
    B00001001,
    B00000001,
    B00000110,
    B00000001,
    B00000001,
    B00001001,
    B00000110
  },
  {
    B00000001,
    B00000011,
    B00000101,
    B00001001,
    B00001111,
    B00000001,
    B00000001,
    B00000001
  },
  {
    B00001111,
    B00001000,
    B00001000,
    B00001110,
    B00000001,
    B00000001,
    B00001001,
    B00000110
  },
  {
    B00000110,
    B00001000,
    B00001000,
    B00001110,
    B00001001,
    B00001001,
    B00001001,
    B00000110
  },
  {
    B00001111,
    B00001001,
    B00001001,
    B00000001,
    B00000001,
    B00000001,
    B00000001,
    B00000001
  },
  {
    B00000110,
    B00001001,
    B00001001,
    B00000110,
    B00001001,
    B00001001,
    B00001001,
    B00000110
  },
  {
    B00000110,
    B00001001,
    B00001001,
    B00000111,
    B00000001,
    B00000001,
    B00000001,
    B00000110
  },
  { // colon
    B00000000,
    B00000000,
    B00000001,
    B00000000,
    B00000000,
    B00000001,
    B00000000,
    B00000000
  },
};

// Alphabet bitmaps for day of week display (5x7 size)
const byte kAlpha[][8] = {
  { // S
    B00000111,
    B00001000,
    B00001000,
    B00000110,
    B00000001,
    B00000001,
    B00001110,
    B00000000
  },
  { // U
    B00001001,
    B00001001,
    B00001001,
    B00001001,
    B00001001,
    B00001001,
    B00000110,
    B00000000
  },
  { // M
    B00001001,
    B00001111,
    B00001111,
    B00001001,
    B00001001,
    B00001001,
    B00001001,
    B00000000
  },
  { // O
    B00000110,
    B00001001,
    B00001001,
    B00001001,
    B00001001,
    B00001001,
    B00000110,
    B00000000
  },
  { // T
    B00001111,
    B00000010,
    B00000010,
    B00000010,
    B00000010,
    B00000010,
    B00000010,
    B00000000
  },
  { // W
    B00001001,
    B00001001,
    B00001001,
    B00001001,
    B00001111,
    B00001111,
    B00001001,
    B00000000
  },
  { // E
    B00001111,
    B00001000,
    B00001000,
    B00001110,
    B00001000,
    B00001000,
    B00001111,
    B00000000
  },
  { // H
    B00001001,
    B00001001,
    B00001001,
    B00001111,
    B00001001,
    B00001001,
    B00001001,
    B00000000
  },
  { // F
    B00001111,
    B00001000,
    B00001000,
    B00001110,
    B00001000,
    B00001000,
    B00001000,
    B00000000
  },
  { // R
    B00001110,
    B00001001,
    B00001001,
    B00001110,
    B00001010,
    B00001001,
    B00001001,
    B00000000
  },
  { // A
    B00000110,
    B00001001,
    B00001001,
    B00001111,
    B00001001,
    B00001001,
    B00001001,
    B00000000
  },
  { // N
    B00001001,
    B00001001,
    B00001101,
    B00001101,
    B00001011,
    B00001011,
    B00001001,
    B00000000
  },
  { // I
    B00000111,
    B00000010,
    B00000010,
    B00000010,
    B00000010,
    B00000010,
    B00000111,
    B00000000
  },
  { // D
    B00001110,
    B00001001,
    B00001001,
    B00001001,
    B00001001,
    B00001001,
    B00001110,
    B00000000
  },
};

// Alphabet indices
#define ALPHA_S 0
#define ALPHA_U 1
#define ALPHA_M 2
#define ALPHA_O 3
#define ALPHA_T 4
#define ALPHA_W 5
#define ALPHA_E 6
#define ALPHA_H 7
#define ALPHA_F 8
#define ALPHA_R 9
#define ALPHA_A 10
#define ALPHA_N 11
#define ALPHA_I 12
#define ALPHA_D 13

// Function to display 3-letter day of week (using 2 matrices)
void printDayOfWeek3(byte dow) {
  byte first, second, third;

  // Select 3 letters based on day of week
  switch(dow) {
    case 1: first = ALPHA_S; second = ALPHA_U; third = ALPHA_N; break; // SUN (Sunday)
    case 2: first = ALPHA_M; second = ALPHA_O; third = ALPHA_N; break; // MON (Monday)
    case 3: first = ALPHA_T; second = ALPHA_U; third = ALPHA_E; break; // TUE (Tuesday)
    case 4: first = ALPHA_W; second = ALPHA_E; third = ALPHA_D; break; // WED (Wednesday)
    case 5: first = ALPHA_T; second = ALPHA_H; third = ALPHA_U; break; // THU (Thursday)
    case 6: first = ALPHA_F; second = ALPHA_R; third = ALPHA_I; break; // FRI (Friday)
    case 7: first = ALPHA_S; second = ALPHA_A; third = ALPHA_T; break; // SAT (Saturday)
    default: first = 0; second = 0; third = 0; break;
  }

  // First letter on display 1
  for (int i = 0; i < 8; ++i) {
    byte data = kAlpha[first][i];
    DotMatrix.setRow(1, i, data << 2);  // Center align
  }

  // Remaining 2 letters on display 0
  for (int i = 0; i < 8; ++i) {
    byte data2 = kAlpha[second][i];
    byte data3 = kAlpha[third][i];
    DotMatrix.setRow(0, i, (data2 << 4) + data3);
  }
}

void printNumber10(int d, int num)
{
  int first = num / 10;
  int second = num % 10;

  for (int i = 0; i < 8; ++i) {
    byte firstData = first > 0 ? kNumber[first][i] : 0;
    byte secondData = kNumber[second][i];
    byte colonData = kNumber[10][i];
    DotMatrix.setRow(d, i, (firstData << 6) + (secondData << 2) + colonData);
  }
}

void printNumber(int d, int num)
{
  int first = num / 10;
  int second = num % 10;

  for (int i = 0; i < 8; ++i) {
    byte firstData = kNumber[first][i];
    byte secondData = kNumber[second][i];
    DotMatrix.setRow(d, i, (firstData << 4) + secondData);
  }
}

void displayTime(byte h, byte m) {
  printNumber10(1, h);
  printNumber(0, m);
}

void clearDisplay() {
  for (int index = 0; index < DotMatrix.getDeviceCount(); index++) {
    DotMatrix.clearDisplay(index);
  }
}

void setTime(byte y, byte mo, byte d, byte w, byte h, byte m, byte s) {
  Clock.setYear(y);
  Clock.setMonth(mo);
  Clock.setDate(d);
  Clock.setDoW(w);
  Clock.setHour(h);
  Clock.setMinute(m);
  Clock.setSecond(s);
}

void setup() {
  // Start the I2C interface
  Wire.begin();

  // Setup buttons (use internal pull-up resistor, buttons connected to GND)
  pinMode(MODE_BUTTON, INPUT_PULLUP);
  pinMode(UP_BUTTON, INPUT_PULLUP);
  pinMode(DOWN_BUTTON, INPUT_PULLUP);

  // Setup dotmatrix
  for (int index = 0; index < DotMatrix.getDeviceCount(); index++) {
    DotMatrix.shutdown(index, false);
    /* and clear the display */
    DotMatrix.clearDisplay(index);
  }

  // Initial brightness setting (read light sensor)
  adjustBrightness();

  Clock.setClockMode(false); // 24h mode (converted to 12-hour format on display)
}

// ==================== Brightness Control Functions ====================

// Adjust brightness by reading photo resistor value
void adjustBrightness() {
  // Read photo resistor value (0-1023)
  int lightLevel = analogRead(PHOTO_RESISTOR);

  // Convert to brightness level (0-7)
  // Lower value means darker, map appropriately
  // Brightness: 0(dimmest) ~ 7(moderate brightness)
  int brightness = map(lightLevel, 0, 1023, 0, 7);

  // Update only when different from current brightness (prevent flickering)
  if (brightness != currentBrightness) {
    currentBrightness = brightness;
    for (int index = 0; index < DotMatrix.getDeviceCount(); index++) {
      DotMatrix.setIntensity(index, currentBrightness);
    }
  }
}

// ==================== RTC Related Functions ====================

// Read time from RTC and convert to 24-hour format
void readTimeFromRTC() {
  year = Clock.getYear();
  month = Clock.getMonth(century);
  date = Clock.getDate();
  dow = Clock.getDoW();
  hour = Clock.getHour(h12, PM);

  // Convert to 24-hour format
  if (h12 && PM && hour != 12) {
    hour += 12;  // Add 12 if PM and not 12 o'clock
  } else if (h12 && !PM && hour == 12) {
    hour = 0;  // AM 12 o'clock is 0 o'clock
  }

  minute = Clock.getMinute();
  sec = Clock.getSecond();
}

// Save time to RTC
void saveTimeToRTC() {
  sec = 0;  // Reset seconds to 0
  setTime(year, month, date, dow, hour, minute, sec);
}

// ==================== Button Handler Functions ====================

// Handle MODE button
void handleModeButton() {
  if (!modeButton.pressed()) return;

  if (currentMode == MODE_NORMAL) {
    readTimeFromRTC();
    currentMode = MODE_SET_HOUR;
  } else if (currentMode == MODE_SET_HOUR) {
    currentMode = MODE_SET_MIN;
  } else if (currentMode == MODE_SET_MIN) {
    currentMode = MODE_SET_YEAR;
  } else if (currentMode == MODE_SET_YEAR) {
    currentMode = MODE_SET_MONTH;
  } else if (currentMode == MODE_SET_MONTH) {
    currentMode = MODE_SET_DATE;
  } else if (currentMode == MODE_SET_DATE) {
    currentMode = MODE_SET_DOW;
  } else if (currentMode == MODE_SET_DOW) {
    saveTimeToRTC();
    currentMode = MODE_NORMAL;
  }
}

// Handle UP button
void handleUpButton() {
  if (!upButton.pressed()) return;

  switch (currentMode) {
    case MODE_SET_HOUR:
      hour = (hour + 1) % 24;
      break;
    case MODE_SET_MIN:
      minute = (minute + 1) % 60;
      break;
    case MODE_SET_YEAR:
      year = (year + 1) % 100;
      break;
    case MODE_SET_MONTH:
      month = (month % 12) + 1;
      break;
    case MODE_SET_DATE:
      date = (date % 31) + 1;
      break;
    case MODE_SET_DOW:
      dow = (dow % 7) + 1;
      break;
    default:
      break;
  }
}

// Handle DOWN button
void handleDownButton() {
  if (!downButton.pressed()) return;

  switch (currentMode) {
    case MODE_SET_HOUR:
      hour = (hour - 1 + 24) % 24;
      break;
    case MODE_SET_MIN:
      minute = (minute - 1 + 60) % 60;
      break;
    case MODE_SET_YEAR:
      year = (year - 1 + 100) % 100;
      break;
    case MODE_SET_MONTH:
      month = ((month - 2 + 12) % 12) + 1;
      break;
    case MODE_SET_DATE:
      date = ((date - 2 + 31) % 31) + 1;
      break;
    case MODE_SET_DOW:
      dow = ((dow - 2 + 7) % 7) + 1;
      break;
    default:
      break;
  }
}

// ==================== Display Functions ====================

// Display normal mode (12-hour format)
void displayNormalMode() {
  bool isPM = (hour >= 12);
  byte displayHour = hour % 12;
  if (displayHour == 0) displayHour = 12;

  displayTime(displayHour, minute);

  // Show dot at bottom right when PM
  // if (isPM) {
  //   DotMatrix.setLed(0, 7, 7, true);
  // }
}

// Display hour/minute setting mode
void displayTimeSettingMode() {
  if (isBlinkOn) {
    printNumber(1, hour);
    printNumber(0, minute);
  } else {
    if (currentMode == MODE_SET_HOUR) {
      DotMatrix.clearDisplay(1);
      printNumber(0, minute);
    } else {
      printNumber(1, hour);
      DotMatrix.clearDisplay(0);
    }
  }
}

// Display year setting mode
void displayYearSettingMode() {
  if (isBlinkOn) {
    printNumber(1, 20);
    printNumber(0, year);
  } else {
    DotMatrix.clearDisplay(1);
    DotMatrix.clearDisplay(0);
  }
}

// Display month/date setting mode
void displayMonthDateSettingMode() {
  if (isBlinkOn) {
    printNumber(1, month);
    printNumber(0, date);
  } else {
    if (currentMode == MODE_SET_MONTH) {
      DotMatrix.clearDisplay(1);
      printNumber(0, date);
    } else {
      printNumber(1, month);
      DotMatrix.clearDisplay(0);
    }
  }
}

// Display day of week setting mode
void displayDaySettingMode() {
  if (isBlinkOn) {
    printDayOfWeek3(dow);
  } else {
    DotMatrix.clearDisplay(1);
    DotMatrix.clearDisplay(0);
  }
}

// Call appropriate display function based on mode
void updateDisplay() {
  if (currentMode == MODE_NORMAL) {
    displayNormalMode();
  } else if (currentMode == MODE_SET_HOUR || currentMode == MODE_SET_MIN) {
    displayTimeSettingMode();
  } else if (currentMode == MODE_SET_YEAR) {
    displayYearSettingMode();
  } else if (currentMode == MODE_SET_MONTH || currentMode == MODE_SET_DATE) {
    displayMonthDateSettingMode();
  } else if (currentMode == MODE_SET_DOW) {
    displayDaySettingMode();
  }
}

// ==================== Main Loop ====================

void loop() {
  // Blink timer
  if (millis() > blinkMillis + BLINK_DURATION) {
    blinkMillis = millis();
    isBlinkOn = !isBlinkOn;
  }

  // Brightness control (update periodically)
  if (millis() > brightnessMillis + BRIGHTNESS_UPDATE_INTERVAL) {
    brightnessMillis = millis();
    adjustBrightness();
  }

  // Handle buttons
  handleModeButton();
  handleUpButton();
  handleDownButton();

  // Read time from RTC in normal mode
  if (currentMode == MODE_NORMAL) {
    readTimeFromRTC();
  }

  // Update display
  updateDisplay();
}
