#include <Arduino.h>
#include <Wire.h>
#include <BH1750.h>
#include <Adafruit_SHTC3.h>
#include <RTClib.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <EEPROM.h>
#include <PubSubClient.h>
#include <time.h>
#include <esp_bt.h>
#include <soc/soc.h>
#include <soc/rtc_cntl_reg.h>

// ===================== 引脚定义 =====================
// I2C 传感器 (BH1750, SHTC3, RTC)
#define I2C_SDA      18
#define I2C_SCL      19
#define I2C_POWER    15      // 控制 I2C 传感器电源 (高电平有效)

// CO2 模块 UART1
#define CO2_RX       22      // ESP32 RX1 接 CO2 TX
#define CO2_TX       23      // ESP32 TX1 接 CO2 RX (可选)

// 串口切换引脚 (低电平 = 使用 CO2 模块)
#define UART_SWITCH  21

// 土壤传感器 UART2 (Modbus RTU)
#define SOIL_RX      16
#define SOIL_TX      17

// ===================== EEPROM 配置 =====================
#define EEPROM_SIZE  512
#define CONFIG_MAGIC 0xA5A55A5A

struct DeviceConfig {
  uint32_t magic;
  char deviceId[41];
  char mqttHost[64];
  uint16_t mqttPort;
  char mqttUser[32];
  char mqttPass[32];
};

DeviceConfig deviceConfig;

const char *CONFIG_AP_SSID = "ESP32_Greenhouse_Collector_Config";
const wifi_power_t WIFI_TX_POWER_LIMIT = WIFI_POWER_2dBm;
const bool ENABLE_BROWNOUT_WORKAROUND = true;
const char *BOARD_ROLE = "collector";
const char *HARDWARE_VERSION = "collector-v1";

// ===================== 传感器对象 =====================
BH1750 lightMeter;
Adafruit_SHTC3 shtc3;
// RTC_DS3231 rtc;          // 需要时取消注释

// ===================== WiFi 配网参数 =====================
WiFiManagerParameter custom_device_id("device_id", "设备ID", "", 40);
WiFiManagerParameter section_platform_intro("<hr><h3>农业大棚 A 板（采集上传）配置</h3><p>这里填写平台账号，不是路由器 WiFi 账号密码。</p>");
WiFiManagerParameter custom_mqtt_user("mqtt_user", "平台注册用户名", "", 31);
WiFiManagerParameter custom_mqtt_pass("mqtt_pass", "平台注册密码", "", 31);
WiFiManagerParameter section_device_intro("<p><b>设备标识</b>（A/B 两块板必须共用同一个设备 ID）</p>");

// ===================== MQTT 相关 =====================
WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);
unsigned long lastMqttPublish = 0;
const unsigned long mqttPublishInterval = 5000;
const size_t mqttPacketSize = 1024;

float lastAirTemp = NAN;
float lastAirHum = NAN;
float lastLux = NAN;
int lastCO2 = -1;
float soilTemperature = NAN;
float soilHumidity = NAN;
float soilPH = NAN;
float soilNitrogen = NAN;
float soilPhosphorus = NAN;
float soilPotassium = NAN;

// NTP 时区: UTC+8
const long gmtOffsetSec = 8 * 3600;
const int daylightOffsetSec = 0;

String getIsoTimeString() {
  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 100)) {
    char buffer[25];
    strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%S", &timeinfo);
    return String(buffer);
  }
  return String(millis());
}

// ===================== CO2 模块相关 =====================
uint8_t co2Buffer[6];
uint8_t co2Index = 0;

// 读取 CO2 并解析 (协议: 帧头 0x2C, 6 字节, 校验和)
bool readCO2(uint16_t &co2Value) {
  while (Serial1.available()) {
    uint8_t b = Serial1.read();
    if (co2Index == 0 && b != 0x2C) continue;
    co2Buffer[co2Index++] = b;
    if (co2Index == 6) {
      co2Index = 0;
      uint8_t sum = 0;
      for (int i = 0; i < 5; i++) sum += co2Buffer[i];
      if (sum != co2Buffer[5]) return false;
      co2Value = (co2Buffer[1] << 8) | co2Buffer[2];
      return true;
    }
  }
  return false;
}

// ===================== 配置与配网 =====================
void loadConfig() {
  EEPROM.begin(EEPROM_SIZE);
  EEPROM.get(0, deviceConfig);
  EEPROM.end();

  if (deviceConfig.magic != CONFIG_MAGIC) {
    memset(&deviceConfig, 0, sizeof(deviceConfig));
    deviceConfig.magic = CONFIG_MAGIC;
    strncpy(deviceConfig.mqttHost, "123.207.2.176", sizeof(deviceConfig.mqttHost) - 1);
    deviceConfig.mqttPort = 1883;
  }
}

void saveConfig() {
  EEPROM.begin(EEPROM_SIZE);
  EEPROM.put(0, deviceConfig);
  EEPROM.commit();
  EEPROM.end();
}

void applyConfigFromPortal() {
  strncpy(deviceConfig.deviceId, custom_device_id.getValue(), sizeof(deviceConfig.deviceId) - 1);
  strncpy(deviceConfig.mqttUser, custom_mqtt_user.getValue(), sizeof(deviceConfig.mqttUser) - 1);
  strncpy(deviceConfig.mqttPass, custom_mqtt_pass.getValue(), sizeof(deviceConfig.mqttPass) - 1);

  if (strlen(deviceConfig.mqttHost) == 0) {
    strncpy(deviceConfig.mqttHost, "123.207.2.176", sizeof(deviceConfig.mqttHost) - 1);
  }
  if (deviceConfig.mqttPort == 0) {
    deviceConfig.mqttPort = 1883;
  }
}

String getDefaultDeviceID() {
  uint64_t chipid = ESP.getEfuseMac();
  char defaultID[20];
  sprintf(defaultID, "A_%04X", (uint16_t)(chipid >> 32));
  return String(defaultID);
}

void applyWiFiPowerLimit() {
  // 降低发射功率可显著减小 WiFi 建连时的瞬时电流峰值。
  WiFi.setTxPower(WIFI_TX_POWER_LIMIT);
  Serial.println("WiFi 发射功率已限制为 2 dBm");
}

void prepareLowPowerForProvisioning() {
  setCpuFrequencyMhz(80);
  btStop();
  Serial.println("已关闭蓝牙并降频到 80MHz，降低配网瞬时功耗");
}

void applyBrownoutWorkaroundIfNeeded(bool needPortal) {
  if (!needPortal || !ENABLE_BROWNOUT_WORKAROUND) {
    return;
  }

  // 仅在首次配网时作为兜底，避免 AP 启动电流峰值导致反复 brownout 重启。
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
  Serial.println("已启用 Brownout 兜底模式（仅用于配网稳定性）");
}

void configureWiFiAndDeviceID() {
  Serial.println("\n启动配网程序...");

  loadConfig();

  bool needPortal = strlen(deviceConfig.deviceId) == 0;

  custom_device_id.setValue(deviceConfig.deviceId, 40);
  custom_mqtt_user.setValue(deviceConfig.mqttUser, 31);
  custom_mqtt_pass.setValue(deviceConfig.mqttPass, 31);

  WiFiManager wifiManager;
  WiFi.persistent(false);
  prepareLowPowerForProvisioning();
  applyBrownoutWorkaroundIfNeeded(needPortal);
  WiFi.mode(needPortal ? WIFI_AP : WIFI_STA);
  applyWiFiPowerLimit();
  WiFi.setSleep(true);
  delay(100);

  wifiManager.setCountry("CN");
  wifiManager.setMinimumSignalQuality(0);
  wifiManager.setConnectTimeout(20);
  wifiManager.setConfigPortalTimeout(180);
  wifiManager.setWebServerCallback([&wifiManager]() {
    if (!wifiManager.server) return;

    auto redirectToPortal = [&wifiManager]() {
      wifiManager.server->sendHeader("Location", "http://192.168.4.1/", true);
      wifiManager.server->send(302, "text/plain", "");
    };

    wifiManager.server->on("/generate_204", HTTP_GET, redirectToPortal);
    wifiManager.server->on("/gen_204", HTTP_GET, redirectToPortal);
    wifiManager.server->on("/hotspot-detect.html", HTTP_GET, redirectToPortal);
    wifiManager.server->on("/ncsi.txt", HTTP_GET, redirectToPortal);
    wifiManager.server->on("/connecttest.txt", HTTP_GET, redirectToPortal);
    wifiManager.server->on("/redirect", HTTP_GET, redirectToPortal);
    wifiManager.server->on("/canonical.html", HTTP_GET, redirectToPortal);
    wifiManager.server->on("/success.txt", HTTP_GET, redirectToPortal);
    wifiManager.server->on("/favicon.ico", HTTP_GET, [&wifiManager]() {
      wifiManager.server->send(204, "text/plain", "");
    });
  });
  wifiManager.addParameter(&section_platform_intro);
  wifiManager.addParameter(&custom_mqtt_user);
  wifiManager.addParameter(&custom_mqtt_pass);
  wifiManager.addParameter(&section_device_intro);
  wifiManager.addParameter(&custom_device_id);

  bool wifiConnected = false;

  if (!needPortal) {
    Serial.println("尝试连接已保存的 WiFi...");
    WiFi.mode(WIFI_STA);
    applyWiFiPowerLimit();
    wifiConnected = wifiManager.autoConnect(CONFIG_AP_SSID);
    if (wifiConnected && WiFi.status() == WL_CONNECTED) {
      Serial.println("已使用保存的 WiFi 参数连接成功");
    } else {
      wifiConnected = false;
      Serial.printf("自动连接失败，状态码: %d\n", (int)WiFi.status());
    }
  }

  // 连接失败或首次开机时，保持在配网门户直到成功，避免失败后反复重启。
  while (!wifiConnected) {
    Serial.print("进入配网模式，热点名称: ");
    Serial.println(CONFIG_AP_SSID);

    WiFi.disconnect(false, true);
    delay(300);
    WiFi.mode(WIFI_AP);
    applyWiFiPowerLimit();
    wifiManager.setConfigPortalTimeout(0);

    bool portalResult = wifiManager.startConfigPortal(CONFIG_AP_SSID);
    if (portalResult && WiFi.status() == WL_CONNECTED) {
      wifiConnected = true;
      break;
    }

    Serial.printf("配网未完成或连接失败，当前状态码: %d\n", (int)WiFi.status());
    Serial.println("将继续保持配网模式，不自动重启");
    delay(1000);
  }

  applyConfigFromPortal();
  if (strlen(deviceConfig.deviceId) == 0) {
    String defaultID = getDefaultDeviceID();
    strncpy(deviceConfig.deviceId, defaultID.c_str(), sizeof(deviceConfig.deviceId) - 1);
    Serial.print("未输入设备 ID，使用默认: ");
    Serial.println(deviceConfig.deviceId);
  }

  saveConfig();

  Serial.println("WiFi 连接成功");
  Serial.print("IP 地址: ");
  Serial.println(WiFi.localIP());
  Serial.print("设备 ID: ");
  Serial.println(deviceConfig.deviceId);
}

void clearConfigAndReboot() {
  WiFiManager wifiManager;
  wifiManager.resetSettings();
  memset(&deviceConfig, 0, sizeof(deviceConfig));
  deviceConfig.magic = CONFIG_MAGIC;
  strncpy(deviceConfig.mqttHost, "123.207.2.176", sizeof(deviceConfig.mqttHost) - 1);
  deviceConfig.mqttPort = 1883;
  saveConfig();
  Serial.println("配置已清除，即将重启进入配网模式...");
  delay(500);
  ESP.restart();
}

String buildTopic(const char *suffix) {
  String topic = "iot/device/";
  topic += deviceConfig.deviceId;
  topic += "/";
  topic += suffix;
  return topic;
}

void publishStatus(int status) {
  String topic = buildTopic("status");
  String payload = String("{\"status\":") + status + "}";
  bool ok = mqttClient.publish(topic.c_str(), payload.c_str(), true);
  Serial.printf("[MQTT] status publish %s, topic=%s, bytes=%u\n",
                ok ? "ok" : "failed", topic.c_str(), (unsigned int)payload.length());
}

void publishRegister() {
  String topic = buildTopic("register");
  String payload = String("{\"deviceId\":\"") + deviceConfig.deviceId +
                   "\",\"timestamp\":\"" + getIsoTimeString() +
                   "\",\"firmwareVersion\":\"1.0.0\",\"hardwareVersion\":\"" + HARDWARE_VERSION +
                   "\",\"boardRole\":\"" + BOARD_ROLE + "\"}";
  bool ok = mqttClient.publish(topic.c_str(), payload.c_str(), false);
  Serial.printf("[MQTT] register publish %s, topic=%s, bytes=%u\n",
                ok ? "ok" : "failed", topic.c_str(), (unsigned int)payload.length());
}

void appendField(String &payload, const char *key, const String &value, bool &first) {
  if (!first) payload += ",";
  payload += "\"";
  payload += key;
  payload += "\":";
  payload += value;
  first = false;
}

void publishSensorData() {
  String topic = buildTopic("data");
  String payload = String("{\"collectTime\":\"") + getIsoTimeString() + "\",\"data\":{";
  bool first = true;

  if (!isnan(lastAirTemp)) {
    appendField(payload, "air_temperature", String(lastAirTemp, 2), first);
  }
  if (!isnan(lastAirHum)) {
    appendField(payload, "air_humidity", String(lastAirHum, 2), first);
  }
  if (lastCO2 >= 0) {
    appendField(payload, "co2", String(lastCO2), first);
  }
  if (!isnan(lastLux)) {
    appendField(payload, "light_intensity", String(lastLux, 2), first);
  }
  if (!isnan(soilTemperature)) {
    appendField(payload, "soil_temperature", String(soilTemperature, 2), first);
  }
  if (!isnan(soilHumidity)) {
    appendField(payload, "soil_humidity", String(soilHumidity, 2), first);
  }
  if (!isnan(soilPH)) {
    appendField(payload, "soil_ph", String(soilPH, 2), first);
  }
  if (!isnan(soilNitrogen)) {
    appendField(payload, "soil_nitrogen", String(soilNitrogen, 2), first);
  }
  if (!isnan(soilPhosphorus)) {
    appendField(payload, "soil_phosphorus", String(soilPhosphorus, 2), first);
  }
  if (!isnan(soilPotassium)) {
    appendField(payload, "soil_potassium", String(soilPotassium, 2), first);
  }

  payload += "}}";
  bool ok = mqttClient.publish(topic.c_str(), payload.c_str(), false);
  Serial.printf("[MQTT] data publish %s, topic=%s, bytes=%u\n",
                ok ? "ok" : "failed", topic.c_str(), (unsigned int)payload.length());
}

bool ensureMqttConnected() {
  if (mqttClient.connected()) {
    return true;
  }

  String clientId = String(deviceConfig.deviceId) + "-" + BOARD_ROLE + "-" + String(random(0xffff), HEX);
  String willTopic = buildTopic("status");
  const char *willPayload = "{\"status\":0}";

  bool ok = false;
  if (strlen(deviceConfig.mqttUser) > 0) {
    ok = mqttClient.connect(clientId.c_str(), deviceConfig.mqttUser, deviceConfig.mqttPass,
                            willTopic.c_str(), 0, true, willPayload);
  } else {
    ok = mqttClient.connect(clientId.c_str(), willTopic.c_str(), 0, true, willPayload);
  }

  if (ok) {
    publishStatus(1);
    publishRegister();
  }

  return ok;
}

// ===================== 土壤传感器 (Modbus) 相关 =====================
// Modbus CRC16 计算
uint16_t modbusCRC16(uint8_t *buf, uint8_t len) {
  uint16_t crc = 0xFFFF;
  for (uint8_t i = 0; i < len; i++) {
    crc ^= buf[i];
    for (uint8_t j = 0; j < 8; j++) {
      if (crc & 0x0001) {
        crc = (crc >> 1) ^ 0xA001;
      } else {
        crc = crc >> 1;
      }
    }
  }
  return crc;
}

// 发送 Modbus 读取请求 (地址, 起始寄存器, 寄存器数量)
void sendSoilReadRequest(uint8_t addr, uint16_t startReg, uint16_t regCount) {
  uint8_t frame[8];
  frame[0] = addr;
  frame[1] = 0x03;
  frame[2] = startReg >> 8;
  frame[3] = startReg & 0xFF;
  frame[4] = regCount >> 8;
  frame[5] = regCount & 0xFF;
  uint16_t crc = modbusCRC16(frame, 6);
  frame[6] = crc & 0xFF;
  frame[7] = (crc >> 8) & 0xFF;
  Serial2.write(frame, 8);
  Serial2.flush();
}

// 读取响应 (超时 ms), 返回接收字节数
int readSoilResponse(uint8_t *buffer, int timeoutMs) {
  unsigned long start = millis();
  int idx = 0;
  while (millis() - start < timeoutMs) {
    while (Serial2.available()) {
      buffer[idx++] = Serial2.read();
      if (idx >= 50) break;
    }
    if (idx >= 5) {
      delay(5);  // 等待剩余字节
      while (Serial2.available() && idx < 50) {
        buffer[idx++] = Serial2.read();
      }
      break;
    }
  }
  return idx;
}

// 解析并打印土壤传感器数据
void readAndPrintSoilData() {
  sendSoilReadRequest(0x02, 0x00, 8);   // 地址 0x02, 寄存器 0x00~0x07

  uint8_t buffer[50];
  int len = readSoilResponse(buffer, 200);

  if (len < 5) {
    Serial.println("[土壤] 无响应或数据不完整");
    return;
  }

  // CRC 校验
  uint16_t crcCalc = modbusCRC16(buffer, len - 2);
  uint16_t crcRecv = buffer[len - 2] | (buffer[len - 1] << 8);
  if (crcCalc != crcRecv) {
    Serial.println("[土壤] CRC 校验错误");
    return;
  }

  // 检查功能码
  if (buffer[1] == 0x83) {
    Serial.printf("[土壤] Modbus 错误, 代码: %d\n", buffer[2]);
    return;
  }
  if (buffer[1] != 0x03) {
    Serial.println("[土壤] 功能码错误");
    return;
  }

  uint8_t dataLen = buffer[2];
  if (len < 5 + dataLen) {
    Serial.println("[土壤] 数据长度不足");
    return;
  }

  // 解析 8 个寄存器 (16 字节数据)
  uint16_t values[8];
  for (int i = 0; i < 8; i++) {
    values[i] = (buffer[3 + i * 2] << 8) | buffer[4 + i * 2];
  }

  float temperature = (int16_t)values[0] / 10.0;
  float humidity = values[1] / 10.0;
  uint16_t ec = values[2];
  uint16_t salt = values[3];
  uint16_t nitrogen = values[4];
  uint16_t phosphorus = values[5];
  uint16_t potassium = values[6];
  float pH = values[7] / 10.0;

  soilTemperature = temperature;
  soilHumidity = humidity;
  soilNitrogen = nitrogen;
  soilPhosphorus = phosphorus;
  soilPotassium = potassium;
  soilPH = pH;

  Serial.println("========== 土壤传感器数据 ==========");
  Serial.printf("温度: %.1f °C\n", temperature);
  Serial.printf("湿度: %.1f %%\n", humidity);
  Serial.printf("EC: %d uS/cm\n", ec);
  Serial.printf("盐分: %d mg/kg\n", salt);
  Serial.printf("氮: %d mg/kg\n", nitrogen);
  Serial.printf("磷: %d mg/kg\n", phosphorus);
  Serial.printf("钾: %d mg/kg\n", potassium);
  Serial.printf("pH: %.1f\n", pH);
  Serial.println("====================================\n");
}

// ===================== 初始化 =====================
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println(F("A板启动，初始化采集与上传链路..."));

  // 配网前先确保可控传感器电源关闭，避免与 WiFi 峰值叠加。
  pinMode(I2C_POWER, OUTPUT);
  digitalWrite(I2C_POWER, LOW);
  delay(20);

  configureWiFiAndDeviceID();
  mqttClient.setServer(deviceConfig.mqttHost, deviceConfig.mqttPort);
  mqttClient.setBufferSize(mqttPacketSize);
  mqttClient.setKeepAlive(30);

  configTime(gmtOffsetSec, daylightOffsetSec, "ntp1.aliyun.com", "ntp.ntsc.ac.cn", "pool.ntp.org");
  Serial.println("NTP 时间同步已启动");

  // 1. 串口切换引脚 (低电平 = 使用 CO2 模块)
  pinMode(UART_SWITCH, OUTPUT);
  digitalWrite(UART_SWITCH, LOW);
  delay(100);

  // 2. I2C 传感器供电
  pinMode(I2C_POWER, OUTPUT);
  digitalWrite(I2C_POWER, HIGH);
  delay(200);

  // 3. I2C 总线初始化
  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(40000);
  Wire.setTimeOut(100);

  // 4. BH1750 光照 (重试3次)
  for (int i = 0; i < 3; i++) {
    if (lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE)) {
      Serial.println(F("BH1750 初始化成功"));
      break;
    }
    delay(200);
    if (i == 2) Serial.println(F("警告: BH1750 初始化失败"));
  }

  // 5. SHTC3 温湿度 (重试3次)
  for (int i = 0; i < 3; i++) {
    if (shtc3.begin()) {
      Serial.println(F("SHTC3 初始化成功"));
      break;
    }
    delay(200);
    if (i == 2) Serial.println(F("警告: SHTC3 初始化失败"));
  }

  // 6. 可选 RTC (默认注释)
  /*
  for (int i = 0; i < 3; i++) {
    if (rtc.begin()) {
      Serial.println(F("RTC 初始化成功"));
      break;
    }
    delay(200);
    if (i == 2) Serial.println(F("警告: RTC 初始化失败"));
  }
  */

  // 7. CO2 模块 UART1
  Serial1.begin(9600, SERIAL_8N1, CO2_RX, CO2_TX);
  Serial.println(F("CO2 模块 UART1 已启动"));

  // 8. 土壤传感器 UART2 (Modbus RTU)
  Serial2.begin(9600, SERIAL_8N1, SOIL_RX, SOIL_TX);
  Serial.println(F("土壤传感器 UART2 已启动"));

  Serial.println(F("初始化完成，开始循环读取数据\n"));
  delay(100);
}

// ===================== 主循环 =====================
void loop() {
  static unsigned long lastSoilRead = 0;
  const unsigned long soilInterval = 5000;  // 土壤传感器每5秒读取一次

  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.equalsIgnoreCase("RESETCFG")) {
      clearConfigAndReboot();
    }
  }

  if (ensureMqttConnected()) {
    mqttClient.loop();
  }

  // ----- 1. 光照强度 (每秒) -----
  float lux = lightMeter.readLightLevel();
  if (lux >= 0) {
    Serial.printf("光照: %.2f lx\n", lux);
    lastLux = lux;
  } else {
    Serial.println("光照: 读取失败");
  }

  // ----- 2. 温湿度 (每秒) -----
  sensors_event_t humidity, temp;
  shtc3.getEvent(&humidity, &temp);
  if (!isnan(temp.temperature) && !isnan(humidity.relative_humidity)) {
    Serial.printf("温度: %.2f °C, 湿度: %.2f %%\n", temp.temperature, humidity.relative_humidity);
    lastAirTemp = temp.temperature;
    lastAirHum = humidity.relative_humidity;
  } else {
    Serial.println("温湿度: 读取失败");
  }

  // ----- 3. CO2 浓度 (每秒) -----
  uint16_t co2 = 0;
  if (readCO2(co2)) {
    Serial.printf("CO2: %d ppm\n", co2);
    lastCO2 = co2;
  } else {
    // 无数据时不输出，保持简洁
  }

  // ----- 4. 土壤传感器 (每5秒一次) -----
  if (millis() - lastSoilRead >= soilInterval) {
    readAndPrintSoilData();
    lastSoilRead = millis();
  }

  if (millis() - lastMqttPublish >= mqttPublishInterval) {
    if (ensureMqttConnected()) {
      publishSensorData();
      lastMqttPublish = millis();
    }
  }

  Serial.println("-----------------------------------");
  delay(1000);
}