#ifndef DISPLAY_H
#define DISPLAY_H

/*
 * CSE233 - Round-Robin Racing Game
 * Display module interface.
 *
 * These functions only read race information through the race_* getters.
 * They do not modify race data or control threads.
 */

void display_config(void);
void display_track(void);
void display_winner(void);
void display_results(void);

#endif /* DISPLAY_H */
