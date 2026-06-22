#include <stdio.h>
#include <string.h>
#include "mem_track.h"

int main(void)
{
    printf("Memory Leak Tracker Test\n");
    printf("========================\n\n");

    printf("Test 1: Proper allocation and free (no leak)\n");
    int* p1 = malloc(sizeof(int));
    if (p1 != NULL) {
        *p1 = 42;
        printf("  Allocated int at %p, value = %d\n", (void*)p1, *p1);
        free(p1);
        printf("  Freed int at %p\n", (void*)p1);
    }

    printf("\nTest 2: Intentional leak (100 bytes)\n");
    char* leak1 = malloc(100);
    if (leak1 != NULL) {
        strcpy(leak1, "leak test 1");
        printf("  Leaked 100 bytes at %p: \"%s\"\n", (void*)leak1, leak1);
    }

    printf("\nTest 3: Calloc allocation and free (no leak)\n");
    int* p2 = calloc(5, sizeof(int));
    if (p2 != NULL) {
        printf("  Calloc'd 5 ints at %p, p2[0] = %d\n", (void*)p2, p2[0]);
        free(p2);
        printf("  Freed calloc'd memory\n");
    }

    printf("\nTest 4: Intentional leak via calloc (200 bytes)\n");
    char* leak2 = calloc(200, 1);
    if (leak2 != NULL) {
        strcpy(leak2, "leak test 2");
        printf("  Leaked 200 bytes via calloc at %p: \"%s\"\n", (void*)leak2, leak2);
    }

    printf("\nTest 5: Realloc (proper, no leak)\n");
    int* p3 = malloc(10 * sizeof(int));
    if (p3 != NULL) {
        printf("  Malloc'd 10 ints at %p\n", (void*)p3);
        int* p3_new = realloc(p3, 20 * sizeof(int));
        if (p3_new != NULL) {
            printf("  Realloc'd to 20 ints at %p\n", (void*)p3_new);
            free(p3_new);
            printf("  Freed realloc'd memory\n");
        } else {
            free(p3);
        }
    }

    printf("\nTest 6: Intentional leak via realloc (300 bytes)\n");
    char* leak3 = malloc(100);
    if (leak3 != NULL) {
        printf("  Malloc'd 100 bytes at %p\n", (void*)leak3);
        char* leak3_new = realloc(leak3, 300);
        if (leak3_new != NULL) {
            strcpy(leak3_new, "leak test 3");
            printf("  Realloc'd to 300 bytes at %p: \"%s\" (not freed)\n",
                   (void*)leak3_new, leak3_new);
        }
    }

    printf("\nTest 7: Realloc with NULL (like malloc, intentional leak: 150 bytes)\n");
    char* leak4 = realloc(NULL, 150);
    if (leak4 != NULL) {
        strcpy(leak4, "realloc(NULL, size) leak");
        printf("  Leaked 150 bytes via realloc(NULL) at %p: \"%s\"\n",
               (void*)leak4, leak4);
    }

    printf("\nTest 8: Realloc with size 0 (like free, no leak)\n");
    char* p4 = malloc(50);
    if (p4 != NULL) {
        printf("  Malloc'd 50 bytes at %p\n", (void*)p4);
        char* result = realloc(p4, 0);
        if (result == NULL) {
            printf("  Realloc to size 0 freed the memory\n");
        }
    }

    printf("\nTest 9: Free NULL (should be safe, no warning)\n");
    free(NULL);
    printf("  free(NULL) completed without errors\n");

    printf("\n=== End of tests, leak report will follow on exit ===\n");

    return 0;
}
