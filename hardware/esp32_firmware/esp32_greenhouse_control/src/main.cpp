#include <Arduino.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <EEPROM.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// --------------------- Hardware pins ---------------------
#define RELAY1_PIN 27  // fan, HIGH = ON
#define RELAY2_PIN 14  // pump, HIGH = ON
#define RELAY3_PIN 15  // light, HIGH = ON
#define RELAY4_PIN 13  // spare1, HIGH = ON
#define RELAY5_PIN 2   // spare2, HIGH = ON

#define NEXTION_RX 21
#define NEXTION_TX 22
#define NEXTION_BAUD 9600

// --------------------- Config storage ---------------------
#define EEPROM_SIZE 512
#define CONFIG_MAGIC 0x5A5AA55A

struct DeviceConfig {
  uint32_t magic;
  char deviceId[41];
  char mqttHost[64];
  uint16_t mqttPort;
  char mqttUser[32];
  char mqttPass[32];
};

DeviceConfig deviceConfig;

const char *CONFIG_AP_SSID = "ESP32_Greenhouse_Control_Config";
const char *BOARD_ROLE = "control";
const char *HARDWARE_VERSION = "control-v1";
const size_t MQTT_PACKET_SIZE = 2048;

WiFiManagerParameter section_intro("<hr><h3>B Board (Display/Control) Config</h3><p>Use same deviceId with A board.</p>");
WiFiManagerParameter custom_device_id("device_id", "Device ID", "", 40);
WiFiManagerParameter custom_mqtt_host("mqtt_host", "MQTT Host", "", 63);
WiFiManagerParameter custom_mqtt_port("mqtt_port", "MQTT Port", "1883", 5);
WiFiManagerParameter custom_mqtt_user("mqtt_user", "MQTT User", "", 31);
WiFiManagerParameter custom_mqtt_pass("mqtt_pass", "MQTT Password", "", 31);

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

unsigned long lastReconnectTry = 0;
unsigned long lastScreenRefresh = 0;
const unsigned long screenRefreshInterval = 1000;

unsigned long lastNpkMarqueeTick = 0;
const unsigned long npkMarqueeInterval = 300;
const size_t npkMarqueeWindow = 12;

// --------------------- Runtime data ---------------------
float g_light = NAN;
float g_airTemp = NAN;
float g_airHum = NAN;
int g_co2 = -1;
float g_soilTemp = NAN;
float g_soilHum = NAN;
float g_soilPH = NAN;
float g_soilN = NAN;
float g_soilP = NAN;
float g_soilK = NAN;

float th_airTemp = 35.0f;
float th_soilHumLow = 30.0f;
float th_co2High = 1000.0f;
bool thresholdConfigured = false;

bool dataUpdated = false;

String npkDisplayText = "--/--/--";
String npkMarqueeTrack = "   --/--/--   ";
size_t npkMarqueeIndex = 0;

// --------------------- Utility ---------------------
String getDefaultDeviceID() {
  uint64_t chipid = ESP.getEfuseMac();
  char defaultID[20];
  sprintf(defaultID, "B_%04X", (uint16_t)(chipid >> 32));
  return String(defaultID);
}

String buildTopic(const char *suffix) {
  String topic = "iot/device/";
  topic += deviceConfig.deviceId;
  topic += "/";
  topic += suffix;
  return topic;
}

void sendNextionEnd() {
  Serial2.write(0xFF);
  Serial2.write(0xFF);
  Serial2.write(0xFF);
}

void sendToNextion(const char *control, const char *value) {
  Serial2.print("page0.");
  Serial2.print(control);
  Serial2.print(".txt=\"");
  Serial2.print(value);
  Serial2.print("\"");
  sendNextionEnd();
}

void sendToNextion(const char *control, float value, int decimals = 1) {
  char buf[20];
  dtostrf(value, 1, decimals, buf);
  sendToNextion(control, buf);
}

void sendToNextion(const char *control, int value) {
  char buf[12];
  sprintf(buf, "%d", value);
  sendToNextion(control, buf);
}

void sendToNextionIfValidFloat(const char *control, float value, int decimals = 1) {
  if (isnan(value)) {
    sendToNextion(control, "--");
  } else {
    sendToNextion(control, value, decimals);
  }
}

String formatValueOrDash(float value, int decimals = 1) {
  if (isnan(value)) {
    return "--";
  }
  return String(value, decimals);
}

void rebuildNpkMarquee() {
  npkDisplayText = formatValueOrDash(g_soilN) + "/" + formatValueOrDash(g_soilP) + "/" + formatValueOrDash(g_soilK);
  npkMarqueeTrack = "   " + npkDisplayText + "   ";
  npkMarqueeIndex = 0;
}

void updateNpkMarquee(bool force = false) {
  if (npkMarqueeTrack.length() == 0) {
    rebuildNpkMarquee();
  }

  unsigned long now = millis();
  if (!force && (now - lastNpkMarqueeTick < npkMarqueeInterval)) {
    return;
  }
  lastNpkMarqueeTick = now;

  size_t trackLen = npkMarqueeTrack.length();
  if (trackLen == 0) {
    return;
  }

  String frame;
  frame.reserve(npkMarqueeWindow);
  for (size_t i = 0; i < npkMarqueeWindow; i++) {
    size_t idx = (npkMarqueeIndex + i) % trackLen;
    frame += npkMarqueeTrack.charAt(idx);
  }

  sendToNextion("g0", frame.c_str());
  npkMarqueeIndex = (npkMarqueeIndex + 1) % trackLen;
}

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
  strncpy(deviceConfig.mqttHost, custom_mqtt_host.getValue(), sizeof(deviceConfig.mqttHost) - 1);
  strncpy(deviceConfig.mqttUser, custom_mqtt_user.getValue(), sizeof(deviceConfig.mqttUser) - 1);
  strncpy(deviceConfig.mqttPass, custom_mqtt_pass.getValue(), sizeof(deviceConfig.mqttPass) - 1);

  int port = atoi(custom_mqtt_port.getValue());
  if (port > 0 && port <= 65535) {
    deviceConfig.mqttPort = (uint16_t)port;
  }

  if (strlen(deviceConfig.deviceId) == 0) {
    String defaultID = getDefaultDeviceID();
    strncpy(deviceConfig.deviceId, defaultID.c_str(), sizeof(deviceConfig.deviceId) - 1);
  }
  if (strlen(deviceConfig.mqttHost) == 0) {
    strncpy(deviceConfig.mqttHost, "123.207.2.176", sizeof(deviceConfig.mqttHost) - 1);
  }
  if (deviceConfig.mqttPort == 0) {
    deviceConfig.mqttPort = 1883;
  }
}

void clearConfigAndReboot() {
  WiFiManager wifiManager;
  wifiManager.resetSettings();

  memset(&deviceConfig, 0, sizeof(deviceConfig));
  deviceConfig.magic = CONFIG_MAGIC;
  strncpy(deviceConfig.mqttHost, "123.207.2.176", sizeof(deviceConfig.mqttHost) - 1);
  deviceConfig.mqttPort = 1883;
  saveConfig();

  Serial.println("Config cleared, rebooting...");
  delay(500);
  ESP.restart();
}

void configureWiFiAndDevice() {
  loadConfig();

  custom_device_id.setValue(deviceConfig.deviceId, 40);
  custom_mqtt_host.setValue(deviceConfig.mqttHost, 63);
  char portBuf[6];
  sprintf(portBuf, "%u", deviceConfig.mqttPort == 0 ? 1883 : deviceConfig.mqttPort);
  custom_mqtt_port.setValue(portBuf, 5);
  custom_mqtt_user.setValue(deviceConfig.mqttUser, 31);
  custom_mqtt_pass.setValue(deviceConfig.mqttPass, 31);

  WiFiManager wifiManager;
  WiFi.persistent(false);
  WiFi.setSleep(true);

  wifiManager.setCountry("CN");
  wifiManager.setConnectTimeout(20);
  wifiManager.setConfigPortalTimeout(180);
  wifiManager.addParameter(&section_intro);
  wifiManager.addParameter(&custom_device_id);
  wifiManager.addParameter(&custom_mqtt_host);
  wifiManager.addParameter(&custom_mqtt_port);
  wifiManager.addParameter(&custom_mqtt_user);
  wifiManager.addParameter(&custom_mqtt_pass);

  bool needPortal = strlen(deviceConfig.deviceId) == 0;
  bool wifiConnected = false;

  if (!needPortal) {
    Serial.println("Trying saved WiFi config...");
    wifiConnected = wifiManager.autoConnect(CONFIG_AP_SSID);
  }

  while (!wifiConnected) {
    Serial.print("Enter config portal: ");
    Serial.println(CONFIG_AP_SSID);
    WiFi.disconnect(false, true);
    delay(200);
    wifiManager.setConfigPortalTimeout(0);
    bool portalResult = wifiManager.startConfigPortal(CONFIG_AP_SSID);
    if (portalResult && WiFi.status() == WL_CONNECTED) {
      wifiConnected = true;
    }
  }

  applyConfigFromPortal();
  saveConfig();

  Serial.println("WiFi connected");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
  Serial.print("Device ID: ");
  Serial.println(deviceConfig.deviceId);
}

void setRelayState(uint8_t relayNo, bool on) {
  uint8_t pin = RELAY1_PIN;
  if (relayNo == 2) {
    pin = RELAY2_PIN;
  } else if (relayNo == 3) {
    pin = RELAY3_PIN;
  } else if (relayNo == 4) {
    pin = RELAY4_PIN;
  } else if (relayNo == 5) {
    pin = RELAY5_PIN;
  }
  digitalWrite(pin, on ? HIGH : LOW);
}

void setAllRelaysState(bool on) {
  setRelayState(1, on);
  setRelayState(2, on);
  setRelayState(3, on);
  setRelayState(4, on);
  setRelayState(5, on);
}

void runAutoControl() {
  if (!thresholdConfigured) {
    return;
  }
  if (!isnan(g_airTemp)) {
    setRelayState(1, g_airTemp > th_airTemp);
  }
  if (!isnan(g_soilHum)) {
    setRelayState(2, g_soilHum < th_soilHumLow);
  }
  if (g_co2 >= 0) {
    setRelayState(3, g_co2 > th_co2High);
  }
}

void printThresholdInfo() {
  Serial.println("=== Current Thresholds ===");
  Serial.printf("Air Temp High: %.1f°C\n", th_airTemp);
  Serial.printf("Soil Humidity Low: %.1f%%\n", th_soilHumLow);
  Serial.printf("CO2 High: %.0f ppm\n", th_co2High);
  Serial.printf("Threshold Configured: %s\n", thresholdConfigured ? "YES" : "NO");
  Serial.println("=========================");
}

void refreshScreen() {
  sendToNextionIfValidFloat("t5", g_airTemp, 1);
  sendToNextionIfValidFloat("t6", g_airHum, 1);
  sendToNextionIfValidFloat("t7", g_light, 1);
  if (g_co2 >= 0) {
    sendToNextion("t8", g_co2);
  } else {
    sendToNextion("t8", "--");
  }
  sendToNextionIfValidFloat("t18", g_soilHum, 1);
  sendToNextionIfValidFloat("t9", g_soilPH, 1);

  rebuildNpkMarquee();
  updateNpkMarquee(true);
}

void publishAck(const String &commandId, const char *result, const char *message, const String &targetBoard) {
  JsonDocument doc;
  doc["commandId"] = commandId;
  doc["result"] = result;
  doc["message"] = message;

  String payload;
  serializeJson(doc, payload);

  String ackTopic1 = buildTopic("ack");
  mqttClient.publish(ackTopic1.c_str(), payload.c_str(), false);

  if (targetBoard.length() > 0) {
    String ackTopic2 = "iot/device/";
    ackTopic2 += deviceConfig.deviceId;
    ackTopic2 += "/";
    ackTopic2 += targetBoard;
    ackTopic2 += "/ack";
    mqttClient.publish(ackTopic2.c_str(), payload.c_str(), false);
  }
}

String getCommandIdFromDoc(const JsonDocument &doc) {
  if (doc["commandId"].is<const char *>()) {
    return String(doc["commandId"].as<const char *>());
  }
  if (doc["commandId"].is<long>() || doc["commandId"].is<int>()) {
    return String((long)doc["commandId"].as<long>());
  }
  return "0";
}

String getTargetBoardFromDoc(const JsonDocument &doc, const char *fallback) {
  if (doc["targetBoard"].is<const char *>()) {
    return String(doc["targetBoard"].as<const char *>());
  }
  return String(fallback);
}

String getCommandTypeFromDoc(const JsonDocument &doc) {
  if (doc["type"].is<const char *>()) {
    return String(doc["type"].as<const char *>());
  }
  if (doc["commandType"].is<const char *>()) {
    return String(doc["commandType"].as<const char *>());
  }
  return "";
}

JsonVariantConst getCommandValueFromDoc(const JsonDocument &doc) {
  if (!doc["value"].isNull()) {
    return doc["value"].as<JsonVariantConst>();
  }
  return doc["commandValue"].as<JsonVariantConst>();
}

bool parseBoolValue(const JsonVariantConst &v, bool &ok) {
  ok = true;
  if (v.is<bool>()) return v.as<bool>();
  if (v.is<int>()) return v.as<int>() != 0;
  if (v.is<const char *>()) {
    String s = v.as<const char *>();
    s.toLowerCase();
    if (s == "on" || s == "1" || s == "true") return true;
    if (s == "off" || s == "0" || s == "false") return false;
  }
  ok = false;
  return false;
}

bool readFloatByKeys(const JsonObjectConst &obj, float &out,
                     const char *key1, const char *key2 = nullptr) {
  JsonVariantConst v;
  if (key1) {
    v = obj[key1].as<JsonVariantConst>();
  }
  if (v.isNull() && key2) {
    v = obj[key2].as<JsonVariantConst>();
  }
  if (v.isNull()) {
    return false;
  }

  if (v.is<float>() || v.is<int>() || v.is<long>()) {
    out = v.as<float>();
    return true;
  }
  if (v.is<const char *>()) {
    const char *s = v.as<const char *>();
    if (s && strlen(s) > 0) {
      out = atof(s);
      return true;
    }
  }
  return false;
}

bool readIntByKeys(const JsonObjectConst &obj, int &out,
                   const char *key1, const char *key2 = nullptr) {
  JsonVariantConst v;
  if (key1) {
    v = obj[key1].as<JsonVariantConst>();
  }
  if (v.isNull() && key2) {
    v = obj[key2].as<JsonVariantConst>();
  }
  if (v.isNull()) {
    return false;
  }

  if (v.is<int>() || v.is<long>() || v.is<float>()) {
    out = v.as<int>();
    return true;
  }
  if (v.is<const char *>()) {
    const char *s = v.as<const char *>();
    if (s && strlen(s) > 0) {
      out = atoi(s);
      return true;
    }
  }
  return false;
}

void handleTelemetryMessage(JsonDocument &doc) {
  JsonObjectConst data = doc["data"].as<JsonObjectConst>();
  if (data.isNull()) {
    data = doc["params"].as<JsonObjectConst>();
  }
  if (data.isNull()) {
    data = doc.as<JsonObjectConst>();
  }
  if (data.isNull()) {
    return;
  }

  readFloatByKeys(data, g_light, "light_intensity", "lux");
  readFloatByKeys(data, g_airTemp, "air_temperature", "airTemp");
  readFloatByKeys(data, g_airHum, "air_humidity", "airHum");
  readIntByKeys(data, g_co2, "co2");
  readFloatByKeys(data, g_soilTemp, "soil_temperature", "soilTemp");
  readFloatByKeys(data, g_soilHum, "soil_humidity", "soilHum");
  readFloatByKeys(data, g_soilPH, "soil_ph", "pH");
  readFloatByKeys(data, g_soilN, "soil_nitrogen", "nitrogen");
  readFloatByKeys(data, g_soilP, "soil_phosphorus", "phosphorus");
  readFloatByKeys(data, g_soilK, "soil_potassium", "potassium");

  runAutoControl();
  dataUpdated = true;
}

void handleLegacyParamsCommand(JsonDocument &doc) {
  JsonObject params = doc["params"];
  if (params.isNull()) {
    return;
  }

  publishAck("0", "accepted", "received", BOARD_ROLE);

  if (params["th_airTemp"].is<float>() || params["th_airTemp"].is<int>()) th_airTemp = params["th_airTemp"].as<float>();
  if (params["th_soilHum"].is<float>() || params["th_soilHum"].is<int>()) th_soilHumLow = params["th_soilHum"].as<float>();
  if (params["th_co2"].is<float>() || params["th_co2"].is<int>()) th_co2High = params["th_co2"].as<float>();

  if (params["relay1"].is<bool>() || params["relay1"].is<int>()) setRelayState(1, params["relay1"].as<int>() != 0);
  if (params["relay2"].is<bool>() || params["relay2"].is<int>()) setRelayState(2, params["relay2"].as<int>() != 0);
  if (params["relay3"].is<bool>() || params["relay3"].is<int>()) setRelayState(3, params["relay3"].as<int>() != 0);
  if (params["relay4"].is<bool>() || params["relay4"].is<int>()) setRelayState(4, params["relay4"].as<int>() != 0);
  if (params["relay5"].is<bool>() || params["relay5"].is<int>()) setRelayState(5, params["relay5"].as<int>() != 0);

  publishAck("0", "done", "legacy params applied", BOARD_ROLE);
}

void handleControlCommand(JsonDocument &doc) {
  String commandId = getCommandIdFromDoc(doc);
  String targetBoard = getTargetBoardFromDoc(doc, BOARD_ROLE);
  String type = getCommandTypeFromDoc(doc);
  JsonVariantConst commandValue = getCommandValueFromDoc(doc);

  targetBoard.toLowerCase();
  type.toLowerCase();

  if (targetBoard.length() > 0 && targetBoard != BOARD_ROLE) {
    publishAck(commandId, "failed", "targetBoard mismatch", targetBoard);
    return;
  }

  publishAck(commandId, "accepted", "received", BOARD_ROLE);

  if (type == "fan" || type == "relay1") {
    bool ok = false;
    bool on = parseBoolValue(commandValue, ok);
    if (!ok) {
      publishAck(commandId, "failed", "invalid value", BOARD_ROLE);
      return;
    }
    setRelayState(1, on);
    publishAck(commandId, "done", "fan updated", BOARD_ROLE);
    return;
  }

  if (type == "pump" || type == "relay2") {
    bool ok = false;
    bool on = parseBoolValue(commandValue, ok);
    if (!ok) {
      publishAck(commandId, "failed", "invalid value", BOARD_ROLE);
      return;
    }
    setRelayState(2, on);
    publishAck(commandId, "done", "pump updated", BOARD_ROLE);
    return;
  }

  if (type == "light" || type == "relay3" || type == "buzzer") {
    bool ok = false;
    bool on = parseBoolValue(commandValue, ok);
    if (!ok) {
      publishAck(commandId, "failed", "invalid value", BOARD_ROLE);
      return;
    }
    setRelayState(3, on);
    publishAck(commandId, "done", "light updated", BOARD_ROLE);
    return;
  }

  if (type == "spare1" || type == "relay4" || type == "backup_1") {
    bool ok = false;
    bool on = parseBoolValue(commandValue, ok);
    if (!ok) {
      publishAck(commandId, "failed", "invalid value", BOARD_ROLE);
      return;
    }
    setRelayState(4, on);
    publishAck(commandId, "done", "spare1 updated", BOARD_ROLE);
    return;
  }

  if (type == "spare2" || type == "relay5" || type == "backup_2") {
    bool ok = false;
    bool on = parseBoolValue(commandValue, ok);
    if (!ok) {
      publishAck(commandId, "failed", "invalid value", BOARD_ROLE);
      return;
    }
    setRelayState(5, on);
    publishAck(commandId, "done", "spare2 updated", BOARD_ROLE);
    return;
  }

  if (type == "threshold") {
    JsonObjectConst v = commandValue.as<JsonObjectConst>();
    if (!v.isNull()) {
      if (v["airTempHigh"].is<float>() || v["airTempHigh"].is<int>()) th_airTemp = v["airTempHigh"].as<float>();
      if (v["soilHumLow"].is<float>() || v["soilHumLow"].is<int>()) th_soilHumLow = v["soilHumLow"].as<float>();
      if (v["co2High"].is<float>() || v["co2High"].is<int>()) th_co2High = v["co2High"].as<float>();
      thresholdConfigured = true;
      printThresholdInfo();
      runAutoControl();
      publishAck(commandId, "done", "threshold updated and enabled", BOARD_ROLE);
      return;
    }
  }

  publishAck(commandId, "failed", "unsupported command type", BOARD_ROLE);
}

void handleDisplayCommand(JsonDocument &doc) {
  String commandId = getCommandIdFromDoc(doc);
  String targetBoard = getTargetBoardFromDoc(doc, "display");
  String type = getCommandTypeFromDoc(doc);
  type.toLowerCase();

  publishAck(commandId, "accepted", "received", targetBoard);

  if (type == "refresh") {
    refreshScreen();
    publishAck(commandId, "done", "screen refreshed", targetBoard);
    return;
  }

  publishAck(commandId, "failed", "unsupported display command", targetBoard);
}

void mqttCallback(char *topic, byte *payload, unsigned int length) {
  String topicStr(topic);
  Serial.print("MQTT message on: ");
  Serial.println(topicStr);

  String message;
  message.reserve(length + 1);
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, message);
  if (err) {
    Serial.print("JSON parse failed: ");
    Serial.println(err.c_str());
    return;
  }

  if (topicStr.endsWith("/telemetry/latest") || topicStr.endsWith("/data")) {
    handleTelemetryMessage(doc);
    return;
  }

  if (topicStr.endsWith("/command/control")) {
    if (!doc["params"].isNull()) {
      handleLegacyParamsCommand(doc);
      return;
    }
    handleControlCommand(doc);
    return;
  }

  if (topicStr.endsWith("/command/display")) {
    handleDisplayCommand(doc);
    return;
  }
}

void publishOnlineStatus() {
  JsonDocument doc;
  doc["status"] = 1;
  doc["boardRole"] = BOARD_ROLE;
  doc["hardwareVersion"] = HARDWARE_VERSION;

  String payload;
  serializeJson(doc, payload);
  String statusTopic = buildTopic("status");
  mqttClient.publish(statusTopic.c_str(), payload.c_str(), true);
}

void subscribeTopics() {
  String telemetryTopic = buildTopic("telemetry/latest");
  String dataTopic = buildTopic("data");
  String controlTopic = buildTopic("command/control");
  String displayTopic = buildTopic("command/display");

  mqttClient.subscribe(telemetryTopic.c_str(), 1);
  mqttClient.subscribe(dataTopic.c_str(), 1);
  mqttClient.subscribe(controlTopic.c_str(), 1);
  mqttClient.subscribe(displayTopic.c_str(), 1);

  Serial.println("Subscribed topics:");
  Serial.println(telemetryTopic);
  Serial.println(dataTopic);
  Serial.println(controlTopic);
  Serial.println(displayTopic);
}

bool ensureMqttConnected() {
  if (mqttClient.connected()) {
    return true;
  }

  unsigned long now = millis();
  if (now - lastReconnectTry < 2000) {
    return false;
  }
  lastReconnectTry = now;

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
    Serial.println("MQTT connected");
    subscribeTopics();
    publishOnlineStatus();
  } else {
    Serial.print("MQTT connect failed, state=");
    Serial.println(mqttClient.state());
  }

  return ok;
}

void setup() {
  Serial.begin(115200);
  delay(800);
  Serial.println("B board booting...");

  pinMode(RELAY1_PIN, OUTPUT);
  pinMode(RELAY2_PIN, OUTPUT);
  pinMode(RELAY3_PIN, OUTPUT);
  pinMode(RELAY4_PIN, OUTPUT);
  pinMode(RELAY5_PIN, OUTPUT);
  setAllRelaysState(false);

  Serial2.begin(NEXTION_BAUD, SERIAL_8N1, NEXTION_RX, NEXTION_TX);
  delay(200);

  configureWiFiAndDevice();

  mqttClient.setServer(deviceConfig.mqttHost, deviceConfig.mqttPort);
  mqttClient.setCallback(mqttCallback);
  mqttClient.setBufferSize(MQTT_PACKET_SIZE);
  mqttClient.setKeepAlive(30);

  refreshScreen();
}

void handleSerialDebugCommands() {
  if (!Serial.available()) {
    return;
  }

  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  cmd.toUpperCase();

  if (cmd == "RESETCFG") {
    clearConfigAndReboot();
    return;
  }

  if (cmd == "R1 ON") setRelayState(1, true);
  if (cmd == "R1 OFF") setRelayState(1, false);
  if (cmd == "R2 ON") setRelayState(2, true);
  if (cmd == "R2 OFF") setRelayState(2, false);
  if (cmd == "R3 ON") setRelayState(3, true);
  if (cmd == "R3 OFF") setRelayState(3, false);
  if (cmd == "R4 ON") setRelayState(4, true);
  if (cmd == "R4 OFF") setRelayState(4, false);
  if (cmd == "R5 ON") setRelayState(5, true);
  if (cmd == "R5 OFF") setRelayState(5, false);
}

void loop() {
  handleSerialDebugCommands();

  if (WiFi.status() != WL_CONNECTED) {
    return;
  }

  if (ensureMqttConnected()) {
    mqttClient.loop();
  }

  unsigned long now = millis();
  if (dataUpdated || (now - lastScreenRefresh >= screenRefreshInterval)) {
    refreshScreen();
    dataUpdated = false;
    lastScreenRefresh = now;
  }

  updateNpkMarquee();
}
