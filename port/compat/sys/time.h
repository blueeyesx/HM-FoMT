#pragma once
#include <time.h>
struct timeval { long tv_sec; long tv_usec; }; struct timezone;
int gettimeofday(struct timeval*, struct timezone*);
