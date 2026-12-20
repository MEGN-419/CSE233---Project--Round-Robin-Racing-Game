/*
 * scheduler.c - The Round-Robin scheduling algorithm.
 * The scheduler is called by the main thread. It gives one turn to each
 * unfinished car, moving through the car IDs in a circular order.
 */

#include "scheduler.h"
#include "race.h"
#include "display.h"

void run_scheduler(void)
{
    int next = 0;   /* ID from which the next cyclic search should begin. */
    int id;         /* ID of the car selected for the current turn. */

    /* Keep scheduling until every car has crossed the finish line. */
    while (race_get_finished_count() < race_count()) {
        /* Find the next car that is not finished. Finished cars are skipped. */
        id = race_next_ready(next);
        if (id < 0) {
            break;
        }

        /* Give this car permission to run for one time quantum. */
        race_grant_turn(id);

        /* Do not select another car until the current car gives up its turn. */
        race_wait_turn_done();

        /* Print the updated positions after every scheduled turn. */
        display_track();

        /* Continue searching from the car after the one that just ran.
           Modulo makes the order wrap back to car zero at the end. */
        next = (id + 1) % race_count();

        /* The displayed cycle increases when the search wraps around. */
        if (next == 0) {
            race_next_cycle();
        }
    }
}
