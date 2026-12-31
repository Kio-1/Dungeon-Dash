# Dungeon Dash

A 2D terminal-based C++ maze game featuring 19 levels, teleporter puzzles, hazards, and real-time timers.

## Features
- **19 Levels** with increasing difficulty and custom ASCII layouts.
- **OOP Design** with `Player` and `Dev` modes using inheritance and polymorphism.
- **Teleporter System** powered by nested `std::map` coordinate mappings.
- **Flicker-Free Rendering** using ANSI escape codes, `_getch()` input, and Windows API window maximization.

## How to Build & Run (Windows / MinGW)
```bash
g++ game.cpp -o game.exe -static -static-libgcc -static-libstdc++
./game.exe

## Controls
W / A / S / D — Move

Avoid X traps, step on T to teleport, and reach E to exit.