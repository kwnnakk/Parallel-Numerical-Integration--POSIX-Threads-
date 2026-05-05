# Parallel Numerical Integration with POSIX Threads

A comprehensive study of parallel numerical integration using the trapezoidal rule, implementing four different workload distribution strategies with POSIX Threads (pthreads) in C.

This project evaluates the performance of static partitioning (with/without mutex), round-robin scheduling, and dynamic task queue scheduling under different computational workload scenarios.

**Developed as part of the course:**  
*Parallel Programming*  
Department of Informatics, Athens University of Economics and Business

## Table of Contents
- [Overview](#overview)
- [Architecture](#architecture)
- [Project Structure](#project-structure)
- [Three f(x) Test Functions](#three-fx-test-functions)
- [Key Insights](#key-insights)
- [Key Concepts Demonstrated](#key-concepts-demonstrated)
- [Technologies Used](#technologies-used)
- [Prerequisites & Compilation](#prerequisites--compilation)
- [Usage](#usage)
- [Performance Summary (f(x) = x², N=5,000,000)](#performance-summary-fx-x-n5000000)
- [Key Findings](#key-findings)
- [Test Environment](#test-environment)
- [Author](#author)
- [License](#license)
---

## Overview

The system implements numerical integration using the trapezoidal rule:

\[ \int_a^b f(x)dx \approx \frac{h}{2} \left[ f(a) + f(b) + 2 \sum_{i=1}^{n-1} f(a + ih) \right], \quad h = (b-a)/n \]

Four parallel strategies are implemented:

- **Static Partitioning with Mutex** – Contiguous blocks, mutex-protected shared sum
- **Static Partitioning without Mutex** – Contiguous blocks, per-thread local sums
- **Round Robin Scheduling** – Interleaved iteration distribution
- **Task Queue (Dynamic Scheduling)** – Work queue with configurable grain size

Additional features:
- Progressive result display (real-time progress reporting)
- Customizable f(x) functions for load imbalance testing
- Automated benchmarking with statistical analysis

---

## Architecture

### Static Partitioning (`integration_with_mutex.c` / `integration_without_mutex.c`)

- **Work Distribution**: Divides iterations into equal contiguous blocks
- **With Mutex**: Uses mutex to protect shared sum variable
- **Without Mutex**: Each thread stores local sum in dedicated array; main thread aggregates results
- **Progressive Versions**: Report progress every 10% of each thread's work

### Round Robin Scheduling (`integration_round_robin.c`)

- **Work Distribution**: Interleaved assignment (`i = thread_id + k * thread_count`)
- **Synchronization**: Mutex for shared sum protection
- **Best for**: Narrow continuous heavy computation regions (distributes heavy points evenly)

### Task Queue (`integration_task_queue.c`)

- **Work Distribution**: Splits work into K-sized tasks; threads dynamically grab next task
- **Synchronization**: Mutex for task queue and shared sum
- **Best for**: Rare, scattered heavy computation points (dynamic load balancing)

---

## Project Structure

```
parallel-integration/
│
├── experiments/
│   └── report.pdf                              
│
├── integration.c                                  
├── integration_with_mutex.c                       
├── integration_with_mutex_progressive.c           
├── integration_without_mutex.c                    
├── integration_without_mutex_progressive.c        
├── integration_round_robin.c                      
├── integration_round_robin_modified.c             
├── integration_task_queue.c                       
├── integration_task_queue_modified.c              
├── menu.c                                        
│
├── README.md
└── .gitignore
```

---

## Three f(x) Test Functions

| Function                         | Description                                                | Best Method             |
|:---------------------------------|:-----------------------------------------------------------|:------------------------|
| `f(x) = x²`                      | Uniform lightweight computation                            | Static without mutex    |
| Continuous heavy region          | Narrow heavy region (first 0.01% of interval)              | Round Robin             |
| Scattered rare heavy points      | Heavy points only in second quarter, 1/50000 density       | Task Queue              |

---

## Key Insights

| Workload Type                    | Optimal Strategy          | Runner-up               |
|:---------------------------------|:--------------------------|:------------------------|
| Uniform (x²)                     | Static without mutex      | Round Robin             |
| Continuous heavy region          | Round Robin               | Task Queue              |
| Scattered rare heavy points      | Task Queue (K=100)        | Round Robin             |

---

## Key Concepts Demonstrated

- **POSIX Threads (pthreads)** – Thread creation, joining, and synchronization
- **Mutex Locks** – Protecting critical sections and shared variables
- **Static vs Dynamic Scheduling** – Contiguous blocks vs work queue
- **Round Robin Distribution** – Interleaved iteration assignment
- **Load Balancing** – Handling computational heterogeneity
- **Grain Size Optimization** – Finding the right task granularity
- **Progressive Reporting** – Real-time result display with minimal overhead
- **Performance Metrics** – Execution time, speedup, and efficiency

---

## Technologies Used

| Technology                     | Purpose                                |
|:-------------------------------|:---------------------------------------|
| **C (C99/C11)**                | Core implementation language           |
| **POSIX Threads**              | Parallel execution                     |
| **GCC**                        | Compilation (`-lpthread -lm`)          |
| **gettimeofday()**             | High-precision timing                  |
| **Linux/WSL**                  | Development and testing environment    |

---

### Prerequisites

- GCC compiler with pthread support
- Linux environment (or WSL on Windows)

### Compilation

#### Using the automated menu (recommended):

```bash
gcc -o menu menu.c -lm
./menu
```

#### Or manually compile individual versions:

```bash
# Sequential (compiles with default f(x) = x²)
gcc integration.c -o integration -lm

# With Mutex (compiles with default f(x) = x²)
gcc integration_with_mutex.c -o integration_with_mutex -lpthread -lm

# Without Mutex (compiles with default f(x) = x²)
gcc integration_without_mutex.c -o integration_without_mutex -lpthread -lm

# Round Robin (compiles with default f(x) = x²)
gcc integration_round_robin.c -o integration_round_robin -lpthread -lm

# Task Queue (compiles with default f(x) = x²)
gcc integration_task_queue.c -o integration_task_queue -lpthread -lm

# Progressive versions (compiles with default f(x) = x²)
gcc integration_with_mutex_progressive.c -o integration_with_mutex_progressive -lpthread -lm
gcc integration_without_mutex_progressive.c -o integration_without_mutex_progressive -lpthread -lm

# Modified versions (force specific f(x) functions)
gcc integration_round_robin_modified.c -o integration_round_robin_modified -lpthread -lm -DFUNC_ROUND_ROBIN
gcc integration_task_queue_modified.c -o integration_task_queue_modified -lpthread -lm -DFUNC_TASK_QUEUE

```

> **Note:** To compile with different f(x) functions (x², Round Robin, or Task Queue) for the normal versions, add the corresponding flag:
> - `-DFUNC_SQUARE` (default)
> - `-DFUNC_ROUND_ROBIN`
> - `-DFUNC_TASK_QUEUE`
>
> **Example:**
> ```bash
> gcc integration_with_mutex.c -o integration_with_mutex_rr -lpthread -lm -DFUNC_ROUND_ROBIN
> ```

### Usage

#### Manual run (single execution):

```bash
# Sequential
./integration 1000000

# With mutex (N=1,000,000, threads=4)
./integration_with_mutex 1000000 4

# Without mutex (N=1,000,000, threads=4)
./integration_without_mutex 1000000 4

# Round Robin (N=1,000,000, threads=4)
./integration_round_robin 1000000 4

# Task Queue (N=1,000,000, K=100, threads=4)
./integration_task_queue 1000000 100 4
```
---

## Performance Summary (f(x) = x², N=5,000,000)

| Method                              | 1 thread    | 4 threads   | 12 threads  |
|-------------------------------------|-------------|-------------|-------------|
| Sequential                          | 0.036304s   | –           | –           |
| With Mutex                          | 0.036247s   | 0.017044s   | 0.011823s   |
| Without Mutex                       | 0.038801s   | 0.014845s   | **0.011512s** |
| Round Robin                         | 0.034045s   | 0.015105s   | 0.012930s   |
| Task Queue (K=100)                  | 0.036326s   | 0.026921s   | 0.029224s   |

**Best for uniform workload:** Static without mutex (minimum synchronization overhead)

---

## Key Findings

| Strategy                           | Best For                                    | Limitations                              |
|------------------------------------|---------------------------------------------|------------------------------------------|
| **Static without mutex**           | Uniform, lightweight computations           | Load imbalance with heterogeneous f(x)   |
| **Static with mutex**              | Small thread counts                         | Mutex overhead at scale                  |
| **Round Robin**                    | Narrow continuous heavy regions             | Fails with rare scattered heavy points   |
| **Task Queue**                     | Rare scattered heavy points                 | Overhead for uniform workloads           |

### Why Round Robin Wins for Continuous Heavy Regions

When heavy computation is confined to a narrow contiguous region (e.g., first 0.01% of interval):

- **Static partitioning**: Entire heavy region falls into one thread's block → severe imbalance
- **Task Queue (K=100)** : Heavy region fits within one task → one thread does all heavy work
- **Round Robin**: Interleaved distribution spreads heavy points across ALL threads → balanced

### Why Task Queue Wins for Scattered Rare Heavy Points

When heavy points are rare (1/50000) and only in second quarter:

- **Static partitioning**: All heavy points go to thread 1 (block containing the quarter)
- **Round Robin**: Few points distributed unevenly due to low density
- **Task Queue**: Dynamic assignment ensures threads who finish light tasks quickly pick up remaining heavy tasks → balanced

### Mutex Overhead

- Without mutex is **consistently faster** (5-15%) for uniform workloads
- Difference diminishes when computational cost dominates (heavy f(x))
- Progressive reporting adds significant overhead (5-10× slower)

---

## Test Environment

| Component              | Specification                              |
|------------------------|--------------------------------------------|
| **CPU**                | Intel Core i7-9750H @ 2.60GHz              |
| **Cores / Threads**    | 6 physical / 12 logical                    |
| **RAM**                | 5.7 GB                                     |
| **Operating System**   | Ubuntu 24.04.4 LTS (WSL)                   |
| **Compiler**           | GCC 13.3.0                                 |
| **Compilation Flags**  | `-lpthread -lm` (no optimization -O0)      |
| **Timing Function**    | `gettimeofday()` (microsecond precision)   |

---

## Author

- **Konstantina Karapetsa**

---