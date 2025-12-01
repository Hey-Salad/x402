/**
 * HeySalad x402 Payment Terminal
 * 
 * Copyright (c) 2025 HEYSALAD PAYMENTS LTD
 * Author: Peter Machona
 * 
 * This software is licensed under the HeySalad Non-Commercial Open Source License.
 * See LICENSE file for details. Commercial use requires a separate license.
 * 
 * HeySalad® is a registered trademark of SALADHR TECHNOLOGY LTD (UK00004063403)
 * 
 * Hardware: XIAO ESP32-S3 Sense + Round Display GC9A01A
 * 
 * Features:
 * - Round 240x240 color display with QR codes
 * - x402 USDC payments on Avalanche
 * - BLE for mobile app control
 * - Web dashboard for management
 * - Button-triggered payments
 */

#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ESPAsyncWebServer.h>
#include <AsyncTCP.h>
#include <AsyncJson.h>
#include <ArduinoJson.h>
#include <SPIFFS.h>
#include <ESPmDNS.h>
#include <NimBLEDevice.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_GC9A01A.h>
#include <Preferences.h>
#include <qrcode.h>

#include "config.h"

namespace {

constexpr uint32_t STATUS_BROADCAST_INTERVAL_MS = 5000;
constexpr uint32_t WIFI_RETRY_INTERVAL_MS = 10000;
constexpr uint32_t BUTTON_DEBOUNCE_MS = 50;
constexpr size_t BLE_CHUNK_SIZE = 200;
constexpr uint32_t BLE_CHUNK_DELAY_MS = 50;

class PaymentTerminal;

class BleRxCallbacks : public NimBLECharacteristicCallbacks {
public:
    explicit BleRxCallbacks(PaymentTerminal& owner) : parent(owner) {}
protected:
    void onWrite(NimBLECharacteristic* characteristic) override;
private:
    PaymentTerminal& parent;
};

class PaymentTerminal {
public:
    void begin();
    void loop();
    static PaymentTerminal* instance;
    void handleControlMessage(const String& message, AsyncWebSocketClient* origin = nullptr);

private:
    void loadSettings();
    void saveSettings();
    void initFilesystem();
    void initDisplay();
    void initGPIO();
    void initBLE();
    void initWiFi();
    void setupServer();
    void setupWebSocket();

    bool connectStoredNetwork();
    bool connectConfiguredNetworks();
    bool connectPreferredNetwork();
    void startAccessPoint();
    void displaySetupMode();
    void maintainWiFi();

    bool createPayment(float amount, const char* description);
    bool checkPaymentStatus();
    void handleButtonPress();
    void updatePaymentState();

    void displayIdle();
    void displayCreating();
    void displayQRCode();
    void displayPolling();
    void displaySuccess();
    void displayFailed(const char* reason);
    void displayTimeout();
    void drawQRCode(const char* data);
    void drawCircularProgress(int x, int y, int radius, float progress, uint16_t color);
    void drawHeySaladLogo(int x, int y, int size);
    void setDisplayImage(const char* path);
    void drawPlaceholderColor(uint16_t color565);
    bool drawRgb565Asset(const char* path);
    void drawIpOverlay();

    void playTone(uint16_t freq, uint16_t duration);
    void playSuccess();
    void playError();
    void playClick();

    void sendJsonStatus(AsyncWebSocketClient* client = nullptr);
    void notifyBLE(const String& payload);
    String buildStatusPayload() const;
    void fillStatusJson(JsonDocument& doc) const;

    void handleWebSocketEvent(AsyncWebSocket* server, AsyncWebSocketClient* client,
                              AwsEventType type, void* arg, uint8_t* data, size_t len);

    AsyncWebServer server{80};
    AsyncWebSocket websocket{"/ws"};
    Preferences preferences;

    SPIClass* displaySPI = nullptr;
    Adafruit_GC9A01A* display = nullptr;
    std::vector<uint16_t> displayFramebuffer;

    NimBLEServer* bleServer = nullptr;
    NimBLECharacteristic* bleTxChar = nullptr;
    NimBLECharacteristic* bleRxChar = nullptr;

    struct Settings {
        String wifiSsid;
        String wifiPassword;
        String terminalId;
        String apiUrl;
        float defaultAmount;
    } settings;

    bool filesystemReady = false;
    bool displayReady = false;
    bool bleReady = false;
    Config::PaymentState paymentState = Config::PaymentState::Idle;

    String currentPaymentId;
    String currentQRData;
    float currentAmount = 0;
    unsigned long paymentStartTime = 0;
    unsigned long lastPollTime = 0;

    unsigned long lastStatusBroadcast = 0;
    unsigned long lastWifiCheck = 0;
    unsigned long lastButtonCheck = 0;
    bool lastButtonState = HIGH;

    unsigned long lastAnimationTime = 0;
    int animationFrame = 0;
};

PaymentTerminal* PaymentTerminal::instance = nullptr;

void BleRxCallbacks::onWrite(NimBLECharacteristic* characteristic) {
    std::string value = characteristic->getValue();
    if (!value.empty() && PaymentTerminal::instance) {
        String message = String(value.c_str(), value.length());
        PaymentTerminal::instance->handleControlMessage(message, nullptr);
    }
}

void PaymentTerminal::begin() {
    instance = this;
    Serial.println();
    Serial.println(F("=== HeySalad x402 Payment Terminal ==="));

    loadSettings();
    initFilesystem();
    initGPIO();
    initDisplay();
    initBLE();
    initWiFi();
    setupServer();

    paymentState = Config::PaymentState::Idle;
    displayIdle();

    lastStatusBroadcast = millis();
    Serial.println(F("Terminal ready!"));
}

void PaymentTerminal::loop() {
    websocket.cleanupClients();
    maintainWiFi();
    updatePaymentState();

    bool buttonState = digitalRead(Config::GPIO_CONFIG.button_pin);
    if (lastButtonState == HIGH && buttonState == LOW) {
        if (millis() - lastButtonCheck > BUTTON_DEBOUNCE_MS) {
            handleButtonPress();
            lastButtonCheck = millis();
        }
    }
    lastButtonState = buttonState;

    if (millis() - lastAnimationTime > 100) {
        lastAnimationTime = millis();
        animationFrame++;
    }

    if (millis() - lastStatusBroadcast >= STATUS_BROADCAST_INTERVAL_MS) {
        sendJsonStatus();
        lastStatusBroadcast = millis();
    }

    delay(10);
}

void PaymentTerminal::handleButtonPress() {
    Serial.println(F("Button pressed!"));
    playClick();

    switch (paymentState) {
        case Config::PaymentState::Idle:
            paymentState = Config::PaymentState::Creating;
            displayCreating();
            if (createPayment(settings.defaultAmount, "HeySalad Terminal Payment")) {
                paymentState = Config::PaymentState::ShowingQR;
                paymentStartTime = millis();
                lastPollTime = 0;
                displayQRCode();
            } else {
                paymentState = Config::PaymentState::Failed;
                displayFailed("Failed to create payment");
                playError();
            }
            break;

        case Config::PaymentState::Success:
        case Config::PaymentState::Failed:
        case Config::PaymentState::Timeout:
            paymentState = Config::PaymentState::Idle;
            displayIdle();
            break;

        default:
            break;
    }
}

void PaymentTerminal::updatePaymentState() {
    if (paymentState != Config::PaymentState::ShowingQR && 
        paymentState != Config::PaymentState::Polling) {
        return;
    }

    if (millis() - paymentStartTime > Config::PAYMENT_API.timeout_ms) {
        paymentState = Config::PaymentState::Timeout;
        displayTimeout();
        playError();
        return;
    }

    if (millis() - lastPollTime > Config::PAYMENT_API.poll_interval_ms) {
        lastPollTime = millis();
        paymentState = Config::PaymentState::Polling;
        
        if (checkPaymentStatus()) {
            paymentState = Config::PaymentState::Success;
            displaySuccess();
            playSuccess();
        } else {
            displayPolling();
        }
    }
}

void PaymentTerminal::loadSettings() {
    settings.terminalId = Config::PAYMENT_API.terminal_id;
    settings.apiUrl = Config::PAYMENT_API.base_url;
    settings.defaultAmount = Config::PAYMENT_API.default_amount;

    if (preferences.begin("heysalad", true)) {
        settings.wifiSsid = preferences.getString("wifi_ssid", "");
        settings.wifiPassword = preferences.getString("wifi_pass", "");
        settings.terminalId = preferences.getString("terminal_id", settings.terminalId);
        settings.apiUrl = preferences.getString("api_url", settings.apiUrl);
        settings.defaultAmount = preferences.getFloat("default_amt", settings.defaultAmount);
        preferences.end();
    }
}

void PaymentTerminal::saveSettings() {
    if (preferences.begin("heysalad", false)) {
        preferences.putString("wifi_ssid", settings.wifiSsid);
        preferences.putString("wifi_pass", settings.wifiPassword);
        preferences.putString("terminal_id", settings.terminalId);
        preferences.putString("api_url", settings.apiUrl);
        preferences.putFloat("default_amt", settings.defaultAmount);
        preferences.end();
    }
}

void PaymentTerminal::initFilesystem() {
    filesystemReady = SPIFFS.begin(true);
    if (!filesystemReady) {
        Serial.println(F("[FS] Failed to mount SPIFFS"));
    }
}

void PaymentTerminal::initDisplay() {
    displaySPI = new SPIClass(FSPI);
    displaySPI->begin(
        Config::DISPLAY_CONFIG.sck_pin,
        -1,
        Config::DISPLAY_CONFIG.mosi_pin,
        Config::DISPLAY_CONFIG.cs_pin);

    display = new Adafruit_GC9A01A(
        displaySPI,
        Config::DISPLAY_CONFIG.dc_pin,
        Config::DISPLAY_CONFIG.cs_pin,
        Config::DISPLAY_CONFIG.rst_pin);

    display->begin(60000000);

    if (Config::DISPLAY_CONFIG.bl_pin >= 0) {
        pinMode(Config::DISPLAY_CONFIG.bl_pin, OUTPUT);
        digitalWrite(Config::DISPLAY_CONFIG.bl_pin, HIGH);
    }

    display->fillScreen(Config::Colors::BLACK);
    display->setTextColor(Config::Colors::WHITE);
    display->setCursor(24, 100);
    display->setTextSize(2);
    display->println(F("HeySalad"));
    display->setCursor(30, 130);
    display->setTextSize(1);
    display->println(F("Payment Terminal"));

    displayReady = true;
    Serial.println(F("[Display] Initialized"));
}

void PaymentTerminal::initGPIO() {
    pinMode(Config::GPIO_CONFIG.button_pin, INPUT_PULLUP);
    
    if (Config::GPIO_CONFIG.led_enabled && Config::GPIO_CONFIG.led_pin >= 0) {
        pinMode(Config::GPIO_CONFIG.led_pin, OUTPUT);
        digitalWrite(Config::GPIO_CONFIG.led_pin, LOW);
    }

    if (Config::GPIO_CONFIG.buzzer_enabled && Config::GPIO_CONFIG.buzzer_pin >= 0) {
        ledcSetup(0, Config::GPIO_CONFIG.buzzer_frequency, 8);
        ledcAttachPin(Config::GPIO_CONFIG.buzzer_pin, 0);
    }
}

void PaymentTerminal::initBLE() {
    if (!Config::BLE_CONFIG.enabled) return;

    NimBLEDevice::init(Config::BLE_CONFIG.device_name);
    NimBLEDevice::setSecurityAuth(BLE_SM_PAIR_AUTHREQ_BOND);
    NimBLEDevice::setPower(ESP_PWR_LVL_P9);

    bleServer = NimBLEDevice::createServer();
    NimBLEService* service = bleServer->createService(Config::BLE_CONFIG.service_uuid);

    bleTxChar = service->createCharacteristic(
        Config::BLE_CONFIG.tx_char_uuid,
        NIMBLE_PROPERTY::NOTIFY | NIMBLE_PROPERTY::READ);

    bleRxChar = service->createCharacteristic(
        Config::BLE_CONFIG.rx_char_uuid,
        NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR);
    bleRxChar->setCallbacks(new BleRxCallbacks(*this));

    service->start();

    NimBLEAdvertising* advertising = NimBLEDevice::getAdvertising();
    advertising->addServiceUUID(service->getUUID());
    advertising->setScanResponse(true);
    advertising->start();

    bleReady = true;
    Serial.println(F("[BLE] Advertising started"));
}

void PaymentTerminal::initWiFi() {
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(WIFI_PS_MIN_MODEM);

    if (!connectPreferredNetwork()) {
        startAccessPoint();
    } else {
        Serial.printf("[WiFi] Connected: %s (IP: %s)\n", 
            WiFi.SSID().c_str(), WiFi.localIP().toString().c_str());
        if (MDNS.begin("heysalad-pay")) {
            Serial.println(F("[mDNS] heysalad-pay.local"));
        }
    }
}

bool PaymentTerminal::connectPreferredNetwork() {
    if (settings.wifiSsid.length() > 0 && connectStoredNetwork()) {
        return true;
    }
    return connectConfiguredNetworks();
}

bool PaymentTerminal::connectStoredNetwork() {
    if (settings.wifiSsid.isEmpty()) return false;

    Serial.printf("[WiFi] Trying stored: %s\n", settings.wifiSsid.c_str());
    WiFi.begin(settings.wifiSsid.c_str(), settings.wifiPassword.c_str());
    
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 12000) {
        delay(200);
        Serial.print('.');
    }
    Serial.println();
    return WiFi.status() == WL_CONNECTED;
}

bool PaymentTerminal::connectConfiguredNetworks() {
    for (const auto& net : Config::WIFI_NETWORKS) {
        if (!net.ssid || !net.password) continue;

        Serial.printf("[WiFi] Trying: %s\n", net.ssid);
        WiFi.begin(net.ssid, net.password);
        
        unsigned long start = millis();
        while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) {
            delay(200);
            Serial.print('.');
        }
        Serial.println();

        if (WiFi.status() == WL_CONNECTED) {
            settings.wifiSsid = net.ssid;
            settings.wifiPassword = net.password;
            saveSettings();
            return true;
        }
    }
    return false;
}

void PaymentTerminal::startAccessPoint() {
    Serial.println(F("[WiFi] Starting AP mode"));
    WiFi.mode(WIFI_AP);
    WiFi.softAP(Config::AP_CONFIG.ssid, Config::AP_CONFIG.password,
                Config::AP_CONFIG.channel, false, Config::AP_CONFIG.max_connections);
    Serial.printf("[WiFi] AP: %s (IP: %s)\n", 
        Config::AP_CONFIG.ssid, WiFi.softAPIP().toString().c_str());
    displaySetupMode();
}

void PaymentTerminal::displaySetupMode() {
    if (!displayReady) return;
    
    display->fillScreen(Config::Colors::HEYSALAD_RED);
    display->fillCircle(120, 50, 25, Config::Colors::WHITE);
    display->fillCircle(120, 50, 18, Config::Colors::HEYSALAD_RED);
    display->fillCircle(120, 50, 12, Config::Colors::WHITE);
    display->fillCircle(120, 50, 6, Config::Colors::HEYSALAD_RED);
    
    display->setTextColor(Config::Colors::WHITE);
    display->setTextSize(2);
    display->setCursor(55, 90);
    display->print(F("SETUP MODE"));
    
    display->setTextSize(1);
    display->setCursor(35, 120);
    display->print(F("Connect to WiFi:"));
    
    display->setTextSize(2);
    display->setCursor(20, 140);
    display->print(Config::AP_CONFIG.ssid);
    
    display->setTextSize(1);
    display->setCursor(50, 170);
    display->print(F("Password:"));
    display->setCursor(40, 185);
    display->print(Config::AP_CONFIG.password);
    
    display->setCursor(55, 210);
    display->print(F("Then open:"));
    display->setCursor(40, 225);
    display->print(WiFi.softAPIP().toString());
}

void PaymentTerminal::maintainWiFi() {
    if (millis() - lastWifiCheck < WIFI_RETRY_INTERVAL_MS) return;
    lastWifiCheck = millis();

    if (WiFi.getMode() == WIFI_AP) return;

    if (WiFi.status() != WL_CONNECTED) {
        Serial.println(F("[WiFi] Reconnecting..."));
        if (!connectPreferredNetwork()) {
            startAccessPoint();
        }
    }
}

bool PaymentTerminal::createPayment(float amount, const char* description) {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println(F("[Payment] WiFi not connected"));
        return false;
    }

    HTTPClient http;
    String url = String(settings.apiUrl) + "/api/terminal/create-payment";
    
    Serial.printf("[Payment] Creating: $%.2f\n", amount);
    
    http.begin(url);
    http.addHeader("Content-Type", "application/json");
    http.setTimeout(10000);

    JsonDocument doc;
    doc["amount"] = amount;
    doc["description"] = description;
    doc["terminal_id"] = settings.terminalId;

    String payload;
    serializeJson(doc, payload);

    int httpCode = http.POST(payload);
    
    if (httpCode == 200) {
        String response = http.getString();
        Serial.println("[Payment] Response: " + response);

        JsonDocument respDoc;
        if (deserializeJson(respDoc, response) == DeserializationError::Ok) {
            if (respDoc["success"].as<bool>()) {
                currentPaymentId = respDoc["data"]["payment_id"].as<String>();
                currentQRData = respDoc["data"]["qr_data"].as<String>();
                currentAmount = amount;
                
                Serial.println("[Payment] ID: " + currentPaymentId);
                http.end();
                return true;
            }
        }
    }

    Serial.printf("[Payment] HTTP Error: %d\n", httpCode);
    http.end();
    return false;
}

bool PaymentTerminal::checkPaymentStatus() {
    if (currentPaymentId.isEmpty()) return false;

    HTTPClient http;
    String url = String(settings.apiUrl) + "/api/terminal/payment/" + currentPaymentId;
    
    http.begin(url);
    http.setTimeout(5000);
    
    int httpCode = http.GET();
    
    if (httpCode == 200) {
        String response = http.getString();
        JsonDocument doc;
        
        if (deserializeJson(doc, response) == DeserializationError::Ok) {
            String status = doc["data"]["status"].as<String>();
            Serial.println("[Payment] Status: " + status);
            http.end();
            return (status == "completed");
        }
    }

    http.end();
    return false;
}

// ============ Display Functions ============

void PaymentTerminal::displayIdle() {
    if (!displayReady) return;

    display->fillScreen(Config::Colors::BLACK);

    int pulse = 40 + 10 * sin(animationFrame * 0.2);
    drawHeySaladLogo(120, 70, pulse);

    display->setTextColor(Config::Colors::WHITE);
    display->setTextSize(3);
    char amountStr[20];
    sprintf(amountStr, "$%.2f", settings.defaultAmount);
    int16_t x1, y1;
    uint16_t w, h;
    display->getTextBounds(amountStr, 0, 0, &x1, &y1, &w, &h);
    display->setCursor((240 - w) / 2, 130);
    display->print(amountStr);

    display->setTextColor(Config::Colors::GREEN);
    display->setTextSize(1);
    display->setCursor(70, 160);
    display->print(F("USDC on Avalanche"));

    display->setTextColor(Config::Colors::WHITE);
    display->setTextSize(2);
    display->setCursor(50, 195);
    display->print(F("Press to Pay"));

    for (int i = 0; i < 8; i++) {
        int angle = (animationFrame * 5 + i * 45) % 360;
        int x = 120 + 110 * cos(radians(angle));
        int y = 120 + 110 * sin(radians(angle));
        display->fillCircle(x, y, 3, Config::Colors::HEYSALAD_RED);
    }

    drawIpOverlay();
}

void PaymentTerminal::displayCreating() {
    if (!displayReady) return;

    display->fillScreen(Config::Colors::BLACK);
    display->setTextColor(Config::Colors::WHITE);
    display->setTextSize(2);
    display->setCursor(60, 100);
    display->print(F("Creating"));
    display->setCursor(60, 125);
    display->print(F("Payment..."));

    drawCircularProgress(120, 170, 25, (animationFrame % 100) / 100.0f, Config::Colors::HEYSALAD_RED);
}

void PaymentTerminal::displayQRCode() {
    if (!displayReady) return;

    display->fillScreen(Config::Colors::BLACK);

    display->setTextColor(Config::Colors::GREEN);
    display->setTextSize(2);
    char amountStr[20];
    sprintf(amountStr, "$%.2f USDC", currentAmount);
    int16_t x1, y1;
    uint16_t w, h;
    display->getTextBounds(amountStr, 0, 0, &x1, &y1, &w, &h);
    display->setCursor((240 - w) / 2, 15);
    display->print(amountStr);

    drawQRCode(currentQRData.c_str());

    display->setTextColor(Config::Colors::WHITE);
    display->setTextSize(1);
    display->setCursor(50, 210);
    display->print(F("Scan with Core Wallet"));
}

void PaymentTerminal::displayPolling() {
    if (!displayReady) return;

    display->fillRect(0, 200, 240, 40, Config::Colors::BLACK);

    unsigned long elapsed = (millis() - paymentStartTime) / 1000;
    
    display->setTextColor(Config::Colors::YELLOW);
    display->setTextSize(1);
    char statusStr[30];
    sprintf(statusStr, "Waiting... %lus", elapsed);
    int16_t x1, y1;
    uint16_t w, h;
    display->getTextBounds(statusStr, 0, 0, &x1, &y1, &w, &h);
    display->setCursor((240 - w) / 2, 215);
    display->print(statusStr);

    for (int i = 0; i < 3; i++) {
        int dotX = 100 + i * 20;
        int brightness = ((animationFrame + i * 10) % 30) < 15 ? 255 : 100;
        display->fillCircle(dotX, 230, 3, brightness > 200 ? Config::Colors::YELLOW : Config::Colors::GRAY);
    }
}

void PaymentTerminal::displaySuccess() {
    if (!displayReady) return;

    display->fillScreen(Config::Colors::GREEN);

    for (int i = 0; i < 3; i++) {
        display->fillCircle(120, 100, 50 + i * 15, Config::Colors::WHITE);
        delay(50);
        display->fillCircle(120, 100, 50 + i * 15, Config::Colors::GREEN);
    }

    display->drawLine(95, 100, 110, 115, Config::Colors::WHITE);
    display->drawLine(110, 115, 145, 80, Config::Colors::WHITE);
    display->drawLine(96, 101, 111, 116, Config::Colors::WHITE);
    display->drawLine(111, 116, 146, 81, Config::Colors::WHITE);

    display->setTextColor(Config::Colors::WHITE);
    display->setTextSize(3);
    display->setCursor(75, 140);
    display->print(F("PAID!"));

    char amountStr[20];
    sprintf(amountStr, "$%.2f", currentAmount);
    display->setTextSize(2);
    int16_t x1, y1;
    uint16_t w, h;
    display->getTextBounds(amountStr, 0, 0, &x1, &y1, &w, &h);
    display->setCursor((240 - w) / 2, 175);
    display->print(amountStr);

    display->setTextSize(1);
    display->setCursor(60, 210);
    display->print(F("Press to continue"));
}

void PaymentTerminal::displayFailed(const char* reason) {
    if (!displayReady) return;

    display->fillScreen(Config::Colors::RED);
    display->setTextColor(Config::Colors::WHITE);
    display->setTextSize(3);
    display->setCursor(60, 90);
    display->print(F("FAILED"));

    display->setTextSize(1);
    int16_t x1, y1;
    uint16_t w, h;
    display->getTextBounds(reason, 0, 0, &x1, &y1, &w, &h);
    display->setCursor((240 - w) / 2, 140);
    display->print(reason);

    display->setCursor(70, 200);
    display->print(F("Press to retry"));
}

void PaymentTerminal::displayTimeout() {
    if (!displayReady) return;

    display->fillScreen(Config::Colors::ORANGE);
    display->setTextColor(Config::Colors::WHITE);
    display->setTextSize(3);
    display->setCursor(50, 90);
    display->print(F("TIMEOUT"));

    display->setTextSize(1);
    display->setCursor(65, 140);
    display->print(F("Payment expired"));

    display->setCursor(70, 200);
    display->print(F("Press to retry"));
}

void PaymentTerminal::drawQRCode(const char* data) {
    String paymentUrl = String(settings.apiUrl) + "/pay/" + currentPaymentId;
    
    QRCode qrcode;
    uint8_t qrcodeData[qrcode_getBufferSize(Config::QR_CONFIG.version)];
    qrcode_initText(&qrcode, qrcodeData, Config::QR_CONFIG.version, 
                    Config::QR_CONFIG.ecc_level, paymentUrl.c_str());

    int maxSize = 160;
    int scale = maxSize / qrcode.size;
    int qrPixelSize = qrcode.size * scale;
    int offsetX = (240 - qrPixelSize) / 2;
    int offsetY = 40;

    display->fillRect(offsetX - 5, offsetY - 5, qrPixelSize + 10, qrPixelSize + 10, Config::Colors::WHITE);

    for (int y = 0; y < qrcode.size; y++) {
        for (int x = 0; x < qrcode.size; x++) {
            if (qrcode_getModule(&qrcode, x, y)) {
                display->fillRect(offsetX + x * scale, offsetY + y * scale, 
                                  scale, scale, Config::Colors::BLACK);
            }
        }
    }
}

void PaymentTerminal::drawCircularProgress(int x, int y, int radius, float progress, uint16_t color) {
    int angle = progress * 360;
    for (int i = 0; i < angle; i += 5) {
        int px = x + radius * cos(radians(i - 90));
        int py = y + radius * sin(radians(i - 90));
        display->fillCircle(px, py, 3, color);
    }
}

void PaymentTerminal::drawHeySaladLogo(int x, int y, int size) {
    display->fillCircle(x, y, size, Config::Colors::GREEN);
    display->fillCircle(x - size/3, y - size/4, size/4, Config::Colors::RED);
    display->fillCircle(x + size/3, y + size/4, size/4, Config::Colors::YELLOW);
    display->fillCircle(x, y + size/3, size/5, Config::Colors::ORANGE);
}

void PaymentTerminal::setDisplayImage(const char* path) {
    if (!displayReady) return;

    uint16_t fallbackColor = Config::Colors::GRAY;
    if (path == Config::ACTIVE_IMAGE) {
        fallbackColor = Config::Colors::GREEN;
    } else if (path == Config::ERROR_IMAGE) {
        fallbackColor = Config::Colors::RED;
    }

    if (!path || !drawRgb565Asset(path)) {
        drawPlaceholderColor(fallbackColor);
    }
}

void PaymentTerminal::drawPlaceholderColor(uint16_t color565) {
    if (!displayReady) return;
    display->fillScreen(color565);
}

bool PaymentTerminal::drawRgb565Asset(const char* path) {
    if (!filesystemReady || !path) return false;

    File file = SPIFFS.open(path, "r");
    if (!file) return false;

    const size_t pixelCount = 240 * 240;
    const size_t expectedBytes = pixelCount * sizeof(uint16_t);

    if (file.size() != expectedBytes) {
        file.close();
        return false;
    }

    if (displayFramebuffer.size() != pixelCount) {
        displayFramebuffer.resize(pixelCount);
    }

    uint8_t* raw = reinterpret_cast<uint8_t*>(displayFramebuffer.data());
    file.read(raw, expectedBytes);
    file.close();

    display->startWrite();
    display->setAddrWindow(0, 0, 240, 240);
    display->writePixels(displayFramebuffer.data(), pixelCount);
    display->endWrite();
    return true;
}

void PaymentTerminal::drawIpOverlay() {
    if (!displayReady) return;
    
    String ip = (WiFi.getMode() == WIFI_AP) ? WiFi.softAPIP().toString() : WiFi.localIP().toString();
    
    display->fillRect(0, 222, 240, 18, Config::Colors::BLACK);
    display->setTextColor(Config::Colors::GRAY);
    display->setTextSize(1);
    display->setCursor(6, 226);
    display->print(F("IP: "));
    display->print(ip);
}

// ============ Audio Functions ============

void PaymentTerminal::playTone(uint16_t freq, uint16_t duration) {
    if (!Config::GPIO_CONFIG.buzzer_enabled) return;
    ledcWriteTone(0, freq);
    delay(duration);
    ledcWriteTone(0, 0);
}

void PaymentTerminal::playSuccess() {
    playTone(1000, 100);
    playTone(1500, 100);
    playTone(2000, 200);
}

void PaymentTerminal::playError() {
    playTone(400, 200);
    playTone(300, 300);
}

void PaymentTerminal::playClick() {
    playTone(1000, 50);
}

// ============ Web Server ============

void PaymentTerminal::setupServer() {
    setupWebSocket();

    server.on("/", HTTP_GET, [this](AsyncWebServerRequest* request) {
        if (WiFi.getMode() == WIFI_AP) {
            request->send(200, "text/html", Config::SETUP_HTML);
        } else {
            request->send(200, "text/html", Config::HTML_TEMPLATE);
        }
    });

    server.on("/setup", HTTP_GET, [this](AsyncWebServerRequest* request) {
        request->send(200, "text/html", Config::SETUP_HTML);
    });

    server.on("/api/wifi/scan", HTTP_GET, [this](AsyncWebServerRequest* request) {
        int n = WiFi.scanNetworks();
        JsonDocument doc;
        JsonArray networks = doc["networks"].to<JsonArray>();
        
        for (int i = 0; i < n && i < 20; i++) {
            JsonObject net = networks.add<JsonObject>();
            net["ssid"] = WiFi.SSID(i);
            net["rssi"] = WiFi.RSSI(i);
            net["secure"] = WiFi.encryptionType(i) != WIFI_AUTH_OPEN;
        }
        WiFi.scanDelete();
        
        String payload;
        serializeJson(doc, payload);
        request->send(200, "application/json", payload);
    });

    server.on("/api/reboot", HTTP_POST, [this](AsyncWebServerRequest* request) {
        request->send(200, "application/json", "{\"success\":true}");
        delay(500);
        ESP.restart();
    });

    server.on("/api/status", HTTP_GET, [this](AsyncWebServerRequest* request) {
        JsonDocument doc;
        fillStatusJson(doc);
        doc["api_url"] = settings.apiUrl;
        String payload;
        serializeJson(doc, payload);
        request->send(200, "application/json", payload);
    });

    AsyncCallbackJsonWebHandler* createHandler = new AsyncCallbackJsonWebHandler(
        "/api/payment/create",
        [this](AsyncWebServerRequest* request, JsonVariant& json) {
            float amount = json["amount"] | settings.defaultAmount;
            const char* desc = json["description"] | "HeySalad Terminal Payment";

            if (paymentState != Config::PaymentState::Idle) {
                request->send(409, "application/json", "{\"error\":\"Payment in progress\"}");
                return;
            }

            paymentState = Config::PaymentState::Creating;
            displayCreating();

            if (createPayment(amount, desc)) {
                paymentState = Config::PaymentState::ShowingQR;
                paymentStartTime = millis();
                lastPollTime = 0;
                displayQRCode();

                JsonDocument respDoc;
                respDoc["success"] = true;
                respDoc["data"]["payment_id"] = currentPaymentId;
                respDoc["data"]["qr_data"] = currentQRData;
                respDoc["data"]["amount"] = currentAmount;
                respDoc["data"]["expires_at"] = paymentStartTime + Config::PAYMENT_API.timeout_ms;
                
                String payload;
                serializeJson(respDoc, payload);
                request->send(200, "application/json", payload);
            } else {
                paymentState = Config::PaymentState::Failed;
                displayFailed("API Error");
                request->send(500, "application/json", "{\"error\":\"Failed to create payment\"}");
            }
        }
    );
    server.addHandler(createHandler);

    server.on("^\\/api\\/payment\\/([a-zA-Z0-9-]+)$", HTTP_GET, 
        [this](AsyncWebServerRequest* request) {
            String paymentId = request->pathArg(0);
            
            if (paymentId != currentPaymentId) {
                request->send(404, "application/json", "{\"error\":\"Payment not found\"}");
                return;
            }

            const char* statusStr = "pending";
            switch (paymentState) {
                case Config::PaymentState::Success: statusStr = "completed"; break;
                case Config::PaymentState::Failed: statusStr = "failed"; break;
                case Config::PaymentState::Timeout: statusStr = "expired"; break;
                default: statusStr = "pending"; break;
            }

            JsonDocument doc;
            doc["success"] = true;
            doc["data"]["payment_id"] = currentPaymentId;
            doc["data"]["status"] = statusStr;
            doc["data"]["amount"] = currentAmount;
            
            String payload;
            serializeJson(doc, payload);
            request->send(200, "application/json", payload);
        }
    );

    AsyncCallbackJsonWebHandler* settingsHandler = new AsyncCallbackJsonWebHandler(
        "/api/settings",
        [this](AsyncWebServerRequest* request, JsonVariant& json) {
            bool changed = false;
            bool wifiChanged = false;

            if (json["wifi_ssid"].is<const char*>()) {
                settings.wifiSsid = json["wifi_ssid"].as<String>();
                changed = true;
                wifiChanged = true;
            }
            if (json["wifi_password"].is<const char*>()) {
                settings.wifiPassword = json["wifi_password"].as<String>();
                changed = true;
                wifiChanged = true;
            }
            if (json["terminal_id"].is<const char*>()) {
                settings.terminalId = json["terminal_id"].as<String>();
                changed = true;
            }
            if (json["api_url"].is<const char*>()) {
                settings.apiUrl = json["api_url"].as<String>();
                changed = true;
            }
            if (json["default_amount"].is<float>()) {
                settings.defaultAmount = json["default_amount"].as<float>();
                changed = true;
            }

            if (changed) {
                saveSettings();
            }

            JsonDocument doc;
            doc["success"] = true;
            doc["changed"] = changed;
            doc["wifi_changed"] = wifiChanged;
            String payload;
            serializeJson(doc, payload);
            request->send(200, "application/json", payload);

            if (wifiChanged) {
                delay(1000);
                WiFi.disconnect();
                delay(500);
                if (connectStoredNetwork()) {
                    Serial.println(F("[WiFi] Connected to new network!"));
                    if (MDNS.begin("heysalad-pay")) {
                        Serial.println(F("[mDNS] heysalad-pay.local"));
                    }
                    displayIdle();
                }
            }
        }
    );
    server.addHandler(settingsHandler);

    server.on("/assets/*", HTTP_GET, [this](AsyncWebServerRequest* request) {
        String path = request->url();
        if (filesystemReady && SPIFFS.exists(path)) {
            String contentType = "application/octet-stream";
            if (path.endsWith(".svg")) contentType = "image/svg+xml";
            else if (path.endsWith(".png")) contentType = "image/png";
            request->send(SPIFFS, path, contentType);
        } else {
            request->send(404);
        }
    });

    DefaultHeaders::Instance().addHeader("Access-Control-Allow-Origin", "*");
    DefaultHeaders::Instance().addHeader("Access-Control-Allow-Methods", "GET,POST,OPTIONS");
    DefaultHeaders::Instance().addHeader("Access-Control-Allow-Headers", "Content-Type");

    server.onNotFound([](AsyncWebServerRequest* request) {
        if (request->method() == HTTP_OPTIONS) {
            request->send(200);
        } else {
            request->send(404, "application/json", "{\"error\":\"Not found\"}");
        }
    });

    server.begin();
    Serial.println(F("[Server] Started on port 80"));
}

void PaymentTerminal::setupWebSocket() {
    websocket.onEvent([this](AsyncWebSocket* srv, AsyncWebSocketClient* client,
                             AwsEventType type, void* arg, uint8_t* data, size_t len) {
        handleWebSocketEvent(srv, client, type, arg, data, len);
    });
    server.addHandler(&websocket);
}

void PaymentTerminal::handleWebSocketEvent(AsyncWebSocket* srv, AsyncWebSocketClient* client,
                                           AwsEventType type, void* arg, uint8_t* data, size_t len) {
    switch (type) {
        case WS_EVT_CONNECT:
            Serial.printf("[WS] Client %u connected\n", client->id());
            sendJsonStatus(client);
            break;
        case WS_EVT_DISCONNECT:
            Serial.printf("[WS] Client %u disconnected\n", client->id());
            break;
        case WS_EVT_DATA: {
            auto* info = reinterpret_cast<AwsFrameInfo*>(arg);
            if (info && info->opcode == WS_TEXT && info->final && info->index == 0) {
                String message = String(reinterpret_cast<const char*>(data), len);
                handleControlMessage(message, client);
            }
            break;
        }
        default:
            break;
    }
}

void PaymentTerminal::handleControlMessage(const String& message, AsyncWebSocketClient* origin) {
    JsonDocument doc;
    if (deserializeJson(doc, message) != DeserializationError::Ok) {
        return;
    }

    const char* command = doc["command"] | doc["type"] | "";
    if (strlen(command) == 0) return;

    String cmd = String(command);

    if (cmd.equalsIgnoreCase("get_status")) {
        if (origin) {
            origin->text(buildStatusPayload());
        } else {
            sendJsonStatus();
        }
    } else if (cmd.equalsIgnoreCase("create_payment")) {
        float amount = doc["amount"] | settings.defaultAmount;
        const char* desc = doc["description"] | "HeySalad Terminal Payment";
        
        if (paymentState == Config::PaymentState::Idle) {
            paymentState = Config::PaymentState::Creating;
            displayCreating();
            
            if (createPayment(amount, desc)) {
                paymentState = Config::PaymentState::ShowingQR;
                paymentStartTime = millis();
                lastPollTime = 0;
                displayQRCode();
            } else {
                paymentState = Config::PaymentState::Failed;
                displayFailed("API Error");
            }
        }
        sendJsonStatus();
    } else if (cmd.equalsIgnoreCase("cancel_payment")) {
        paymentState = Config::PaymentState::Idle;
        displayIdle();
        sendJsonStatus();
    } else if (cmd.equalsIgnoreCase("set_amount")) {
        settings.defaultAmount = doc["amount"] | settings.defaultAmount;
        saveSettings();
        displayIdle();
        sendJsonStatus();
    }
}

void PaymentTerminal::sendJsonStatus(AsyncWebSocketClient* client) {
    String payload = buildStatusPayload();
    if (client) {
        client->text(payload);
    } else {
        websocket.textAll(payload);
    }
    notifyBLE(payload);
}

String PaymentTerminal::buildStatusPayload() const {
    JsonDocument doc;
    fillStatusJson(doc);
    String payload;
    serializeJson(doc, payload);
    return payload;
}

void PaymentTerminal::fillStatusJson(JsonDocument& doc) const {
    doc["version"] = Config::VERSION;
    doc["terminal_id"] = settings.terminalId;
    doc["uptime"] = millis() / 1000;
    doc["heap_free"] = ESP.getFreeHeap();

    const char* stateStr = "idle";
    switch (paymentState) {
        case Config::PaymentState::Creating: stateStr = "creating"; break;
        case Config::PaymentState::ShowingQR: stateStr = "showing_qr"; break;
        case Config::PaymentState::Polling: stateStr = "polling"; break;
        case Config::PaymentState::Success: stateStr = "success"; break;
        case Config::PaymentState::Failed: stateStr = "failed"; break;
        case Config::PaymentState::Timeout: stateStr = "timeout"; break;
        default: stateStr = "idle"; break;
    }
    doc["payment_state"] = stateStr;
    doc["default_amount"] = settings.defaultAmount;

    if (!currentPaymentId.isEmpty()) {
        doc["current_payment"]["id"] = currentPaymentId;
        doc["current_payment"]["amount"] = currentAmount;
        doc["current_payment"]["elapsed_ms"] = millis() - paymentStartTime;
    }

    JsonObject network = doc["network"].to<JsonObject>();
    if (WiFi.getMode() == WIFI_AP) {
        network["mode"] = "ap";
        network["ssid"] = Config::AP_CONFIG.ssid;
        network["ip"] = WiFi.softAPIP().toString();
    } else {
        network["mode"] = WiFi.status() == WL_CONNECTED ? "sta" : "disconnected";
        network["ssid"] = WiFi.SSID();
        network["ip"] = WiFi.localIP().toString();
        network["rssi"] = WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0;
    }

    doc["ble"]["enabled"] = Config::BLE_CONFIG.enabled;
    doc["ble"]["ready"] = bleReady;
}

void PaymentTerminal::notifyBLE(const String& payload) {
    if (!bleReady || !bleTxChar) return;
    if (bleTxChar->getSubscribedCount() == 0) return;

    const size_t total = payload.length();
    const uint8_t* data = reinterpret_cast<const uint8_t*>(payload.c_str());
    
    for (size_t offset = 0; offset < total; offset += BLE_CHUNK_SIZE) {
        size_t chunk = std::min(BLE_CHUNK_SIZE, total - offset);
        bleTxChar->setValue(data + offset, chunk);
        bleTxChar->notify();
        delay(BLE_CHUNK_DELAY_MS);
    }
}

}  // namespace

PaymentTerminal terminal;

void setup() {
    Serial.begin(115200);
    delay(200);
    terminal.begin();
}

void loop() {
    terminal.loop();
}
