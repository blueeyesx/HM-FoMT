// Pustaka C minimal di atas euser, agar tidak bergantung pada Open C
#include <e32std.h>
#include <e32math.h>

extern "C" {
typedef __SIZE_TYPE__ sz;
int errno = 0;
void* stdout = 0;

void* malloc(sz n) { return User::Alloc(n ? n : 1); }
void free(void* p) { User::Free(p); }
void* calloc(sz a, sz b) { return User::AllocZ(a * b ? a * b : 1); }
void* realloc(void* p, sz n) { return p ? User::ReAlloc(p, n ? n : 1) : malloc(n); }
void abort(void) { User::Invariant(); }

int memcmp(const void* a, const void* b, sz n)
    { const TUint8* x = (const TUint8*) a; const TUint8* y = (const TUint8*) b;
      for (; n; --n, ++x, ++y) if (*x != *y) return *x - *y; return 0; }

sz strlen(const char* s) { const char* p = s; while (*p) ++p; return p - s; }
sz strnlen(const char* s, sz n) { sz i = 0; while (i < n && s[i]) ++i; return i; }
int strncmp(const char* a, const char* b, sz n)
    { for (; n; --n, ++a, ++b) { if (*a != *b || !*a) return (TUint8) *a - (TUint8) *b; } return 0; }
int strcmp(const char* a, const char* b) { return strncmp(a, b, ~(sz) 0); }
int tolower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
int toupper(int c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }
int strncasecmp(const char* a, const char* b, sz n)
    { for (; n; --n, ++a, ++b) { int d = tolower(*a) - tolower(*b); if (d || !*a) return d; } return 0; }
int strcasecmp(const char* a, const char* b) { return strncasecmp(a, b, ~(sz) 0); }
char* strchr(const char* s, int c) { for (;; ++s) { if (*s == (char) c) return (char*) s; if (!*s) return 0; } }
char* strrchr(const char* s, int c) { const char* r = 0; for (;; ++s) { if (*s == (char) c) r = s; if (!*s) return (char*) r; } }
char* strstr(const char* h, const char* n) { sz l = strlen(n); if (!l) return (char*) h; for (; *h; ++h) if (!strncmp(h, n, l)) return (char*) h; return 0; }
char* strcpy(char* d, const char* s) { char* p = d; while ((*p++ = *s++)) {} return d; }
char* strcat(char* d, const char* s) { strcpy(d + strlen(d), s); return d; }
char* strncpy(char* d, const char* s, sz n) { sz i = 0; for (; i < n && s[i]; ++i) d[i] = s[i]; for (; i < n; ++i) d[i] = 0; return d; }
char* strncat(char* d, const char* s, sz n) { char* p = d + strlen(d); while (n-- && *s) *p++ = *s++; *p = 0; return d; }
char* strndup(const char* s, sz n) { sz l = strnlen(s, n); char* d = (char*) malloc(l + 1); if (d) { Mem::Copy(d, s, l); d[l] = 0; } return d; }
char* strdup(const char* s) { return strndup(s, ~(sz) 0); }

int isdigit(int c) { return c >= '0' && c <= '9'; }
int isupper(int c) { return c >= 'A' && c <= 'Z'; }
int islower(int c) { return c >= 'a' && c <= 'z'; }
int isalpha(int c) { return isupper(c) || islower(c); }
int isalnum(int c) { return isalpha(c) || isdigit(c); }
int isxdigit(int c) { return isdigit(c) || (tolower(c) >= 'a' && tolower(c) <= 'f'); }
int isspace(int c) { return c == ' ' || (c >= 9 && c <= 13); }
int isprint(int c) { return c >= 32 && c < 127; }

unsigned long strtoul(const char* s, char** end, int base)
    {
    while (isspace(*s)) ++s;
    int neg = *s == '-'; if (*s == '-' || *s == '+') ++s;
    if ((!base || base == 16) && s[0] == '0' && tolower(s[1]) == 'x') { s += 2; base = 16; }
    if (!base) base = s[0] == '0' ? 8 : 10;
    unsigned long v = 0;
    for (;; ++s)
        {
        int d = isdigit(*s) ? *s - '0' : isalpha(*s) ? tolower(*s) - 'a' + 10 : 99;
        if (d >= base) break;
        v = v * base + d;
        }
    if (end) *end = (char*) s;
    return neg ? 0 - v : v;
    }
long strtol(const char* s, char** end, int base) { return (long) strtoul(s, end, base); }
int atoi(const char* s) { return (int) strtol(s, 0, 10); }
float strtof(const char* s, char** end) { return (float) strtol(s, end, 10); }
int abs(int v) { return v < 0 ? -v : v; }
struct divres { int quot, rem; };
divres div(int a, int b) { divres r = { a / b, a % b }; return r; }
void qsort(void* base, sz n, sz w, int (*cmp)(const void*, const void*))
    {
    TUint8* a = (TUint8*) base;
    for (sz i = 1; i < n; ++i)
        for (sz j = i; j && cmp(a + (j - 1) * w, a + j * w) > 0; --j)
            for (sz k = 0; k < w; ++k) { TUint8 t = a[j * w + k]; a[j * w + k] = a[(j - 1) * w + k]; a[(j - 1) * w + k] = t; }
    }

// Format sederhana: %s %c %d %i %u %x %X dengan lebar/nol
int vsnprintf(char* out, sz size, const char* f, __builtin_va_list ap)
    {
    sz n = 0;
#define PUT(ch) do { if (n + 1 < size) out[n] = (ch); ++n; } while (0)
    for (; *f; ++f)
        {
        if (*f != '%') { PUT(*f); continue; }
        ++f;
        char pad = ' '; int width = 0;
        if (*f == '0') pad = '0';
        while (isdigit(*f)) width = width * 10 + *f++ - '0';
        while (*f == 'l' || *f == 'z') ++f;
        if (!*f) break;
        if (*f == 's') { const char* s = __builtin_va_arg(ap, const char*); while (s && *s) PUT(*s++); }
        else if (*f == 'c') { PUT((char) __builtin_va_arg(ap, int)); }
        else if (*f == 'd' || *f == 'i' || *f == 'u' || *f == 'x' || *f == 'X')
            {
            unsigned v = __builtin_va_arg(ap, unsigned);
            unsigned base = (*f == 'x' || *f == 'X') ? 16 : 10;
            if ((*f == 'd' || *f == 'i') && (int) v < 0) { PUT('-'); v = 0 - v; }
            char t[16]; int l = 0;
            do { t[l++] = "0123456789ABCDEF"[v % base]; v /= base; } while (v);
            while (width > l) { PUT(pad); --width; }
            while (l) PUT(t[--l]);
            }
        else PUT(*f);
        }
    if (size) out[n < size ? n : size - 1] = 0;
    return n;
#undef PUT
    }
int snprintf(char* o, sz s, const char* f, ...) { __builtin_va_list a; __builtin_va_start(a, f); int r = vsnprintf(o, s, f, a); __builtin_va_end(a); return r; }
int sprintf(char* o, const char* f, ...) { __builtin_va_list a; __builtin_va_start(a, f); int r = vsnprintf(o, 1024, f, a); __builtin_va_end(a); return r; }
int printf(const char*, ...) { return 0; }
int fprintf(void*, const char*, ...) { return 0; }
int vprintf(const char*, __builtin_va_list) { return 0; }
int vfprintf(void*, const char*, __builtin_va_list) { return 0; }
int putchar(int c) { return c; }
int sscanf(const char*, const char*, ...) { return 0; }
void* fopen(const char*, const char*) { return 0; }
int fclose(void*) { return 0; }
char* fgets(char*, int, void*) { return 0; }

static double MathR(TInt (*fn)(TReal&, const TReal&), double x) { TReal r = 0; fn(r, x); return r; }
double sin(double x) { return MathR(Math::Sin, x); }
double cos(double x) { return MathR(Math::Cos, x); }
double sqrt(double x) { return MathR(Math::Sqrt, x); }
double pow(double x, double y) { TReal r = 0; Math::Pow(r, x, y); return r; }
double fabs(double x) { return x < 0 ? -x : x; }
double floor(double x) { double t = (double) (long long) x; return t > x ? t - 1 : t; }
float sinf(float x) { return (float) sin(x); }
float cosf(float x) { return (float) cos(x); }
float sqrtf(float x) { return (float) sqrt(x); }
float powf(float x, float y) { return (float) pow(x, y); }
float exp2f(float x) { return (float) pow(2.0, x); }
float fabsf(float x) { return x < 0 ? -x : x; }
float floorf(float x) { return (float) floor(x); }
void sincosf(float x, float* s, float* c) { *s = sinf(x); *c = cosf(x); }

long time(long* t)
    {
    TTime now; now.UniversalTime();
    TTimeIntervalSeconds s; now.SecondsFrom(TTime(TDateTime(1970, EJanuary, 0, 0, 0, 0, 0)), s);
    if (t) *t = s.Int();
    return s.Int();
    }
long mktime(void*) { return 0; }
void* localtime(const long*) { static int tm[9] = { 0, 0, 0, 1, 0, 100, 0, 0, 0 }; return tm; }
void* localtime_r(const long* t, void* out) { Mem::Copy(out, localtime(t), 9 * sizeof(int)); return out; }
int stat(const char*, void*) { return -1; }
int mkdir(const char*, int) { return -1; }
struct tv { long sec, usec; };
int gettimeofday(tv* v, void*) { v->sec = time(0); v->usec = 0; return 0; }

void* anonymousMemoryMap(sz n) { return User::AllocZ(n); }
void mappedMemoryFree(void* p, sz) { User::Free(p); }
}
