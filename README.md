# The Last Train 🚆

CS-1002 Programming Fundamentals Semester Project  
**Group Members:** 26i-2530 & 26i-2504

A console-based C++17 rescue game set in a 5-floor, 20-room building. You have to explore the rooms, find the three hidden code digits, unlock the security cabinet, repair Lift 2, rescue the injured passenger and cat, and board the train before your Energy or Time hits zero.

## Folder Structure
- `include/` - Header files (`config.h`, `state.h`, `level.h`, `simulator.h`, `physics.h`, `switches.h`, `logger.h`, `util.h`, `viewer_iface.h`)
- `src/core/` - C++ source files (`main_core.cpp`, `level.cpp`, `simulator.cpp`, `physics.cpp`, `switches.cpp`, `logger.cpp`, `util.cpp`, `viewer_iface_core.cpp`)
- `data/` - Building map (`building.txt`), starting state (`initial-state.txt`), and sample test commands (`test_winning_run.txt`)
- `out/` - Output save file (`savegame.txt`) and end-of-game report (`game_summary.txt`)
- `docs/` - Project diagram, flowchart, and console UI screenshot

## How to Build
Open a terminal in the main project folder and compile with:
```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train