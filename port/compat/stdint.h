#pragma once
typedef signed char int8_t; typedef unsigned char uint8_t;
typedef short int16_t; typedef unsigned short uint16_t;
typedef int int32_t; typedef unsigned int uint32_t;
typedef long long int64_t; typedef unsigned long long uint64_t;
typedef long intptr_t; typedef unsigned long uintptr_t;
#define INT16_MAX 32767
#define INT16_MIN (-32768)
#define UINT16_MAX 65535
#define INT32_MAX 2147483647
#define INT32_MIN (-2147483647-1)
#define UINT32_MAX 4294967295u
#define INT64_MAX 9223372036854775807LL
#define SIZE_MAX ((__SIZE_TYPE__)-1)
/* GCCE 4.6 belum punya __builtin_bswap16 */
#if __GNUC__ == 4 && __GNUC_MINOR__ < 8
#define __builtin_bswap16(x) ((unsigned short) (__builtin_bswap32(x) >> 16))
#endif

/* GCCE 3.4.x (GCC < 4.3) belum punya __builtin_bswap32/64. */
#if __GNUC__ < 4 || (__GNUC__ == 4 && __GNUC_MINOR__ < 3)
static __inline__ uint32_t mgba_bswap32(uint32_t x) {
	return (x >> 24) | ((x >> 8) & 0xFF00u) | ((x << 8) & 0xFF0000u) | (x << 24);
}
static __inline__ uint64_t mgba_bswap64(uint64_t x) {
	return ((uint64_t) mgba_bswap32((uint32_t) x) << 32) | mgba_bswap32((uint32_t) (x >> 32));
}
#define __builtin_bswap16(x) ((uint16_t) (((uint16_t) (x) >> 8) | ((uint16_t) (x) << 8)))
#define __builtin_bswap32(x) mgba_bswap32(x)
#define __builtin_bswap64(x) mgba_bswap64(x)
#endif
