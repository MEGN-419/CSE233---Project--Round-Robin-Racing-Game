/*
 * race.h - Shared declarations used by the race, car, scheduler and display
 * files. The actual shared variables are kept private inside race.c.
 */

#ifndef RACE_H
#define RACE_H

#define MAX_CARS 8

/* Possible states for a car during the race. */
#define ST_READY    1
#define ST_RUNNING  2
#define ST_FINISHED 3
#define ST_BLOCKED  4

/* Setup and cleanup. */
int race_init(int number_of_cars, int quantum_ms, int finish_distance);
void race_destroy(void);

/* Read-only information about the race and its cars. */
int race_count(void);
int race_get_finish_line(void);
int race_get_quantum(void);
int race_get_cycle(void);
int race_get_turn_number(void);
int race_get_current_turn(void);
int race_get_finished_count(void);
int race_get_sim_time(void);
int race_is_over(void);
const char *race_get_name(int id);
int race_get_position(int id);
int race_get_speed(int id);
int race_get_state(int id);
int race_get_waiting_time(int id);
int race_get_turns(int id);
int race_get_finish_time(int id);
int race_get_finish_order(int place);
int race_get_weather(void);
int race_get_weather_version(void);
int race_get_last_event(int id);
int race_get_blocked_turns(int id);

/* Functions that change shared race information. */
void race_set_speed(int id, int speed);
void race_set_weather(int weather);
int race_random_range(int upper_limit);

/* Functions used by the Round-Robin scheduler. */
int race_next_ready(int start_id);
void race_grant_turn(int id);
void race_wait_turn_done(void);
void race_next_cycle(void);
void race_stop(void);

/* Functions used by the individual car threads. */
int race_wait_turn(int id);
int race_move(int id);
void race_end_turn(int id);

#endif
