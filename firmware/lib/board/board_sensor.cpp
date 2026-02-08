#include "board_sensor.h"

static const char* POSITION_LABELS[GRID_ROWS][GRID_COLS] = {
    {"front-left",   "front-center",   "front-right"},
    {"middle-left",  "center",         "middle-right"},
    {"back-left",    "back-center",    "back-right"}
};

BoardSensor::BoardSensor(uint8_t sda_pin, uint8_t scl_pin)
    : _sda_pin(sda_pin), _scl_pin(scl_pin) {
    memset(_grid_state, 0, sizeof(_grid_state));
    for (uint8_t i = 0; i < TOTAL_ZONES; i++) {
        _grid_state[i].row = i / GRID_COLS;
        _grid_state[i].col = i % GRID_COLS;
        _grid_state[i].occupied = false;
        _grid_state[i].block_id = 0;
    }
}

bool BoardSensor::init() {
    Wire.begin(_sda_pin, _scl_pin);
    Wire.setClock(400000);  // 400kHz fast mode

    // Verify primary TCA9548A mux is present (zones 0-7)
    Wire.beginTransmission(MUX_PRIMARY_ADDR);
    uint8_t err = Wire.endTransmission();
    if (err != 0) {
        Serial.printf("[Board] Primary I2C mux not found at 0x%02X (err=%d)\n", MUX_PRIMARY_ADDR, err);
        return false;
    }

    // Verify secondary TCA9548A mux is present (zone 8)
    Wire.beginTransmission(MUX_SECONDARY_ADDR);
    err = Wire.endTransmission();
    if (err != 0) {
        Serial.printf("[Board] Secondary I2C mux not found at 0x%02X (err=%d)\n", MUX_SECONDARY_ADDR, err);
        return false;
    }

    Serial.println("[Board] I2C muxes detected, sensor board ready");
    return true;
}

void BoardSensor::select_mux_channel(uint8_t channel) {
    if (channel >= TOTAL_ZONES) return;

    if (channel < 8) {
        // Zones 0-7: primary mux
        Wire.beginTransmission(MUX_PRIMARY_ADDR);
        Wire.write(1 << channel);
        Wire.endTransmission();
        // Disable secondary mux
        Wire.beginTransmission(MUX_SECONDARY_ADDR);
        Wire.write(0);
        Wire.endTransmission();
    } else {
        // Zone 8: secondary mux, channel 0
        Wire.beginTransmission(MUX_PRIMARY_ADDR);
        Wire.write(0);
        Wire.endTransmission();
        Wire.beginTransmission(MUX_SECONDARY_ADDR);
        Wire.write(1 << (channel - 8));
        Wire.endTransmission();
    }
}

bool BoardSensor::read_zone_nfc(uint8_t zone, uint8_t *block_id) {
    select_mux_channel(zone);
    delayMicroseconds(500);  // Settling time after mux switch

    // Read from the NFC reader on this channel.
    // Each zone has an independent I2C-based PN532 NFC reader,
    // multiplexed through TCA9548A. All readers share the same
    // I2C address (0x24) but are isolated by mux channel selection.
    uint8_t pn532_addr = 0x24;
    Wire.beginTransmission(pn532_addr);
    Wire.write(0x01);  // Command: read UID
    if (Wire.endTransmission() != 0) {
        *block_id = 0;
        return false;
    }

    Wire.requestFrom(pn532_addr, (uint8_t)2);
    if (Wire.available() >= 2) {
        uint8_t status = Wire.read();
        *block_id = Wire.read();
        return (status == 0x01 && *block_id > 0);
    }

    *block_id = 0;
    return false;
}

void BoardSensor::scan_all(GridPosition grid[TOTAL_ZONES]) {
    for (uint8_t i = 0; i < TOTAL_ZONES; i++) {
        uint8_t block_id = 0;
        bool found = read_zone_nfc(i, &block_id);
        _grid_state[i].occupied = found;
        _grid_state[i].block_id = found ? block_id : 0;
    }
    memcpy(grid, _grid_state, sizeof(_grid_state));
}

bool BoardSensor::get_position(uint8_t zone_index, GridPosition *pos) {
    if (zone_index >= TOTAL_ZONES) return false;
    *pos = _grid_state[zone_index];
    return true;
}

const char* position_to_label(uint8_t row, uint8_t col) {
    if (row >= GRID_ROWS || col >= GRID_COLS) return "unknown";
    return POSITION_LABELS[row][col];
}
