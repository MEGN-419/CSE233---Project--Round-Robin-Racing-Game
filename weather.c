#include "weather.h"
#include "race.h"
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
void *weather_thread(void *unused){int old=-1,w;(void)unused;while(!race_is_over()){sleep(2);if(race_is_over())break;w=rand()%3;race_set_weather(w);if(w!=old){const char *names[]={"CLEAR","RAIN","FOG"};printf("\n[WEATHER THREAD] Weather changed to %s\n",names[w]);old=w;}}return NULL;}
