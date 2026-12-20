#include "race.h"
#include "car.h"
#include "scheduler.h"
#include "display.h"
#include "weather.h"
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>

int main(void) {
    int n, q, f, i, weather_ok = 0, ids[MAX_CARS];
    pthread_t cars[MAX_CARS], wt;

    srand((unsigned)time(NULL));

    printf("Number of cars (3-%d): ", MAX_CARS);
    if (scanf("%d", &n) != 1) return 1;
    printf("Time quantum in ms (e.g. 300): ");
    if (scanf("%d", &q) != 1) return 1;
    printf("Finish-line distance (e.g. 100): ");
    if (scanf("%d", &f) != 1) return 1;

    if (race_init(n, q, f)) {
        printf("Invalid settings.\n");
        return 1;
    }
    display_config();

    for (i = 0; i < n; i++) {
        ids[i] = i;
        if (pthread_create(&cars[i], NULL, car_thread, &ids[i]) != 0) {
            fprintf(stderr, "Could not create car thread.\n");
            race_stop();
            while (i > 0) pthread_join(cars[--i], NULL);
            race_destroy();
            return 1;
        }
    }

    if (pthread_create(&wt, NULL, weather_thread, NULL) == 0)
        weather_ok = 1;
    else
        fprintf(stderr, "Weather thread unavailable; continuing.\n");

    run_scheduler();
    race_stop();

    for (i = 0; i < n; i++) pthread_join(cars[i], NULL);
    if (weather_ok) pthread_join(wt, NULL);

    display_winner();
    display_results();
    race_destroy();
    return 0;
}