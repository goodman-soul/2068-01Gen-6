#ifdef MEM_TRACK_ENABLED

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __unix__
#include <pthread.h>
#define MT_HAS_THREADS
#endif

#undef malloc
#undef calloc
#undef realloc
#undef free

#define MT_FILENAME_LEN  128

typedef struct mt_block {
    void*              ptr;
    size_t             size;
    char               file[MT_FILENAME_LEN];
    int                line;
    int                allocated;
    struct mt_block*   next;
} mt_block_t;

static mt_block_t*  mt_head = NULL;
static size_t       mt_total_allocated = 0;
static size_t       mt_total_freed = 0;
static int          mt_atexit_registered = 0;

#ifdef MT_HAS_THREADS
static pthread_mutex_t mt_mutex = PTHREAD_MUTEX_INITIALIZER;
#define MT_LOCK()    pthread_mutex_lock(&mt_mutex)
#define MT_UNLOCK()  pthread_mutex_unlock(&mt_mutex)
#else
#define MT_LOCK()    ((void)0)
#define MT_UNLOCK()  ((void)0)
#endif

static mt_block_t* mt_find_block(void* ptr)
{
    mt_block_t* curr = mt_head;
    while (curr != NULL) {
        if (curr->ptr == ptr) {
            return curr;
        }
        curr = curr->next;
    }
    return NULL;
}

static void mt_add_block(void* ptr, size_t size, const char* file, int line)
{
    mt_block_t* block = (mt_block_t*)malloc(sizeof(mt_block_t));
    if (block == NULL) {
        return;
    }

    block->ptr = ptr;
    block->size = size;
    block->line = line;
    block->allocated = 1;
    block->next = mt_head;

    strncpy(block->file, file, MT_FILENAME_LEN - 1);
    block->file[MT_FILENAME_LEN - 1] = '\0';

    mt_head = block;
    mt_total_allocated += size;
}

static void mt_remove_block(mt_block_t* block)
{
    if (block == NULL) {
        return;
    }

    if (block->allocated) {
        mt_total_freed += block->size;
        block->allocated = 0;
    }
}

void mt_report_leaks(void)
{
    MT_LOCK();

    printf("\n========== Memory Leak Report ==========\n");

    mt_block_t* curr = mt_head;
    size_t leak_count = 0;
    size_t leak_bytes = 0;

    while (curr != NULL) {
        if (curr->allocated) {
            printf("LEAK: %zu bytes at %p, allocated in %s:%d\n",
                   curr->size, curr->ptr, curr->file, curr->line);
            leak_count++;
            leak_bytes += curr->size;
        }
        mt_block_t* next = curr->next;
        free(curr);
        curr = next;
    }

    mt_head = NULL;

    printf("----------------------------------------\n");
    printf("Total allocations: %zu bytes\n", mt_total_allocated);
    printf("Total freed:       %zu bytes\n", mt_total_freed);
    printf("Leaks:             %zu blocks, %zu bytes\n", leak_count, leak_bytes);
    printf("========================================\n\n");

    MT_UNLOCK();
}

static void mt_atexit_handler(void)
{
    mt_report_leaks();
}

static void mt_register_atexit(void)
{
    if (!mt_atexit_registered) {
        atexit(mt_atexit_handler);
        mt_atexit_registered = 1;
    }
}

void* mt_malloc(size_t size, const char* file, int line)
{
    MT_LOCK();
    mt_register_atexit();

    void* ptr = malloc(size);
    if (ptr != NULL) {
        mt_add_block(ptr, size, file, line);
    }

    MT_UNLOCK();
    return ptr;
}

void* mt_calloc(size_t nmemb, size_t size, const char* file, int line)
{
    MT_LOCK();
    mt_register_atexit();

    void* ptr = calloc(nmemb, size);
    if (ptr != NULL) {
        mt_add_block(ptr, nmemb * size, file, line);
    }

    MT_UNLOCK();
    return ptr;
}

void* mt_realloc(void* ptr, size_t size, const char* file, int line)
{
    MT_LOCK();
    mt_register_atexit();

    if (ptr == NULL) {
        void* new_ptr = malloc(size);
        if (new_ptr != NULL) {
            mt_add_block(new_ptr, size, file, line);
        }
        MT_UNLOCK();
        return new_ptr;
    }

    if (size == 0) {
        mt_block_t* block = mt_find_block(ptr);
        if (block != NULL) {
            mt_remove_block(block);
        }
        free(ptr);
        MT_UNLOCK();
        return NULL;
    }

    mt_block_t* block = mt_find_block(ptr);
    if (block != NULL) {
        mt_remove_block(block);
    }

    void* new_ptr = realloc(ptr, size);
    if (new_ptr != NULL) {
        if (block != NULL) {
            block->ptr = new_ptr;
            block->size = size;
            strncpy(block->file, file, MT_FILENAME_LEN - 1);
            block->file[MT_FILENAME_LEN - 1] = '\0';
            block->line = line;
            block->allocated = 1;
            mt_total_allocated += size;
        } else {
            mt_add_block(new_ptr, size, file, line);
        }
    } else {
        if (block != NULL) {
            block->allocated = 1;
            mt_total_allocated += block->size;
        }
    }

    MT_UNLOCK();
    return new_ptr;
}

void mt_free(void* ptr, const char* file, int line)
{
    if (ptr == NULL) {
        return;
    }

    MT_LOCK();

    mt_block_t* block = mt_find_block(ptr);
    if (block != NULL) {
        mt_remove_block(block);
    } else {
        printf("WARNING: Freeing untracked pointer %p at %s:%d\n",
               ptr, file, line);
    }

    free(ptr);

    MT_UNLOCK();
}

#endif
