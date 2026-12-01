# LBYARCH: Dot Product in C and x86-64 Assembly

## Submitted by

- Ivan Kenneth C. Reyes

## About the Project

This project computes the dot product of two vectors A and B, each holding n double precision values:

```
sdot = a1*b1 + a2*b2 + ... + an*bn
```

The dot product is implemented as two kernels, one in C and one in x86-64 assembly. Each one stores its answer in the double that `sdot` points to:

```c
void dot_c(int n, double *A, double *B, double *sdot);          // DotProduct/dot_c.c 
extern void dot_asm(int n, double *A, double *B, double *sdot);  // DotProduct/dot_asm.asm 
```

`DotProduct/main.c` runs both kernels on the same vectors, times them, and checks that the x86-64 result matches the C result.

## How to Run

1. Install NASM in `C:\nasm` so that `C:\nasm\nasm.exe` exists. This is required because the project calls NASM using that exact path.
2. Open `DotProduct.slnx` in Visual Studio 2026 (with the Desktop development with C++ workload).
3. Make sure the platform is x64.
4. Pick Debug or Release.
5. Run with Ctrl+F5.

## Execution Time

Average time of the kernel call only, in milliseconds. Each value is the average of 30 runs.

| n | C (Debug) | x86-64 (Debug) | C (Release) | x86-64 (Release) |
|---|---:|---:|---:|---:|
| 2^20 = 1,048,576 | 2.823 | 0.893 | 0.868 | 0.861 |
| 2^24 = 16,777,216 | 45.362 | 14.883 | 14.796 | 15.274 |
| 2^29 = 536,870,912 | 1484.742 | 464.980 | 456.001 | 478.921 |

## Analysis

In Debug mode, the C version was about 3 times slower than the x86-64 version (45.362 ms vs 14.883 ms at n = 2^24). I think this is because Debug turns off optimization (`/Od`), so the C code is not as efficient as my assembly loop. In Release mode (`/O2`), the C version was about as fast as x86-64 (14.796 ms vs 15.274 ms at n = 2^24) since the compiler optimizes the C code. The x86-64 times stayed about the same in both builds because the `.asm` file is assembled the same way.

For both versions, the time went up at about the same rate as n. For example, 2^24 has 16 times more elements than 2^20, and it took about 16 to 18 times longer. The x86-64 output matched the C output for every size in both builds.

## Screenshots

### C correctness check output

Debug:

![C output Debug](screenshots/c_debug.png)

Release:

![C output Release](screenshots/c_release.png)

### x86-64 correctness check output

Debug:

![x86-64 output Debug](screenshots/asm_debug.png)

Release:

![x86-64 output Release](screenshots/asm_release.png)

## Video

[Video link](https://youtu.be/IBYpQYWrqyA)
