# Round-Robin Racing Game
## Requirements
GCC and POSIX threads (Linux, macOS, or Windows via WSL).
## Source files
`main.c` starts and joins threads; `race.c/.h` stores shared data and synchronization; `car.c/.h` implements car threads; `scheduler.c/.h` implements Round-Robin; `weather.c/.h` is the independent weather thread; `display.c/.h` prints the track and results.
## Compile
```bash
gcc -D_POSIX_C_SOURCE=200809L -std=c11 -Wall -Wextra -pthread main.c race.c car.c scheduler.c display.c weather.c -o race
```
## Run
```bash
./race
```
Enter car count (3–8), quantum in milliseconds, and finish-line distance. Example: `4`, `300`, `500`.
## Synchronization
A mutex protects shared car positions, statuses, weather, event information, finish order and simulated time. Each car blocks on its own condition variable until its turn is granted. The scheduler blocks on another condition variable until the active car ends its turn. Thus the program avoids busy waiting.
## Bonus
Random obstacles and breakdowns can cancel a turn's movement. Random boosts double movement for a turn. The weather thread periodically changes clear/rain/fog; rain and fog reduce movement. Track output includes progress bars and event labels. Random events may not all appear in one run; repeat the simulation. Use a longer race distance (e.g. 500) to give the weather thread time to update.
## Tests
Try at least three cars; compare different quantum values; verify finished cars are skipped; run repeatedly to observe events; use a long race to observe weather changes; verify normal program exit and thread joining.
