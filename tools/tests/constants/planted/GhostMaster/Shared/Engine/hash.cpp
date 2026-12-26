// hash.cpp with an inline function that nothing calls. Its text stands in the constants all the same: the game has no such text
//! CONSTANTS nothing in the file refers to them, and the game has no such constants
#include "library.h"
#include "functions.h"
#include "globals.h"

inline void complain()
{
    printf("hash error\n");
}

unsigned int crc32bin(const void *buf, int len)
{
    unsigned int ret = 0;
    int count;

    for (count = 0; count < len; count++) {
        ret = (ret << 8) ^ hash_table[(ret >> 24) ^ ((const unsigned char *) buf)[count]];
    }
    return ret ^ len;
}

unsigned int make_hash(const char *str)
{
    return crc32bin(str, strlen(str));
}
