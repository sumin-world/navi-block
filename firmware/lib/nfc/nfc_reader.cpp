#include "nfc_reader.h"

// Pre-registered NFC tag UIDs mapped to block IDs 1-6.
// Replace these with actual tag UIDs after provisioning.
const uint8_t NFCReader::KNOWN_UIDS[MAX_BLOCKS][NFC_TAG_ID_LENGTH] = {
    {0x04, 0xA1, 0xB2, 0xC3, 0x00, 0x00, 0x00},  // Block 1
    {0x04, 0xD4, 0xE5, 0xF6, 0x00, 0x00, 0x00},  // Block 2
    {0x04, 0x11, 0x22, 0x33, 0x00, 0x00, 0x00},  // Block 3
    {0x04, 0x44, 0x55, 0x66, 0x00, 0x00, 0x00},  // Block 4
    {0x04, 0x77, 0x88, 0x99, 0x00, 0x00, 0x00},  // Block 5
    {0x04, 0xAA, 0xBB, 0xCC, 0x00, 0x00, 0x00},  // Block 6
};

NFCReader::NFCReader(uint8_t ss_pin, uint8_t rst_pin)
    : _mfrc522(ss_pin, rst_pin), _ss_pin(ss_pin), _rst_pin(rst_pin) {}

bool NFCReader::init() {
    SPI.begin();
    _mfrc522.PCD_Init();
    delay(10);

    byte version = _mfrc522.PCD_ReadRegister(MFRC522::VersionReg);
    if (version == 0x00 || version == 0xFF) {
        Serial.println("[NFC] Reader not detected");
        return false;
    }
    Serial.printf("[NFC] MFRC522 firmware version: 0x%02X\n", version);
    return true;
}

bool NFCReader::poll(BlockInfo *out_block) {
    if (!_mfrc522.PICC_IsNewCardPresent()) {
        return false;
    }
    if (!_mfrc522.PICC_ReadCardSerial()) {
        return false;
    }

    out_block->uid_length = _mfrc522.uid.size;
    memcpy(out_block->uid, _mfrc522.uid.uidByte, out_block->uid_length);
    out_block->block_id = resolve_block_id(out_block->uid, out_block->uid_length);
    out_block->detected = (out_block->block_id != 0);
    out_block->last_seen_ms = millis();

    _mfrc522.PICC_HaltA();
    _mfrc522.PCD_StopCrypto1();

    return out_block->detected;
}

void NFCReader::reset() {
    _mfrc522.PCD_Reset();
    _mfrc522.PCD_Init();
}

uint8_t NFCReader::resolve_block_id(uint8_t *uid, uint8_t length) {
    if (length != NFC_TAG_ID_LENGTH) {
        return 0;  // Only 7-byte UIDs (NTAG213/215) are supported
    }
    for (uint8_t i = 0; i < MAX_BLOCKS; i++) {
        bool match = true;
        for (uint8_t j = 0; j < NFC_TAG_ID_LENGTH; j++) {
            if (uid[j] != KNOWN_UIDS[i][j]) {
                match = false;
                break;
            }
        }
        if (match) {
            return i + 1;  // Block IDs are 1-indexed
        }
    }
    return 0;  // Unknown tag
}
