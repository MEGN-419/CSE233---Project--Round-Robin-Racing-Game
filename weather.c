/*
 * weather.c - The optional weather update thread.
 * Weather can be CLEAR, RAIN, or FOG. Each condition changes how far a car
 * moves during its turn. This thread changes the weather every two seconds.
 */

#include "weather.h"
#include "race.h"
#include "display.h"

#include <time.h>

void *weather_thread(void *unused)
{
    int old_weather = race_get_weather();
    int new_weather;
    int elapsed;

    /* Sleep in small pieces so the thread can notice race termination
       without having to wait for the full two-second interval. */
    struct timespec pause_time = {0, 200000000L};  /* 200 milliseconds */

    (void) unused;  /* This thread does not need an argument. */

    while (!race_is_over()) {
        /* Ten sleeps of 200 ms make approximately two seconds. */
        for (elapsed = 0; elapsed < 10 && !race_is_over(); elapsed++) {
            nanosleep(&pause_time, NULL);
        }

        if (race_is_over()) {
            break;
        }

        /* Choose one of the three weather values: 0, 1, or 2. */
        new_weather = race_random_range(3);
        race_set_weather(new_weather);

        /* Only print a message when the weather actually changes. */
        if (new_weather != old_weather) {
            display_weather_change(new_weather);
            old_weather = new_weather;
        }
    }

    return NULL;
}
