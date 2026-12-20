/*
 * race.c - Main shared data and race operations.
 *
 * This file is the center of the program. It stores information about all
 * cars and controls which car is allowed to move. Since several threads use
 * this information, a mutex is used whenever shared values are read or
 * changed. Condition variables are used so threads can wait instead of
 * continuously checking whether it is their turn.
 */

#include "race.h"

#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define MAX_LOG 4096
#define BOOST_TURNS 3

/* This structure stores the information that belongs to one car. */
typedef struct {
    char name[20];
    int position;
    int speed;
    int state;
    int waiting_time;
    int last_end;
    int turns;
    int finish_time;
    int blocked_turns;
    int last_event;
    int boost_turns;
} Car;

/* Shared race information. These variables are only accessed while the
   main race mutex is locked, except for the constant speed list. */
static Car cars[MAX_CARS];
static int n_cars;
static int quantum;
static int finish_line;
static int current_turn = -1;
static int turn_done;
static int cycle_no = 1;
static int turn_number;
static int race_over;
static int sim_time;
static int finished_count;
static int finish_order[MAX_CARS];
static int weather;
static int weather_version;

/* A small log stores which car used each turn and the simulated start/end
   times. It is kept for possible testing and reporting. */
static int log_car[MAX_LOG];
static int log_start[MAX_LOG];
static int log_end[MAX_LOG];
static int log_count;
static int log_open = -1;

/* The main mutex protects the shared race information. */
static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

/* rand() is shared by the whole C program, so protect its use separately. */
static pthread_mutex_t rng_mutex = PTHREAD_MUTEX_INITIALIZER;

/* Each car has its own condition variable. The scheduler has one too. */
static pthread_cond_t car_cond[MAX_CARS];
static pthread_cond_t scheduler_cond = PTHREAD_COND_INITIALIZER;

/* Different base speeds make the race less predictable. */
static const int speeds[MAX_CARS] = {6, 8, 5, 7, 9, 4, 10, 6};

/* Helper function: safely read one integer from the shared race data. */
static int getv(int *value)
{
    int result;

    pthread_mutex_lock(&mutex);
    result = *value;
    pthread_mutex_unlock(&mutex);

    return result;
}

/* Return a random number from 0 up to (but not including) upper_limit. */
int race_random_range(int upper_limit)
{
    int value;

    if (upper_limit <= 0) {
        return 0;
    }

    pthread_mutex_lock(&rng_mutex);
    value = rand() % upper_limit;
    pthread_mutex_unlock(&rng_mutex);

    return value;
}

/* Set up the cars and initialize their condition variables. */
int race_init(int n, int q, int f)
{
    int i;

    /* Reject settings that would make the race invalid. */
    if (n < 3 || n > MAX_CARS || q <= 0 || f <= 0) {
        return -1;
    }

    pthread_mutex_lock(&mutex);

    n_cars = n;
    quantum = q;
    finish_line = f;
    current_turn = -1;
    turn_done = 0;
    cycle_no = 1;
    turn_number = 0;
    race_over = 0;
    sim_time = 0;
    finished_count = 0;
    log_count = 0;
    log_open = -1;
    weather = 0;              /* 0 means clear weather. */
    weather_version = 0;

    for (i = 0; i < n; i++) {
        /* Clear all previous values before setting up this car. */
        memset(&cars[i], 0, sizeof(Car));

        snprintf(cars[i].name, sizeof(cars[i].name), "Car %c", 'A' + i);
        cars[i].speed = speeds[i];
        cars[i].state = ST_READY;
        finish_order[i] = -1;

        pthread_cond_init(&car_cond[i], NULL);
    }

    pthread_mutex_unlock(&mutex);
    return 0;
}

/* Destroy the condition variables after all threads have been joined. */
void race_destroy(void)
{
    int i;

    for (i = 0; i < n_cars; i++) {
        pthread_cond_destroy(&car_cond[i]);
    }

    pthread_cond_destroy(&scheduler_cond);
}

/* Change a car's speed. This is available if the program is extended later. */
void race_set_speed(int id, int speed)
{
    if (id < 0 || id >= n_cars || speed <= 0) {
        return;
    }

    pthread_mutex_lock(&mutex);
    cars[id].speed = speed;
    pthread_mutex_unlock(&mutex);
}

/* The following functions return shared values using the safe helper above. */
int race_count(void)             { return getv(&n_cars); }
int race_get_finish_line(void)   { return getv(&finish_line); }
int race_get_quantum(void)       { return getv(&quantum); }
int race_get_cycle(void)         { return getv(&cycle_no); }
int race_get_turn_number(void)   { return getv(&turn_number); }
int race_get_current_turn(void)  { return getv(&current_turn); }
int race_get_finished_count(void){ return getv(&finished_count); }
int race_get_sim_time(void)      { return getv(&sim_time); }
int race_is_over(void)           { return getv(&race_over); }
int race_get_weather(void)       { return getv(&weather); }
int race_get_weather_version(void) { return getv(&weather_version); }

/* The name does not change after initialization, so it can be returned
   directly. The ID is checked to avoid accessing outside the car array. */
const char *race_get_name(int id)
{
    if (id < 0 || id >= n_cars) {
        return "Unknown";
    }

    return cars[id].name;
}

/* Update the weather and wake car threads so they can re-check their
   waiting condition. The new weather affects a car on its next movement. */
void race_set_weather(int new_weather)
{
    int i;

    if (new_weather < 0 || new_weather > 2) {
        return;
    }

    pthread_mutex_lock(&mutex);

    if (weather != new_weather) {
        weather = new_weather;
        weather_version++;

        for (i = 0; i < n_cars; i++) {
            pthread_cond_broadcast(&car_cond[i]);
        }
    }

    pthread_mutex_unlock(&mutex);
}

/* These small functions keep the display code from accessing the Car
   structure directly. Each value is read while the mutex is locked. */
#define CARGET(function_name, field_name)                 \
    int function_name(int id)                             \
    {                                                     \
        if (id < 0 || id >= n_cars) {                      \
            return -1;                                    \
        }                                                 \
        return getv(&cars[id].field_name);                \
    }

CARGET(race_get_position, position)
CARGET(race_get_speed, speed)
CARGET(race_get_state, state)
CARGET(race_get_waiting_time, waiting_time)
CARGET(race_get_turns, turns)
CARGET(race_get_finish_time, finish_time)
CARGET(race_get_last_event, last_event)
CARGET(race_get_blocked_turns, blocked_turns)

/* Return the car ID that finished in the requested place (0 is first). */
int race_get_finish_order(int place)
{
    int result = -1;

    pthread_mutex_lock(&mutex);
    if (place >= 0 && place < finished_count) {
        result = finish_order[place];
    }
    pthread_mutex_unlock(&mutex);

    return result;
}

/* Search cyclically from start_id and return the next car that is not done. */
int race_next_ready(int start_id)
{
    int k;
    int id;
    int result = -1;

    pthread_mutex_lock(&mutex);

    if (n_cars > 0) {
        start_id = ((start_id % n_cars) + n_cars) % n_cars;

        for (k = 0; k < n_cars; k++) {
            id = (start_id + k) % n_cars;

            if (cars[id].state != ST_FINISHED) {
                result = id;
                break;
            }
        }
    }

    pthread_mutex_unlock(&mutex);
    return result;
}

/* The scheduler calls this when it chooses a car. The signal wakes only
   the selected car because every car waits on its own condition variable. */
void race_grant_turn(int id)
{
    pthread_mutex_lock(&mutex);

    current_turn = id;
    turn_done = 0;
    turn_number++;
    cars[id].state = ST_RUNNING;

    /* Waiting time is the time since this car's previous turn ended. */
    cars[id].waiting_time += sim_time - cars[id].last_end;

    /* Save the start of this turn in the small turn log. */
    if (log_count < MAX_LOG) {
        log_car[log_count] = id;
        log_start[log_count] = sim_time;
        log_end[log_count] = sim_time;
        log_open = log_count;
        log_count++;
    } else {
        log_open = -1;
    }

    pthread_cond_signal(&car_cond[id]);
    pthread_mutex_unlock(&mutex);
}

/* The scheduler blocks here until the car signals that its turn has ended. */
void race_wait_turn_done(void)
{
    pthread_mutex_lock(&mutex);

    /* A while loop is important because condition variables can wake up
       even when the condition we are waiting for is still false. */
    while (!turn_done && !race_over) {
        pthread_cond_wait(&scheduler_cond, &mutex);
    }

    pthread_mutex_unlock(&mutex);
}

/* Increase the displayed cycle number after the scan wraps around. */
void race_next_cycle(void)
{
    pthread_mutex_lock(&mutex);
    cycle_no++;
    pthread_mutex_unlock(&mutex);
}

/* Stop the race and wake every thread that might be waiting on a condition. */
void race_stop(void)
{
    int i;

    pthread_mutex_lock(&mutex);
    race_over = 1;

    for (i = 0; i < n_cars; i++) {
        pthread_cond_broadcast(&car_cond[i]);
    }

    pthread_cond_broadcast(&scheduler_cond);
    pthread_mutex_unlock(&mutex);
}

/* A car thread waits here until current_turn matches its own ID. */
int race_wait_turn(int id)
{
    int allowed;

    pthread_mutex_lock(&mutex);

    while (current_turn != id && !race_over) {
        pthread_cond_wait(&car_cond[id], &mutex);
    }

    allowed = (current_turn == id && !race_over);
    pthread_mutex_unlock(&mutex);

    return allowed;
}

/*
 * Move one car by applying its speed, the time quantum, weather and any
 * random event. Event values used by display.c are:
 * 1 = obstacle, 2 = boost, 3 = breakdown.
 * Weather values are: 0 = clear, 1 = rain, 2 = fog.
 */
int race_move(int id)
{
    int step;
    int roll;
    int weather_percent;
    int result = 0;

    pthread_mutex_lock(&mutex);

    /* Only the car that owns the current turn is allowed to move. */
    if (current_turn != id || race_over) {
        pthread_mutex_unlock(&mutex);
        return -1;
    }

    cars[id].last_event = 0;
    roll = race_random_range(100);

    /* A small chance of hitting an obstacle: the car loses this turn. */
    if (roll < 9) {
        cars[id].last_event = 1;
        cars[id].blocked_turns++;
        cars[id].state = ST_BLOCKED;
        step = 0;
    }
    /* A breakdown also causes the car to lose movement for this turn. */
    else if (roll < 14) {
        cars[id].last_event = 3;
        cars[id].blocked_turns++;
        cars[id].state = ST_BLOCKED;
        step = 0;
    }
    else {
        /* Base movement is speed multiplied by the time quantum. */
        step = cars[id].speed * quantum / 100;
        if (step < 1) {
            step = 1;
        }

        /* Rain and fog slow cars down compared with clear weather. */
        if (weather == 1) {
            weather_percent = 80;
        } else if (weather == 2) {
            weather_percent = 65;
        } else {
            weather_percent = 100;
        }

        step = step * weather_percent / 100;
        if (step < 1) {
            step = 1;
        }

        /* A boost starts a three-turn boost period for this car. */
        if (roll < 29) {
            cars[id].last_event = 2;
            cars[id].boost_turns = BOOST_TURNS;
        }

        /* Apply the boost and reduce the number of boosted turns left. */
        if (cars[id].boost_turns > 0) {
            step *= 2;
            cars[id].boost_turns--;
        }
    }

    cars[id].position += step;

    /* A car finishes as soon as its position reaches or passes the line. */
    if (cars[id].position >= finish_line) {
        cars[id].state = ST_FINISHED;
        cars[id].finish_time = sim_time + quantum;
        finish_order[finished_count] = id;
        finished_count++;
        result = 1;
    }

    pthread_mutex_unlock(&mutex);
    return result;
}

/* The car calls this at the end of its quantum to give control back to the
   scheduler. It also updates the simulated clock and the turn statistics. */
void race_end_turn(int id)
{
    pthread_mutex_lock(&mutex);

    if (current_turn == id) {
        sim_time += quantum;
        cars[id].last_end = sim_time;
        cars[id].turns++;

        /* A blocked car becomes ready again after losing its turn. */
        if (cars[id].state == ST_RUNNING || cars[id].state == ST_BLOCKED) {
            cars[id].state = ST_READY;
        }

        if (log_open >= 0) {
            log_end[log_open] = sim_time;
            log_open = -1;
        }

        /* Mark the turn complete and wake the scheduler. */
        current_turn = -1;
        turn_done = 1;
        pthread_cond_signal(&scheduler_cond);
    }

    pthread_mutex_unlock(&mutex);
}
