#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <TinyGPSPlus.h>
#include "driver/i2s.h"
#include <math.h>

// =====================================================
// WIFI
// =====================================================

const char* ssid = "Data chahiye??";
const char* password = "pyaar se bolo";

// =====================================================
// OLED
// =====================================================

#define OLED_SDA 21
#define OLED_SCL 22

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);

// =====================================================
// GPS NEO-6M
// =====================================================

TinyGPSPlus gps;

HardwareSerial GPSserial(1);

#define GPS_RX 16
#define GPS_TX 17

// =====================================================
// SIM800L
// =====================================================

HardwareSerial SIM800(2);

#define SIM_RX 26
#define SIM_TX 27

const char phoneNumber[] = "+919304310072";

// =====================================================
// SOS BUTTON
// =====================================================

#define SOS_BUTTON 4

// =====================================================
// 2-PIN BUZZER
// =====================================================

#define BUZZER_PIN 5

// =====================================================
// INMP441 MICROPHONE
// =====================================================

#define MIC_I2S I2S_NUM_0

#define MIC_SCK 32
#define MIC_WS  25
#define MIC_SD  33

// =====================================================
// MAX98357A SPEAKER
// =====================================================

#define SPK_I2S I2S_NUM_1

#define SPK_BCLK 14
#define SPK_LRC  13
#define SPK_DIN  12

// =====================================================
// VARIABLES
// =====================================================

unsigned long lastDisplay = 0;

bool sosSent = false;

// =====================================================
// OLED FUNCTION
// =====================================================

void showOLED(
  String line1,
  String line2 = "",
  String line3 = ""
) {

  display.clearDisplay();

  display.setTextColor(
    SSD1306_WHITE
  );

  display.setTextSize(1);

  display.setCursor(0, 0);
  display.println(line1);

  display.setCursor(0, 20);
  display.println(line2);

  display.setCursor(0, 40);
  display.println(line3);

  display.display();
}

// =====================================================
// WIFI
// =====================================================

void connectWiFi() {

  Serial.println();
  Serial.println("Connecting to WiFi...");

  showOLED(
    "WiFi",
    "Connecting...",
    "Please wait"
  );

  WiFi.mode(WIFI_STA);

  WiFi.begin(
    ssid,
    password
  );

  int attempts = 0;

  while (
    WiFi.status() != WL_CONNECTED &&
    attempts < 30
  ) {

    delay(500);

    Serial.print(".");

    attempts++;
  }

  Serial.println();

  if (
    WiFi.status() == WL_CONNECTED
  ) {

    Serial.println(
      "WiFi CONNECTED"
    );

    Serial.print("IP: ");
    Serial.println(
      WiFi.localIP()
    );

    showOLED(
      "WiFi CONNECTED",
      WiFi.localIP().toString(),
      "Internet ready"
    );

    delay(2000);

  } else {

    Serial.println(
      "WiFi connection failed"
    );

    showOLED(
      "WiFi FAILED",
      "Check network",
      "Continuing..."
    );

    delay(2000);
  }
}

// =====================================================
// MICROPHONE SETUP
// =====================================================

void setupMicrophone() {

  i2s_config_t config = {

    .mode = (i2s_mode_t)(
      I2S_MODE_MASTER |
      I2S_MODE_RX
    ),

    .sample_rate = 16000,

    .bits_per_sample =
      I2S_BITS_PER_SAMPLE_32BIT,

    .channel_format =
      I2S_CHANNEL_FMT_ONLY_LEFT,

    .communication_format =
      I2S_COMM_FORMAT_I2S_MSB,

    .intr_alloc_flags =
      ESP_INTR_FLAG_LEVEL1,

    .dma_buf_count = 8,

    .dma_buf_len = 64,

    .use_apll = false,

    .tx_desc_auto_clear = false,

    .fixed_mclk = 0
  };

  i2s_pin_config_t pins = {

    .bck_io_num = MIC_SCK,

    .ws_io_num = MIC_WS,

    .data_out_num =
      I2S_PIN_NO_CHANGE,

    .data_in_num = MIC_SD
  };

  i2s_driver_install(
    MIC_I2S,
    &config,
    0,
    NULL
  );

  i2s_set_pin(
    MIC_I2S,
    &pins
  );

  i2s_zero_dma_buffer(
    MIC_I2S
  );

  Serial.println(
    "INMP441 OK"
  );
}

// =====================================================
// SPEAKER SETUP
// =====================================================

void setupSpeaker() {

  i2s_config_t config = {

    .mode = (i2s_mode_t)(
      I2S_MODE_MASTER |
      I2S_MODE_TX
    ),

    .sample_rate = 16000,

    .bits_per_sample =
      I2S_BITS_PER_SAMPLE_16BIT,

    .channel_format =
      I2S_CHANNEL_FMT_ONLY_LEFT,

    .communication_format =
      I2S_COMM_FORMAT_I2S_MSB,

    .intr_alloc_flags =
      ESP_INTR_FLAG_LEVEL1,

    .dma_buf_count = 8,

    .dma_buf_len = 256,

    .use_apll = false,

    .tx_desc_auto_clear = true,

    .fixed_mclk = 0
  };

  i2s_pin_config_t pins = {

    .bck_io_num = SPK_BCLK,

    .ws_io_num = SPK_LRC,

    .data_out_num = SPK_DIN,

    .data_in_num =
      I2S_PIN_NO_CHANGE
  };

  i2s_driver_install(
    SPK_I2S,
    &config,
    0,
    NULL
  );

  i2s_set_pin(
    SPK_I2S,
    &pins
  );

  i2s_zero_dma_buffer(
    SPK_I2S
  );

  Serial.println(
    "MAX98357A OK"
  );
}

// =====================================================
// BUZZER
// =====================================================

void startBuzzer() {

  Serial.println(
    "BUZZER ON"
  );

  digitalWrite(
    BUZZER_PIN,
    HIGH
  );
}

void stopBuzzer() {

  Serial.println(
    "BUZZER OFF"
  );

  digitalWrite(
    BUZZER_PIN,
    LOW
  );
}

// =====================================================
// MICROPHONE → SPEAKER
// =====================================================

void audioPassThrough() {

  int32_t micBuffer[64];

  int16_t speakerBuffer[64];

  size_t bytesRead = 0;

  i2s_read(
    MIC_I2S,
    micBuffer,
    sizeof(micBuffer),
    &bytesRead,
    0
  );

  if (bytesRead == 0) {
    return;
  }

  int samples =
    bytesRead / sizeof(int32_t);

  if (samples > 64) {
    samples = 64;
  }

  for (int i = 0; i < samples; i++) {

    int32_t sample =
      micBuffer[i] >> 14;

    sample =
      sample / 4;

    if (sample > 32767)
      sample = 32767;

    if (sample < -32768)
      sample = -32768;

    speakerBuffer[i] =
      (int16_t)sample;
  }

  size_t bytesWritten;

  i2s_write(
    SPK_I2S,
    speakerBuffer,
    samples * sizeof(int16_t),
    &bytesWritten,
    0
  );
}

// =====================================================
// PLAY TONE
// =====================================================

void playTone(
  int frequency,
  int duration
) {

  const int sampleRate = 16000;

  int16_t buffer[256];

  size_t bytesWritten;

  float phase = 0.0;

  float increment =
    2.0 * PI *
    frequency /
    sampleRate;

  unsigned long start =
    millis();

  while (
    millis() - start <
    duration
  ) {

    for (
      int i = 0;
      i < 256;
      i++
    ) {

      // LOUD OUTPUT
      buffer[i] =
        (int16_t)(
          sin(phase) * 30000
        );

      phase += increment;

      if (
        phase >= 2.0 * PI
      ) {

        phase -= 2.0 * PI;
      }
    }

    i2s_write(
      SPK_I2S,
      buffer,
      sizeof(buffer),
      &bytesWritten,
      portMAX_DELAY
    );
  }
}

// =====================================================
// SOS ALARM
// =====================================================

void playSOSAlarm() {

  Serial.println();
  Serial.println(
    "===================="
  );
  Serial.println(
    "SOS ALARM"
  );
  Serial.println(
    "===================="
  );

  showOLED(
    "!!! SOS !!!",
    "ALARM ACTIVE",
    "Please help!"
  );

  int shortBeep = 250;
  int longBeep  = 700;
  int pauseTime = 150;

  // ===================================================
  // S = ...
  // ===================================================

  for (
    int i = 0;
    i < 3;
    i++
  ) {

    playTone(
      1000,
      shortBeep
    );

    delay(pauseTime);
  }

  delay(300);

  // ===================================================
  // O = ---
  // ===================================================

  for (
    int i = 0;
    i < 3;
    i++
  ) {

    playTone(
      1000,
      longBeep
    );

    delay(pauseTime);
  }

  delay(300);

  // ===================================================
  // S = ...
  // ===================================================

  for (
    int i = 0;
    i < 3;
    i++
  ) {

    playTone(
      1000,
      shortBeep
    );

    delay(pauseTime);
  }

  delay(500);

  Serial.println(
    "MAX98357A SOS finished"
  );
}

// =====================================================
// MAKE PHONE CALL
// =====================================================

void makeCall() {

  Serial.println();
  Serial.println(
    "===================="
  );
  Serial.println(
    "CALLING SOS NUMBER"
  );
  Serial.println(
    "===================="
  );

  showOLED(
    "SOS CALL",
    "Calling...",
    "9304310072"
  );

  SIM800.print(
    "ATD"
  );

  SIM800.print(
    phoneNumber
  );

  SIM800.println(
    ";"
  );

  delay(3000);

  Serial.println(
    "Call started"
  );

  unsigned long callStart =
    millis();

  while (
    millis() - callStart <
    15000
  ) {

    while (
      SIM800.available()
    ) {

      Serial.write(
        SIM800.read()
      );
    }

    delay(100);
  }

  // Hang up
  SIM800.println(
    "ATH"
  );

  delay(2000);

  Serial.println(
    "Call ended"
  );

  showOLED(
    "CALL FINISHED",
    "Sending SMS...",
    "Please wait"
  );

  delay(1000);
}

// =====================================================
// SEND SOS
// =====================================================

void sendSOS() {

  Serial.println();
  Serial.println(
    "===================="
  );
  Serial.println(
    "SOS ACTIVATED"
  );
  Serial.println(
    "===================="
  );

  // ===================================================
  // START BUZZER IMMEDIATELY
  // ===================================================

  startBuzzer();

  // ===================================================
  // PLAY MAX98357A SOS SOUND
  // ===================================================

  playSOSAlarm();

  // ===================================================
  // GET GPS
  // ===================================================

  showOLED(
    "!!! SOS !!!",
    "Getting GPS...",
    "Please wait"
  );

  unsigned long startTime =
    millis();

  while (
    millis() - startTime <
    10000
  ) {

    while (
      GPSserial.available()
    ) {

      gps.encode(
        GPSserial.read()
      );
    }

    if (
      gps.location.isValid()
    ) {

      break;
    }

    delay(10);
  }

  // ===================================================
  // CALL
  // ===================================================

  makeCall();

  // ===================================================
  // SMS
  // ===================================================

  Serial.println(
    "Sending SMS..."
  );

  SIM800.println(
    "AT+CMGF=1"
  );

  delay(1000);

  SIM800.print(
    "AT+CMGS=\""
  );

  SIM800.print(
    phoneNumber
  );

  SIM800.println(
    "\""
  );

  delay(1000);

  SIM800.println(
    "SOS ALERT!"
  );

  SIM800.println(
    "Emergency assistance is needed."
  );

  // ===================================================
  // GPS LOCATION
  // ===================================================

  if (
    gps.location.isValid()
  ) {

    double lat =
      gps.location.lat();

    double lon =
      gps.location.lng();

    SIM800.print(
      "Latitude: "
    );

    SIM800.println(
      lat,
      6
    );

    SIM800.print(
      "Longitude: "
    );

    SIM800.println(
      lon,
      6
    );

    SIM800.print(
      "Google Maps: "
    );

    SIM800.print(
      "https://maps.google.com/?q="
    );

    SIM800.print(
      lat,
      6
    );

    SIM800.print(",");

    SIM800.println(
      lon,
      6
    );

  } else {

    SIM800.println(
      "GPS location unavailable."
    );
  }

  // ===================================================
  // SEND SMS
  // ===================================================

  SIM800.write(
    26
  );

  delay(5000);

  // ===================================================
  // STOP BUZZER
  // ===================================================

  stopBuzzer();

  // ===================================================
  // FINAL OLED
  // ===================================================

  showOLED(
    "SOS SENT!",
    "Call + SMS sent",
    "Location included"
  );

  sosSent = true;

  Serial.println(
    "SOS PROCESS COMPLETE"
  );
}

// =====================================================
// SETUP
// =====================================================

void setup() {

  Serial.begin(
    115200
  );

  delay(1000);

  Serial.println();
  Serial.println(
    "=============================="
  );
  Serial.println(
    "ESP32 SAFETY DEVICE"
  );
  Serial.println(
    "=============================="
  );

  // ===================================================
  // SOS BUTTON
  // ===================================================

  pinMode(
    SOS_BUTTON,
    INPUT_PULLUP
  );

  // ===================================================
  // BUZZER
  // ===================================================

  pinMode(
    BUZZER_PIN,
    OUTPUT
  );

  digitalWrite(
    BUZZER_PIN,
    LOW
  );

  // ===================================================
  // OLED
  // ===================================================

  Wire.begin(
    OLED_SDA,
    OLED_SCL
  );

  if (
    !display.begin(
      SSD1306_SWITCHCAPVCC,
      OLED_ADDRESS
    )
  ) {

    Serial.println(
      "OLED NOT FOUND!"
    );

    while (true) {
      delay(100);
    }
  }

  showOLED(
    "SAFETY DEVICE",
    "Starting...",
    "Please wait"
  );

  delay(1500);

  // ===================================================
  // WIFI
  // ===================================================

  connectWiFi();

  // ===================================================
  // GPS
  // ===================================================

  GPSserial.begin(
    9600,
    SERIAL_8N1,
    GPS_RX,
    GPS_TX
  );

  Serial.println(
    "GPS UART OK"
  );

  // ===================================================
  // SIM800L
  // ===================================================

  SIM800.begin(
    9600,
    SERIAL_8N1,
    SIM_RX,
    SIM_TX
  );

  Serial.println(
    "SIM800L UART OK"
  );

  delay(1500);

  SIM800.println(
    "AT"
  );

  delay(1000);

  while (
    SIM800.available()
  ) {

    Serial.write(
      SIM800.read()
    );
  }

  // ===================================================
  // AUDIO
  // ===================================================

  setupMicrophone();

  setupSpeaker();

  // ===================================================
  // READY
  // ===================================================

  Serial.println();
  Serial.println(
    "ALL SYSTEMS READY"
  );

  showOLED(
    "SYSTEM READY",
    "WiFi + GPS",
    "SOS READY"
  );
}

// =====================================================
// LOOP
// =====================================================

void loop() {

  // ===================================================
  // GPS
  // ===================================================

  while (
    GPSserial.available()
  ) {

    gps.encode(
      GPSserial.read()
    );
  }

  // ===================================================
  // MICROPHONE → SPEAKER
  // ===================================================

  audioPassThrough();

  // ===================================================
  // WIFI RECONNECT
  // ===================================================

  if (
    WiFi.status() != WL_CONNECTED
  ) {

    static unsigned long
      lastReconnect = 0;

    if (
      millis() -
      lastReconnect >
      10000
    ) {

      lastReconnect =
        millis();

      Serial.println(
        "WiFi reconnecting..."
      );

      WiFi.reconnect();
    }
  }

  // ===================================================
  // OLED
  // ===================================================

  if (
    millis() -
    lastDisplay >=
    1000
  ) {

    lastDisplay =
      millis();

    display.clearDisplay();

    display.setTextColor(
      SSD1306_WHITE
    );

    display.setTextSize(1);

    display.setCursor(
      0,
      0
    );

    display.println(
      "ESP32 SAFETY DEVICE"
    );

    if (
      gps.location.isValid()
    ) {

      display.setCursor(
        0,
        14
      );

      display.print(
        "LAT:"
      );

      display.println(
        gps.location.lat(),
        5
      );

      display.setCursor(
        0,
        28
      );

      display.print(
        "LON:"
      );

      display.println(
        gps.location.lng(),
        5
      );

      display.setCursor(
        0,
        43
      );

      display.print(
        "SAT:"
      );

      display.print(
        gps.satellites.value()
      );

    } else {

      display.setCursor(
        0,
        20
      );

      display.println(
        "GPS SEARCHING..."
      );
    }

    display.setCursor(
      0,
      55
    );

    if (
      WiFi.status() ==
      WL_CONNECTED
    ) {

      display.print(
        "WiFi: OK"
      );

    } else {

      display.print(
        "WiFi: OFF"
      );
    }

    display.display();
  }

  // ===================================================
  // SOS BUTTON
  // ===================================================

  if (
    digitalRead(
      SOS_BUTTON
    ) == LOW
  ) {

    delay(50);

    if (
      digitalRead(
        SOS_BUTTON
      ) == LOW
      &&
      !sosSent
    ) {

      sendSOS();

      // Wait for button release
      while (
        digitalRead(
          SOS_BUTTON
        ) == LOW
      ) {

        delay(10);
      }
    }
  }

  // ===================================================
  // SIM800L RESPONSE
  // ===================================================

  while (
    SIM800.available()
  ) {

    Serial.write(
      SIM800.read()
    );
  }
}