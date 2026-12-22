#pragma once
#include <stddef.h>
#include <stdarg.h>
typedef struct _F FILE;
extern FILE* stdout;
#define EOF (-1)
int printf(const char*,...); int putchar(int); int sprintf(char*,const char*,...); int snprintf(char*,size_t,const char*,...); int vsnprintf(char*,size_t,const char*,va_list); int vprintf(const char*,va_list); int vfprintf(FILE*,const char*,va_list); int fprintf(FILE*,const char*,...); int sscanf(const char*,const char*,...);
FILE* fopen(const char*,const char*); int fclose(FILE*); char* fgets(char*,int,FILE*);
