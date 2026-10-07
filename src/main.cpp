#include <WiFi.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <time.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <secrets.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define BUTTON_PIN_1 27
#define BUTTON_PIN_2 26
//sck 22
//sda 21

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

//display
const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;

//time
const char* ntpServer = "time.google.com";
const long  gmtOffset_sec = 19800; // GMT offset in seconds for IST
const int   daylightOffset_sec = 0; // Daylight offset in seconds

//global variables

//screen state
enum Screen{
      HOMEPAGE,
      MENU,
      TIMER_MENU,TIMER,STOPWATCH,POMODORO,
      WEATHER,MORE_WEATHER,FORECAST_1,FORECAST_2
};

//button state
int lastButtonState_1 = HIGH;
int lastButtonState_2 = HIGH;

//timer_menu
int timerMenuState = 0;

//timer
int remainingTime = 25 * 60; 
unsigned long timerStartTime = 0;
bool timerRunning = false;
int elapsedTime = 0;
int totalelapsedTime = 0;

bool timeUp = false;
unsigned long timeUpStart = 0;

//pomodoro
int pomodoroRemaining = 25 * 60;
unsigned long pomodoroStartTime = 0;
bool pomodoroRunning = false;
int pomodoroElapsed = 0;
int pomodoroTotalElapsed = 0;
bool pomodoroBreak = false;
bool pomodoroTimeUp = false;
unsigned long pomodoroTimeUpStart = 0;

//stopwatch
unsigned long stopwatchStartTime = 0;
unsigned long stopwatchElapsed = 0;
bool stopwatchRunning = false;



//menustate
int menuState = 0;

//currentscreen
Screen currentScreen = HOMEPAGE;

//weather
String url = "https://api.open-meteo.com/v1/forecast?latitude=22.321243&longitude=87.300501&current=temperature_2m,relative_humidity_2m,weather_code,precipitation,apparent_temperature&hourly=precipitation_probability,temperature_2m,weather_code&forecast_hours=8&timezone=Asia/Kolkata";
int weatherstartTime = 0;
float temperature = 0;
float humidity = 0;
int weatherCode = 0;
float precipitation = 0;
float apparentTemperature = 0;
float precipitationProbability = 0;
int weatherCodeHourly = 0;
float temperatureHourly = 0;
JsonDocument doc;

String weather = "";

// 8*8
// ☀ SUN
const unsigned char sunIcon_8[] PROGMEM = {
  0b00011000,
  0b10011001,
  0b01000010,
  0b00111100,
  0b00111100,
  0b01000010,
  0b10011001,
  0b00011000
};
// 🌤 PARTLY CLOUDY
const unsigned char partlyCloudyIcon_8[] PROGMEM = {
  0b00010000,
  0b01010100,
  0b00100010,
  0b01111100,
  0b11111110,
  0b11111111,
  0b01111110,
  0b00111100
};
// ☁ CLOUD
const unsigned char cloudIcon_8[] PROGMEM = {
  0b00000000,
  0b00011000,
  0b00111100,
  0b01111110,
  0b11111111,
  0b11111111,
  0b01111110,
  0b00000000
};
// 🌧 RAIN
const unsigned char rainIcon_8[] PROGMEM = {
  0b00011000,
  0b00111100,
  0b01111110,
  0b11111111,
  0b11111111,
  0b01001010,
  0b10010010,
  0b01001001
};
// ⛈ STORM
const unsigned char stormIcon_8[] PROGMEM = {
  0b00011000,
  0b00111100,
  0b01111110,
  0b11111111,
  0b11111111,
  0b00011000,
  0b00110000,
  0b01100000
};

void drawWeatherIcon_8(int code, int x, int y) {
    if (code >= 0 && code <= 3) {
        display.drawBitmap(x, y, sunIcon_8, 8, 8, SSD1306_WHITE);
    }
    else if ((code >= 4 && code <= 19) ||
             code == 28 ||
             (code >= 40 && code <= 49)) {
        display.drawBitmap(x, y, partlyCloudyIcon_8, 8, 8, SSD1306_WHITE);
    }
    else if ((code >= 20 && code <= 27) ||
             (code >= 50 && code <= 69) ||
             (code >= 80 && code <= 94)) {
        display.drawBitmap(x, y, rainIcon_8, 8, 8, SSD1306_WHITE);
    }
    else if (code == 29 ||
             (code >= 95 && code <= 99)) {
        display.drawBitmap(x, y, stormIcon_8, 8, 8, SSD1306_WHITE);
    }
}


// ==================== 16x16 WEATHER ICONS ====================
const unsigned char sunIcon_16[] PROGMEM = {
  0x00, 0x00,
  0x10, 0x08,
  0x01, 0x00,
  0x11, 0x08,
  0x07, 0xC0,
  0x0F, 0xE0,
  0x1F, 0xF0,
  0x3F, 0xF8,
  0x3F, 0xF8,
  0x1F, 0xF0,
  0x0F, 0xE0,
  0x07, 0xC0,
  0x11, 0x08,
  0x01, 0x00,
  0x10, 0x08,
  0x00, 0x00
};
const unsigned char partlyCloudyIcon_16[] PROGMEM = {
  0x00, 0x60,
  0x04, 0x90,
  0x01, 0x00,
  0x04, 0x90,
  0x00, 0x60,
  0x00, 0x00,
  0x03, 0xC0,
  0x0F, 0xF0,
  0x1F, 0xF8,
  0x3F, 0xFC,
  0x3F, 0xFC,
  0x1F, 0xF8,
  0x0F, 0xF0,
  0x07, 0xE0,
  0x00, 0x00,
  0x00, 0x00
};
const unsigned char rainIcon_16[] PROGMEM = {
  0x00, 0x00,
  0x03, 0xC0,
  0x07, 0xE0,
  0x0F, 0xF0,
  0x1F, 0xF8,
  0x3F, 0xFC,
  0x3F, 0xFC,
  0x1F, 0xF8,
  0x0D, 0xB0,
  0x04, 0x20,
  0x09, 0x10,
  0x02, 0x40,
  0x12, 0x48,
  0x04, 0x20,
  0x00, 0x00,
  0x00, 0x00
};
const unsigned char stormIcon_16[] PROGMEM = {
  0x00, 0x00,
  0x03, 0xC0,
  0x07, 0xE0,
  0x0F, 0xF0,
  0x1F, 0xF8,
  0x3F, 0xFC,
  0x7F, 0xFE,
  0x7F, 0xFE,
  0x3F, 0xFC,
  0x0C, 0x30,
  0x08, 0x10,
  0x1F, 0xF0,
  0x06, 0x60,
  0x0C, 0x30,
  0x00, 0x00,
  0x00, 0x00
};
void drawWeatherIcon_16(int code, int x, int y) {
    if (code >= 0 && code <= 3) {
        display.drawBitmap(x, y, sunIcon_16, 16, 16, SSD1306_WHITE);
    }
    else if ((code >= 4 && code <= 19) ||
             code == 28 ||
             (code >= 40 && code <= 49)) {
        display.drawBitmap(x, y, partlyCloudyIcon_16, 16, 16, SSD1306_WHITE);
    }
    else if ((code >= 20 && code <= 27) ||
             (code >= 50 && code <= 69) ||
             (code >= 80 && code <= 94)) {
        display.drawBitmap(x, y, rainIcon_16, 16, 16, SSD1306_WHITE);
    }
    else if (code == 29 ||
             (code >= 95 && code <= 99)) {
        display.drawBitmap(x, y, stormIcon_16, 16, 16, SSD1306_WHITE);
    }
}

// ==================== 24x24 WEATHER ICONS ====================

const unsigned char sunIcon_24[] PROGMEM = {
  0x00,0x00,0x00,
  0x00,0x18,0x00,
  0x00,0x18,0x00,
  0x08,0x08,0x10,
  0x1C,0x0C,0x38,
  0x0E,0x0C,0x1C,
  0x07,0x00,0x0E,
  0x02,0x3C,0x04,
  0x00,0x7E,0x00,
  0x00,0xFF,0x00,
  0x01,0xFF,0x80,
  0x41,0xFF,0x90,
  0x7D,0xFF,0x9F,
  0x05,0xFF,0x81,
  0x00,0xFF,0x00,
  0x00,0x7E,0x00,
  0x00,0x3C,0x00,
  0x00,0x00,0x00,
  0x00,0x08,0x00,
  0x00,0x1C,0x18,
  0x00,0x0E,0x18,
  0x00,0x07,0x08,
  0x00,0x0E,0x02,
  0x00,0x0C,0x00
};
const unsigned char partlyCloudyIcon_24[] PROGMEM = {
  0x00,0x80,0x00,
  0x00,0x80,0x00,
  0x20,0x82,0x00,
  0x10,0x84,0x00,
  0x0B,0xC8,0x00,
  0x07,0xE0,0x00,
  0x0F,0xF0,0x00,
  0x0F,0xF0,0x00,
  0xFF,0xF7,0x80,
  0x0F,0xF7,0x00,
  0x07,0xFF,0xC0,
  0x03,0xFF,0xE0,
  0x09,0xFF,0xE0,
  0x13,0xFF,0xF8,
  0x27,0xFF,0xFC,
  0x0F,0xFF,0xFC,
  0x0F,0xFF,0xFE,
  0x0F,0xFF,0xFE,
  0x0F,0xFF,0xFE,
  0x07,0xFF,0xFC,
  0x03,0xFF,0xFC,
  0x03,0xFF,0xF8,
  0x00,0x00,0x00,
  0x00,0x00,0x00
};
const unsigned char cloudIcon_24[] PROGMEM = {
  0x00,0x00,0x00,
  0x00,0x00,0x00,
  0x00,0x00,0x00,
  0x00,0x00,0x00,
  0x00,0x00,0x00,
  0x00,0x00,0x00,
  0x00,0x00,0x00,
  0x00,0x00,0x00,
  0x00,0x00,0x00,
  0x00,0x0E,0x00,
  0x00,0x3F,0x80,
  0x00,0x7F,0xC0,
  0x00,0x7F,0xC0,
  0x01,0xFF,0xF0,
  0x07,0xFF,0xF8,
  0x0F,0xFF,0xF8,
  0x1F,0xFF,0xFC,
  0x1F,0xFF,0xFC,
  0x1F,0xFF,0xFC,
  0x1F,0xFF,0xFC,
  0x0F,0xFF,0xF8,
  0x07,0xFF,0xF8,
  0x07,0xFF,0xF0,
  0x00,0x00,0x00
};
const unsigned char rainIcon_24[] PROGMEM = {
  0x00,0x00,0x00,
  0x00,0x00,0x00,
  0x00,0x00,0x00,
  0x00,0x00,0x00,
  0x00,0x00,0x00,
  0x00,0x00,0x00,
  0x00,0x00,0x00,
  0x00,0x00,0x00,
  0x00,0x00,0x00,
  0x00,0x0E,0x00,
  0x00,0x3F,0x80,
  0x00,0x7F,0xC0,
  0x00,0x7F,0xC0,
  0x01,0xFF,0xF0,
  0x07,0xFF,0xF8,
  0x0F,0xFF,0xF8,
  0x1F,0xFF,0xFC,
  0x1F,0xFF,0xFC,
  0x1F,0xFF,0xFC,
  0x1F,0xFF,0xFC,
  0x0F,0xFF,0xF8,
  0x07,0xFF,0xF8,
  0x01,0x08,0x40,
  0x02,0x10,0x80
};
const unsigned char stormIcon_24[] PROGMEM = {
  0x00,0x00,0x00,
  0x00,0x00,0x00,
  0x00,0x00,0x00,
  0x00,0x00,0x00,
  0x00,0x00,0x00,
  0x00,0x00,0x00,
  0x00,0x00,0x00,
  0x00,0x00,0x00,
  0x00,0x00,0x00,
  0x00,0x0E,0x00,
  0x00,0x3F,0x80,
  0x00,0x7F,0xC0,
  0x00,0x7F,0xC0,
  0x01,0xFF,0xF0,
  0x07,0xFF,0xF8,
  0x0F,0xFF,0xF8,
  0x1F,0xFF,0xFC,
  0x1F,0xFF,0xFC,
  0x1F,0xFF,0xFC,
  0x00,0x1F,0x80,
  0x00,0x3E,0x00,
  0x00,0x1C,0x00,
  0x00,0x10,0x00,
  0x00,0x00,0x00
};
void drawWeatherIcon_24(int code, int x, int y) {
    if (code >= 0 && code <= 3) {
        display.drawBitmap(x, y, sunIcon_24, 24, 24, SSD1306_WHITE);
    }
    else if ((code >= 4 && code <= 19) ||
             code == 28 ||
             (code >= 40 && code <= 49)) {
        display.drawBitmap(x, y, partlyCloudyIcon_24, 24, 24, SSD1306_WHITE);
    }
    else if ((code >= 20 && code <= 27) ||
             (code >= 50 && code <= 69) ||
             (code >= 80 && code <= 94)) {
        display.drawBitmap(x, y, rainIcon_24, 24, 24, SSD1306_WHITE);
    }
    else if (code == 29 ||
             (code >= 95 && code <= 99)) {
        display.drawBitmap(x, y, stormIcon_24, 24, 24, SSD1306_WHITE);
    }
}

void setup(){
  Serial.begin(115200);

  pinMode(BUTTON_PIN_1, INPUT_PULLUP);
  pinMode(BUTTON_PIN_2, INPUT_PULLUP);

  //oled
  Wire.begin(21,22);
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    for(;;);
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  //wifi
  WiFi.begin(ssid, password);

  display.setTextSize(1);
  display.setCursor(0,0);
  display.println("Connecting to WiFi...");
  display.display();

  //int attempts = 0;
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.println("Connecting to WiFi...");
    //attempts++;
  }

  if(WiFi.status() == WL_CONNECTED) {
    Serial.println("Connected to WiFi");
    display.setCursor(0,10);
    display.println("Connected to WiFi");
    
    
  } else {
    Serial.println("Failed to connect to WiFi");
    display.setCursor(0,10);
    display.println("Failed to connect to WiFi");
  }
  display.display();  
  delay(2000);

  //time
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  display.clearDisplay();
  display.setCursor(0,0);
  display.println("Obtaining time...");
  display.display();

  struct tm timeinfo;

  while(!getLocalTime(&timeinfo)) {
    display.clearDisplay();
    display.setCursor(0,0);
    display.println("...Waiting for time...");
    display.display();
    delay(500);
  }

  display.clearDisplay();
  display.setCursor(0,0);
  display.println("Time obtained successfully");
  display.display();
  delay(2000);

  //weather
  if(WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    
    http.begin(url);

    int httpCode = http.GET();

    Serial.print("HTTP Code: ");
    Serial.println(httpCode);

    
    String payload = http.getString();
    
    deserializeJson(doc, payload);
    temperature = doc["current"]["temperature_2m"];
    humidity = doc["current"]["relative_humidity_2m"];
    weatherCode = doc["current"]["weather_code"];
    precipitation = doc["current"]["precipitation"];
    apparentTemperature = doc["current"]["apparent_temperature"];
    weatherCodeHourly = doc["hourly"]["weather_code"][0];
    precipitationProbability = doc["hourly"]["precipitation_probability"][0];
    temperatureHourly = doc["hourly"]["temperature_2m"][0];
    http.end();
  }

}

void loop() {
  
  display.clearDisplay();
  
  int buttonState1 = digitalRead(BUTTON_PIN_1);
  int buttonState2 = digitalRead(BUTTON_PIN_2);
  
  
  if(buttonState1 == LOW && buttonState1 != lastButtonState_1) {
    if(currentScreen == HOMEPAGE) {
      currentScreen = MENU;
    }else if(currentScreen == MENU) {
      menuState = (menuState + 1) % 3; 
    }else if(currentScreen == TIMER_MENU) {
      timerMenuState = (timerMenuState + 1) % 4; 
    }else if(currentScreen == TIMER && !timerRunning) {
      timerRunning = true;
      timerStartTime = millis();
      timeUp = false;
    }else if(currentScreen == TIMER && timerRunning){
      timerRunning = false;
      totalelapsedTime = elapsedTime;
    }else if(currentScreen == STOPWATCH && !stopwatchRunning) {
      stopwatchRunning = true;
      stopwatchStartTime = millis() - (stopwatchElapsed * 1000);
    }else if(currentScreen == STOPWATCH && stopwatchRunning){
      stopwatchRunning = false;
    }else if(currentScreen==POMODORO && !pomodoroRunning && !pomodoroBreak && !pomodoroTimeUp){
        pomodoroRunning = true;
        pomodoroStartTime = millis();
        pomodoroBreak = false;
        pomodoroTimeUp = false;
    }else if(currentScreen==POMODORO && pomodoroRunning && !pomodoroBreak && !pomodoroTimeUp){
        pomodoroRunning = false;
        pomodoroTotalElapsed = pomodoroElapsed;
        pomodoroElapsed = 0;
        pomodoroBreak = false;
        pomodoroTimeUp = false;
    }else if(currentScreen==POMODORO && pomodoroRunning && pomodoroBreak && !pomodoroTimeUp){
        pomodoroRunning = true;
        pomodoroStartTime = millis();
        pomodoroElapsed = 0;
        pomodoroTotalElapsed = 0;
        pomodoroBreak = false;
        pomodoroTimeUp = false;
    }else if(currentScreen==POMODORO && !pomodoroRunning && pomodoroBreak && pomodoroTimeUp){
        pomodoroRunning = true;
        pomodoroStartTime = millis();
        pomodoroElapsed = 0;
        pomodoroTotalElapsed = 0;
        pomodoroBreak = false;
        pomodoroTimeUp = false;
    }

    // }else if(currentScreen == WEATHER) {
    //   currentScreen = MORE_WEATHER;
    // }
    else if(currentScreen == WEATHER) {
      currentScreen = FORECAST_1;
    }else if(currentScreen == FORECAST_1) {
      currentScreen = FORECAST_2;
    }
  }
  if(buttonState2 == LOW && buttonState2 != lastButtonState_2) {
    if(currentScreen == MENU) {
      if(menuState == 0) {
        currentScreen = TIMER_MENU;
      } else if(menuState == 1) {
        currentScreen = WEATHER;
      } else if(menuState == 2) {
        currentScreen = HOMEPAGE;
      }
    }else if(currentScreen == TIMER_MENU) {
      if(timerMenuState == 0) {
        currentScreen = TIMER;
      } else if(timerMenuState == 1) {
        currentScreen = POMODORO;
      } else if(timerMenuState == 2) {
        currentScreen = STOPWATCH;
      } else if(timerMenuState == 3) {
        currentScreen = MENU;
      }
    }else if(currentScreen == TIMER && !timerRunning) {
      currentScreen = TIMER_MENU;
    }else if(currentScreen == TIMER && timerRunning) {
      timerRunning = false;
      remainingTime = 25 * 60;
      totalelapsedTime = 0;
      elapsedTime = 0;
    }else if(currentScreen==POMODORO && !pomodoroRunning && !pomodoroBreak && !pomodoroTimeUp){
        currentScreen = TIMER_MENU;
    }else if(currentScreen==POMODORO && pomodoroRunning && !pomodoroBreak && !pomodoroTimeUp){
        pomodoroRunning = false;
        pomodoroTotalElapsed = 0;
        pomodoroElapsed = 0;
        pomodoroBreak = false;
        pomodoroTimeUp = false;
        pomodoroStartTime = millis();
    }else if(currentScreen==POMODORO && pomodoroRunning && pomodoroBreak && !pomodoroTimeUp){
        currentScreen = TIMER_MENU;
        pomodoroRunning = false;
        pomodoroTotalElapsed = 0;
        pomodoroElapsed = 0;
        pomodoroBreak = false;
        pomodoroTimeUp = false;
        pomodoroStartTime = millis();
    }else if(currentScreen==POMODORO && !pomodoroRunning && pomodoroBreak && pomodoroTimeUp){
        currentScreen = TIMER_MENU;
        pomodoroRunning = false;
        pomodoroTotalElapsed = 0;
        pomodoroElapsed = 0;
        pomodoroBreak = false;
        pomodoroTimeUp = false;
        pomodoroStartTime = millis();
    }else if(currentScreen == STOPWATCH && !stopwatchRunning) {
        currentScreen = TIMER_MENU;
    }else if(currentScreen == STOPWATCH && stopwatchRunning) {
      stopwatchRunning = false;
      stopwatchElapsed = 0;
    }else if(currentScreen == WEATHER) {
      currentScreen = HOMEPAGE;
    }else if(currentScreen == WEATHER) {
      currentScreen = MENU;
    }else if(currentScreen == MORE_WEATHER) {
      currentScreen = WEATHER;
    }else if(currentScreen == FORECAST_1) {
      currentScreen = WEATHER;
    }else if(currentScreen == FORECAST_2) {
      currentScreen = FORECAST_1;
    }
  }
  if(currentScreen == HOMEPAGE){

      display.setTextSize(1);
      display.setCursor(20,56);
      display.println("MENU");
      struct tm timeinfo;

      if(getLocalTime(&timeinfo)){

          char dateText[30];
          char timeText[20];

          strftime(dateText, sizeof(dateText), "%d %b, %Y", &timeinfo);
          strftime(timeText, sizeof(timeText), "%H:%M", &timeinfo);

          //date
          display.setTextSize(1);
          display.setCursor(0,0);
          display.println(dateText);

          //time
          display.setTextSize(2);
          display.setCursor(34,24);
          display.println(timeText);
      } else {
          display.setCursor(0,0);
          display.println("Failed to obtain time");
      }
      
  }
  else if(currentScreen == MENU){
      display.setTextSize(1);
      display.setCursor(17,56);
      display.println("CHANGE");
      display.setCursor(78,56);
      display.println("SELECT");
      display.setTextSize(1);
      display.setCursor(104,0);
      display.println("MENU");
      if(menuState == 0){
          display.setTextSize(1);
          display.setCursor(0,16);
          display.println(">TIMER");
      }else{
          display.setTextSize(1);
          display.setCursor(0,16);
          display.println(" TIMER") ;
      }
      if(menuState == 1){
          display.setTextSize(1);
          display.setCursor(0,24);
          display.println(">WEATHER");
      }else{
          display.setTextSize(1);
          display.setCursor(0,24);
          display.println(" WEATHER") ;
      }
      if(menuState == 2){
          display.setTextSize(1);
          display.setCursor(0,32);
          display.println(">BACK");
      }else{
          display.setTextSize(1);
          display.setCursor(0,32);
          display.println(" BACK") ;
      }
  }
  else if(currentScreen == TIMER_MENU){
      display.setTextSize(1);
      display.setCursor(17,56);
      display.println("CHANGE");
      display.setCursor(78,56);
      display.println("SELECT");
      display.setTextSize(1);
      display.setCursor(98,0);
      display.println("TIMER");
      if(timerMenuState == 0){
          display.setTextSize(1);
          display.setCursor(0,16);
          display.println(">TIMER");
      }else{
          display.setTextSize(1);
          display.setCursor(0,16);
          display.println(" TIMER") ;
      }
      if(timerMenuState == 1){
          display.setTextSize(1);
          display.setCursor(0,24);
          display.println(">POMODORO");
      }else{
          display.setTextSize(1);
          display.setCursor(0,24);
          display.println(" POMODORO") ;
      }
      if(timerMenuState == 2){
          display.setTextSize(1);
          display.setCursor(0,32);
          display.println(">STOPWATCH");
      }else{
          display.setTextSize(1);
          display.setCursor(0,32);
          display.println(" STOPWATCH") ;
      }
      if(timerMenuState == 3){
          display.setTextSize(1);
          display.setCursor(0,40);
          display.println(">BACK");
      }else{
          display.setTextSize(1);
          display.setCursor(0,40);
          display.println(" BACK") ;
      }

  }
  else if(currentScreen == TIMER){
    struct tm timeinfo;

    if(getLocalTime(&timeinfo)){

        char timeText[20];
        strftime(timeText, sizeof(timeText), "%H:%M", &timeinfo);
        //time
        display.setTextSize(1);
        display.setCursor(0,0);
        display.println(timeText);
    } else {
        display.setCursor(0,0);
        display.println("Failed to obtain time");
    }
    

        display.setTextSize(1);
        display.setCursor(98,0);
        display.println("TIMER");
        if(!timerRunning){
          display.setTextSize(1);
          display.setCursor(17,56);
          display.println("START");
          display.setCursor(84,56);
          display.println("BACK");
        }else{
          display.setTextSize(1);
          display.setCursor(20,56);
          display.println("STOP");
          display.setCursor(81,56);
          display.println("RESET");
        }
        if(timerRunning) {
          elapsedTime = (millis() - timerStartTime + totalelapsedTime*1000) / 1000;
          remainingTime = 25 * 60 - elapsedTime;

          if(remainingTime <= 0) {
            timerRunning = false;
            remainingTime = 25 * 60;

            timeUp = true;
            timeUpStart = millis();
          }
        
        }
        if(!timeUp){
          display.setTextSize(2);
          display.setCursor(34,24);
          display.printf("%02d:%02d", remainingTime / 60, remainingTime % 60);
        }
        if (timeUp) {
            if ((millis() / 500) % 2 == 0) {
                display.setTextSize(1);
                display.setCursor(20, 56);
                display.println("TIME UP");
            }

            if (millis() - timeUpStart >= 5000) {
                timeUp = false;
            }
        }
        
    }
  else if(currentScreen == POMODORO){
    struct tm timeinfo;

    if(getLocalTime(&timeinfo)){

        char timeText[20];
        strftime(timeText, sizeof(timeText), "%H:%M", &timeinfo);
        //time
        display.setTextSize(1);
        display.setCursor(0,0);
        display.println(timeText);
    } else {
        display.setCursor(0,0);
        display.println("Failed to obtain time");
    }
    
    display.setTextSize(1);
    display.setCursor(80,0);
    display.println("POMODORO");
    if(!pomodoroRunning && !pomodoroBreak && !pomodoroTimeUp){
        display.setTextSize(1);
        display.setCursor(17,56);
        display.println("START");
        display.setCursor(84,56);
        display.println("BACK");
    }else if(pomodoroRunning && pomodoroBreak && !pomodoroTimeUp){
        display.setTextSize(1);
        display.setCursor(17,56);
        display.println("SKIP");
        display.setCursor(84,56);
        display.println("BACK");
    }else if(pomodoroRunning && !pomodoroBreak && !pomodoroTimeUp){
        display.setTextSize(1);
        display.setCursor(20,56);
        display.println("STOP");
        display.setCursor(81,56);
        display.println("RESET");
    }else if(!pomodoroRunning && pomodoroBreak && pomodoroTimeUp){
        display.setTextSize(1);
        display.setCursor(17,56);
        display.println("NEXT");
        display.setCursor(84,56);
        display.println("BACK");
    }

    if(pomodoroRunning && !pomodoroBreak && !pomodoroTimeUp){
        pomodoroElapsed = (millis() - pomodoroStartTime + pomodoroTotalElapsed*1000) / 1000;
        pomodoroRemaining = 25*60 - pomodoroElapsed;
            display.setTextSize(2);
            display.setCursor(34,24);
            display.printf("%02d:%02d", pomodoroRemaining / 60, pomodoroRemaining % 60);
            if(pomodoroRemaining <= 0) {
            pomodoroRunning = true;
            pomodoroTimeUp = false;
            pomodoroBreak = true;
            pomodoroStartTime = millis();
            pomodoroElapsed = 0;
            pomodoroTotalElapsed = 0;
            } 
    }else if(pomodoroRunning && pomodoroBreak && !pomodoroTimeUp){
        pomodoroElapsed = (millis() - pomodoroStartTime + pomodoroTotalElapsed*1000) / 1000;
        pomodoroRemaining = 5*60 - pomodoroElapsed;
            if(pomodoroRemaining <= 0) {
            pomodoroRunning = false;
            pomodoroTimeUp = true;
            pomodoroBreak = true;
            pomodoroTimeUpStart = millis();
            pomodoroElapsed = 0;
            pomodoroTotalElapsed = 0;
            }  
        display.setTextSize(2);
        display.setCursor(34,24);
        display.printf("%02d:%02d", pomodoroRemaining / 60, pomodoroRemaining % 60);
    }else if(!pomodoroRunning && pomodoroBreak && pomodoroTimeUp){
        if ((millis() / 500) % 2 == 0) {
            display.setTextSize(2);
            display.setCursor(16, 24);
            display.println("TIME UP!");
        }
        if (millis() - pomodoroTimeUpStart >= 5000){
            display.setTextSize(1);
            display.setCursor(28, 24);
            display.println("NEXT SESSION");  
        }
    }
  }
  else if(currentScreen == STOPWATCH){
    struct tm timeinfo;

    if(getLocalTime(&timeinfo)){

        char timeText[20];
        strftime(timeText, sizeof(timeText), "%H:%M", &timeinfo);
        //time
        display.setTextSize(1);
        display.setCursor(0,0);
        display.println(timeText);
    } else {
        display.setCursor(0,0);
        display.println("Failed to obtain time");
    }
    
    display.setTextSize(1);
    display.setCursor(72,0);
    display.println("STOPWATCH");


        if(!stopwatchRunning){
          display.setTextSize(1);
          display.setCursor(17,56);
          display.println("START");
          display.setCursor(84,56);
          display.println("BACK");
        }else{
          display.setTextSize(1);
          display.setCursor(20,56);
          display.println("STOP");
          display.setCursor(81,56);
          display.println("RESET");
        }
        if(stopwatchRunning) {
          stopwatchElapsed = (millis() - stopwatchStartTime) / 1000;
        }
        display.setTextSize(2);
        display.setCursor(34,24);
        display.printf("%02d:%02d", stopwatchElapsed / 60, stopwatchElapsed % 60);
  }
  else if(currentScreen == WEATHER || currentScreen == MORE_WEATHER || currentScreen == FORECAST_1 || currentScreen == FORECAST_2){
    
    //time
    struct tm timeinfo;
    if(getLocalTime(&timeinfo)){

        char timeText[20];
        strftime(timeText, sizeof(timeText), "%H:%M", &timeinfo);
        //time
        display.setTextSize(1);
        display.setCursor(96,0);
        display.println(timeText);
    }else {
        display.setCursor(0,0);
        display.println("Failed to obtain time");
    }

    if((millis() - weatherstartTime) >= (600 * 1000)){
        weatherstartTime = millis();
        HTTPClient http;
          http.begin(url);
          int httpCode = http.GET();
          String payload = http.getString();
          
          deserializeJson(doc, payload);
          temperature = doc["current"]["temperature_2m"];
          humidity = doc["current"]["relative_humidity_2m"];
          weatherCode = doc["current"]["weather_code"];
          precipitation = doc["current"]["precipitation"];

          Serial.print("Current Temperature: ");
          Serial.println(temperature);
          Serial.print("Current Humidity: ");
          Serial.println(humidity);
          Serial.print("Weather Code: ");
          Serial.println(weatherCode);
          Serial.print("Precipitation: ");
          Serial.println(precipitation);

          http.end();
    }

    if(currentScreen == WEATHER){
      display.setTextSize(1);
      display.setCursor(0,56);
      display.println("MORE");
      display.setTextSize(1);
      display.setCursor(100,56);
      display.println("BACK");
      display.setTextSize(1);
      display.setCursor(0,0);
      display.println("WEATHER");
      display.drawLine(5, 10, 123, 10, SSD1306_WHITE);
      display.drawLine(5, 54, 123, 54, SSD1306_WHITE);
      display.drawLine(5, 42, 123, 42, SSD1306_WHITE);
      display.drawLine(64, 44, 64, 51, SSD1306_WHITE);
      display.setTextSize(1);
      display.setCursor(11,45);
      display.printf("HUM %.0f%%", humidity);
      display.setTextSize(1);
      display.setCursor(72,45);
      display.printf("RAIN %.0f%%", precipitationProbability);

      if (weatherCode >= 0 && weatherCode <= 3) {
          // CLEAR SKY
          weather = "Clear sky";
          display.setCursor(48,32);
          display.println(weather);
          drawWeatherIcon_24(weatherCode, 12, 12);
      }
      else if ((weatherCode >= 4 && weatherCode <= 19) ||
              weatherCode == 28 ||
              (weatherCode >= 40 && weatherCode <= 49)) {
          // CLOUDY
          weather = "Cloudy";
          display.setCursor(48,32);
          display.println(weather);
          drawWeatherIcon_24(weatherCode, 12, 12);
      }
      else if ((weatherCode >= 20 && weatherCode <= 27) ||
              (weatherCode >= 50 && weatherCode <= 69) ||
              (weatherCode >= 80 && weatherCode <= 94)) {
          // RAIN
          weather = "Rain";
          display.setCursor(48,32);
          display.println(weather);
          drawWeatherIcon_24(weatherCode, 12, 12);

      }
      else if (weatherCode == 29 ||
              (weatherCode >= 95 && weatherCode <= 99)) {

          // THUNDERSTORM
          weather = "Thunderstorm";
          display.setCursor(48,32 );
          display.println(weather);
          drawWeatherIcon_24(weatherCode, 12, 12);
      }else{
          weather = "Unknown";
          display.setCursor(48,32);
          display.println(weather);
      }
      
      display.setTextSize(2);
      display.setCursor(48,14);
      display.printf("%.1f%cC", temperature, 247);
    }
    // else if(currentScreen == MORE_WEATHER){

    //   display.setTextSize(1);

    //   display.setCursor(5, 16);
    //   display.print("HUMIDITY");
    //   display.setCursor(90, 16);
    //   display.printf("%.0f%%", humidity);

    //   display.setCursor(5, 24);
    //   display.print("FEELS LIKE");
    //   display.setCursor(90, 24);
    //   display.printf("%.1f", apparentTemperature);
    //   display.print(" C");

    //   display.setCursor(5, 32);
    //   display.print("PRECIPITATION");
    //   display.setCursor(90, 32);
    //   display.printf("%.1f", precipitation);
    //   display.print(" mm");

    //   display.setCursor(5, 48);
    //   display.print("CONDITION");
      
    //   // condition text here

    //   display.setCursor(20, 56);
    //   display.print("MORE");

    //   display.setCursor(84, 56);
    //   display.print("BACK");}
    
    else if(currentScreen == FORECAST_1){
        display.setTextSize(1);
        display.setCursor(0,0);
        display.println("FORECAST");
        display.drawLine(5, 10, 123, 10, SSD1306_WHITE);

        int currentHour = timeinfo.tm_hour;
        int forecastIndex = 0;
        for(int i=0; i<8; i++){
            String timeStr = doc["hourly"]["time"][i];
            int hour = timeStr.substring(11, 13).toInt();
            if(hour == currentHour){
                forecastIndex = i;
                break;
            }
        }

        for(int i=forecastIndex; i<forecastIndex+4 && i<8; i++){
            String timeStr = doc["hourly"]["time"][i];
            int hour = timeStr.substring(11, 13).toInt();
            float temp = doc["hourly"]["temperature_2m"][i];
            int code = doc["hourly"]["weather_code"][i];
            float precipProb = doc["hourly"]["precipitation_probability"][i];
            display.setTextSize(1);
            display.setCursor(5, 16 + (i-forecastIndex)*12);
            display.printf("%02d:00", hour);
            drawWeatherIcon_8(code, 48, 16 + (i-forecastIndex)*12);
            display.setCursor(65, 16 + (i-forecastIndex)*12);
            display.printf("%.0f%cC", temp, 247);
            display.setCursor(100, 16 + (i-forecastIndex)*12);
            display.printf("%2.0f%%", precipProb);
        }
        
    }else if(currentScreen == FORECAST_2){
      
    }
          
  }
  lastButtonState_1 = buttonState1;
  lastButtonState_2 = buttonState2;   
  display.display();
}
  
