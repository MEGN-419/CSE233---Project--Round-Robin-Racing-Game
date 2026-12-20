#include "race.h"
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define MAX_LOG 4096
typedef struct { char name[20]; int position,speed,state,waiting_time,last_end,turns,finish_time,blocked_turns,last_event; } Car;
static Car cars[MAX_CARS];
static int n_cars,quantum,finish_line,current_turn=-1,turn_done,cycle_no=1,race_over,sim_time,finished_count,finish_order[MAX_CARS],weather;
static int log_car[MAX_LOG],log_start[MAX_LOG],log_end[MAX_LOG],log_count,log_open=-1;
static pthread_mutex_t mutex=PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t car_cond[MAX_CARS],scheduler_cond=PTHREAD_COND_INITIALIZER;
static const int speeds[MAX_CARS]={6,8,5,7,9,4,10,6};
static int getv(int *p){int v;pthread_mutex_lock(&mutex);v=*p;pthread_mutex_unlock(&mutex);return v;}
int race_init(int n,int q,int f){int i;if(n<3||n>MAX_CARS||q<=0||f<=0)return -1;
 pthread_mutex_lock(&mutex);n_cars=n;quantum=q;finish_line=f;current_turn=-1;turn_done=0;cycle_no=1;race_over=0;sim_time=0;finished_count=0;log_count=0;log_open=-1;weather=0;
 for(i=0;i<n;i++){memset(&cars[i],0,sizeof(Car));snprintf(cars[i].name,sizeof(cars[i].name),"Car %c",'A'+i);cars[i].speed=speeds[i];cars[i].state=ST_READY;finish_order[i]=-1;pthread_cond_init(&car_cond[i],NULL);}
 pthread_mutex_unlock(&mutex);return 0;}
void race_destroy(void){int i;for(i=0;i<n_cars;i++)pthread_cond_destroy(&car_cond[i]);pthread_cond_destroy(&scheduler_cond);}
void race_set_speed(int id,int s){if(id<0||id>=n_cars||s<=0)return;pthread_mutex_lock(&mutex);cars[id].speed=s;pthread_mutex_unlock(&mutex);}
int race_count(void){return getv(&n_cars);} int race_get_finish_line(void){return getv(&finish_line);} int race_get_quantum(void){return getv(&quantum);}
int race_get_cycle(void){return getv(&cycle_no);} int race_get_current_turn(void){return getv(&current_turn);} int race_get_finished_count(void){return getv(&finished_count);}
int race_get_sim_time(void){return getv(&sim_time);} int race_is_over(void){return getv(&race_over);} int race_get_weather(void){return getv(&weather);}
void race_set_weather(int w){if(w<0||w>2)return;pthread_mutex_lock(&mutex);weather=w;pthread_mutex_unlock(&mutex);}
const char *race_get_name(int id){return id>=0&&id<n_cars?cars[id].name:"Unknown";}
#define CARGET(fn,field) int fn(int id){return id>=0&&id<n_cars?getv(&cars[id].field):-1;}
CARGET(race_get_position,position) CARGET(race_get_speed,speed) CARGET(race_get_state,state)
CARGET(race_get_waiting_time,waiting_time) CARGET(race_get_turns,turns) CARGET(race_get_finish_time,finish_time)
CARGET(race_get_last_event,last_event) CARGET(race_get_blocked_turns,blocked_turns)
int race_get_finish_order(int k){int v=-1;pthread_mutex_lock(&mutex);if(k>=0&&k<finished_count)v=finish_order[k];pthread_mutex_unlock(&mutex);return v;}
int race_next_ready(int from){int k,id,r=-1;pthread_mutex_lock(&mutex);if(n_cars){from=((from%n_cars)+n_cars)%n_cars;for(k=0;k<n_cars;k++){id=(from+k)%n_cars;if(cars[id].state!=ST_FINISHED){r=id;break;}}}pthread_mutex_unlock(&mutex);return r;}
void race_grant_turn(int id){pthread_mutex_lock(&mutex);current_turn=id;turn_done=0;cars[id].state=ST_RUNNING;cars[id].waiting_time+=sim_time-cars[id].last_end;
 if(log_count<MAX_LOG){log_car[log_count]=id;log_start[log_count]=sim_time;log_end[log_count]=sim_time;log_open=log_count++;}else log_open=-1;
 pthread_cond_signal(&car_cond[id]);pthread_mutex_unlock(&mutex);}
void race_wait_turn_done(void){pthread_mutex_lock(&mutex);while(!turn_done&&!race_over)pthread_cond_wait(&scheduler_cond,&mutex);pthread_mutex_unlock(&mutex);}
void race_next_cycle(void){pthread_mutex_lock(&mutex);cycle_no++;pthread_mutex_unlock(&mutex);}
void race_stop(void){int i;pthread_mutex_lock(&mutex);race_over=1;for(i=0;i<n_cars;i++)pthread_cond_broadcast(&car_cond[i]);pthread_cond_broadcast(&scheduler_cond);pthread_mutex_unlock(&mutex);}
int race_wait_turn(int id){int ok;pthread_mutex_lock(&mutex);while(current_turn!=id&&!race_over)pthread_cond_wait(&car_cond[id],&mutex);ok=current_turn==id&&!race_over;pthread_mutex_unlock(&mutex);return ok;}
/* Event codes: 1 obstacle, 2 boost, 3 breakdown. Weather: clear=100%, rain=80%, fog=65%. */
int race_move(int id){int step,roll,wp,result=0;pthread_mutex_lock(&mutex);if(current_turn!=id||race_over){pthread_mutex_unlock(&mutex);return -1;}
 cars[id].last_event=0;roll=rand()%100;
 if(roll<9){cars[id].last_event=1;cars[id].blocked_turns++;step=0;}
 else if(roll<14){cars[id].last_event=3;cars[id].blocked_turns++;step=0;}
 else {step=cars[id].speed*quantum/100;if(step<1)step=1;wp=weather==1?80:(weather==2?65:100);step=step*wp/100;if(step<1)step=1;
 if(roll<29){cars[id].last_event=2;step*=2;}}
 cars[id].position+=step;if(cars[id].position>=finish_line){cars[id].state=ST_FINISHED;cars[id].finish_time=sim_time+quantum;finish_order[finished_count++]=id;result=1;}
 pthread_mutex_unlock(&mutex);return result;}
void race_end_turn(int id){pthread_mutex_lock(&mutex);if(current_turn==id){sim_time+=quantum;cars[id].last_end=sim_time;cars[id].turns++;if(cars[id].state==ST_RUNNING)cars[id].state=ST_READY;
 if(log_open>=0){log_end[log_open]=sim_time;log_open=-1;}current_turn=-1;turn_done=1;pthread_cond_signal(&scheduler_cond);}pthread_mutex_unlock(&mutex);}
