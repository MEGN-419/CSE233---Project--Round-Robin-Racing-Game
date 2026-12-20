#ifndef RACE_H
#define RACE_H
#define MAX_CARS 8
#define ST_READY 1
#define ST_RUNNING 2
#define ST_FINISHED 3
int race_init(int,int,int); void race_destroy(void); void race_set_speed(int,int);
int race_count(void); int race_get_finish_line(void); int race_get_quantum(void);
int race_get_cycle(void); int race_get_current_turn(void); int race_get_finished_count(void);
int race_get_sim_time(void); int race_is_over(void); const char *race_get_name(int);
int race_get_position(int); int race_get_speed(int); int race_get_state(int);
int race_get_waiting_time(int); int race_get_turns(int); int race_get_finish_time(int);
int race_get_finish_order(int); int race_get_weather(void); void race_set_weather(int);
int race_get_last_event(int); int race_get_blocked_turns(int);
int race_next_ready(int); void race_grant_turn(int); void race_wait_turn_done(void);
void race_next_cycle(void); void race_stop(void); int race_wait_turn(int);
int race_move(int); void race_end_turn(int);
#endif
