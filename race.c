/*
 * CSE233 - Round-Robin Racing Game
 * Dispatcher + Scheduler written in the same style as Lab 7:
 *   Car struct (like the PCB), dispatcher(), round_robin_scheduler(),
 *   simulate_race(), and clock-based dispatcher performance measurement.
 *
 * Build:  gcc -Wall -pthread -o race race.c
 * Run:    ./race [num_cars] [finish_line] [quantum] [tick_ms]
 *         defaults: 4 cars, finish line 100, quantum 5, tick 50 ms
 *
 * Quantum is measured in SIMULATION TICKS. In one tick a car advances by
 * its base speed (movement units). One tick takes tick_ms of real time.
 *   progress per turn = speed * quantum   (less if it crosses the finish)
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>

#define MAX_CARS     8
#define TRACK_WIDTH  50

/* Car status (equivalent of PCB "state" in Lab 7) */
enum { WAITING = 0, RUNNING = 1, FINISHED = 2, BLOCKED = 3 };
static const char *STATE_NAME[] = {"WAITING", "RUNNING", "FINISHED", "BLOCKED"};

/* ---------- Car Control Block (like PCB) ---------- */
struct Car {
    int  id;
    char name[16];
    int  position;        /* shared: protected by race_lock          */
    int  speed;           /* base movement units per tick            */
    int  state;           /* shared: protected by race_lock          */
    int  turn_granted;    /* 1 = scheduler gave this car a turn      */
    int  turn_done;       /* 1 = car finished its quantum            */
    int  finish_rank;     /* 0 = not finished, 1 = winner, ...       */
    struct timespec t_grant, t_start; /* for dispatcher latency      */
    pthread_cond_t turn_cv;           /* car waits here for its turn */
    pthread_t thread;
};

/* ---------- Shared race data (all protected by race_lock) ---------- */
static struct Car cars[MAX_CARS];
static int  num_cars      = 4;
static int  finish_line   = 100;
static int  quantum       = 5;     /* ticks per turn */
static int  tick_ms       = 50;
static int  finished_cnt  = 0;
static int  race_over     = 0;     /* tells car threads to exit  */
static int  current_turn  = -1;    /* index of car holding turn  */
static int  turn_number   = 0;     /* total turns dispatched     */
static int  cycle_number  = 1;     /* RR cycle (one pass of cars)*/
static int  finish_order[MAX_CARS];

static pthread_mutex_t race_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  done_cv   = PTHREAD_COND_INITIALIZER; /* car -> scheduler */

/* dispatcher statistics (scheduler thread only) */
static double total_latency_us = 0, max_latency_us = 0;
static long   dispatch_count   = 0;
static clock_t total_dispatch_cpu = 0;

static double diff_us(struct timespec a, struct timespec b) {
    return (b.tv_sec - a.tv_sec) * 1e6 + (b.tv_nsec - a.tv_nsec) / 1e3;
}

static void sleep_ms(int ms) {
    struct timespec ts = { ms / 1000, (ms % 1000) * 1000000L };
    nanosleep(&ts, NULL);
}

/* ===================== CAR THREAD ===================== */
static void *car_thread(void *arg) {
    struct Car *c = (struct Car *)arg;

    pthread_mutex_lock(&race_lock);
    for (;;) {
        /* Block (no busy waiting) until the scheduler grants a turn */
        while (!c->turn_granted && !race_over)
            pthread_cond_wait(&c->turn_cv, &race_lock);
        if (race_over) break;

        c->state = RUNNING;
        clock_gettime(CLOCK_MONOTONIC, &c->t_start);

        /* Run for one quantum, tick by tick */
        for (int t = 0; t < quantum && c->state != FINISHED; t++) {
            pthread_mutex_unlock(&race_lock);
            sleep_ms(tick_ms);                 /* simulated work */
            pthread_mutex_lock(&race_lock);

            c->position += c->speed;           /* only the active car moves */
            if (c->position >= finish_line) {
                c->state = FINISHED;
                c->finish_rank = ++finished_cnt;
                finish_order[c->finish_rank - 1] = c->id;
            }
        }

        /* Yield: signal the scheduler that the turn is over */
        c->turn_granted = 0;
        c->turn_done = 1;
        pthread_cond_signal(&done_cv);

        if (c->state == FINISHED) break;       /* never gets another turn */
    }
    pthread_mutex_unlock(&race_lock);
    return NULL;
}

/* ===================== DISPATCHER ===================== */
/* Gives the CPU ("track") to car `idx` for one quantum and waits for it to
 * yield. Equivalent of dispatcher(processes, process_id) in Lab 7. */
void dispatcher(struct Car cars[], int idx) {
    struct Car *c = &cars[idx];
    clock_t cpu_start = clock();

    pthread_mutex_lock(&race_lock);
    if (c->state == FINISHED) {                /* safety check */
        pthread_mutex_unlock(&race_lock);
        return;
    }
    turn_number++;
    current_turn   = idx;
    c->turn_done   = 0;
    c->turn_granted = 1;
    clock_gettime(CLOCK_MONOTONIC, &c->t_grant);
    pthread_cond_signal(&c->turn_cv);          /* turn begins */

    printf("[Cycle %d | Turn %d] Dispatching %s (pos %d) for quantum = %d ticks\n",
           cycle_number, turn_number, c->name, c->position, quantum);

    while (!c->turn_done)                      /* turn ends when car signals */
        pthread_cond_wait(&done_cv, &race_lock);

    /* statistics: grant -> start latency (dispatch latency) */
    double lat = diff_us(c->t_grant, c->t_start);
    total_latency_us += lat;
    if (lat > max_latency_us) max_latency_us = lat;
    dispatch_count++;

    if (c->state != FINISHED) c->state = WAITING;
    current_turn = -1;
    pthread_mutex_unlock(&race_lock);

    total_dispatch_cpu += clock() - cpu_start;
}

/* ===================== ROUND-ROBIN SCHEDULER ===================== */
/* Picks the next non-finished car in cyclic order and dispatches it once.
 * Returns the index dispatched, or -1 if every car is finished. */
int round_robin_scheduler(struct Car cars[]) {
    static int next = 0;                       /* cyclic pointer */
    static int last = -1;                      /* last dispatched car */

    for (int i = 0; i < num_cars; i++) {
        int idx = (next + i) % num_cars;

        pthread_mutex_lock(&race_lock);
        int st = cars[idx].state;
        pthread_mutex_unlock(&race_lock);

        if (st != FINISHED) {                  /* skip finished cars */
            if (last >= 0 && idx <= last) cycle_number++;  /* wrapped => new cycle */
            dispatcher(cars, idx);
            last = idx;
            next = (idx + 1) % num_cars;
            return idx;
        }
    }
    return -1;
}

/* ===================== DISPLAY ===================== */
static void print_track(void) {
    pthread_mutex_lock(&race_lock);
    for (int i = 0; i < num_cars; i++) {
        int p = cars[i].position;
        int col = (p >= finish_line) ? TRACK_WIDTH : p * TRACK_WIDTH / finish_line;
        printf("  %-6s |", cars[i].name);
        for (int k = 0; k <= TRACK_WIDTH; k++)
            putchar(k == col ? '>' : '.');
        printf("| %3d/%d  %s\n", p > finish_line ? finish_line : p,
               finish_line, STATE_NAME[cars[i].state]);
    }
    pthread_mutex_unlock(&race_lock);
    printf("\n");
}

/* ===================== SIMULATION ===================== */
void simulate_race(struct Car cars[], int (*scheduler)(struct Car[])) {
    int winner_announced = 0;
    for (;;) {
        pthread_mutex_lock(&race_lock);
        int done = (finished_cnt == num_cars);
        pthread_mutex_unlock(&race_lock);
        if (done) break;

        int idx = scheduler(cars);
        if (idx < 0) break;

        print_track();

        pthread_mutex_lock(&race_lock);
        if (!winner_announced && finished_cnt >= 1) {
            winner_announced = 1;
            printf("*** WINNER: %s reached the finish line! "
                   "(remaining cars continue) ***\n\n",
                   cars[finish_order[0]].name);
        } else if (cars[idx].state == FINISHED) {
            printf("*** %s finished in place %d ***\n\n",
                   cars[idx].name, cars[idx].finish_rank);
        }
        pthread_mutex_unlock(&race_lock);
    }
}

/* ===================== MAIN ===================== */
int main(int argc, char *argv[]) {
    static const int base_speeds[MAX_CARS] = {3, 2, 4, 1, 3, 2, 4, 1};

    if (argc > 1) num_cars    = atoi(argv[1]);
    if (argc > 2) finish_line = atoi(argv[2]);
    if (argc > 3) quantum     = atoi(argv[3]);
    if (argc > 4) tick_ms     = atoi(argv[4]);
    if (num_cars < 3 || num_cars > MAX_CARS || finish_line <= 0 ||
        quantum <= 0 || tick_ms < 0) {
        fprintf(stderr, "Usage: %s [cars 3-%d] [finish>0] [quantum>0] [tick_ms>=0]\n",
                argv[0], MAX_CARS);
        return 1;
    }

    /* Initialise cars */
    for (int i = 0; i < num_cars; i++) {
        cars[i].id = i;
        snprintf(cars[i].name, sizeof cars[i].name, "Car-%d", i + 1);
        cars[i].position = 0;
        cars[i].speed = base_speeds[i];
        cars[i].state = WAITING;
        pthread_cond_init(&cars[i].turn_cv, NULL);
    }

    printf("========== ROUND-ROBIN RACING GAME ==========\n");
    printf("Cars: %d | Finish line: %d units | Quantum: %d ticks | Tick: %d ms\n",
           num_cars, finish_line, quantum, tick_ms);
    printf("Quantum is measured in simulation ticks; a car moves 'speed' units per tick.\n");
    for (int i = 0; i < num_cars; i++)
        printf("  %s: speed %d (= %d units per turn)\n",
               cars[i].name, cars[i].speed, cars[i].speed * quantum);
    printf("=============================================\n\n");

    /* One thread per car */
    for (int i = 0; i < num_cars; i++)
        pthread_create(&cars[i].thread, NULL, car_thread, &cars[i]);

    simulate_race(cars, round_robin_scheduler);

    /* Race ending: wake any remaining threads, then join all of them */
    pthread_mutex_lock(&race_lock);
    race_over = 1;
    for (int i = 0; i < num_cars; i++) pthread_cond_signal(&cars[i].turn_cv);
    pthread_mutex_unlock(&race_lock);
    for (int i = 0; i < num_cars; i++) pthread_join(cars[i].thread, NULL);

    /* Results */
    printf("=============== FINAL RESULTS ===============\n");
    for (int r = 0; r < finished_cnt; r++) {
        struct Car *c = &cars[finish_order[r]];
        printf("  Place %d: %s  (final position %d)\n", r + 1, c->name, c->position);
    }

    /* Dispatcher performance (Lab 7, Part 3) */
    if (dispatch_count > 0) {
        printf("\n---------- Dispatcher performance ----------\n");
        printf("Dispatches            : %ld\n", dispatch_count);
        printf("Avg dispatch latency  : %.2f us (signal -> car running)\n",
               total_latency_us / dispatch_count);
        printf("Max dispatch latency  : %.2f us\n", max_latency_us);
        printf("Dispatcher CPU time   : %f s (clock())\n",
               (double)total_dispatch_cpu / CLOCKS_PER_SEC);
    }

    for (int i = 0; i < num_cars; i++) pthread_cond_destroy(&cars[i].turn_cv);
    pthread_cond_destroy(&done_cv);
    pthread_mutex_destroy(&race_lock);
    printf("\nAll threads joined. Resources released.\n");
    return 0;
}
