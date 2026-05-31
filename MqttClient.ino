// BUILD AS "Minimal SPIFFS (1.9 MB OTA/190 KB FS)
#include "login_data.h"
#include "utilities.h"

#define TINY_GSM_MUX_BUFFER 1024
#define TINY_GSM_RX_BUFFER 1024
#define TINY_GSM_TX_BUFFER 1024
#define MQTT_MAX_PACKET_SIZE 1024

#define SerialMon Serial
#define SerialAT Serial1

#define TINY_GSM_USE_GPRS true
#define TINY_GSM_USE_WIFI false

#define DATA_TIME 500

// MQTT
#include <TinyGsmClient.h>
#include <PubSubClient.h>
#include <GSON.h>
// System
#include <buildTime.h>
#include <esp_system.h>
// PSU CRC
#include "CRC16.h"
#include "CRC.h"
// CAN bus
#include <CAN.h>
// I2C Accel
#include <Wire.h>                 // Must include Wire library for I2C
#include <Adafruit_MMA8451.h>
#include <Adafruit_Sensor.h>
// OTA updates & log
#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
#include "web_log.h"

CRC16 crc;

WebLog Log;

Adafruit_MMA8451 mma = Adafruit_MMA8451();

TinyGsm        modem(SerialAT);
TinyGsmClient client(modem);
PubSubClient  mqtt(client);

const char *topicInPSU       = "ees-link/control/#";
const char *topicOut         = "ees-link/telemetry/" STR(CAR_ID);
// const char *topicSystem      = "SUS_OUT/" STR(CAR_ID);


struct PSU_REGs{
  uint16_t actOutVoltage;
  uint16_t actCurrent;
  uint16_t actPower;
  uint16_t actInVoltage;
  uint16_t actOutEnergy;
  bool areDataValid;
};
PSU_REGs psu;

float VBat = 0;

bool isDCConnected = 0;

uint32_t lastReconnectAttempt = 0;

uint32_t zeroEnergy;
uint32_t correctionEnergy;

uint8_t resetReason = 0;

bool isAccelReady = false;
bool isCANReady = false;
bool areGPSDataValid = false;

int16_t rssi;

uint32_t error_code;

void mqttCallback(char *topic, byte *payload, unsigned int len){
  SerialMon.print("Message arrived [");
  SerialMon.print(topic);
  SerialMon.print("]: ");
  SerialMon.write(payload, len);
  SerialMon.println();
  
  String pl;
  for (int i = 0; i < len; i++){
    pl += (char)(payload[i]);
  }

  signaliseException(OK_INFO);
  
  parsePSUInputData(pl);
}

void setup(){
  Serial.begin(115200);
  Serial2.begin(115200, SERIAL_8N1, 18, 19);
  Serial2.setTimeout(10);

  Serial.printf("BUILD %02d%02d%d%d-%02d%02d\n", BUILD_DAY, BUILD_MONTH, BUILD_YEAR_CH2, BUILD_YEAR_CH3, BUILD_HOUR, BUILD_MIN);
  Log.printf("BUILD %02d%02d%d%d-%02d%02d\n", BUILD_DAY, BUILD_MONTH, BUILD_YEAR_CH2, BUILD_YEAR_CH3, BUILD_HOUR, BUILD_MIN);

  pinMode(LED_ERR, OUTPUT);
  pinMode(LED_ACT, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  digitalWrite(LED_ERR, LOW);
  digitalWrite(LED_ACT, LOW);
  digitalWrite(BUZZER, LOW);
  tone(BUZZER, 300, 300);

  init_OTA();

  mqtt_init();
  mqtt.setCallback(mqttCallback);

  gps_init();
  // can_init();
  // accel_init();
  
  mqtt_update();
  send_crash_log();

  digitalWrite(LED_ACT, HIGH);
}

void loop(){
  static uint32_t tmr;
  static uint32_t gps_tmr;

  mqtt_update();
  
  if (millis() - tmr > DATA_TIME){
    gps_update();

    char message[1024];

    psu = readPSURegisters();
    Serial.print(psu.actOutVoltage);
    Serial.print(" V ");
    Serial.print(psu.actCurrent);
    Serial.print(" A ");
    Serial.print(psu.actPower);
    Serial.print(" W ");
    Serial.print(psu.actInVoltage);
    Serial.print(" V ");
    Serial.print(psu.actOutEnergy);
    Serial.println(" Wh");

    Log.print(psu.actOutVoltage);
    Log.print(" V ");
    Log.print(psu.actCurrent);
    Log.print(" A ");
    Log.print(psu.actPower);
    Log.print(" W ");
    Log.print(psu.actInVoltage);
    Log.print(" V ");
    Log.print(psu.actOutEnergy);
    Log.println(" Wh");


    if(getAccelData()){
      can_send_accel_data();
    }

    isDCConnected = getDCState();
    VBat = getAuxBatVoltage();
    
    buildFullTelemetryPackage().toCharArray(message, 1024);
    mqtt.publish(topicOut, message);

    Serial.print("Signal quality (RSSI): ");
    Serial.print(rssi);
    Serial.println(" dBm");

    Log.print("Signal quality (RSSI): ");
    Log.print(rssi);
    Log.println(" dBm");

    tmr = millis();
  }
}




