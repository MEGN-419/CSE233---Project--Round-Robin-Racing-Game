# CSE233 Project Report: Round-Robin Racing Game

**University:** Alamein International University  
**Course:** CSE233 – Operating Systems  
**Project:** Round-Robin Racing Game  
**Team members:** [Add all 4–6 names and IDs]  
**Date:** [Add submission date]

## 1. Introduction
This project simulates a race in which every car is represented by a POSIX thread. The main thread acts as a Round-Robin scheduler and grants one configured time quantum to each unfinished car in cyclic order. The simulation demonstrates thread creation, scheduling, mutual exclusion, condition-variable synchronization and safe thread cleanup.

## 2. Program inputs and initial configuration
The user enters the number of cars (3–8), the time quantum in milliseconds, and the finish-line distance in movement units. Every car starts at position zero and has a unique name and base speed. The program prints the configuration before scheduling begins.

## 3. Thread responsibilities
- **Main thread:** reads and validates input, initializes shared state, creates threads, starts scheduling, joins threads and prints final results.
- **Car threads:** wait until selected by the scheduler, simulate the allocated quantum, update their position through the protected race functions, and signal turn completion.
- **Scheduler (main thread):** scans car IDs cyclically, skips finished cars, grants one turn, and waits until that turn is complete.
- **Weather thread:** periodically selects clear, rain or fog weather, updates shared weather state and notifies car condition variables.

## 4. Round-Robin scheduling algorithm
The scheduler starts scanning at car ID zero. It selects the next car that has not finished, signals that car, and waits for its completion signal. It then resumes scanning at the following ID. Finished cars are skipped. The process continues until all cars have finished. The displayed cycle increments when the scan wraps past the last car ID; the turn number counts each actual scheduled turn.

## 5. Shared variables and synchronization
The shared state includes car positions, speeds, statuses, waiting times, turn counts, finish times/order, current turn, simulation time, cycle/turn counters, weather and event information. A pthread mutex protects these values. Each car has a condition variable on which it blocks until its turn is granted. The scheduler waits on a separate condition variable until the active car signals that its turn has ended. All condition waits re-check their conditions in `while` loops to handle spurious wakeups. A separate mutex protects random-number generation used by multiple threads. Another mutex serializes terminal output.

## 6. Movement rule and optional extensions
Base movement is calculated as `speed × quantum_ms / 100`, with a minimum of one unit. Weather applies a multiplier: clear 100%, rain 80%, and fog 65%. Random obstacles and breakdowns cause zero movement for that turn and increment the blocked-turn count. A random boost doubles movement for three consecutive turns. The separate weather thread attempts an update every two seconds. The text interface displays the track, car states, cycle, turn, simulation time, weather, winner and final results.

## 7. Testing and evidence
Complete this section after running the program. Include the actual input, expected behavior, observed behavior, pass/fail result, and a screenshot or recording for each required case.

| Professor's test case | Input / procedure | Expected result | Actual result | Pass? | Evidence file |
|---|---|---|---|---|---|
| Normal race | At least 3 cars | Turns follow cyclic order | [Fill in] | [ ] | [Screenshot] |
| Different time quantum | Run with two different quantum values | Movement per turn changes | [Fill in] | [ ] | [Screenshot] |
| Car finishes early | Observe a car after it crosses finish line | Finished car is skipped | [Fill in] | [ ] | [Screenshot] |
| Simultaneous access | Repeat multi-threaded runs | Shared state remains consistent | [Fill in] | [ ] | [Output/log] |
| Race termination | Allow every car to finish | Scheduler stops after all finish | [Fill in] | [ ] | [Screenshot] |
| Thread cleanup | Observe normal exit / use a thread checker if available | All created threads are joined or safely terminated | [Fill in] | [ ] | [Output/log] |

The `tests/run_tests.sh` script provides reproducible smoke-test runs and stores their console output in `tests/output/`. The team must still review the outputs and capture screenshots/recording from its own execution environment.

## 8. Conclusion
The project demonstrates Round-Robin scheduling using POSIX threads, shared-state protection with a mutex, condition-variable signaling, completion handling and optional racing events. The final report should be updated with the team's names, execution screenshots and observed test results before submission.
