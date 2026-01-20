#include "Zigbee.h"
#include <OneWireNg_CurrentPlatform.h>

/* Configuration Matérielle */
#define PIN_DS18B20_DATA  4
#define PIN_DS18B20_POWER 5
#define BUTTON_PIN        9

/* Configuration Zigbee & Sommeil */
#define TEMP_SENSOR_ENDPOINT 01
#define SLEEP_DURATION_SEC   60
#define USE_LOGGING          false

/* Commandes DS18B20 */
#define CMD_SKIP_ROM         0xCC
#define CMD_MATCH_ROM        0x55
#define CMD_CONVERT_T        0x44
#define CMD_READ_SCRATCHPAD  0xBE

static OneWireNg_CurrentPlatform ow(PIN_DS18B20_DATA, false);
ZigbeeTempSensor zbSensor = ZigbeeTempSensor(TEMP_SENSOR_ENDPOINT);

void setup() {
  if (USE_LOGGING) {
    Serial.begin(115200);
    Serial.println("Reveil...");
  }

  // 1. Alimentation
  if (USE_LOGGING) {
    Serial.println("Alimentation...");
  }
  pinMode(PIN_DS18B20_POWER, OUTPUT);
  digitalWrite(PIN_DS18B20_POWER, HIGH); 
  delay(10); 

  // 2. Lancement Mesure (ASYNCHRONE)
  if (USE_LOGGING) {
    Serial.println("Mesure...");
  }
  ow.reset();
  ow.writeByte(CMD_SKIP_ROM);  // Envoi manuel de "Skip ROM"
  ow.writeByte(CMD_CONVERT_T); // Envoi "Convert T"
  
  // 3. Init Zigbee (pendant la mesure)
  if (USE_LOGGING) {
    Serial.println("Init Zigbee...");
  }
  zbSensor.setManufacturerAndModel("ESP32-C6", "BatterySensor");
  zbSensor.setPowerSource(ZB_POWER_SOURCE_BATTERY, 100, 30);
  Zigbee.addEndpoint(&zbSensor);

  esp_zb_cfg_t zigbeeConfig = ZIGBEE_DEFAULT_ED_CONFIG();
  zigbeeConfig.nwk_cfg.zed_cfg.ed_timeout = ESP_ZB_ED_AGING_TIMEOUT_64MIN;
  zigbeeConfig.nwk_cfg.zed_cfg.keep_alive = 3000;

  if (!Zigbee.begin(&zigbeeConfig, false)) {
    if (USE_LOGGING) {
      Serial.println("Zigbee fail...");
    }
    goToDeepSleep();
  }

  // 4. Attente connexion
  unsigned long startConnect = millis();
  while (!Zigbee.connected()) {
    if (millis() - startConnect > 5000) { 
      if (USE_LOGGING) {
        Serial.println("Zigbee not connected...");
      }
      goToDeepSleep(); 
    }
    delay(20);
  }

// 5. Lecture Température
OneWireNg::Id id;
if (ow.search(id) == OneWireNg::EC_MORE) {
    // Séquence "Select ROM" + Conversion
    ow.reset();
    ow.writeByte(CMD_MATCH_ROM);
    for (int i = 0; i < 8; i++) {
        ow.writeByte(id[i]);
    }
    ow.writeByte(CMD_CONVERT_T);
    delay(750);  // Attendre la conversion (crucial!)
    
    // Maintenant lire le scratchpad
    ow.reset();
    ow.writeByte(CMD_MATCH_ROM);
    for (int i = 0; i < 8; i++) {
        ow.writeByte(id[i]);
    }
    ow.writeByte(CMD_READ_SCRATCHPAD);
    
    uint8_t data[9];
    for (int i = 0; i < 9; i++) {
        data[i] = ow.readByte();
    }
    
    // Décodage
    if (USE_LOGGING) {
      Serial.println("Decodage OW...");
    }
    int16_t tempRaw = (data[1] << 8) | data[0];
    float tempC = (float)tempRaw / 16.0;
    
    if (tempC > -50 && tempC < 80 && tempC != 85.0) {
      if (zbSensor.setTemperature(tempC)) {
          delay(100);
          zbSensor.report();
          if (USE_LOGGING) Serial.printf("T: %.2f envoyée\n", tempC);
          delay(500);  // Attendre transmission complète
      } else {
          if (USE_LOGGING) Serial.println("setTemperature échoué");
      } 
    }
  }

  delay(100); 
  goToDeepSleep();
}

void loop() {
  // Vide
}

void goToDeepSleep() {
  digitalWrite(PIN_DS18B20_POWER, LOW);
  pinMode(PIN_DS18B20_POWER, INPUT);
  pinMode(PIN_DS18B20_DATA, INPUT); 

  esp_sleep_enable_timer_wakeup(SLEEP_DURATION_SEC * 1000000ULL);
  
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  if (digitalRead(BUTTON_PIN) == LOW) {
    delay(3000);
    if (digitalRead(BUTTON_PIN) == LOW) Zigbee.factoryReset();
  }

  Serial.flush(); 
  esp_deep_sleep_start();
}
