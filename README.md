# Simple Dot Matrix Clock

Arduino-based digital clock using 8x8 LED dot matrix displays with automatic brightness control.
![image](https://github.com/user-attachments/assets/bf401d53-4b48-4e13-80bb-b2beb4c0846b)

## Features

- **12-hour time display** using two 8x8 LED dot matrix modules
- **Real-time clock** with DS3231 RTC module for accurate timekeeping
- **Automatic brightness adjustment** using photo resistor sensor
- **Complete time/date settings** through physical buttons (hour, minute, year, month, date, day of week)
- **Setting mode with visual feedback** - blinking display indicates which field is being edited
- **Custom designed number bitmaps** for clear digit display

## Hardware Requirements

### Components

- Arduino board (Uno, Nano, or compatible)
- DS3231 Real Time Clock module
- 2x MAX7219 8x8 LED Dot Matrix modules
- Photo resistor (light sensor)
- 3x Push buttons
- Resistors and connecting wires

### Pin Connections

#### DS3231 RTC Module
```
VCC → 5V
GND → GND
SDA → A4
SCL → A5
```

#### LED Dot Matrix (MAX7219)
```
VCC → 5V
GND → GND
DIN → D12
CS  → D10
CLK → D11
```

#### Buttons
```
MODE → D3 (PD3)
UP   → D4 (PD4)
DOWN → D5 (PD5)
```
Note: Buttons use internal pull-up resistors and should be connected to GND.

#### Photo Resistor (Voltage Divider Circuit)
```
     5V
      |
   [Photo Resistor]
      |
      +-------- A0
      |
   [10kΩ Resistor]
      |
     GND
```

The photo resistor forms a voltage divider circuit with the 10kΩ resistor. As ambient light changes, the resistance of the photo resistor changes, creating a varying voltage at A0 that the Arduino reads to adjust display brightness.

**Note:**
- Photo resistor should be connected between 5V and A0
- 10kΩ resistor should be connected between A0 and GND (pull-down)
- All buttons are connected between the respective pins and GND (using internal pull-up resistors)
- MAX7219 modules can be daisy-chained (connect DOUT of first module to DIN of second module)

## Required Libraries

Install these libraries through Arduino IDE Library Manager:

- [DS3231](https://github.com/NorthernWidget/DS3231) - RTC library
- [LedControl](http://playground.arduino.cc/Main/LedControl) - MAX7219 control library
- [Button](https://github.com/madleech/Button) - Button handling library
- Wire (built-in) - I2C communication

## Operation Modes

### Normal Mode
Displays current time in 12-hour format with automatic brightness adjustment based on ambient light.

### Setting Modes
Press MODE button to cycle through settings:

1. **Hour Setting** - Use UP/DOWN buttons to adjust hour (0-23)
2. **Minute Setting** - Use UP/DOWN buttons to adjust minute (0-59)
3. **Year Setting** - Use UP/DOWN buttons to adjust year (20XX)
4. **Month Setting** - Use UP/DOWN buttons to adjust month (1-12)
5. **Date Setting** - Use UP/DOWN buttons to adjust date (1-31)
6. **Day of Week Setting** - Use UP/DOWN buttons to select day (SUN-SAT)

Press MODE after Day of Week setting to save and return to Normal Mode.

### Blinking Indicator
When in setting mode, the currently editable field will blink every 500ms to indicate which value is being adjusted.

## Automatic Brightness Control

The photo resistor continuously monitors ambient light levels and adjusts the LED brightness accordingly:
- Brightness range: 0 (dimmest) to 7 (brightest)
- Update interval: 500ms
- Automatic mapping from light sensor readings (0-1023) to brightness levels (0-7)

## Project Structure

```
simple-dotmatrix-clock/
├── simple-dotmatrix-clock.ino    # Main clock program
└── README.md
```

## Upload Instructions

1. Install all required libraries through Arduino IDE
2. Open `simple-dotmatrix-clock.ino` in Arduino IDE
3. Select your Arduino board type and port
4. Upload the sketch to your Arduino
5. Use the MODE/UP/DOWN buttons to set the initial time

## Troubleshooting

- **Display not showing**: Check MAX7219 wiring and power connections
- **Wrong time**: Use MODE button to enter settings and adjust time
- **Brightness issues**: Check photo resistor connection at A0 pin
- **Buttons not responding**: Verify buttons are connected to correct pins with internal pull-up enabled

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## Author

Suhwan Hwang

## Acknowledgments

- DS3231 library by NorthernWidget
- LedControl library for MAX7219 control
- Arduino community for support and resources
