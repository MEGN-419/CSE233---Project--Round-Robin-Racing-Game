/*
 * display.c - All functions that print information about the race.
 * A separate mutex is used for terminal output because the scheduler and the
 * weather thread can print messages at almost the same time.
 */

#include "display.h"
#include "race.h"

#include <stdio.h>
#include <pthread.h>

/* This mutex prevents two threads from mixing their printed messages. */
static pthread_mutex_t output_mutex = PTHREAD_MUTEX_INITIALIZER;

/* Print a small progress bar. The bar always has 24 characters. */
static void print_progress_bar(int position, int finish_distance)
{
    int i;
    int filled;

    filled = position * 24 / finish_distance;
    if (filled > 24) {
        filled = 24;
    }

    putchar('[');
    for (i = 0; i < 24; i++) {
        if (i < filled) {
            putchar('#');
        } else {
            putchar('-');
        }
    }
    putchar(']');
}

/* Print the selected settings and each car's starting information. */
void display_config(void)
{
    int i;

    pthread_mutex_lock(&output_mutex);

    printf("\n========== ROUND-ROBIN RACING GAME ==========\n");
    printf("Number of cars: %d\n", race_count());
    printf("Finish line:    %d units\n", race_get_finish_line());
    printf("Time quantum:   %d ms\n", race_get_quantum());
    printf("Bonus features: obstacles, boosts, breakdowns and weather\n\n");

    for (i = 0; i < race_count(); i++) {
        printf("%-7s | Base speed: %d | Starting position: 0\n",
               race_get_name(i), race_get_speed(i));
    }

    printf("=============================================\n");
    pthread_mutex_unlock(&output_mutex);
}

/* Print the current track after a car has completed its turn. */
void display_track(void)
{
    int i;
    int state;
    int event;
    int weather = race_get_weather();
    const char *weather_names[] = {"CLEAR", "RAIN", "FOG"};

    pthread_mutex_lock(&output_mutex);

    printf("\nCycle %d | Turn %d | Simulated time: %d ms | Weather: %s\n",
           race_get_cycle(), race_get_turn_number(), race_get_sim_time(),
           weather_names[weather]);

    for (i = 0; i < race_count(); i++) {
        state = race_get_state(i);
        event = race_get_last_event(i);

        printf("%-7s ", race_get_name(i));
        print_progress_bar(race_get_position(i), race_get_finish_line());
        printf(" %3d/%-3d ", race_get_position(i), race_get_finish_line());

        /* Show the car's current state or the event from its last turn. */
        if (state == ST_FINISHED) {
            printf("FINISHED");
        } else if (event == 1) {
            printf("BLOCKED - obstacle");
        } else if (event == 3) {
            printf("BLOCKED - breakdown");
        } else if (state == ST_RUNNING) {
            printf("RUNNING");
        } else {
            printf("READY");
        }

        if (event == 2) {
            printf(" [BOOST]");
        }

        putchar('\n');
    }

    pthread_mutex_unlock(&output_mutex);
}

/* The weather thread calls this when it chooses a different weather type. */
void display_weather_change(int weather)
{
    const char *weather_names[] = {"CLEAR", "RAIN", "FOG"};

    if (weather < 0 || weather > 2) {
        return;
    }

    pthread_mutex_lock(&output_mutex);
    printf("\n[WEATHER THREAD] Weather changed to %s.\n",
           weather_names[weather]);
    pthread_mutex_unlock(&output_mutex);
}

/* The first car in finish_order is the winner. */
void display_winner(void)
{
    int winner_id = race_get_finish_order(0);

    pthread_mutex_lock(&output_mutex);

    if (winner_id >= 0) {
        printf("\n========== WINNER: %s ==========\n",
               race_get_name(winner_id));
        printf("Finished first in %d ms.\n",
               race_get_finish_time(winner_id));
    }

    pthread_mutex_unlock(&output_mutex);
}

/* Print the finishing order and some statistics for every car. */
void display_results(void)
{
    int i;
    int id;
    int total_waiting_time = 0;
    int number_of_cars = race_count();

    pthread_mutex_lock(&output_mutex);

    printf("\n========== FINAL RESULTS ==========\n");

    for (i = 0; i < race_get_finished_count(); i++) {
        id = race_get_finish_order(i);
        printf("%d. %-7s | Position: %d | Finish time: %d ms | Turns: %d\n",
               i + 1, race_get_name(id), race_get_position(id),
               race_get_finish_time(id), race_get_turns(id));
    }

    printf("\nWaiting-time information:\n");
    for (i = 0; i < number_of_cars; i++) {
        total_waiting_time += race_get_waiting_time(i);
        printf("%-7s | Waiting time: %d ms | Blocked turns: %d\n",
               race_get_name(i), race_get_waiting_time(i),
               race_get_blocked_turns(i));
    }

    if (number_of_cars > 0) {
        printf("Average waiting time: %.2f ms\n",
               (double) total_waiting_time / number_of_cars);
    }

    printf("===================================\n");
    pthread_mutex_unlock(&output_mutex);
}
