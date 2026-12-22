#pragma once
typedef __SIZE_TYPE__ size_t;
typedef long ptrdiff_t;
#define NULL ((void*)0)
#if __GNUC__ < 4 /* GCCE 3.4.x belum punya __builtin_offsetof */
#define offsetof(T, M) ((size_t) &(((T*) 0)->M))
#else
#define offsetof(t,m) __builtin_offsetof(t,m)
#endif
