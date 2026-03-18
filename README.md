# C Memory Manager

A custom dynamic memory allocator implemented in C, demonstrating low-level systems programming concepts and manual memory management.

## Overview
This project implements a heap-based memory manager similar to `malloc` and `free`. It handles allocation, deallocation, and resizing of memory blocks while maintaining heap consistency and efficiency.

The allocator is built using low-level pointer manipulation and custom block metadata structures.

## Features
- Custom `umalloc` (malloc-style allocation)
- `ufree` for releasing memory
- Block splitting and heap extension
- Free list management with size-based bins
- Heap consistency checking utilities
- Performance and correctness testing support

## Key Concepts
- Manual memory management
- Pointer arithmetic
- Memory alignment
- Free list design
- Fragmentation handling
- Systems-level debugging

## Project Structure
Typical components include:
- `umalloc.c` — core allocator logic
- `check_heap.c` — heap validation utilities
- `driver.py` or test drivers — correctness & performance testing
- supporting headers and utilities

## Build & Run

Compile (if Makefile exists):
```bash
make
