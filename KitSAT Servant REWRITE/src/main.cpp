#include <Arduino.h>
#include <Wire.h>
#include <OneButton.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <LoRa.h>
#include <SPI.h>
#include "UI.h"
#include "dataStruct.h"

// OLED
#define OLED_WIDTH 128
#define OLED_HEIGHT 64
#define OLED_ADDR 0x3C
#define I2C_SDA 21
#define I2C_SCL 22

// LORA
#define LORA_SS         5
#define LORA_RST        4
#define LORA_DIO0       2
#define LORA_FREQ       433E6

// Inisialisasi
OneButton btn1(32, true, true);
Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);

godMessages recievedMessages;
// End

// Global Variable
  // Menu
  const uint8_t* mainMenuItems[] = {
    ui_sensor,
    ui_status,
    ui_setting
  };

  int totalMenuItems = 3;
  int selectedMenuItems = 0;

  enum Page {
    SENSOR_MENU,
    STATUS_MENU,
    SETTINGS_MENU,
    MAIN_MENU
  };
  Page currentPage = MAIN_MENU;
  // End
  // Devices State
  bool OLED_STATUS = false;
  bool LORA_STATUS = false; 
  // End
  // LoRa
  bool signalReceived = false;
  int lastPacketTime = 0;
  // End
  // Misc
  int lastUpdate = 0;
// End

// class callbacks
void statusMenu();
void sensorMenu();

// Tambahkan parameter: (Nama Array, Jumlah Item, Indeks yang dipilih)
void drawMenu(const uint8_t* items[], int total, int selected) {
  display.clearDisplay();
  display.drawBitmap(0, 0, items[selected], 128, 64, WHITE);
  display.display();
}

void setup() {
  Serial.begin(115200);
  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(1000000);

  // OLED SETUP
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("[E] Oled Error!");
    OLED_STATUS = false;
    for(;;); 
  } else {
    OLED_STATUS = true;
  }

  // LoRa Setup
  SPI.begin();
  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);
  if (!LoRa.begin(LORA_FREQ)) {
    LORA_STATUS = false;
  } else {
    LORA_STATUS = true;
  }

  LoRa.setSpreadingFactor(12);
  LoRa.setSignalBandwidth(125E3);
  LoRa.setCodingRate4(5);
  LoRa.setSyncWord(0x12);


  // Main Menu button
  btn1.attachClick([]() {
    if (currentPage == MAIN_MENU) {
      selectedMenuItems++;
      if (selectedMenuItems >= totalMenuItems) selectedMenuItems = 0;
      drawMenu(mainMenuItems, 3, selectedMenuItems);
    }
  });

  btn1.attachLongPressStart([]() {
    if (currentPage == MAIN_MENU) {
      switch (selectedMenuItems) {
      case 0:
        currentPage = SENSOR_MENU;
        break;
      
      case 1:
        currentPage = STATUS_MENU;
        break;
      
      case 2:
        currentPage = SETTINGS_MENU;
        display.clearDisplay();
        display.setTextColor(SSD1306_WHITE);
        display.setCursor(0,0);
        display.print("Ini setting");
        display.display();
        break;
      }
    }
  });

  btn1.attachDoubleClick([]() {
    if (currentPage != MAIN_MENU) {
      currentPage = MAIN_MENU;
      selectedMenuItems = 0;
      drawMenu(mainMenuItems, 3, selectedMenuItems);
    }
  });

  display.setTextColor(WHITE);
  display.clearDisplay();
  drawMenu(mainMenuItems, 3, selectedMenuItems);
}

void loop() {
  btn1.tick();

  // Nerima packet
  int packetSize = LoRa.parsePacket();
  // deteksi packet
  if (packetSize) {
    if (packetSize == sizeof(godMessages)) {
      LoRa.readBytes((uint8_t*)&recievedMessages, sizeof(recievedMessages));
      lastPacketTime = millis();
      signalReceived = true;
    }
  }
  if (millis() - lastPacketTime > 5000) {
    signalReceived = false;
  }

  // Realtime Sensor
  if (millis() - lastUpdate > 1000) {
    lastUpdate = millis();
    // Display Sensor Menu
    if (currentPage == SENSOR_MENU) {
      if (signalReceived == false) {
        display.clearDisplay();
        display.setTextColor(1);
        display.setTextWrap(false);
        display.setCursor(38, 29);
        display.print("No Signal");
        display.drawRect(0, 0, 127, 64, 1);
        display.display();
      } else {
        sensorMenu();
      }
    } else if (currentPage == STATUS_MENU) {
      statusMenu();
    }
  }

  delay(10);
}

// buat nampilin status
void statusMenu() {
  String LORASTATUS = "";
  String CARDSTATUS = "";
  String CARDSIZE = "";
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setCursor(0,0);
  
  if (LORA_STATUS == false) {
    LORASTATUS = "[E] LoRa Error!";
  } else {
    LORASTATUS = "[i] LoRa Active!";
  }
  if (recievedMessages.cardStatus == false) {
    CARDSTATUS = "[E] Card Error!";
  } else {
    CARDSTATUS = "[i] Card Active!";
  }
  if (recievedMessages.cardSize) {
    CARDSIZE = String(recievedMessages.cardSize / 1024) + "G";
  }
  display.setTextColor(1);
  display.setTextWrap(false);
  display.setCursor(0, 0);
  display.print(LORASTATUS);

  display.setCursor(0, 8);
  display.print(CARDSTATUS);

  display.setCursor(0, 16);
  display.print(CARDSIZE);
  display.display();
}

void sensorMenu() {
  display.clearDisplay();
  display.drawRect(0, 29, 77, 35, 1);

  display.drawRect(0, 0, 77, 29, 1);

  display.drawRect(77, 0, 51, 64, 1);

  display.setTextColor(1);
  display.setTextWrap(false);
  display.setCursor(1, 2);
  display.print("[Lat]:");

  display.setCursor(1, 11);
  display.print("[Lng]:");

  display.setCursor(1, 20);
  display.print("[Alt]:");

  display.setCursor(36, 2);
  display.print(recievedMessages.latitude); // Lat

  display.setCursor(36, 11);
  display.print(recievedMessages.longitude); // Longitude

  display.setCursor(36, 20);
  display.print(recievedMessages.gpsAltitude); // Alt

  display.setCursor(1, 31);
  display.print("[C]:");
  display.setCursor(24, 31);
  display.print(String(recievedMessages.temperature / 1, 1));

  display.setCursor(1, 39);
  display.print("[P]:");
  display.setCursor(24, 39);
  display.print(String(recievedMessages.pressure / 100.0, 0) + "hPa");

  display.setCursor(1, 47);
  display.print("[h]:");
  display.setCursor(24, 47);
  display.print(String(recievedMessages.humidity, 0) + "%");
  
  display.setCursor(1, 55);
  display.print("[PAlt]:");
  display.setCursor(42, 55);
  display.print(String(recievedMessages.bme280Altitude / 1, 1) + "M");

  display.setCursor(89, 7);
  display.print(String(LoRa.packetRssi()) + "dBm");

  display.setCursor(79, 16);
  display.print("[S]:");

  display.drawLine(126, 22, 126, 32, 1);

  display.setCursor(80, 25);
  display.print(String(recievedMessages.windSpeed) + "M/s");

  display.setCursor(79, 36);
  display.print(recievedMessages.uptime);

  display.drawBitmap(78, 2, icon_rssi, 11, 13, 1);

  display.drawBitmap(79, 47, icon_battery, 47, 15, 1);

  display.setTextColor(0, 51);
  display.setCursor(88, 51);
  display.print(String(recievedMessages.batteryVoltage) + "v");

  display.display();
}