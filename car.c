/*
 * car.c - Code that is executed by each car thread.
 * Every car has its own thread, but the car is not allowed to move whenever
 * it wants. It must wait until the scheduler gives it permission.
 */

#include "car.h"
#include "race.h"

#include <time.h>

void *car_thread(void *arg)
{
    /* The argument points to the ID assigned to this car in main.c. */
    int id = *(int *) arg;
    int quantum = race_get_quantum();
    struct timespec turn_time;

    /* Convert milliseconds into the seconds/nanoseconds format used by
       nanosleep(). For example, 1500 ms becomes 1 second and 500 ms. */
    turn_time.tv_sec = quantum / 1000;
    turn_time.tv_nsec = (long) (quantum % 1000) * 1000000L;

    /* race_wait_turn() blocks this thread until the scheduler selects it.
       It returns 0 when the race has been stopped. */
    while (race_wait_turn(id)) {
        /* Simulate the time that this car spends using its time quantum. */
        nanosleep(&turn_time, NULL);

        /* Update the car's position, then tell the scheduler the turn ended. */
        race_move(id);
        race_end_turn(id);
    }

    return NULL;
}
