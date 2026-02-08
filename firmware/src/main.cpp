#include <Arduino.h>
#include <ArduinoJson.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include "nfc_reader.h"
#include "board_sensor.h"

// --- Pin Definitions ---
#define NFC_SS_PIN   5
#define NFC_RST_PIN  4
#define I2C_SDA_PIN  21
#define I2C_SCL_PIN  22
#define BUZZER_PIN   25
#define LED_PIN      2

// --- BLE UUIDs ---
#define SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define GRID_STATE_UUID     "beb5483e-36e1-4688-b7f5-ea07361b26a8"
#define COMMAND_UUID        "d1a7a81e-45c2-4f8a-9b1c-0e3f7a6b8c2d"

// --- Scan Interval ---
#define SCAN_INTERVAL_MS 200

// --- Forward Declarations ---
void play_placement_feedback(bool correct);
void setup_ble();
void serialize_grid_state(GridPosition grid[TOTAL_ZONES], char *buf, size_t buf_size);
bool grid_changed(GridPosition *a, GridPosition *b);

// --- Global Objects ---
NFCReader nfc_reader(NFC_SS_PIN, NFC_RST_PIN);
BoardSensor board_sensor(I2C_SDA_PIN, I2C_SCL_PIN);
BLECharacteristic *grid_state_char = nullptr;
BLECharacteristic *command_char = nullptr;

bool ble_connected = false;
unsigned long last_scan_ms = 0;
GridPosition current_grid[TOTAL_ZONES];
GridPosition previous_grid[TOTAL_ZONES];

// --- BLE Callbacks ---
class ServerCallbacks : public BLEServerCallbacks {
    void onConnect(BLEServer *server) override {
        ble_connected = true;
        Serial.println("[BLE] Client connected");
    }

    void onDisconnect(BLEServer *server) override {
        ble_connected = false;
        Serial.println("[BLE] Client disconnected");
        BLEDevice::startAdvertising();
    }
};

class CommandCallbacks : public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *characteristic) override {
        std::string value = characteristic->getValue();
        if (value.empty()) return;

        StaticJsonDocument<256> doc;
        DeserializationError err = deserializeJson(doc, value.c_str());
        if (err) {
            Serial.printf("[CMD] JSON parse error: %s\n", err.c_str());
            return;
        }

        const char *cmd = doc["cmd"];
        if (!cmd) {
            Serial.println("[CMD] Missing 'cmd' field");
            return;
        }
        if (strcmp(cmd, "reset") == 0) {
            nfc_reader.reset();
            Serial.println("[CMD] NFC reader reset");
        } else if (strcmp(cmd, "buzz") == 0) {
            uint16_t duration = doc["duration_ms"] | 200;
            uint16_t freq = doc["freq_hz"] | 1000;
            tone(BUZZER_PIN, freq, duration);
        } else if (strcmp(cmd, "feedback") == 0) {
            bool correct = doc["correct"] | false;
            play_placement_feedback(correct);
        }
    }
};

// --- BLE Setup ---
void setup_ble() {
    BLEDevice::init("NaviBlock");
    BLEServer *server = BLEDevice::createServer();
    server->setCallbacks(new ServerCallbacks());

    BLEService *service = server->createService(SERVICE_UUID);

    grid_state_char = service->createCharacteristic(
        GRID_STATE_UUID,
        BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY
    );
    grid_state_char->addDescriptor(new BLE2902());

    command_char = service->createCharacteristic(
        COMMAND_UUID,
        BLECharacteristic::PROPERTY_WRITE
    );
    command_char->setCallbacks(new CommandCallbacks());

    service->start();

    BLEAdvertising *advertising = BLEDevice::getAdvertising();
    advertising->addServiceUUID(SERVICE_UUID);
    advertising->setScanResponse(true);
    advertising->setMinPreferred(0x06);
    BLEDevice::startAdvertising();

    Serial.println("[BLE] Advertising started");
}

// --- Grid State Serialization ---
void serialize_grid_state(GridPosition grid[TOTAL_ZONES], char *buf, size_t buf_size) {
    StaticJsonDocument<512> doc;
    JsonArray blocks = doc.createNestedArray("blocks");

    for (uint8_t i = 0; i < TOTAL_ZONES; i++) {
        if (!grid[i].occupied) continue;
        JsonObject block = blocks.createNestedObject();
        block["id"] = grid[i].block_id;
        block["row"] = grid[i].row;
        block["col"] = grid[i].col;
        block["pos"] = position_to_label(grid[i].row, grid[i].col);
    }

    doc["ts"] = millis();
    serializeJson(doc, buf, buf_size);
}

// --- Change Detection ---
bool grid_changed(GridPosition *a, GridPosition *b) {
    for (uint8_t i = 0; i < TOTAL_ZONES; i++) {
        if (a[i].occupied != b[i].occupied || a[i].block_id != b[i].block_id) {
            return true;
        }
    }
    return false;
}

// --- Feedback ---
void play_placement_feedback(bool correct) {
    if (correct) {
        tone(BUZZER_PIN, 880, 150);
        delay(160);
        tone(BUZZER_PIN, 1100, 150);
    } else {
        tone(BUZZER_PIN, 300, 400);
    }
}

// --- Main ---
void setup() {
    Serial.begin(115200);
    Serial.println("\n[NaviBlock] Initializing...");

    pinMode(BUZZER_PIN, OUTPUT);
    pinMode(LED_PIN, OUTPUT);

    if (!nfc_reader.init()) {
        Serial.println("[NaviBlock] NFC init failed, halting");
        while (true) { delay(1000); }
    }

    if (!board_sensor.init()) {
        Serial.println("[NaviBlock] Board sensor init failed, halting");
        while (true) { delay(1000); }
    }

    memset(current_grid, 0, sizeof(current_grid));
    memset(previous_grid, 0, sizeof(previous_grid));

    setup_ble();

    digitalWrite(LED_PIN, HIGH);
    Serial.println("[NaviBlock] Ready");
}

void loop() {
    unsigned long now = millis();
    if (now - last_scan_ms < SCAN_INTERVAL_MS) return;
    last_scan_ms = now;

    memcpy(previous_grid, current_grid, sizeof(current_grid));
    board_sensor.scan_all(current_grid);

    if (grid_changed(current_grid, previous_grid)) {
        Serial.println("[NaviBlock] Grid state changed");

        char json_buf[512];
        serialize_grid_state(current_grid, json_buf, sizeof(json_buf));
        Serial.printf("[NaviBlock] %s\n", json_buf);

        if (ble_connected && grid_state_char != nullptr) {
            grid_state_char->setValue((uint8_t *)json_buf, strlen(json_buf));
            grid_state_char->notify();
        }
    }
}
