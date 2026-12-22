#ifndef PSYQ_MALLOC_H
#define PSYQ_MALLOC_H

/* Heap of the BIOS. */

void InitHeap(void *head, unsigned int size);
void *malloc(unsigned int size);
void free(void *p);

#endif /* PSYQ_MALLOC_H */
