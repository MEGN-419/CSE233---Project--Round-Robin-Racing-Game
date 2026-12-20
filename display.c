/*
 * CSE233 - Round-Robin Racing Game
 * display.c - all console output for the race.
 *
 * This module reads race information only through the public race_* getters.
 * It does not access the race's private structures or synchronization objects.
 */

#include <stdio.h>
#include <string.h>

#include "display.h"
#include "race.h"

#define TRACK_WIDTH 30

/* Print a progress bar. The displayed position is capped at the finish line. */
static void print_progress_bar(int position, int finish_line)
{
    int filled;
    int i;

    if (finish_line <= 0) {
        printf("[invalid finish line]");
        return;
    }

    if (position < 0)
        position = 0;
    if (position > finish_line)
        position = finish_line;

    filled = (position * TRACK_WIDTH) / finish_line;

    putchar('[');
    for (i = 0; i < TRACK_WIDTH; i++) {
        if (i < filled)
            putchar('=');
        else if (i == filled && filled < TRACK_WIDTH)
            putchar('>');
        else
            putchar(' ');
    }
    putchar(']');
}

/* Return nonzero if this car has already appeared in the finishing order. */
static int car_has_finished(int car_id)
{
    int i;
    int finished_count = race_get_finished_count();

    for (i = 0; i < finished_count; i++) {
        if (race_get_finish_order(i) == car_id)
            return 1;
    }

    return 0;
}

/* Print the initial configuration before the scheduler starts the race. */
void display_config(void)
{
    int i;
    int count = race_count();

    printf("\n");
    printf("============================================================\n");
    printf("                 ROUND-ROBIN RACING GAME\n");
    printf("============================================================\n");
    printf("Number of cars : %d\n", count);
    printf("Finish line    : %d units\n", race_get_finish_line());
    printf("Time quantum   : %d ms\n", race_get_quantum());
    printf("Movement rule  : speed * quantum_ms / 100 (minimum 1 unit)\n");
    printf("------------------------------------------------------------\n");
    printf("%-12s %-15s %-18s\n", "Car", "Base speed", "Initial position");
    printf("------------------------------------------------------------\n");

    for (i = 0; i < count; i++) {
        printf("%-12s %-15d %-18d\n",
               race_get_name(i),
               race_get_speed(i),
               race_get_position(i));
    }

    printf("============================================================\n");
    printf("                    RACE STARTING!\n");
    printf("============================================================\n\n");
}

/* Print the current track, cycle, active turn, and each car's position. */
void display_track(void)
{
    int i;
    int count = race_count();
    int finish_line = race_get_finish_line();
    int current_turn = race_get_current_turn();

    printf("\n------------------------- RACE TRACK ------------------------\n");
    printf("Cycle: %d\n", race_get_cycle());

    if (current_turn >= 0 && current_turn < count)
        printf("Current turn: %s\n", race_get_name(current_turn));
    else
        printf("Current turn: No car is running\n");

    printf("Finish line: %d units\n\n", finish_line);

    for (i = 0; i < count; i++) {
        int position = race_get_position(i);
        const char *status = car_has_finished(i) ? "FINISHED" : "RACING";

        printf("%-8s ", race_get_name(i));
        print_progress_bar(position, finish_line);
        printf(" %d/%d  %s\n", position, finish_line, status);
    }

    printf("--------------------------------------------------------------\n");
}

/* Announce the first car recorded in the finishing order. */
void display_winner(void)
{
    int winner_id;

    if (race_get_finished_count() <= 0) {
        printf("\nNo winner has been recorded yet.\n");
        return;
    }

    winner_id = race_get_finish_order(0);

    if (winner_id < 0 || winner_id >= race_count()) {
        printf("\nWinner information is unavailable.\n");
        return;
    }

    printf("\n");
    printf("============================================================\n");
    printf("                       WE HAVE A WINNER!\n");
    printf("============================================================\n");
    printf("                         %s WINS!\n", race_get_name(winner_id));
    printf("Final position : %d units\n", race_get_position(winner_id));
    printf("Finish time    : %d ms\n", race_get_finish_time(winner_id));
    printf("============================================================\n\n");
}

/* Print finishing order, final positions, a text Gantt chart, and waiting times.
 * Call this after all car threads have finished and have been joined.
 */
void display_results(void)
{
    int i;
    int count = race_count();
    int finished_count = race_get_finished_count();
    int log_count = race_log_count();
    long total_waiting_time = 0;
    double average_waiting_time;

    printf("\n");
    printf("============================================================\n");
    printf("                       FINAL RESULTS\n");
    printf("============================================================\n");

    printf("\nFINISHING ORDER\n");
    printf("------------------------------------------------------------\n");
    printf("%-8s %-12s %-18s %-15s\n",
           "Rank", "Car", "Final position", "Finish time");
    printf("------------------------------------------------------------\n");

    for (i = 0; i < finished_count; i++) {
        int car_id = race_get_finish_order(i);

        if (car_id >= 0 && car_id < count) {
            printf("%-8d %-12s %-18d %-15d ms\n",
                   i + 1,
                   race_get_name(car_id),
                   race_get_position(car_id),
                   race_get_finish_time(car_id));
        }
    }

    if (finished_count == 0)
        printf("No cars have finished.\n");

    printf("\nFINAL CAR SUMMARY\n");
    printf("------------------------------------------------------------\n");
    printf("%-12s %-16s %-16s %-10s\n",
           "Car", "Final position", "Waiting time", "Turns");
    printf("------------------------------------------------------------\n");

    for (i = 0; i < count; i++) {
        int waiting_time = race_get_waiting_time(i);
        int turns = race_get_turns(i);

        if (waiting_time < 0)
            waiting_time = 0;

        total_waiting_time += waiting_time;

        printf("%-12s %-16d %-16d %-10d\n",
               race_get_name(i),
               race_get_position(i),
               waiting_time,
               turns);
    }

    average_waiting_time = (count > 0)
        ? (double) total_waiting_time / count
        : 0.0;

    printf("Average waiting time: %.2f ms\n", average_waiting_time);

    printf("\nROUND-ROBIN GANTT CHART\n");
    printf("------------------------------------------------------------\n");

    if (log_count == 0) {
        printf("No scheduler turns were recorded.\n");
    } else {
        for (i = 0; i < log_count; i++) {
            int car_id = race_log_car(i);
            int start_time = race_log_start(i);
            int end_time = race_log_end(i);

            if (car_id >= 0 && car_id < count) {
                printf("| %-6s %d-%d ms ",
                       race_get_name(car_id), start_time, end_time);
            }
        }
        printf("|\n");

        /* Print the time boundaries beneath the Gantt entries. */
        printf("Start: 0 ms");
        for (i = 0; i < log_count; i++) {
            printf(" -> %d ms", race_log_end(i));
        }
        printf("\n");
    }

    printf("============================================================\n");
}
