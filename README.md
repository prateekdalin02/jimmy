# Jimmy — ESP32 Desk Assistant

Jimmy is a compact ESP32-based desk assistant built around a 0.96-inch SSD1306 OLED display and two physical buttons. It provides a simple on-desk interface for time, productivity tools, and weather information.

## Features

- 🕒 Real-time clock using Wi-Fi/NTP
- ⏱️ Countdown timer
- 🍅 Pomodoro timer
- ⏱️ Stopwatch
- 🌤️ Current weather
- 📅 Short-term weather forecast
- 🎛️ Two-button navigation system
- 📡 Wi-Fi connectivity
- 🖥️ SSD1306 OLED interface
- 🔐 Wi-Fi credentials kept outside version control

## Current Version — V1

The current version focuses on getting the core desk-assistant experience working reliably with a simple two-button interface.

### Main screens

```text
HOME
  └── MENU
       └── TIMER
            ├── TIMER
            ├── POMODORO
            ├── STOPWATCH
            └── BACK
       └── WEATHER
            ├── CURRENT WEATHER
            ├── MORE WEATHER
            ├── FORECAST 1
            └── FORECAST 2
```

## Interface

The assistant uses two push buttons.

| Button | Typical action |
|---|---|
| Button 1 | Change / Start / Stop / Select depending on the current screen |
| Button 2 | Select / Back / Reset depending on the current screen |

The interface is intentionally minimal so the device can be operated without a keyboard, touchscreen, or phone.

## Pomodoro

The Pomodoro mode currently uses a 25-minute work session followed by a 5-minute break.

### State flow

```text
IDLE
  │
  │ START
  ▼
WORK RUNNING
  │
  │ 25:00 completed
  ▼
BREAK RUNNING
  │
  │ 5:00 completed
  ▼
BREAK DONE
  │
  │ NEXT
  ▼
WORK RUNNING
```

During a work session, the user can stop/pause or reset. A break can be skipped, and after the break finishes the device waits for the user to start the next work session.

## Hardware

### Main components

- ESP32 DevKit V1
- 0.96-inch SSD1306 OLED display
- 2 × push buttons
- USB cable / 5V power source

### OLED wiring

The OLED uses I2C.

| OLED | ESP32 |
|---|---|
| VCC | 3.3V |
| GND | GND |
| SDA | GPIO 21 |
| SCL / SCK | GPIO 22 |

### Buttons

| Button | ESP32 GPIO |
|---|---:|
| Button 1 | GPIO 27 |
| Button 2 | GPIO 26 |

The buttons use the ESP32's internal pull-up resistors with `INPUT_PULLUP`.

## Software

The project is developed using **PlatformIO** with the Arduino framework.

### Main dependencies

- Adafruit GFX Library
- Adafruit SSD1306
- ArduinoJson
- ESP32 Wi-Fi support
- HTTPClient
- Wire / I2C

## Weather

Weather data is retrieved over Wi-Fi using the Open-Meteo API.

The device requests current conditions and short-term forecast information and displays the relevant information across the weather screens.

## Time

The ESP32 synchronizes time using NTP and displays Indian Standard Time (IST).

## Project Structure

```text
Jimmy/
├── include/
│   ├── secrets.h          # Local Wi-Fi credentials (not committed)
│   ├── README
│   └── ...
├── lib/
├── src/
│   └── main.cpp           # Main application
├── test/
├── platformio.ini
├── .gitignore
└── README.md
```

## Wi-Fi Credentials

Wi-Fi credentials are stored locally in:

```text
include/secrets.h
```

Example:

```cpp
#ifndef SECRETS_H
#define SECRETS_H

#define WIFI_SSID "your_wifi_name"
#define WIFI_PASSWORD "your_wifi_password"

#endif
```

`secrets.h` is excluded from Git using `.gitignore`, so Wi-Fi credentials should not be committed to the repository.

## Getting Started

### 1. Clone the repository

```bash
git clone <repository-url>
cd Jimmy
```

### 2. Create `secrets.h`

Create:

```text
include/secrets.h
```

and add your Wi-Fi credentials using the format shown above.

### 3. Open the project in PlatformIO

Open the project folder in VS Code with the PlatformIO extension installed.

### 4. Build

From the project directory:

```bash
pio run
```

### 5. Upload

Connect the ESP32 and run:

```bash
pio run --target upload
```

Or use the PlatformIO **Upload** button in VS Code.

## PlatformIO Configuration

The current board configuration is:

```ini
[env:esp32doit-devkit-v1]
platform = espressif32
board = esp32doit-devkit-v1
framework = arduino

lib_deps =
    adafruit/Adafruit GFX Library
    adafruit/Adafruit SSD1306
    bblanchon/ArduinoJson
```

## Code Architecture

The application uses a screen/state based structure. The main screen states include:

```cpp
enum Screen {
    HOMEPAGE,
    MENU,
    TIMER_MENU,
    TIMER,
    STOPWATCH,
    POMODORO,
    WEATHER,
    MORE_WEATHER,
    FORECAST_1,
    FORECAST_2
};
```

Each screen handles its own display and button behaviour while the main loop continuously updates the active state.

## Planned Improvements

Possible future improvements include:

- Custom timer durations
- Improved weather accuracy and data validation
- More detailed forecast screens
- Better menu navigation
- Additional productivity modes
- Cleaner UI animations
- Persistent settings
- Alarm functionality
- More sensors and desk-environment data
- Improved modular code structure
- Hardware enclosure

## Development Notes

This project is being developed incrementally as a personal embedded-systems project. The focus is on learning embedded C++, ESP32 development, display interfaces, networking, API integration, UI/state-machine design, and professional project management with Git and PlatformIO.

## Author

**Prateek Dalin**  
Electronics & Electrical Communication Engineering Department
IIT Kharagpur

## License

License to be decided.
