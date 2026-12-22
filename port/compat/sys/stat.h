#pragma once
struct stat { long st_size; int st_mode; };
#define S_ISDIR(m) 0
#define S_ISREG(m) 1
int stat(const char*, struct stat*); int mkdir(const char*, int);
