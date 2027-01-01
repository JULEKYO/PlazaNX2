/* Explicit, read-only host diagnostic of the same optional HTTPS transport.
 * Not part of offline tests because the remote service can be unavailable. */
#define _POSIX_C_SOURCE 200809L
#include "release_transport.h"
#include <stdio.h>
#include <time.h>
int main(void){
 PlzUpdateCenter c;plz_update_init(&c);
 PlzReleaseTransport*t=plz_release_transport_start();
 if(!t){puts("HTTPS transport unavailable");return 2;}
 struct timespec time={0,20000000};unsigned tick=0;
 bool done=false;while(tick++<1000&&!(done=plz_release_transport_tick(t,&c)))nanosleep(&time,NULL);
 plz_release_transport_free(t);
 unsigned available=0;for(unsigned i=0;i<PLZ_UPDATE_COUNT;i++){printf("%s: %s (%s)\n",plz_update_name((PlzUpdateComponent)i),plz_update_status(c.row[i].status),*c.row[i].latest?c.row[i].latest:"no release");if(c.row[i].latest[0])available++;}
 return done&&available?0:3;
}
