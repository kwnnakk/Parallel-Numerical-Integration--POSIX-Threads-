# Running Guide – Parallel Numerical Integration

This document explains how to compile and run the parallel integration programs.

---

#### Using the menu:

```
./menu

```
Then navigate through the options:

```
╔══════════════════════════════════════════════════════════════════╗
║  INTEGRATION CALCULATOR - MAIN MENU                             ║
╚══════════════════════════════════════════════════════════════════╝

  Current Configuration:
    N (iterations)          : 1000000
    Number of threads       : 4
    K (iterations/task)     : 100 (for Task Queue)
    Number of runs          : 20 (for statistics)
    Function f(x)           : f(x) = x²

  1. Configure Settings (N, Threads, K, Runs, f(x))
  2. Sequential Integration
  3. Parallel Integration (multiple runs, average time)
  4. Exit

Enter your choice:
```

---

## Expected Output (Example)

### Normal version example:

```text
============================================================
PARALLEL INTEGRATION WITH MUTEX
============================================================
CONFIGURATION
------------------------------------------------------------
| Total iterations (N)               : 1000000               |
| Number of threads                  : 4                     |
| Iterations per thread              : 250000                |
| Integration limits                 : [0.00, 10.00]         |
| Function f(x)                      : x²                    |
------------------------------------------------------------

============================================================
EXECUTION STARTING
============================================================

============================================================
FINAL RESULTS
============================================================
| Integral from 0.00 to 10.00        : 333333.333333         |
| Execution time                     : 0.004630 seconds      |
============================================================
```

###  Progressive version example (every 10%):

```
============================================================
EXECUTION STARTING
============================================================

************************************************************
| THREAD  0 PROGRESS                                 (10%) |
************************************************************
| Partial sum                         : 21.333333          |
| Contribution to total               : 100.00%            |
| Current total integral              : 21.333333          |
************************************************************

... (continues for 20%, 30%, etc.)

============================================================
FINAL RESULTS
============================================================
| Integral from 0.00 to 10.00        : 333333.333333       |
| Execution time                     : 0.011234 seconds    |
============================================================
```
---

## Compilation Flags

```bash
# Standard compilation for pthread programs
gcc gcc -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast -o integration_round_robin integration_round_robin.c -lpthread -lm

# With specific function definition
gcc -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast -o integration_round_robin_modified integration_round_robin_modified.c -lpthread -lm -DFUNC_ROUND_ROBIN

```

## Notes

- For accurate measurements, close other CPU-intensive applications before running
- Run each configuration at least **5–10 times** for statistical significance
- The menu automatically runs **20 times** and reports average, minimum, and maximum times
- Modified versions (`_modified`) force specific f(x) functions regardless of menu settings
- Progressive versions report progress every 10% of each thread's work (adds overhead)
- All times are measured using `gettimeofday()` with microsecond precision
- No compiler optimizations (`-O0`) were used for consistent measurements

---

## 7. Troubleshooting

| Problem | Solution |
|---------|----------|
| `pthread_create: Resource temporarily unavailable` | Reduce number of threads or increase system limits |
| Compilation errors with `-Wno-pointer-to-int-cast` | Remove flag if not supported by your GCC version |
| Menu not showing properly | Ensure terminal supports UTF-8 and box-drawing characters |
| `undefined reference to pthread_create` | Add `-lpthread` flag during compilation |
| `undefined reference to sin` or `cos` | Add `-lm` flag during compilation |
| Program crashes with segmentation fault | Ensure N is divisible by NPROCS (for static partitioning) |

### Verify your environment

```bash
# Check available cores
nproc

# Check GCC version
gcc --version

# Check if running on WSL
uname -a