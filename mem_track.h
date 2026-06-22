#ifndef MEM_TRACK_H
#define MEM_TRACK_H

#include <stdlib.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifdef MEM_TRACK_ENABLED

void* mt_malloc(size_t size, const char* file, int line);
void* mt_calloc(size_t nmemb, size_t size, const char* file, int line);
void* mt_realloc(void* ptr, size_t size, const char* file, int line);
void  mt_free(void* ptr, const char* file, int line);

void  mt_report_leaks(void);

#define malloc(size)          mt_malloc(size, __FILE__, __LINE__)
#define calloc(nmemb, size)   mt_calloc(nmemb, size, __FILE__, __LINE__)
#define realloc(ptr, size)    mt_realloc(ptr, size, __FILE__, __LINE__)
#define free(ptr)             mt_free(ptr, __FILE__, __LINE__)

#else

#define mt_report_leaks() ((void)0)

#endif

#ifdef __cplusplus
}
#endif

#endif
