#include "car.h"
#include "race.h"
#include <time.h>
void *car_thread(void *arg){int id=*(int *)arg;struct timespec t;t.tv_sec=race_get_quantum()/1000;t.tv_nsec=(long)(race_get_quantum()%1000)*1000000L;
 while(race_wait_turn(id)){nanosleep(&t,NULL);race_move(id);race_end_turn(id);}return NULL;}
