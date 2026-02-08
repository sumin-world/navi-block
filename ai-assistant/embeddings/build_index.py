"""Build and persist a FAISS vector index from spatial cognition training documents.

Training documents are plain text or markdown files placed in the data/ directory.
Each file is chunked, embedded via OpenAI, and stored in a local FAISS index.

Usage:
    python build_index.py --data-dir ./data --index-dir ./index
"""

import argparse
import os
import sys

from langchain_community.document_loaders import DirectoryLoader, TextLoader
from langchain.text_splitter import RecursiveCharacterTextSplitter
from langchain_openai import OpenAIEmbeddings
from langchain_community.vectorstores import FAISS


def load_documents(data_dir: str):
    """Load all .txt and .md files from the data directory."""
    docs = []
    for ext in ["**/*.txt", "**/*.md"]:
        loader = DirectoryLoader(
            data_dir,
            glob=ext,
            loader_cls=TextLoader,
            loader_kwargs={"encoding": "utf-8"},
            show_progress=True,
        )
        docs.extend(loader.load())
    if not docs:
        print(f"[build_index] No documents found in {data_dir}", file=sys.stderr)
        sys.exit(1)
    print(f"[build_index] Loaded {len(docs)} document(s)")
    return docs


def chunk_documents(docs, chunk_size: int = 500, chunk_overlap: int = 80):
    """Split documents into overlapping chunks for embedding."""
    splitter = RecursiveCharacterTextSplitter(
        chunk_size=chunk_size,
        chunk_overlap=chunk_overlap,
        separators=["\n\n", "\n", ". ", " ", ""],
    )
    chunks = splitter.split_documents(docs)
    print(f"[build_index] Split into {len(chunks)} chunk(s)")
    return chunks


def build_index(chunks, index_dir: str):
    """Embed chunks and persist FAISS index to disk."""
    embedding = OpenAIEmbeddings(model="text-embedding-3-small")
    vector_db = FAISS.from_documents(chunks, embedding)
    vector_db.save_local(index_dir)
    print(f"[build_index] Index saved to {index_dir}")
    return vector_db


def main():
    parser = argparse.ArgumentParser(description="Build FAISS index for NaviBlock RAG")
    parser.add_argument("--data-dir", default="./data", help="Directory containing training docs")
    parser.add_argument("--index-dir", default="./index", help="Output directory for FAISS index")
    parser.add_argument("--chunk-size", type=int, default=500)
    parser.add_argument("--chunk-overlap", type=int, default=80)
    args = parser.parse_args()

    if not os.path.isdir(args.data_dir):
        print(f"[build_index] Data directory not found: {args.data_dir}", file=sys.stderr)
        sys.exit(1)

    docs = load_documents(args.data_dir)
    chunks = chunk_documents(docs, args.chunk_size, args.chunk_overlap)
    build_index(chunks, args.index_dir)


if __name__ == "__main__":
    main()
