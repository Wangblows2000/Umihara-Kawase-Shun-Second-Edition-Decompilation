#ifndef PSYQ_LIBDS_H
#define PSYQ_LIBDS_H

/* libds: CD-ROM access with a queue. Only its callback functions are in the
   program (src/lib/libds/dscb.c); the old function is returned. */

void *DsSyncCallback(void (*func)());
void *DsReadyCallback(void (*func)());
void *DsStartCallback(void (*func)());
void *DsDataCallback(void (*func)()); /* dscb.c still defines it as void */

#endif /* PSYQ_LIBDS_H */
