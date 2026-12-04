#define _POSIX_C_SOURCE 199309L
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "allocator.h"

#define HEAP_SIZE (4 * 1024 * 1024)
#define NUM_OPS   500
#define IO_BUF_SZ 1024

static uint8_t heap[HEAP_SIZE];
static uint8_t io_src[IO_BUF_SZ];
static uint8_t io_dst[IO_BUF_SZ];

static inline double elapsed_ms(struct timespec start, struct timespec end) {
    uint64_t sec_diff  = (uint64_t)(end.tv_sec - start.tv_sec);
    int64_t  nsec_diff = (int64_t)(end.tv_nsec - start.tv_nsec);
    uint64_t ns = sec_diff * 1000000000ULL + (uint64_t)nsec_diff;
    return (double)ns / 1e6;
}

static inline double elapsed_us(struct timespec start, struct timespec end) {
    uint64_t sec_diff  = (uint64_t)(end.tv_sec - start.tv_sec);
    int64_t  nsec_diff = (int64_t)(end.tv_nsec - start.tv_nsec);
    uint64_t ns = sec_diff * 1000000000ULL + (uint64_t)nsec_diff;
    return (double)ns / 1e3;
}

static int cmp_double(const void *a, const void *b) {
    double da = *(const double *)a;
    double db = *(const double *)b;
    return (da > db) - (da < db);
}

static void print_stats(const char *label, const char *unit, double *samples, size_t n) {
    qsort(samples, n, sizeof(double), cmp_double);

    double sum = 0.0;
    for (size_t i = 0; i < n; i++) {
        sum += samples[i];
    }

    double avg = sum / (double)n;
    double p50 = samples[n / 2];
    double p99 = samples[(n * 99) / 100];

    printf("%s (n=%zu): avg=%.3f %s | min=%.3f %s | p50=%.3f %s | p99=%.3f %s | max=%.3f %s\n",
           label,
           n,
           avg, unit,
           samples[0], unit,
           p50, unit,
           p99, unit,
           samples[n - 1], unit);
}

int main(void) {
    for (size_t i = 0; i < IO_BUF_SZ; i++) {
        io_src[i] = (uint8_t)(i & 0xFFu);
    }

    if (mm_init(heap, sizeof(heap)) != 0) {
        fprintf(stderr, "mm_init failed\n");
        return 1;
    }

    void **ptrs = calloc(NUM_OPS, sizeof(void *));
    double *malloc_ms = malloc(NUM_OPS * sizeof(double));
    double *write_us  = malloc(NUM_OPS * sizeof(double));
    double *read_us   = malloc(NUM_OPS * sizeof(double));
    double *free_ms   = malloc(NUM_OPS * sizeof(double));

    if (!ptrs || !malloc_ms || !write_us || !read_us || !free_ms) {
        perror("calloc/malloc");
        return 1;
    }

    for (size_t i = 0; i < NUM_OPS; i++) {
        size_t req_size = 16 + ((i * 73) % 1024);
        struct timespec t0, t1;

        clock_gettime(CLOCK_MONOTONIC, &t0);
        void *p = mm_malloc(req_size);
        clock_gettime(CLOCK_MONOTONIC, &t1);

        malloc_ms[i] = elapsed_ms(t0, t1);
        ptrs[i] = p;

        if (p != NULL) {
            clock_gettime(CLOCK_MONOTONIC, &t0);
            mm_write(p, 0, io_src, req_size);
            clock_gettime(CLOCK_MONOTONIC, &t1);
            write_us[i] = elapsed_us(t0, t1);

            clock_gettime(CLOCK_MONOTONIC, &t0);
            mm_read(p, 0, io_dst, req_size);
            clock_gettime(CLOCK_MONOTONIC, &t1);
            read_us[i] = elapsed_us(t0, t1);
        } else {
            write_us[i] = 0.0;
            read_us[i]  = 0.0;
        }
    }

    for (size_t i = 0; i < NUM_OPS; i++) {
        struct timespec t0, t1;

        clock_gettime(CLOCK_MONOTONIC, &t0);
        mm_free(ptrs[i]);
        clock_gettime(CLOCK_MONOTONIC, &t1);

        free_ms[i] = elapsed_ms(t0, t1);
    }

    print_stats("mm_malloc", "ms", malloc_ms, NUM_OPS);
    print_stats("mm_write",  "μs", write_us,  NUM_OPS);
    print_stats("mm_read",   "μs", read_us,   NUM_OPS);
    print_stats("mm_free",   "ms", free_ms,   NUM_OPS);

    free(free_ms);
    free(read_us);
    free(write_us);
    free(malloc_ms);
    free(ptrs);
    return 0;
}

//gcc -O2 -Wall -Wextra statistics.c -L. -lallocator -Wl,-rpath,'$ORIGIN' -o statistics