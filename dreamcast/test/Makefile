CFLAGS = -O2 -g -Wall -Wextra -Wno-unused-parameter
lrrun: lrrun.c libretro.h
	$(CC) $(CFLAGS) -rdynamic -o $@ lrrun.c -lEGL -lGL -lpng -ldl
clean:
	rm -f lrrun
