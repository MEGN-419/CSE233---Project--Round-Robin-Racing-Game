
# CSE233 - Round-Robin Racing Game

A C program for **CSE233 (Operating Systems)** that simulates a car race using threads (`pthread`) and Round-Robin scheduling.

- **University:** Alamein International University
- **Due Date:** 21/12/2026

## Files

```text
round-robin-racing-game/
├── main.c        # Starts the program, creates and joins car threads
├── race.c        # Shared race data and locks (mutex / condition variables)
├── car.c         # Car thread code
├── scheduler.c   # Round-Robin scheduler and dispatcher
├── display.c     # Prints the track, winner, and final results
└── README.md     # Project guide
```

## Setup (Ubuntu)

Install `gcc` if you do not have it yet:

```bash
sudo apt update
sudo apt install gcc
```

## How to Run

1. Clone the repo and enter the folder:
   ```bash
   git clone <repo-url>
   cd <folder-name>
   ```

2. Compile all C files together:
   ```bash
   gcc main.c race.c car.c scheduler.c display.c -pthread -o race_sim
   ```

3. Run the program:
   ```bash
   ./race_sim
   ```

## To Add Later

- [ ] Final `.h` files and command-line arguments
- [ ] Short explanation of the race rules and scheduling
- [ ] Test results and screenshots
- [ ] Team member names and IDs