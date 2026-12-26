// playpss.h -- how large the film player's pictures are at most, and what it needs for one
#ifndef PLAYPSS_H
#define PLAYPSS_H

#define MOVIE_MAX_WIDTH 720    // our name
#define MOVIE_MAX_HEIGHT 512    // our name
#define MOVIE_MAX_MACROBLOCKS ((MOVIE_MAX_WIDTH / 16) * (MOVIE_MAX_HEIGHT / 16))    // our name
// Bytes for the DMA tags of one picture, see setLoadImageTags: six quadwords for each block of 16 by 16 pixels, ten for the rest, on a multiple of 256
#define MOVIE_TAGS_SIZE (((MOVIE_MAX_MACROBLOCKS * 6 + 10) * 16 + 255) / 256 * 256)    // our name

#endif
