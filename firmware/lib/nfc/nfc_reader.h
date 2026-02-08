#ifndef NFC_READER_H
#define NFC_READER_H

#include <Arduino.h>
#include <SPI.h>
#include <MFRC522.h>

#define MAX_BLOCKS 6
#define NFC_TAG_ID_LENGTH 7

struct BlockInfo {
    uint8_t block_id;
    uint8_t uid[NFC_TAG_ID_LENGTH];
    uint8_t uid_length;
    bool detected;
    unsigned long last_seen_ms;
};

class NFCReader {
public:
    NFCReader(uint8_t ss_pin, uint8_t rst_pin);
    bool init();
    bool poll(BlockInfo *out_block);
    void reset();

private:
    MFRC522 _mfrc522;
    uint8_t _ss_pin;
    uint8_t _rst_pin;
    uint8_t resolve_block_id(uint8_t *uid, uint8_t length);
    static const uint8_t KNOWN_UIDS[MAX_BLOCKS][NFC_TAG_ID_LENGTH];
};

#endif
