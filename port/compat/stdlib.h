#pragma once
#include <stddef.h>
typedef struct { int quot, rem; } div_t;
void* malloc(size_t); void* calloc(size_t,size_t); void* realloc(void*,size_t); void free(void*); void abort(void); div_t div(int,int); int abs(int);
long strtol(const char*,char**,int); unsigned long strtoul(const char*,char**,int); float strtof(const char*,char**); int atoi(const char*); void qsort(void*,size_t,size_t,int(*)(const void*,const void*));
