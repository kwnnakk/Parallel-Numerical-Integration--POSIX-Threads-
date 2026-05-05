#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <math.h>

// Global variables for configuration
int CURRENT_N = 1000000;      // Default N
int CURRENT_NPROCS = 4;       // Default number of threads
int CURRENT_K = 100;          // Default iterations per task (for task queue)
int CURRENT_RUNS = 20;        // Default number of runs for statistics
int CURRENT_FUNC = 1;         // Default function: 1 = x²

// Function prototypes
void run_sequential_single();
void run_sequential_multiple();
void run_with_mutex(int progressive);
void run_without_mutex(int progressive);
void run_round_robin(int modify_f);
void run_task_queue(int modify_f);

// Compilation functions - ALWAYS compile fresh
void compile_sequential();
void compile_with_mutex(int progressive);
void compile_without_mutex(int progressive);
void compile_round_robin(int modify_f);
void compile_task_queue(int modify_f);

// Check if file exists
int file_exists(const char *filename) {
    return access(filename, F_OK) == 0;
}

// Clear screen function
void clear_screen() {
    printf("\033[2J\033[1;1H");
}

// Print header
void print_header(const char *title) {
    printf("\n");
    printf("╔══════════════════════════════════════════════════════════════════╗\n");
    printf("║  %-64s║\n", title);
    printf("╚══════════════════════════════════════════════════════════════════╝\n");
}

// Print menu option
void print_option(int num, const char *desc) {
    printf("  %d. %s\n", num, desc);
}

// Wait for user input
void wait_for_enter() {
    printf("\nPress Enter to continue...");
    getchar();
    getchar();
}

// Get function flag based on CURRENT_FUNC
const char* get_func_flag() {
    if (CURRENT_FUNC == 2) {
        return "-DFUNC_ROUND_ROBIN";
    } else if (CURRENT_FUNC == 3) {
        return "-DFUNC_TASK_QUEUE";
    } else {
        return "-DFUNC_SQUARE";
    }
}

// Get function description
const char* get_func_description() {
    if (CURRENT_FUNC == 2) {
        return "f(x) = narrow continuous heavy region (Round Robin)";
    } else if (CURRENT_FUNC == 3) {
        return "f(x) = second-quarter rare heavy points (Task Queue)";
    } else {
        return "f(x) = x²";
    }
}

// Run a program multiple times and calculate average time (for parallel versions)
double run_multiple_times(const char *executable, int runs, const char *description, int use_k) {
    double times[1000];
    double total = 0.0;
    FILE *fp;
    char command[512];
    char output[4096];
    double elapsed;
    
    printf("\n");
    printf("╔══════════════════════════════════════════════════════════════════╗\n");
    printf("║  Running %-55s ║\n", description);
    printf("║  %d runs...                                                      ║\n", runs);
    printf("╚══════════════════════════════════════════════════════════════════╝\n");
    
    for (int i = 0; i < runs; i++) {
        if (use_k) {
            sprintf(command, "%s %d %d %d 2>&1", executable, CURRENT_N, CURRENT_K, CURRENT_NPROCS);
        } else {
            sprintf(command, "%s %d %d 2>&1", executable, CURRENT_N, CURRENT_NPROCS);
        }
        fp = popen(command, "r");
        
        if (fp == NULL) {
            printf("Error: Failed to run %s\n", executable);
            return -1.0;
        }
        
        elapsed = -1.0;
        
        printf("\n");
        printf("╔══════════════════════════════════════════════════════════════════╗\n");
        printf("║  RUN %-59d ║\n", i + 1);
        printf("╚══════════════════════════════════════════════════════════════════╝\n");
        
        while (fgets(output, sizeof(output), fp) != NULL) {
            printf("%s", output);
            
            char *time_pos = strstr(output, "Execution time");
            if (time_pos != NULL) {
                char *colon_pos = strchr(time_pos, ':');
                if (colon_pos != NULL) {
                    char *num_start = colon_pos + 1;
                    while (*num_start == ' ' || *num_start == '\t') {
                        num_start++;
                    }
                    sscanf(num_start, "%lf", &elapsed);
                }
            }
        }
        
        pclose(fp);
        
        if (elapsed < 0) {
            printf("  Run %2d: ERROR - Could not find execution time\n", i + 1);
            elapsed = 0.0;
        }
        
        times[i] = elapsed;
        total += elapsed;
        usleep(100000);
    }
    
    double average = total / runs;
    
    double min_time = times[0];
    double max_time = times[0];
    for (int i = 1; i < runs; i++) {
        if (times[i] < min_time) min_time = times[i];
        if (times[i] > max_time) max_time = times[i];
    }
    
    printf("\n");
    printf("╔══════════════════════════════════════════════════════════════════╗\n");
    printf("║  RESULTS FOR %-51s ║\n", description);
    printf("╠══════════════════════════════════════════════════════════════════╣\n");
    printf("║  Number of runs:   %-45d ║\n", runs);
    printf("║  Average time:     %-37f seconds ║\n", average);
    printf("║  Minimum time:     %-37f seconds ║\n", min_time);
    printf("║  Maximum time:     %-37f seconds ║\n", max_time);
    printf("╚══════════════════════════════════════════════════════════════════╝\n");
    
    return average;
}

// ==================== COMPILE FUNCTIONS ====================

void compile_sequential() {
    printf("Compiling sequential version with %s...\n", get_func_flag());
    char command[512];
    sprintf(command, "gcc integration.c -o integration_c -lm %s", get_func_flag());
    system(command);
    printf("Compilation complete!\n");
}

void compile_with_mutex(int progressive) {
    char command[512];
    if (progressive) {
        printf("Compiling with_mutex_progressive version with %s...\n", get_func_flag());
        sprintf(command, "gcc -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast -o integration_with_mutex_progressive integration_with_mutex_progressive.c -lpthread -lm %s", get_func_flag());
    } else {
        printf("Compiling with_mutex version with %s...\n", get_func_flag());
        sprintf(command, "gcc -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast -o integration_with_mutex integration_with_mutex.c -lpthread -lm %s", get_func_flag());
    }
    system(command);
    printf("Compilation complete!\n");
}

void compile_without_mutex(int progressive) {
    char command[512];
    if (progressive) {
        printf("Compiling without_mutex_progressive version with %s...\n", get_func_flag());
        sprintf(command, "gcc -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast -o integration_without_mutex_progressive integration_without_mutex_progressive.c -lpthread -lm %s", get_func_flag());
    } else {
        printf("Compiling without_mutex version with %s...\n", get_func_flag());
        sprintf(command, "gcc -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast -o integration_without_mutex integration_without_mutex.c -lpthread -lm %s", get_func_flag());
    }
    system(command);
    printf("Compilation complete!\n");
}

void compile_round_robin(int modify_f) {
    char command[512];
    if (modify_f) {
        printf("Compiling round_robin_modified version with -DFUNC_ROUND_ROBIN...\n");
        sprintf(command, "gcc -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast -o integration_round_robin_modified integration_round_robin_modified.c -lpthread -lm -DFUNC_ROUND_ROBIN");
    } else {
        printf("Compiling round_robin version with %s...\n", get_func_flag());
        sprintf(command, "gcc -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast -o integration_round_robin integration_round_robin.c -lpthread -lm %s", get_func_flag());
    }
    system(command);
    printf("Compilation complete!\n");
}

void compile_task_queue(int modify_f) {
    char command[512];
    if (modify_f) {
        printf("Compiling task_queue_modified version with -DFUNC_TASK_QUEUE...\n");
        sprintf(command, "gcc -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast -o integration_task_queue_modified integration_task_queue_modified.c -lpthread -lm -DFUNC_TASK_QUEUE");
    } else {
        printf("Compiling task_queue version with %s...\n", get_func_flag());
        sprintf(command, "gcc -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast -o integration_task_queue integration_task_queue.c -lpthread -lm %s", get_func_flag());
    }
    system(command);
    printf("Compilation complete!\n");
}

// ==================== RUN FUNCTIONS ====================

void run_sequential_single() {
    compile_sequential();
    
    printf("\n");
    printf("╔══════════════════════════════════════════════════════════════════╗\n");
    printf("║  Running Sequential Integration (single run)                     ║\n");
    printf("║  N = %d                                                   ║\n", CURRENT_N);
    printf("║  %s                                                       ║\n", get_func_description());
    printf("╚══════════════════════════════════════════════════════════════════╝\n");
    printf("\n");
    
    char command[512];
    sprintf(command, "./integration_c %d", CURRENT_N);
    system(command);
}

void run_sequential_multiple() {
    compile_sequential();
    
    const char *executable = "./integration_c";
    const char *description = "Sequential Integration";
    
    char full_description[200];
    sprintf(full_description, "%s - N=%d, %s", description, CURRENT_N, get_func_description());
    
    double times[1000];
    double total = 0.0;
    FILE *fp;
    char command[512];
    char output[4096];
    double elapsed;
    
    printf("\n");
    printf("╔══════════════════════════════════════════════════════════════════╗\n");
    printf("║  Running %-55s  ║\n", full_description);
    printf("║  %d runs...                                                      ║\n", CURRENT_RUNS);
    printf("╚══════════════════════════════════════════════════════════════════╝\n");
    
    for (int i = 0; i < CURRENT_RUNS; i++) {
        sprintf(command, "%s %d 2>&1", executable, CURRENT_N);
        fp = popen(command, "r");
        
        if (fp == NULL) {
            printf("Error: Failed to run %s\n", executable);
            return;
        }
        
        elapsed = -1.0;
        
        printf("\n");
        printf("╔══════════════════════════════════════════════════════════════════╗\n");
        printf("║  RUN %-59d ║\n", i + 1);
        printf("╚══════════════════════════════════════════════════════════════════╝\n");
        
        while (fgets(output, sizeof(output), fp) != NULL) {
            printf("%s", output);
            
            char *time_pos = strstr(output, "Execution time");
            if (time_pos != NULL) {
                char *colon_pos = strchr(time_pos, ':');
                if (colon_pos != NULL) {
                    char *num_start = colon_pos + 1;
                    while (*num_start == ' ' || *num_start == '\t') {
                        num_start++;
                    }
                    sscanf(num_start, "%lf", &elapsed);
                }
            }
        }
        
        pclose(fp);
        
        if (elapsed < 0) {
            printf("  Run %2d: ERROR - Could not find execution time\n", i + 1);
            elapsed = 0.0;
        }
        
        times[i] = elapsed;
        total += elapsed;
        usleep(100000);
    }
    
    double average = total / CURRENT_RUNS;
    
    double min_time = times[0];
    double max_time = times[0];
    for (int i = 1; i < CURRENT_RUNS; i++) {
        if (times[i] < min_time) min_time = times[i];
        if (times[i] > max_time) max_time = times[i];
    }
    
    printf("\n");
    printf("╔══════════════════════════════════════════════════════════════════╗\n");
    printf("║  RESULTS FOR %-51s  ║\n", full_description); 
    printf("╠══════════════════════════════════════════════════════════════════╣\n");
    printf("║  Number of runs:   %-45d ║\n", CURRENT_RUNS);
    printf("║  Average time:     %-37f seconds ║\n", average);
    printf("║  Minimum time:     %-37f seconds ║\n", min_time);
    printf("║  Maximum time:     %-37f seconds ║\n", max_time);
    printf("╚══════════════════════════════════════════════════════════════════╝\n");
}

void run_with_mutex(int progressive) {
    compile_with_mutex(progressive);
    
    const char *executable = progressive ? "./integration_with_mutex_progressive" : "./integration_with_mutex";
    const char *description = progressive ? "With Mutex (Progressive)" : "With Mutex (Normal)";
    
    char full_description[200];
    sprintf(full_description, "%s - N=%d, Threads=%d, %s", description, CURRENT_N, CURRENT_NPROCS, get_func_description());
    
    run_multiple_times(executable, CURRENT_RUNS, full_description, 0);
}

void run_without_mutex(int progressive) {
    compile_without_mutex(progressive);
    
    const char *executable = progressive ? "./integration_without_mutex_progressive" : "./integration_without_mutex";
    const char *description = progressive ? "Without Mutex (Progressive)" : "Without Mutex (Normal)";
    
    char full_description[200];
    sprintf(full_description, "%s - N=%d, Threads=%d, %s", description, CURRENT_N, CURRENT_NPROCS, get_func_description());
    
    run_multiple_times(executable, CURRENT_RUNS, full_description, 0);
}

void run_round_robin(int modify_f) {
    compile_round_robin(modify_f);
    
    const char *executable = modify_f ? "./integration_round_robin_modified" : "./integration_round_robin";
    const char *description = modify_f ? "Round Robin (Modified f(x))" : "Round Robin (Normal)";
    
    char full_description[200];
    
    if (modify_f) {
        sprintf(full_description, "%s - N=%d, Threads=%d (narrow continuous heavy region)", 
                description, CURRENT_N, CURRENT_NPROCS);
    } else {
        sprintf(full_description, "%s - N=%d, Threads=%d, %s", 
                description, CURRENT_N, CURRENT_NPROCS, get_func_description());
    }
    
    run_multiple_times(executable, CURRENT_RUNS, full_description, 0);
}

void run_task_queue(int modify_f) {
    compile_task_queue(modify_f);
    
    const char *executable = modify_f ? "./integration_task_queue_modified" : "./integration_task_queue";
    const char *description = modify_f ? "Task Queue (Modified f(x))" : "Task Queue (Normal)";
    
    char full_description[200];
    
    if (modify_f) {
        sprintf(full_description, "%s - N=%d, K=%d, Threads=%d (second-quarter rare heavy points)", 
                description, CURRENT_N, CURRENT_K, CURRENT_NPROCS);
    } else {
        sprintf(full_description, "%s - N=%d, K=%d, Threads=%d, %s", 
                description, CURRENT_N, CURRENT_K, CURRENT_NPROCS, get_func_description());
    }
    
    run_multiple_times(executable, CURRENT_RUNS, full_description, 1);
}

// ==================== CONFIGURATION MENU ====================

void configure_settings() {
    int choice;
    int new_n, new_nprocs, new_k, new_runs;
    
    clear_screen();
    print_header(" CONFIGURATION SETTINGS ");
    printf("\n");
    printf("  Current N (iterations)        : %d\n", CURRENT_N);
    printf("  Current number of threads     : %d\n", CURRENT_NPROCS);
    printf("  Current K (iterations/task)   : %d (for Task Queue)\n", CURRENT_K);
    printf("  Current number of runs        : %d (for statistics)\n", CURRENT_RUNS);
    printf("  Current function f(x)         : %s\n", get_func_description());
    printf("\n");
    print_option(1, "Change N (iterations)");
    print_option(2, "Change number of threads");
    print_option(3, "Change K (iterations per task for Task Queue)");
    print_option(4, "Change number of runs (for statistics)");
    print_option(5, "Choose integration function f(x)");
    print_option(6, "Back to Main Menu");
    printf("\n");
    printf("Enter your choice: ");
    scanf("%d", &choice);
    
    switch (choice) {
        case 1:
            printf("\nEnter new N (e.g., 500000, 1000000, 5000000): ");
            scanf("%d", &new_n);
            if (new_n > 0) {
                CURRENT_N = new_n;
                printf("N set to %d\n", CURRENT_N);
            } else {
                printf("Invalid N! Keeping %d\n", CURRENT_N);
            }
            wait_for_enter();
            break;
            
        case 2:
            printf("\nEnter number of threads (1, 2, 4, 8, 12): ");
            scanf("%d", &new_nprocs);
            if (new_nprocs > 0) {
                CURRENT_NPROCS = new_nprocs;
                printf("Number of threads set to %d\n", CURRENT_NPROCS);
            } else {
                printf("Invalid number! Keeping %d\n", CURRENT_NPROCS);
            }
            wait_for_enter();
            break;
            
        case 3:
            printf("\nEnter K (iterations per task, e.g., 100, 1000, 10000): ");
            scanf("%d", &new_k);
            if (new_k > 0) {
                CURRENT_K = new_k;
                printf("K set to %d\n", CURRENT_K);
            } else {
                printf("Invalid K! Keeping %d\n", CURRENT_K);
            }
            wait_for_enter();
            break;
            
        case 4:
            printf("\nEnter number of runs (e.g., 10, 20, 30): ");
            scanf("%d", &new_runs);
            if (new_runs > 0) {
                CURRENT_RUNS = new_runs;
                printf("Number of runs set to %d\n", CURRENT_RUNS);
            } else {
                printf("Invalid number! Keeping %d\n", CURRENT_RUNS);
            }
            wait_for_enter();
            break;
            
        case 5:
            printf("\nSelect f(x) function:\n");
            printf("  1. f(x) = x² (lightweight, uniform)\n");
            printf("  2. f(x) = narrow continuous heavy region (Round Robin wins)\n");
            printf("  3. f(x) = second-quarter rare heavy points (Task Queue wins)\n");
            printf("Enter choice (1-3): ");
            scanf("%d", &CURRENT_FUNC);
            if (CURRENT_FUNC < 1 || CURRENT_FUNC > 3) {
                printf("Invalid choice! Setting to default (1)\n");
                CURRENT_FUNC = 1;
            }
            printf("Function set to: %s\n", get_func_description());
            wait_for_enter();
            break;
            
        case 6:
            break;
            
        default:
            printf("Invalid choice!\n");
            wait_for_enter();
    }
}

// ==================== MAIN MENU ====================

int main() {
    int choice, subchoice, progressive_choice, modify_f_choice, seq_choice;
    
    while (1) {
        clear_screen();
        print_header(" INTEGRATION CALCULATOR - MAIN MENU ");
        printf("\n");
        printf("  Current Configuration:\n");
        printf("    N (iterations)          : %d\n", CURRENT_N);
        printf("    Number of threads       : %d\n", CURRENT_NPROCS);
        printf("    K (iterations/task)     : %d (for Task Queue)\n", CURRENT_K);
        printf("    Number of runs          : %d (for statistics)\n", CURRENT_RUNS);
        printf("    Function f(x)           : %s\n", get_func_description());
        printf("\n");
        print_option(1, "Configure Settings (N, Threads, K, Runs, f(x))");
        print_option(2, "Sequential Integration");
        print_option(3, "Parallel Integration (multiple runs, average time)");
        print_option(4, "Exit");
        printf("\n");
        printf("Enter your choice: ");
        scanf("%d", &choice);
        
        switch (choice) {
            case 1:
                configure_settings();
                break;
                
            case 2:
                clear_screen();
                print_header(" SEQUENTIAL INTEGRATION ");
                printf("\n");
                print_option(1, "Single run");
                print_option(2, "Multiple runs (statistics)");
                printf("\n");
                printf("Enter your choice: ");
                scanf("%d", &seq_choice);
                
                if (seq_choice == 1) {
                    run_sequential_single();
                } else if (seq_choice == 2) {
                    run_sequential_multiple();
                } else {
                    printf("Invalid choice!\n");
                }
                wait_for_enter();
                break;
                
            case 3:
                while (1) {
                    clear_screen();
                    print_header(" PARALLEL INTEGRATION - SELECT METHOD ");
                    printf("\n");
                    printf("  Current: N=%d, Threads=%d, K=%d, Runs=%d\n", CURRENT_N, CURRENT_NPROCS, CURRENT_K, CURRENT_RUNS);
                    printf("  Function: %s\n", get_func_description());
                    printf("\n");
                    print_option(1, "With Mutex (Static Partitioning)");
                    print_option(2, "Without Mutex (Static Partitioning)");
                    print_option(3, "Round Robin Scheduling");
                    print_option(4, "Task Queue (Dynamic Scheduling)");
                    print_option(5, "Back to Main Menu");
                    printf("\n");
                    printf("Enter your choice: ");
                    scanf("%d", &subchoice);
                    
                    switch (subchoice) {
                        case 1:
                            clear_screen();
                            print_header(" WITH MUTEX - STATIC PARTITIONING ");
                            printf("\n");
                            print_option(1, "Without Progressive Update");
                            print_option(2, "With Progressive Update (every 10%% of N)");
                            printf("\n");
                            printf("Enter your choice: ");
                            scanf("%d", &progressive_choice);
                            
                            if (progressive_choice == 1) {
                                run_with_mutex(0);
                            } else if (progressive_choice == 2) {
                                run_with_mutex(1);
                            } else {
                                printf("Invalid choice!\n");
                            }
                            wait_for_enter();
                            break;
                            
                        case 2:
                            clear_screen();
                            print_header(" WITHOUT MUTEX - STATIC PARTITIONING ");
                            printf("\n");
                            print_option(1, "Without Progressive Update");
                            print_option(2, "With Progressive Update (every 10%% of N)");
                            printf("\n");
                            printf("Enter your choice: ");
                            scanf("%d", &progressive_choice);
                            
                            if (progressive_choice == 1) {
                                run_without_mutex(0);
                            } else if (progressive_choice == 2) {
                                run_without_mutex(1);
                            } else {
                                printf("Invalid choice!\n");
                            }
                            wait_for_enter();
                            break;
                            
                        case 3:
                            clear_screen();
                            print_header(" ROUND ROBIN SCHEDULING ");
                            printf("\n");
                            printf("  Note: Round Robin (interleaved) scheduling distributes points\n");
                            printf("        with a fixed step (i = thread_id + k * thread_count).\n");
                            printf("        To make Round Robin WIN, we use a f(x) with a VERY NARROW,\n");
                            printf("        CONTINUOUS heavy region (first 0.01%% of the interval).\n");
                            printf("        Round Robin spreads this region evenly across threads,\n");
                            printf("        while Task Queue (with K=100) puts it all in one chunk.\n\n");
                            print_option(1, "Use current f(x) from configuration");
                            print_option(2, "Force f(x) = NARROW CONTINUOUS heavy region (for Round Robin to win)");
                            printf("\n");
                            printf("Enter your choice: ");
                            scanf("%d", &modify_f_choice);
                            
                            if (modify_f_choice == 1) {
                                run_round_robin(0);
                            } else if (modify_f_choice == 2) {
                                run_round_robin(1);
                            } else {
                                printf("Invalid choice!\n");
                            }
                            wait_for_enter();
                            break;
                            
                        case 4:
                            clear_screen();
                            print_header(" TASK QUEUE (DYNAMIC SCHEDULING) ");
                            printf("\n");
                            printf("  Note: Task Queue splits work into chunks (K=100) and assigns dynamically.\n");
                            printf("        To make Task Queue WIN, we use a f(x) with the following properties:\n");
                            printf("        - Heavy points exist ONLY in the second quarter [N/4, N/2).\n");
                            printf("        - Within that region, only 1/50000 points are heavy (very rare).\n");
                            printf("        - Each heavy point executes 200,000 trig operations (sin*cos).\n");
                            printf("        Result: Static partitioning (Mutex) overloads thread 1.\n");
                            printf("                Round Robin distributes unevenly (few points -> imbalance).\n");
                            printf("                Task Queue dynamically balances all threads -> WINS.\n\n");
                            print_option(1, "Use current f(x) from configuration");
                            print_option(2, "Force f(x) = second-quarter rare heavy points (for Task Queue to win)");
                            printf("\n");
                            printf("Enter your choice: ");
                            scanf("%d", &modify_f_choice);
                            
                            if (modify_f_choice == 1) {
                                run_task_queue(0);
                            } else if (modify_f_choice == 2) {
                                run_task_queue(1);
                            } else {
                                printf("Invalid choice!\n");
                            }
                            wait_for_enter();
                            break;
                            
                        case 5:
                            goto main_menu;
                            
                        default:
                            printf("Invalid choice!\n");
                            wait_for_enter();
                    }
                }
                break;
                
            case 4:
                printf("\nExiting...\n");
                return 0;
                
            default:
                printf("Invalid choice!\n");
                wait_for_enter();
        }
        main_menu:;
    }
    
    return 0;
}