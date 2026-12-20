#include "scheduler.h"
#include "race.h"
#include "display.h"
void run_scheduler(void){int next=0,id,seen=0;
    while(race_get_finished_count()<race_count()){id=race_next_ready(next);
        if(id<0)break;race_grant_turn(id);race_wait_turn_done();
        display_track();next=(id+1)%race_count();
        if(++seen>=race_count()){race_next_cycle();
            seen=0;
        }
    }
}
