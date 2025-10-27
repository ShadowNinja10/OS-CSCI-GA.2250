# CSCI-GA.2250 — Operating Systems Labs (Fall 2024)

High-level descriptions of each programming lab and the system problem it models.

---

## Lab 1 — Two-Pass Linker

**Problem.** Implement a **two-pass linker** that reads multiple object modules and produces a single memory map by resolving symbol definitions/usages and relocating addresses for a tiny word-addressable machine (512 words). Input is tokenized (symbols, integers, mode chars `M/A/R/I/E`) and each module contains a **definition list**, **use list**, and **program text**. The opcode is the high digit of a 4-digit instruction, the operand is the low three digits. The linker must compute module base addresses, build a symbol table (absolute addresses), and then relocate/resolve all operands. It must also rigorously detect/report specified errors (duplicate definitions, out-of-range addresses, illegal opcodes/operands, unused/undefined symbols, etc.). The design constraint is **no token buffering** across passes—process one token at a time and perform **Pass 1 (symbol table, bases)** then **Pass 2 (relocation + external resolution)**. :contentReference[oaicite:0]{index=0}

---

## Lab 2 — Scheduler / Dispatcher (DES)

**Problem.** Build a **discrete-event simulation (DES)** of an OS CPU scheduler for single-CPU, single-threaded processes with alternating CPU bursts and I/O bursts. You ingest a list of processes `(AT, TC, CB, IO)` and simulate state transitions (CREATED → READY → RUNNING → BLOCKED → …) by scheduling events in time. Implement multiple scheduling policies—**FCFS, LCFS, SRTF, RR(q), PRIO(q,maxprio), PREPRIO(q,maxprio)**—behind a common interface (e.g., `add_process()`, `get_next_process()`), keeping the event loop and simulation core unified. Generate per-process stats (FT, TT, IT, CW), and summary stats (finishing time, CPU/IO utilization, average turnaround/wait, throughput). Tie-breaking rules and use of a provided random sequence ensure deterministic behavior; round-robin/priority variants use quantum and active/expired run queues as specified. :contentReference[oaicite:1]{index=1}

---

## Lab 3 — Virtual Memory Manager

**Problem.** Simulate a **paged virtual memory system** for multiple processes, each with 64 virtual pages and a set of **VMAs** (range + write-protect + file-mapped flags). On each instruction (`c/r/w/e`) you emulate the hardware/MMU: if the referenced page is not present, trigger a **page fault handler** that validates against VMAs, allocates a frame (from free list or via replacement), and loads content (**ZERO**, **IN/OUT**, **FIN/FOUT**) depending on prior state and file mapping. Maintain **PTE bits** (PRESENT/VALID, REFERENCED, MODIFIED, WRITE_PROTECT, PAGEDOUT) in a compact 32-bit structure and a **frame table** with reverse mappings to owning `(proc, vpage)`. Implement page replacement as pluggable policies over frames: **FIFO, Random, Clock, NRU (Enhanced Second Chance), Aging, Working Set**. Produce optional traces (ops, page tables, frame table) and a summary of counts/costs (e.g., maps, unmaps, ins/outs, zeros, segv/segprot; total cycles). :contentReference[oaicite:2]{index=2}

---

## Lab 4 — I/O Scheduler (Disk Arm Scheduling)

**Problem.** Implement an **I/O scheduler** for disk requests, selecting the next request to minimize head movement according to several classic policies. Each request has `(id, arrival_time, track_number)`; at each decision, choose which pending request the disk head should service given current time and track. Implement and compare:
- **FIFO** — process in arrival order. :contentReference[oaicite:3]{index=3}
- **SSTF** — pick request with **shortest seek** from current head position. :contentReference[oaicite:4]{index=4}
- **LOOK** — sweep in one direction until no further requests, then reverse (within the min/max tracks that have pending requests). :contentReference[oaicite:5]{index=5}
- **CLOOK** — sweep upward; when you pass the max pending track, **wrap to the lowest** pending track and continue. :contentReference[oaicite:6]{index=6}
- **FLOOK** — use **active/add queues** (two-queue LOOK): service from active; when empty, swap with add; maintain current sweep direction. :contentReference[oaicite:7]{index=7}

Track and report typical disk metrics (total time, total head movement, per-request wait/turnaround, max wait, utilization) to compare algorithms. :contentReference[oaicite:8]{index=8}

---
