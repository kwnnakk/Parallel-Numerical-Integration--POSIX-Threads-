#include <stdio.h>
#include <math.h>
#include <sys/time.h>
#include <stdlib.h>

// Default values (will be overridden by command line if provided)
int N = 1000000;      // total number of iterations
double h, a = 0.0, b = 10.0;  // integration limits [a, b] and step size

// ==================== FUNCTION DEFINITIONS ====================

#ifdef FUNC_SQUARE
// f(x) = x²
double f(double x) {
    return x * x;
}
#endif

#ifdef FUNC_ROUND_ROBIN
ωdouble f(double x) {
    double temp = 0.0;
    long position = (long)((x - a) / h);
    
    // Very narrow region: first 0.01% of the interval (N/10000)
    // This creates a small contiguous block of heavy computations
    if (position < N / 10000) { 
        // Heavy computation: 30,000 iterations per call
        // Each iteration does sin(x) * cos(x) * sin(x) (3 trig functions)
        for (int k = 0; k < 30000; k++) {
            temp += sin(x) * cos(x) * sin(x);
        }
    } else {
        // Light computation: simple square (extremely fast)
        temp = x * x;
    }
    return temp;
}
#endif

#ifdef FUNC_TASK_QUEUE
double f(double x) {
    double temp = 0.0;
    long position = (long)((x - a) / h);

    // Only in the second quarter (N/4 to N/2) - continuous region
    if (position >= N / 4 && position < N / 2) {
        // Rarer condition (1/50000) → fewer heavy points
        if ((position * position) % 50000 == 0) {
            // Lighter weight (200,000 iterations) for faster execution
            for (int k = 0; k < 200000; k++) {
                temp += sin(x) * cos(x);
            }
        } else {
            temp = x * x;
        }
    } else {
        temp = x * x;
    }
    return temp;
}
#endif

#ifndef FUNC_SQUARE
#ifndef FUNC_ROUND_ROBIN
#ifndef FUNC_TASK_QUEUE
// Default: f(x) = x²
double f(double x) {
    return x * x;
}
#endif
#endif
#endif

// ==================== PRINT FUNCTIONS ====================

// Print a separator line
void print_separator(char ch, int length) {
    for (int i = 0; i < length; i++) {
        putchar(ch);
    }
    putchar('\n');
}

// Print a formatted line with fixed-width columns
void print_line(const char *label, const char *value) {
    printf("| %-32s : %-31s |\n", label, value);
}

// ==================== MAIN ====================

int main(int argc, char *argv[]) {
    // Parse command line arguments
    // Usage: ./integration [N]
    if (argc >= 2) {
        N = atoi(argv[1]);
    }
    
    h = (b - a) / N;
    
    double sum = 0.0;
    
    struct timeval start, end;
    
    // Print welcome banner
    printf("\n");
    print_separator('=', 70);
    printf("| %-66s |\n", "SEQUENTIAL INTEGRATION");
    print_separator('=', 70);
    printf("| %-66s |\n", "CONFIGURATION");
    print_separator('-', 70);
    
    char iter_buf[50];
    sprintf(iter_buf, "%d", N);
    print_line("Total iterations (N)", iter_buf);
    
    char limits_buf[50];
    sprintf(limits_buf, "[%.2f, %.2f]", a, b);
    print_line("Integration limits", limits_buf);
    
    #ifdef FUNC_SQUARE
    print_line("Function f(x)", "x²");
    #elif defined(FUNC_ROUND_ROBIN)
    print_line("Function f(x)", "heavy region (Round Robin)");
    #elif defined(FUNC_TASK_QUEUE)
    print_line("Function f(x)", "scattered heavy points (Task Queue optimized)");
    #else
    print_line("Function f(x)", "x² (default)");
    #endif
    
    print_separator('-', 70);
    printf("\n");
    print_separator('=', 70);
    printf("| %-66s |\n", "EXECUTION STARTING");
    print_separator('=', 70);
    printf("\n");
    
    gettimeofday(&start, NULL);
    
    // Sequential trapezoidal integration
    for (int i = 0; i < N; i++) {
        double x1 = a + i * h;
        double x2 = a + (i + 1) * h;
        sum += (f(x1) + f(x2)) * h / 2.0;
    }
    
    gettimeofday(&end, NULL);
    
    double elapsed = (end.tv_sec - start.tv_sec) +
                     (end.tv_usec - start.tv_usec) / 1e6;
    
    // Print results
    printf("\n");
    print_separator('=', 70);
    printf("| %-66s |\n", "FINAL RESULTS");
    print_separator('=', 70);
    
    char result_buf[50];
    sprintf(result_buf, "%f", sum);
    print_line("Integral from 0.00 to 10.00", result_buf);
    
    char time_buf[50];
    sprintf(time_buf, "%.6f seconds", elapsed);
    print_line("Execution time", time_buf);
    
    print_separator('=', 70);
    printf("\n");
    
    return 0;
}