# NaviBlock

An AI-powered spatial cognition training system for visually impaired users. NaviBlock combines NFC-tagged physical blocks, a sensor-equipped base board, and real-time voice feedback to enable hands-on spatial learning through tactile and auditory interaction.

Developed as part of **Team NAVI** at Yonsei University's 2025-1 IHEI Workstation program.

## Problem

Over 80% of visually impaired individuals report difficulty with independent mobility, contributing to employment rates as low as 30%. Existing tools such as braille maps, white canes, and navigation apps focus on static information delivery or simple route guidance rather than active spatial cognition training. There is a significant gap in interactive, feedback-driven tools that help users build and internalize spatial awareness.

## Solution

NaviBlock addresses this gap through a multi-sensory learning system:

- **NFC-tagged learning blocks**: Physical cubes embedded with NFC tags that users manipulate on a sensor board.
- **Position-sensing base board**: Detects block placement in real time via sensor integration.
- **Voice-guided exercises**: TTS-based instructions guide users through progressively difficult spatial arrangement tasks (e.g., "Place block 2 to the right and behind block 1").
- **AI assistant**: A RAG-based conversational agent built with GPT-4 and FAISS vector search, trained on spatial cognition educational content to answer user questions in context.
- **Adaptive difficulty**: Scenarios scale in complexity based on user progress.

## Architecture

```
+------------------+       +------------------+       +------------------+
|  NFC Blocks      | ----> |  Sensor Board    | ----> |  ESP32 MCU       |
|  (NTAG215)       |       |  (PN532 x9)      |       |  (BLE + I2C)     |
+------------------+       +------------------+       +--------+---------+
                                                               |
                                                            BLE 4.2
                                                               |
                                                      +--------+---------+
                                                      |  Mobile App      |
                                                      |  (Android/iOS)   |
                                                      +--------+---------+
                                                               |
                                                      +--------+---------+
                                                      |  AI Assistant    |
                                                      |  (GPT-4 + FAISS)|
                                                      +------------------+
```

## Tech Stack

| Layer | Technology |
|-------|-----------|
| Hardware | ESP32, PN532 NFC readers (x9), TCA9548A I2C mux (x2), NFC tags (NTAG215) |
| Firmware | Arduino framework (PlatformIO), I2C/SPI communication |
| AI Backend | Python, OpenAI GPT-4 API, FAISS vector store, LangChain |
| Voice | pyttsx3 (TTS), RAG-based retrieval for contextual responses |
| App | Cross-platform mobile (Android/iOS) |
| Prompt Engineering | System prompt optimized via Clova Studio experimentation |

## AI Assistant Details

The voice assistant uses a Retrieval-Augmented Generation (RAG) pipeline:

1. Educational content on spatial cognition for visually impaired users is chunked and embedded using OpenAI embeddings.
2. Embeddings are indexed in a FAISS vector database for efficient similarity search.
3. On user query, the top-k relevant documents are retrieved and injected into the GPT-4 context window alongside a carefully tuned system prompt.
4. The system prompt enforces a calm, clear, and instructive tone optimized for accessibility, and directs the model to provide concrete spatial references (distances, directions, relative positions).

```python
# Simplified pipeline
from langchain_openai import ChatOpenAI, OpenAIEmbeddings
from langchain_community.vectorstores import FAISS
from langchain.chains import RetrievalQA
from langchain.prompts import PromptTemplate

embedding = OpenAIEmbeddings(model="text-embedding-3-small")
vector_db = FAISS.from_documents(training_docs, embedding)

qa_chain = RetrievalQA.from_chain_type(
    llm=ChatOpenAI(model_name="gpt-4", temperature=0.3),
    retriever=vector_db.as_retriever(search_kwargs={"k": 3}),
    return_source_documents=False,
    chain_type_kwargs={"prompt": prompt_template},
)
```

## App Features

- **Home**: Practice time tracking with daily goals, minimal interface with large touch targets for accessibility.
- **Practice Mode**: Step-by-step spatial arrangement exercises with voice instructions and real-time placement feedback.
- **Review Mode**: Revisit completed exercises and track progress.
- **Curriculum**: Structured learning path with progressive difficulty.
- **Chatbot**: AI assistant for on-demand spatial cognition Q&A.

## Project Status

- [x] Problem definition and user research
- [x] App UI/UX design and layout
- [x] AI assistant (RAG pipeline) implementation
- [x] System prompt optimization
- [x] Hardware component selection (ESP32 + NFC)
- [ ] ESP32-NFC firmware for block position detection
- [ ] App final build (Android/iOS)
- [ ] User testing at visually impaired welfare centers
- [ ] Beta launch (target: August 2025)

## Team

| Member | Role |
|--------|------|
| Suyeon Seo | Team Lead, UI/UX Designer, App Development |
| Eunseo Kang | Data Analyst, Data-driven Insight Generation |
| Dongwan Hong | AI Developer, Prior Art Research |
| Sumin Kim | Product Management, Hardware Product Development |

## Getting Started

### Prerequisites

- [PlatformIO](https://platformio.org/) for firmware development
- Python 3.10+ for the AI assistant
- OpenAI API key

### AI Assistant Setup

```bash
cd ai-assistant
pip install -r requirements.txt

# Build the FAISS vector index from training documents
export OPENAI_API_KEY="your-api-key"
python embeddings/build_index.py --data-dir ./data --index-dir ./index

# Run the assistant
python main.py                # Text mode
python main.py --voice        # With TTS output
```

### Firmware Build

```bash
cd firmware
pio run                       # Compile
pio run --target upload       # Flash to ESP32
pio device monitor            # Serial monitor
```

## Repository Structure

```
navi-block/
├── firmware/                # ESP32 + NFC module firmware (PlatformIO)
│   ├── src/
│   │   └── main.cpp
│   ├── lib/
│   │   ├── nfc/             # NFC reader driver (MFRC522 + PN532)
│   │   └── board/           # Board sensor & I2C mux driver (TCA9548A)
│   └── platformio.ini
├── ai-assistant/            # RAG-based voice assistant
│   ├── data/                # Training documents for embedding
│   ├── embeddings/          # FAISS index builder
│   ├── prompts/             # System prompt for GPT-4
│   ├── main.py
│   └── requirements.txt
├── docs/                    # Design documents
│   └── architecture.md
└── README.md
```

## License

This project was developed as part of Yonsei University's Institute for Higher Education Innovation (IHEI) Workstation program (2025-1). All rights reserved by Team NAVI.
