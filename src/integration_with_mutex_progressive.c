#include <stdio.h>
#include <math.h>
#include <sys/time.h>
#include <pthread.h>
#include <stdlib.h>

int N = 1000000;      // total number of iterations
int NPROCS = 4;         // number of threads (processors)
int WORK;               // iterations per thread (static partitioning)

double h, a = 0.0, b = 10.0;  // integration limits [a, b] and step size

double sum = 0.0;               // final result (approximate integral)
double *thread_sums;            // each thread's partial sum
long long *partial_counts;      // each thread's iteration count

pthread_mutex_t sum_lock = PTHREAD_MUTEX_INITIALIZER;     // mutex for sum
pthread_mutex_t print_lock = PTHREAD_MUTEX_INITIALIZER;   // mutex for printing

// ==================== FUNCTION DEFINITIONS ====================

#ifdef FUNC_SQUARE
// f(x) = x²
double f(double x) {
    return x * x;
}
#endif

#ifdef FUNC_ROUND_ROBIN
double f(double x) {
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
void print_separator(char ch) {
    for (int i = 0; i < 70; i++) {
        putchar(ch);
    }
    putchar('\n');
}

// Print a formatted line with two columns
void print_line(const char *label, const char *value) {
    printf("| %-32s : %-31s |\n", label, value);
}

// Print a formatted header
void print_header(const char *title) {
    printf("\n");
    print_separator('=');
    printf("| %-66s |\n", title);
    print_separator('=');
}

// Print a formatted footer
void print_footer() {
    print_separator('=');
    printf("\n");
}

// Print thread summary (individual contributions)
void print_thread_summary() {
    double total = sum;
    printf("\n");
    print_separator('=');
    printf("| %-66s |\n", "THREAD CONTRIBUTIONS");
    print_separator('=');
    
    for (int i = 0; i < NPROCS; i++) {
        char label[50];
        char value[50];
        sprintf(label, "Thread %d", i);
        sprintf(value, "%.6f (%.2f%%)", thread_sums[i], 
                (thread_sums[i] * 100.0) / total);
        print_line(label, value);
    }
    print_separator('=');
}

// Print thread completion progress (with contribution percentage)
void print_thread_milestone(int thread_id, double partial_sum, double percent, double current_total) {
    double contribution_percent = (partial_sum * 100.0) / current_total;
    
    pthread_mutex_lock(&print_lock);
    printf("\n");
    print_separator('*');
    if(percent <= 90) {
        printf("| THREAD %2d PROGRESS                                     (%.0f%%)       |\n", thread_id, percent);
    }
    else {
        printf("| THREAD %2d PROGRESS                                     (%.0f%%)      |\n", thread_id, percent);
    }
    print_separator('*');
    char sum_buf[50];
    sprintf(sum_buf, "%.6f", partial_sum);
    printf("| %-32s : %-31s |\n", "Partial sum", sum_buf);
    char contrib_buf[50];
    sprintf(contrib_buf, "%.2f%%", contribution_percent);
    printf("| %-32s : %-31s |\n", "Contribution to total", contrib_buf);
    char total_buf[50];
    sprintf(total_buf, "%.6f", current_total);
    printf("| %-32s : %-31s |\n", "Current total integral", total_buf);
    print_separator('*');
    pthread_mutex_unlock(&print_lock);
}

// ==================== THREAD FUNCTION ====================

// Thread function with per-thread progress reporting (ALL milestones)
void *thrfunc(void *iter) {
    int i, me = (int) iter;
    double mysum = 0.0;
    int local_count = 0;
    int next_milestone = WORK / 10;      // first milestone (10%)
    int milestone_step = WORK / 10;      // step 10%
    
    for (i = me * WORK; i < (me + 1) * WORK; i++) {
        // left and right endpoint of trapezoid
        double x1 = a + i * h;
        double x2 = a + (i + 1) * h;
        // area of trapezoid       
        mysum += (f(x1) + f(x2)) * h / 2.0;
        local_count++;
        
        // Update thread_sums
        thread_sums[me] = mysum;
        partial_counts[me] = local_count;
        
        // Check if we should print local progress
        if (local_count >= next_milestone && next_milestone <= WORK) {
            double percent = (local_count * 100.0) / WORK;
            double current_total = 0.0;
            for (int j = 0; j < NPROCS; j++) {
                current_total += thread_sums[j];
            }
            
            print_thread_milestone(me, mysum, percent, current_total);
            
            // next milestone
            next_milestone += milestone_step;
        }
    }
    
    // Add local sum to global sum (WITH MUTEX)
    pthread_mutex_lock(&sum_lock);
    sum += mysum;
    pthread_mutex_unlock(&sum_lock);
    
    // Final store
    thread_sums[me] = mysum;
    partial_counts[me] = local_count;
    
    return NULL;
}

// ==================== MAIN ====================

int main(int argc, char *argv[]) {
    // Parse command line arguments
    // Usage: ./integration_with_mutex_progressive [N] [NPROCS]

    if (argc >= 2) {
        N = atoi(argv[1]);
    }
    if (argc >= 3) {
        NPROCS = atoi(argv[2]);
    }
    
    // Calculate WORK based on N and NPROCS
    WORK = N / NPROCS;
    
    // Dynamically allocate arrays
    thread_sums = (double*)malloc(NPROCS * sizeof(double));
    partial_counts = (long long*)malloc(NPROCS * sizeof(long long));
    if (thread_sums == NULL || partial_counts == NULL) {
        printf("Memory allocation failed!\n");
        return 1;
    }
    
    // Calculate step size
    h = (b - a) / N;
    
    struct timeval start, end;
    
    // Initialize arrays
    for (int i = 0; i < NPROCS; i++) {
        thread_sums[i] = 0.0;
        partial_counts[i] = 0;
    }
    
    // Print welcome banner
    print_header("PARALLEL INTEGRATION WITH MUTEX (PER-THREAD PROGRESS)");
    print_separator('-');
    printf("| %-66s |\n", "CONFIGURATION");
    print_separator('-');
    char config_buf[35];
    sprintf(config_buf, "%d iterations, %d threads", N, NPROCS);
    print_line("Total iterations / Threads", config_buf);
    sprintf(config_buf, "[%.2f, %.2f]", a, b);
    print_line("Integration limits", config_buf);
    
    // Show which function is being used
    #ifdef FUNC_SQUARE
    print_line("Function f(x)", "x²");
    #elif defined(FUNC_ROUND_ROBIN)
    print_line("Function f(x)", "heavy region (Round Robin)");
    #elif defined(FUNC_TASK_QUEUE)
    print_line("Function f(x)", "block weight 10/500 - for Task Queue");
    #else
    print_line("Function f(x)", "x² (default)");
    #endif
    
    sprintf(config_buf, "every 10%% of each thread's work");
    print_line("Progress report interval", config_buf);
    print_separator('-');
    
    printf("\n");
    print_separator('=');
    printf("| %-66s |\n", " EXECUTION STARTING ");
    print_separator('=');
    printf("\n");
    
    gettimeofday(&start, NULL);
    
    pthread_t tids[NPROCS];
    
    // Create threads
    for (int i = 0; i < NPROCS; i++)
        pthread_create(&tids[i], NULL, thrfunc, (void *) i);
    
    // Wait for all threads to complete
    for (int i = 0; i < NPROCS; i++)
        pthread_join(tids[i], NULL);
    
    gettimeofday(&end, NULL);
    
    double elapsed = (end.tv_sec - start.tv_sec) +
                     (end.tv_usec - start.tv_usec) / 1e6;
    
    // Print final results
    print_header(" FINAL RESULTS ");
    print_separator('-');
    printf("| %-66s |\n", "COMPUTATION RESULTS");
    print_separator('-');
    char final_val_buf[35];
    sprintf(final_val_buf, "%.6f", sum);
    print_line("Integral from 0.00 to 10.00", final_val_buf);
    print_separator('-');
    printf("| %-66s |\n", "PERFORMANCE");
    print_separator('-');
    char time_buf[40];
    sprintf(time_buf, "%.6f seconds", elapsed);
    print_line("Execution time", time_buf);
    print_separator('-');
    
    // Print thread contributions summary
    print_thread_summary();
    
    print_footer();
    
    // Free dynamically allocated memory
    free(thread_sums);
    free(partial_counts);
    
    return 0;
}