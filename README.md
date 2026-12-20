# CSE233 – Round-Robin Racing Game

A terminal-based racing simulation for the Operating Systems project. Each car is a POSIX thread. The main thread runs a Round-Robin scheduler and gives each unfinished car one time quantum per turn.

## Requirements / environment
- C compiler with C11 support (GCC or Clang)
- POSIX threads and condition variables
- Linux, macOS, or Windows through WSL / an MSYS2 environment with pthread support

## Files
- `main.c` – validates input, creates threads, runs the scheduler, joins threads, and prints results.
- `race.c`, `race.h` – shared race state, movement rules, synchronization, random events, and result data.
- `car.c`, `car.h` – one worker thread per car.
- `scheduler.c`, `scheduler.h` – cyclic Round-Robin scheduling.
- `weather.c`, `weather.h` – independent periodic weather thread.
- `display.c`, `display.h` – synchronized terminal output.
- `REPORT_TEMPLATE.md` – project report draft to complete with your team details and actual test evidence.
- `tests/run_tests.sh` – repeatable smoke-test runs.

## Compile
Run this command from the project directory:

```bash
gcc -D_POSIX_C_SOURCE=200809L -std=c11 -Wall -Wextra -Wpedantic -pthread main.c race.c car.c scheduler.c display.c weather.c -o race
```

## Run

```bash
./race
```

Enter:
1. Number of cars (3–8)
2. Time quantum in **milliseconds**
3. Finish-line distance in movement units

Example input: `4`, `300`, `100`.

## Scheduling and movement
The main thread scans car IDs cyclically. Finished cars are skipped. It signals one eligible car, then waits on a condition variable until that car ends its turn. A car cannot move unless its ID is the active turn. The car sleeps for the configured quantum and then applies its movement. The base movement is `speed × quantum / 100`, with a minimum movement of one unit before weather/event effects. The simulation clock advances by one quantum after each scheduled turn.

The displayed cycle increments when the cyclic scan wraps past the final car ID. The turn counter increments for every actual car turn, including turns after some cars have finished.

## Shared data and synchronization
The `mutex` in `race.c` protects positions, speeds, states, finish order, timing, turn ownership, weather and event values. Each car has a condition variable to wait for its turn; the scheduler uses `scheduler_cond` to wait for the active car to finish. Condition waits use `while` loops to recheck their predicates. The random-number generator is protected by a separate `rng_mutex`, because both car threads and the weather thread can request random values. `display.c` uses an output mutex so weather messages and track/result output do not interleave.

When weather changes, `race_set_weather()` updates the shared weather value and broadcasts the per-car condition variables. Waiting car threads wake and re-check their turn predicate; the new weather is applied when each car next moves.

## Optional bonus features
- Obstacles and breakdowns can block a car for the current turn (zero movement); the event is shown as `BLOCKED` in the track display and the blocked-turn total appears in the results.
- A boost increases movement for **three consecutive car turns**.
- Clear, rain and fog weather conditions apply 100%, 80% and 65% movement multipliers.
- A separate weather thread attempts a weather update every two seconds and notifies waiting car threads.
- The text track shows positions, status, cycle, turn, simulation time and weather.

Random events are probabilistic, so not every event is guaranteed to occur in every run. Weather changes may not be visible in short races.

## Testing
Run the smoke tests from this folder:

```bash
bash tests/run_tests.sh
```

The script compiles the project and runs sample normal-race, different-quantum, and short-finish scenarios. It saves console output under `tests/output/`. These are smoke-test outputs, not a substitute for the team's manual verification and screenshots/recording for the final submission.

For a longer weather test, run the program manually with 3 cars, a 300 ms quantum and a finish distance around 10000. A long race gives the weather thread time to update. For an early-finisher test, use different car speeds (or a short finish distance) and verify that finished cars no longer receive turns.

## Notes
- The program waits for all remaining cars to finish after announcing the winner; it does not stop immediately at the first finish.
- All successfully created car threads are joined. The weather thread is joined if its creation succeeds.
- The weather thread checks the stop flag every 200 ms, so shutdown does not have to wait for a full two-second sleep.
