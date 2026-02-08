# NaviBlock System Architecture

## Overview

NaviBlock is a multi-component system with three primary subsystems communicating through well-defined interfaces.

## Subsystem Diagram

```
┌─────────────────────────────────────────────────────────────────┐
│                        Mobile App (Frontend)                     │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐  ┌────────────────┐  │
│  │  Home    │  │ Practice │  │ Curriculum│  │   Chatbot      │  │
│  │  Screen  │  │  Screen  │  │  Screen   │  │   (AI Assist.) │  │
│  └──────────┘  └─────┬────┘  └──────────┘  └───────┬────────┘  │
│                      │                              │            │
│                      │ BLE                    HTTPS (REST)       │
└──────────────────────┼──────────────────────────────┼────────────┘
                       │                              │
┌──────────────────────┼─────────┐  ┌─────────────────┼────────────┐
│     Hardware Layer   │         │  │   AI Backend     │            │
│  ┌───────────────────▼──────┐  │  │  ┌──────────────▼─────────┐  │
│  │  ESP32 Main Controller   │  │  │  │  RAG Pipeline          │  │
│  │  - BLE Server            │  │  │  │  - FAISS Vector Store  │  │
│  │  - Grid Scan Loop        │  │  │  │  - GPT-4 LLM           │  │
│  │  - Buzzer/LED Feedback   │  │  │  │  - TTS (pyttsx3)       │  │
│  └─────────┬────────────────┘  │  │  └────────────────────────┘  │
│            │ I2C (TCA9548A x2)  │  │                               │
│  ┌─────────▼────────────────┐  │  └───────────────────────────────┘
│  │  3x3 NFC Sensor Grid    │  │
│  │  - 9 NFC readers (PN532)│  │
│  │  - I2C multiplexed      │  │
│  └──────────────────────────┘  │
└────────────────────────────────┘
```

## Data Flow

### Exercise Mode

1. User places NFC block on sensor board.
2. ESP32 scans all 9 grid zones via I2C-multiplexed NFC readers (200ms cycle).
3. On state change, ESP32 serializes grid state to JSON.
4. JSON payload sent to app via BLE notification.
5. App compares placement against current exercise target.
6. App sends feedback command (correct/incorrect buzzer pattern) back via BLE write.
7. App plays TTS instruction for next placement.

### Chatbot Mode

1. User activates chatbot via app.
2. User query sent to AI backend via HTTPS.
3. Query embedded and matched against FAISS index (top-3 retrieval).
4. Retrieved context + system prompt + query sent to GPT-4.
5. Response returned to app and played via TTS.

## Communication Protocols

| Interface | Protocol | Data Format | Frequency |
|-----------|----------|-------------|-----------|
| ESP32 <-> NFC Readers | I2C (400kHz) via TCA9548A mux x2 | Raw bytes | 200ms poll |
| ESP32 <-> App | BLE 4.2 (GATT) | JSON | On change |
| App <-> AI Backend | HTTPS REST | JSON | On demand |

## BLE GATT Profile

**Service UUID**: `4fafc201-1fb5-459e-8fcc-c5c9c331914b`

| Characteristic | UUID | Properties | Description |
|---------------|------|------------|-------------|
| Grid State | `beb5483e-36e1-4688-b7f5-ea07361b26a8` | Read, Notify | Current block positions as JSON |
| Command | `d1a7a81e-45c2-4f8a-9b1c-0e3f7a6b8c2d` | Write | Commands from app (reset, buzz, feedback) |

### Grid State JSON Schema

```json
{
  "blocks": [
    {
      "id": 1,
      "row": 0,
      "col": 2,
      "pos": "front-right"
    }
  ],
  "ts": 123456789
}
```

### Command JSON Schema

```json
{
  "cmd": "buzz",
  "freq_hz": 880,
  "duration_ms": 150
}
```

```json
{
  "cmd": "feedback",
  "correct": true
}
```
