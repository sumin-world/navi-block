#ifndef BOARD_SENSOR_H
#define BOARD_SENSOR_H

#include <Arduino.h>
#include <Wire.h>

// Grid layout: 3x3 sensor zones on the base board.
// Each zone has an NFC antenna multiplexed through a TCA9548A I2C mux.
#define GRID_ROWS 3
#define GRID_COLS 3
#define TOTAL_ZONES (GRID_ROWS * GRID_COLS)

// TCA9548A I2C multiplexer addresses
// Two muxes are used: primary (0x70) handles zones 0-7,
// secondary (0x71) handles zone 8 on its channel 0.
#define MUX_PRIMARY_ADDR  0x70
#define MUX_SECONDARY_ADDR 0x71

struct GridPosition {
    uint8_t row;  // 0-2
    uint8_t col;  // 0-2
    bool occupied;
    uint8_t block_id;  // 0 = empty
};

class BoardSensor {
public:
    BoardSensor(uint8_t sda_pin, uint8_t scl_pin);
    bool init();
    void scan_all(GridPosition grid[TOTAL_ZONES]);
    bool get_position(uint8_t zone_index, GridPosition *pos);
    void select_mux_channel(uint8_t channel);

private:
    uint8_t _sda_pin;
    uint8_t _scl_pin;
    GridPosition _grid_state[TOTAL_ZONES];
    bool read_zone_nfc(uint8_t zone, uint8_t *block_id);
};

// Utility: convert grid position to human-readable spatial description
const char* position_to_label(uint8_t row, uint8_t col);

#endif
