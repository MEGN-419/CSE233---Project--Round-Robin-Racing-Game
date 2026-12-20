# CSE233 Project Report: Round-Robin Racing Game
## Introduction
Each car is represented by a POSIX thread and receives CPU time through a Round-Robin scheduler.
## Thread responsibilities
Main reads input and manages thread lifecycle. Car threads wait for turns and move. The scheduler chooses unfinished cars cyclically. The weather thread periodically changes weather. Display functions print progress and results.
## Scheduling
The scheduler grants one quantum to each unfinished car in cyclic order and waits until the car signals completion. Finished cars are skipped.
## Shared data and synchronization
Positions, speed, state, waiting time, finish order, current turn, cycle, simulated time, weather and event values are shared. A pthread mutex protects them. Per-car condition variables signal turn start; a scheduler condition variable signals turn completion. This prevents busy waiting.
## Bonus features
Random obstacles and breakdowns cause a one-turn loss of movement. Random boosts double movement. A separate weather thread changes clear/rain/fog, which apply different movement multipliers. Text progress bars and event messages visualize the race.
## Testing
Include screenshots and input/output evidence for: normal race, different quantum, early finish, random bonus events, weather changes, and clean thread termination.
## Conclusion
The project demonstrates Round-Robin scheduling, multithreading, mutual exclusion, condition-variable synchronization and safe thread cleanup.
