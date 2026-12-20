/*
 * CSE233 - Operating Systems Project
 * Round-Robin Racing Game
 *
 * main.c contains the main() function. It is responsible for starting the
 * program, getting the user's settings, creating the threads, starting the
 * scheduler, and cleaning everything up at the end.
 */

#include "race.h"
#include "car.h"
#include "scheduler.h"
#include "display.h"
#include "weather.h"

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>

int main(void)
{
    int n;                  /* Number of cars selected by the user. */
    int q;                  /* Time quantum, measured in milliseconds. */
    int f;                  /* Distance from the start to the finish line. */
    int i;
    int weather_ok = 0;     /* Becomes 1 if the weather thread is created. */
    int created = 0;        /* Counts car threads that were created correctly. */
    int ids[MAX_CARS];      /* Each car thread receives its own car ID. */

    pthread_t cars[MAX_CARS];
    pthread_t weather_id;

    /* Use a different random sequence each time the program is started. */
    srand((unsigned int) time(NULL));

    /* Read the race settings from the user. */
    printf("Number of cars (3-%d): ", MAX_CARS);
    if (scanf("%d", &n) != 1) {
        fprintf(stderr, "Invalid car count.\n");
        return 1;
    }

    printf("Time quantum in milliseconds (e.g. 300): ");
    if (scanf("%d", &q) != 1) {
        fprintf(stderr, "Invalid time quantum.\n");
        return 1;
    }

    printf("Finish-line distance (e.g. 100): ");
    if (scanf("%d", &f) != 1) {
        fprintf(stderr, "Invalid finish distance.\n");
        return 1;
    }

    /* race_init() checks the values and prepares the shared race data. */
    if (race_init(n, q, f) != 0) {
        fprintf(stderr,
                "Invalid settings: cars must be 3-%d; quantum and finish distance must be positive.\n",
                MAX_CARS);
        return 1;
    }

    /* Show the cars, their speeds, and the selected race settings. */
    display_config();

    /* Create one separate thread for every car in the race. */
    for (i = 0; i < n; i++) {
        ids[i] = i;

        /* The address of ids[i] is passed so each thread gets its own ID. */
        if (pthread_create(&cars[i], NULL, car_thread, &ids[i]) != 0) {
            fprintf(stderr, "Could not create car thread %d. Stopping safely.\n", i);

            /* Wake up any car threads that may already be waiting. */
            race_stop();

            /* Join only the threads that were successfully created. */
            while (created > 0) {
                pthread_join(cars[--created], NULL);
            }

            race_destroy();
            return 1;
        }

        created++;
    }

    /* The weather thread is an optional bonus feature. The race can still
       run if the system cannot create this extra thread. */
    if (pthread_create(&weather_id, NULL, weather_thread, NULL) == 0) {
        weather_ok = 1;
    } else {
        fprintf(stderr,
                "Weather thread unavailable; continuing without dynamic weather.\n");
    }

    /* The main thread now acts as the Round-Robin scheduler. */
    run_scheduler();

    /* Tell all waiting threads that the race is over. */
    race_stop();

    /* Wait for every car thread to finish before printing the final results. */
    for (i = 0; i < created; i++) {
        pthread_join(cars[i], NULL);
    }

    /* Join the weather thread too, but only if it was created successfully. */
    if (weather_ok) {
        pthread_join(weather_id, NULL);
    }

    /* Print the winner first, followed by the complete finishing results. */
    display_winner();
    display_results();

    /* Release the condition variables and other race resources. */
    race_destroy();

    return 0;
}
