/* Movie functions of the Dreamcast version that shared files call. */
#ifndef MOVIE_DC_H
#define MOVIE_DC_H

#include "psyq/types.h"

/* tv_movie.c: the last complete picture of TV.STR goes to video memory, and into an ordering table */
void TvMovieUploadPicture(void);
void TvMovieAddPicture(u_long *ot, int x, int y);

#endif /* MOVIE_DC_H */
