"""NaviBlock voice assistant with RAG-based spatial cognition guidance.

Architecture:
    User speech -> STT (or text input) -> RAG retrieval -> GPT-4 completion -> TTS output

The assistant retrieves relevant spatial cognition training content from a FAISS
vector store and injects it into the GPT-4 context to produce grounded, accurate
responses about spatial concepts, exercise guidance, and block placement instructions.

Usage:
    python main.py                          # Interactive text mode
    python main.py --voice                  # Voice input/output mode
    python main.py --index-dir ./index      # Custom index path
"""

import argparse
import os
import sys
from typing import Optional

import pyttsx3
from langchain_openai import ChatOpenAI, OpenAIEmbeddings
from langchain_community.vectorstores import FAISS
from langchain.chains import RetrievalQA
from langchain.prompts import PromptTemplate

from prompts.system_prompt import SYSTEM_PROMPT


class VoiceOutput:
    """Text-to-speech output using pyttsx3."""

    def __init__(self, rate: int = 165):
        self.engine = pyttsx3.init()
        self.engine.setProperty("rate", rate)
        voices = self.engine.getProperty("voices")
        # Prefer a female voice if available for warmth
        for voice in voices:
            if "female" in voice.name.lower():
                self.engine.setProperty("voice", voice.id)
                break

    def speak(self, text: str):
        self.engine.say(text)
        self.engine.runAndWait()


def load_vector_db(index_dir: str) -> FAISS:
    """Load a persisted FAISS index from disk."""
    if not os.path.isdir(index_dir):
        print(f"[assistant] Index directory not found: {index_dir}", file=sys.stderr)
        print("[assistant] Run build_index.py first to create the index.", file=sys.stderr)
        sys.exit(1)

    embedding = OpenAIEmbeddings(model="text-embedding-3-small")
    vector_db = FAISS.load_local(index_dir, embedding, allow_dangerous_deserialization=True)
    print(f"[assistant] Loaded vector index from {index_dir}")
    return vector_db


def _build_prompt() -> PromptTemplate:
    """Build a prompt template that injects the system prompt and retrieved context."""
    template = (
        SYSTEM_PROMPT
        + "\n\n"
        + "Use the following retrieved context to help answer the user's question.\n"
        + "Context:\n{context}\n\n"
        + "Question: {question}\n"
        + "Answer:"
    )
    return PromptTemplate(template=template, input_variables=["context", "question"])


def build_qa_chain(vector_db: FAISS, temperature: float = 0.3) -> RetrievalQA:
    """Construct a RetrievalQA chain with GPT-4 and the FAISS retriever."""
    llm = ChatOpenAI(
        model_name="gpt-4",
        temperature=temperature,
    )
    retriever = vector_db.as_retriever(search_kwargs={"k": 3})
    chain = RetrievalQA.from_chain_type(
        llm=llm,
        chain_type="stuff",
        retriever=retriever,
        return_source_documents=False,
        chain_type_kwargs={
            "prompt": _build_prompt(),
        },
    )
    return chain


def run_interactive(chain: RetrievalQA, voice_output: Optional[VoiceOutput]):
    """Main REPL loop for the assistant."""
    print("=" * 60)
    print("NaviBlock Spatial Cognition Assistant")
    print("Type your question or 'quit' to exit.")
    print("=" * 60)

    while True:
        try:
            user_input = input("\n[You] ").strip()
        except (EOFError, KeyboardInterrupt):
            print("\n[assistant] Goodbye.")
            break

        if not user_input:
            continue
        if user_input.lower() in ("quit", "exit", "q"):
            print("[assistant] Goodbye.")
            break

        try:
            result = chain.invoke({"query": user_input})
            answer = result["result"]
        except Exception as e:
            answer = f"An error occurred: {e}"

        print(f"\n[Assistant] {answer}")

        if voice_output is not None:
            voice_output.speak(answer)


def main():
    parser = argparse.ArgumentParser(description="NaviBlock voice assistant")
    parser.add_argument("--index-dir", default="./index", help="FAISS index directory")
    parser.add_argument("--voice", action="store_true", help="Enable TTS voice output")
    parser.add_argument("--temperature", type=float, default=0.3)
    args = parser.parse_args()

    api_key = os.environ.get("OPENAI_API_KEY")
    if not api_key:
        print("[assistant] OPENAI_API_KEY environment variable is required.", file=sys.stderr)
        sys.exit(1)

    vector_db = load_vector_db(args.index_dir)
    chain = build_qa_chain(vector_db, args.temperature)
    voice_output = VoiceOutput() if args.voice else None

    run_interactive(chain, voice_output)


if __name__ == "__main__":
    main()
