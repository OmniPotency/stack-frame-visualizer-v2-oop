# Stack Frame Visualizer V2 (OOP Edition)

**Relic #2 — part of "The Relic of Who I Was"**

A full object-oriented redesign of my earlier Stack Frame Visualizer project. Where the original crammed everything into a single procedural function, this version separates concerns properly — encapsulation, abstraction, inheritance, polymorphism, and composition — while still demonstrating the exact same core concept: how a stack-based buffer overflow can corrupt a function's return address.

This project came out of revisiting first-semester work with second-semester eyes. The paper below documents that process in full — critiquing the original design, walking through OOP principles, and explaining the redesign decision-by-decision, including how it connects to real cybersecurity topics like stack canaries, ASLR, and Return-Oriented Programming (ROP).

## 📄 Files in this repo
- **`sfvisual_oop.cpp`** — the redesigned OOP implementation
- **`HOW_TO_RUN.md`** — full build/run guide, including required compiler flags and troubleshooting
- **`STACK_FRAME_VISUALIZER_RESEARCH_PAPER.pdf`** — the accompanying paper covering the redesign process, OOP concepts applied, and security relevance

## ⚠️ Important
This program intentionally disables stack protection (`-fno-stack-protector`) to demonstrate the overflow — see `HOW_TO_RUN.md` for exact build instructions and safety context. Do not run compiled builds from untrusted sources.

**Supervised by:** Sir Sheikh Qaisar Ayub — Object-Oriented Programming, Air University

---
*Part of the "OmniPotency" journey — starting with where I came from.*
