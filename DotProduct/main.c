/* main.c
 * runs the C and x86-64 kernels on n = 2^20, 2^24 and 2^30 (2^29 or 2^28 if
 * 2^30 doesn't fit in memory)
 */

#define WIN32_LEAN_AND_MEAN
#include <windows.h>   
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define RUNS     30         // atleast 20 i made it 30
#define SEED     12345u     // fixed seed 
#define REL_TOL  1e-9       // relative tolerance
#define GB       (1024.0 * 1024.0 * 1024.0)

void dot_c(int n, double *A, double *B, double *sdot);              // dot_c.c
extern void dot_asm(int n, double *A, double *B, double *sdot);     // dot_asm.asm

typedef struct {
    int    exp;         // n = 2^exp 
    double ms_c;        // C average time 
    double ms_asm;      // x86-64 average time 
    int    passed;      
} Result;

static LARGE_INTEGER freq;  // counter ticks per second 

static double ticks_to_ms(LONGLONG ticks)
{
    return (double)ticks * 1000.0 / (double)freq.QuadPart;
}

// tests with known answers: {1,2,3} . {4,5,6} = 32, and n = 0 gives 0
// Returns 1 if passed. 
static int sanity_checks(void)
{
    double A[3] = { 1.0, 2.0, 3.0 };
    double B[3] = { 4.0, 5.0, 6.0 };
    double sdot;

    int ok, all_ok = 1;

    sdot = -1.0;                        // garbage value 
    dot_c(3, A, B, &sdot);
    ok = (sdot == 32.0);
    all_ok = all_ok && ok;
    if (ok)
        printf("C sanity check: dot({1,2,3}, {4,5,6}) = %f (expected 32) OK\n", sdot);
    else
        printf("C sanity check FAILED (got %f, expected 32)\n", sdot);

    sdot = -1.0;                        // garbage value 
    dot_c(0, A, B, &sdot);
    ok = (sdot == 0.0);
    all_ok = all_ok && ok;
    if (ok)
        printf("C sanity check: n = 0 gives %f (expected 0) OK\n", sdot);
    else
        printf("C sanity check FAILED for n = 0 (got %f, expected 0)\n", sdot);

    sdot = -1.0;
    dot_asm(3, A, B, &sdot);
    ok = (sdot == 32.0);
    all_ok = all_ok && ok;
    if (ok)
        printf("x86-64 sanity check: dot({1,2,3}, {4,5,6}) = %f (expected 32) OK\n", sdot);
    else
        printf("x86-64 sanity check FAILED (got %f, expected 32)\n", sdot);

    sdot = -1.0;
    dot_asm(0, A, B, &sdot);
    ok = (sdot == 0.0);
    all_ok = all_ok && ok;
    if (ok)
        printf("x86-64 sanity check: n = 0 gives %f (expected 0) OK\n", sdot);
    else
        printf("x86-64 sanity check FAILED for n = 0 (got %f, expected 0)\n", sdot);

    return all_ok;
}

// allocates, fills, times and checks one size n = 2^exp.
// returns 0 if the memory couldn't be allocated (nothing is left allocated). 
static int run_size(int exp, Result *r)
{
    int n = 1 << exp;                           
    size_t bytes = (size_t)n * sizeof(double);  
    double *A, *B;
    double sdot_c = 0.0, sdot_asm = 0.0;
    LARGE_INTEGER t0, t1;
    LONGLONG total;
    MEMORYSTATUSEX mem;
    int i, run;

    printf("----------------------------------------\n");
    printf("n = %d (2^%d)\n", n, exp);

    // if A and B need more than 3/4 of the RAM, treat it the same as malloc failing.
    mem.dwLength = sizeof(mem);
    if (GlobalMemoryStatusEx(&mem) && 2 * bytes > mem.ullTotalPhys / 4 * 3) {
        printf("Not enough RAM for 2^%d (A and B need %.1f GB, this PC has %.1f GB)\n",
               exp, 2.0 * (double)bytes / GB, (double)mem.ullTotalPhys / GB);
        return 0;
    }

    A = (double *)malloc(bytes);
    B = (double *)malloc(bytes);
    if (A == NULL || B == NULL) {
        printf("malloc failed for 2^%d (%.1f GB per vector)\n", exp, (double)bytes / GB);
        free(A);                       
        free(B);
        return 0;
    }

    // random values in [0, 1] 
    srand(SEED);
    for (i = 0; i < n; i++) {
        A[i] = (double)rand() / RAND_MAX;
        B[i] = (double)rand() / RAND_MAX;
    }

    // time the C kernel
    total = 0;
    for (run = 0; run < RUNS; run++) {
        QueryPerformanceCounter(&t0);
        dot_c(n, A, B, &sdot_c);
        QueryPerformanceCounter(&t1);
        total += t1.QuadPart - t0.QuadPart;
    }
    r->ms_c = ticks_to_ms(total) / RUNS;

    // time the x86-64 kernel
    total = 0;
    for (run = 0; run < RUNS; run++) {
        QueryPerformanceCounter(&t0);
        dot_asm(n, A, B, &sdot_asm);
        QueryPerformanceCounter(&t1);
        total += t1.QuadPart - t0.QuadPart;
    }
    r->ms_asm = ticks_to_ms(total) / RUNS;

    // x86-64 result has to match C within the relative tolerance
    r->passed = (fabs(sdot_asm - sdot_c) <= REL_TOL * fabs(sdot_c));
    r->exp = exp;

    printf("C      sdot = %.6f   avg time = %.3f ms\n", sdot_c, r->ms_c);
    printf("x86-64 sdot = %.6f   avg time = %.3f ms\n", sdot_asm, r->ms_asm);
    if (r->passed)
        printf("x86-64 output is correct (matches C)\n");
    else
        printf("x86-64 output is WRONG (C = %.10f, x86-64 = %.10f)\n", sdot_c, sdot_asm);

    free(A);
    free(B);
    return 1;
}

int main(void)
{
    Result results[3];
    int count = 0;          // how many sizes ran 
    int largest = 0;        // exponent of the largest size that ran 
    int all_passed;
    int exp, k;

    QueryPerformanceFrequency(&freq);

#ifdef _DEBUG
    printf("Build: Debug\n");
#else
    printf("Build: Release\n");
#endif
    printf("Runs per kernel: %d\n\n", RUNS);

    all_passed = sanity_checks();
    printf("\n");

    // n = 2^20 and 2^24
    for (exp = 20; exp <= 24; exp += 4) {
        if (run_size(exp, &results[count]))
            count++;
        else
            printf("Skipping 2^%d\n", exp);
    }

    // try 2^30 first, then 2^29, then 2^28 
    for (exp = 30; exp >= 28; exp--) {
        if (run_size(exp, &results[count])) {
            largest = exp;
            count++;
            break;
        }
        if (exp > 28)
            printf("Could not allocate 2^%d, using 2^%d instead\n", exp, exp - 1);
    }

    if (largest != 0)
        printf("\nLargest n used: 2^%d (%d)\n", largest, 1 << largest);
    else
        printf("\nCould not allocate 2^30, 2^29 or 2^28, skipped the large size\n");

    // summary table
    printf("\nSummary (average of %d runs, ms)\n", RUNS);
    printf("%-6s %10s %10s   %s\n", "n", "C", "x86-64", "check");
    for (k = 0; k < count; k++) {
        printf("2^%-4d %10.3f %10.3f   %s\n", results[k].exp, results[k].ms_c,
               results[k].ms_asm, results[k].passed ? "OK" : "WRONG");
        all_passed = all_passed && results[k].passed;
    }

    if (!all_passed)
        printf("\nSome checks failed\n");
    return all_passed ? 0 : 1;
}
