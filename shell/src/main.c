#include "include/shell.h"

// --- Global Variable Definitions ---
token tokens[500];
int token_count = 0;
int pos = 0;

struct Job jobs[100];
int job_count = 0;
int next_job_id = 1;

int log_there = 0;

int shell_pgid = 0;
int foreground_pgid = 0;
char foreground_command[1000];

int main() {
    char* shell_home = getcwd(NULL, 0);
    char* prev_cwd = malloc(1024); // Allocate 1024 bytes for the path
    prev_cwd[0] = '\0'; // Initialize it to an empty string
// Assuming allocation was successful..
    char* history[15] = {NULL};
    int history_size = 0, history_old = 0;
    
    load_history(history, &history_size, &history_old);
    
    shell_pgid = getpgrp();
    setup_signal_handlers();
    signal(SIGTTIN, SIG_IGN);
    signal(SIGTTOU, SIG_IGN);

    while(1) {
        check_background_jobs();
        log_there = 0;
        prompt(shell_home);
        
        char* buffer = NULL;
        size_t buf_size = 0;
        ssize_t line_size = getline(&buffer, &buf_size, stdin);

        if (line_size < 0) { // Handle Ctrl-D (EOF)
            printf("logout\n");
            for(int i = 0; i < job_count; i++) kill(-jobs[i].pgid, SIGKILL);
            exit(0);
        }
        buffer[strcspn(buffer, "\n")] = 0;

        if (strlen(buffer) == 0) {
            free(buffer);
            continue;
        }

        char buffer_copy_for_hist[1024];
        strcpy(buffer_copy_for_hist, buffer);
        
        if (!tokenize(buffer) || !parse_shellcmd()) {
            printf("Invalid Syntax!\n");
            free(buffer);
            continue;
        }

        if (!log_there) {
            int is_duplicate = 0;
            if (history_size > 0) {
                int last_index = (history_old + history_size - 1) % 15;
                if(last_index < 0) last_index += 15;
                is_duplicate = (history[last_index] != NULL) && (strcmp(buffer_copy_for_hist, history[last_index]) == 0);
            }
            if (!is_duplicate) {
                if (history_size < 15) {
                    history[history_size++] = strdup(buffer_copy_for_hist);
                } else {
                    free(history[history_old]);
                    history[history_old] = strdup(buffer_copy_for_hist);
                    history_old = (history_old + 1) % 15;
                }
                save_history(history, history_size, history_old);
            }
        }

        execute_sequence(buffer, history, &history_size, &history_old, shell_home, prev_cwd);
        free(buffer);
    }
    
    free(shell_home);
    free(prev_cwd);
    return 0;
}