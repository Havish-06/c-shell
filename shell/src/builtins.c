#include "include/shell.h"
int compare_strings(const void *a, const void *b) {
    const char *str_a = *(const char **)a;
    const char *str_b = *(const char **)b;
    return strcmp(str_a, str_b);
}
void evaluate_hop(char* shellhome, char* prev_cwd, int start, int end) {
    char curr_cwd[1024];
    getcwd(curr_cwd, sizeof(curr_cwd));
    if (end - start == 0) {
        if (chdir(shellhome) == 0) strcpy(prev_cwd, curr_cwd);
        return;
    }
    for (int i = start + 1; i <= end; i++) {
        if (strcmp(tokens[i].val, ".") == 0) continue;
        else if (strcmp(tokens[i].val, "~") == 0) { if (chdir(shellhome) == 0) strcpy(prev_cwd, curr_cwd); }
        else if (strcmp(tokens[i].val, "..") == 0) { if (chdir("..") == 0) 
        strcpy(prev_cwd, curr_cwd); }
        else if (strcmp(tokens[i].val, "-") == 0) {
            if (strlen(prev_cwd) > 0) {
                char temp[1024];
                getcwd(temp, sizeof(temp));
                if (chdir(prev_cwd) == 0) strcpy(prev_cwd, temp);
            }
        } else {
            if (chdir(tokens[i].val) != 0) printf("No such directory!\n");
            else strcpy(prev_cwd, curr_cwd);
        }
    }
}

void evaluate_reveal(char* shellhome, char* prev_cwd, int start, int end) {
    // --- This first part for parsing arguments and finding the path remains the same ---
    //  printf("DEBUG: Entered evaluate_reveal. The value of prev_cwd is: \"%s\"\n", prev_cwd); // <-- ADD THIS LINE
    
    char curr_cwd[1024], *real = NULL;
    getcwd(curr_cwd, sizeof(curr_cwd));
    int flag_a = 0, flag_l = 0, path = 0, dir_idx = 0;
    for (int i = start + 1; i <= end && tokens[i].val[0]!='>' ; i++) {
        if (tokens[i].val[0] == '-'&& tokens[i].val[1] != '\0' ) {
            if (strchr(tokens[i].val, 'a')) flag_a = 1;
            if (strchr(tokens[i].val, 'l')) flag_l = 1;
        } else {
            path++;
            dir_idx = i;
            if (path >= 2) { printf("reveal: Invalid Syntax!\n"); return; }
        }
    }
    if (path == 0) real = strdup(curr_cwd);
    else {
        if (strcmp(tokens[dir_idx].val, ".") == 0) real = strdup(curr_cwd);
        else if (strcmp(tokens[dir_idx].val, "~") == 0) real = strdup(shellhome);
         else if (strcmp(tokens[dir_idx].val, "-") == 0) {
            // CHECK if prev_cwd is valid before using it
             if (prev_cwd == NULL || prev_cwd[0] == '\0') {
                printf("No such directory!\n");
                free(real); // 'real' is likely NULL here, but freeing it is safe
                return;     // Exit the function immediately
            }
            real = strdup(prev_cwd);
        }       else if (strcmp(tokens[dir_idx].val, "..") == 0) { asprintf(&real, "%s/..", curr_cwd); }
        else if (tokens[dir_idx].val[0] == '~') { asprintf(&real, "%s%s", shellhome, tokens[dir_idx].val + 1); }
        else real = strdup(tokens[dir_idx].val);
    }
    
    DIR* dir_ptr = opendir(real);
    if (!dir_ptr) {
        printf("No such directory!\n");
        free(real);
        return;
    }

    // --- MODIFIED LOGIC STARTS HERE ---

    // 1. Read all file names into a dynamic array
    char **filenames = NULL;
    int file_count = 0;
    struct dirent* f;
    while ((f = readdir(dir_ptr))) {
        // Apply the '-a' filter before storing
        if (flag_a == 0 && f->d_name[0] == '.') {
            continue;
        }
        
        file_count++;
        filenames = realloc(filenames, file_count * sizeof(char *));
        if (filenames == NULL) { /* Handle memory error */ return; }
        filenames[file_count - 1] = strdup(f->d_name);
    }
    closedir(dir_ptr);

    // 2. Sort the array of file names
    if (file_count > 0) {
        qsort(filenames, file_count, sizeof(char *), compare_strings);
    }

    // 3. Print the sorted list
    for (int i = 0; i < file_count; i++) {
        if (!flag_l) {
            printf("%s ", filenames[i]);
        } else {
            printf("%s\n", filenames[i]);
        }
    }
    // Add a final newline if not in long format and if files were printed
    if (!flag_l && file_count > 0) {
        printf("\n");
    }

    // 4. Clean up all allocated memory
    for (int i = 0; i < file_count; i++) {
        free(filenames[i]); // Free each duplicated string
    }
    free(filenames); // Free the array of pointers
    free(real);      // Free the path string
}


// New function signature
void evaluate_log(char* history[], int* history_size, int* history_old, int start, int end, char* shell_home, char* prev_cwd) {
    if (end - start == 0) {
        for (int i = 0; i < *history_size; i++) {
            int index = (*history_old + i) % 15;
            printf("%s\n",  history[index]);
        }
    } else if (end - start == 1 && strcmp(tokens[start + 1].val, "purge") == 0) {
        for (int i = 0; i < 15; i++) { free(history[i]); history[i] = NULL; }
        *history_size = 0; *history_old = 0;
        save_history(history, *history_size, *history_old);
    } else if (end - start == 2 && strcmp(tokens[start + 1].val, "execute") == 0) {
        char *endptr;
        long index = strtol(tokens[start + 2].val, &endptr, 10);
        if (*endptr != '\0' || index < 1 || index > *history_size) {
            printf("log: Invalid syntax!\n");
            return;
        }
        int actual_index = (*history_old + index - 1) % 15;
        char *historical_cmd = strdup(history[actual_index]);
        printf("%s\n", historical_cmd);
        tokenize(historical_cmd);
        log_there=1;
        execute(history, history_size, history_old, shell_home, prev_cwd, 0, historical_cmd);
 // Tokenize for execution, though not directly executed here.
        free(historical_cmd);
        
    } else {
        printf("log: Invalid Syntax!\n");
    }
}

int compare_jobs(const void *a, const void *b) {
    // The arguments are pointers to pointers to Job structs.
    const struct Job *job_a = *(const struct Job **)a;
    const struct Job *job_b = *(const struct Job **)b;
    
    return strcmp(job_a->command, job_b->command);
}

void evaluate_activities() {
    if (job_count == 0) {
        return;
    }

    struct Job *sorted_jobs[100]; 
    for (int i = 0; i < job_count; i++) {
        sorted_jobs[i] = &jobs[i];
    }
    qsort(sorted_jobs, job_count, sizeof(struct Job *), compare_jobs);

    for (int i = 0; i < job_count; i++) {
        printf("[%d] : %s - %s\n", 
               sorted_jobs[i]->pgid, 
               sorted_jobs[i]->command, 
               sorted_jobs[i]->status);
    }
}

void execute_fg(int start, int end) {
    int job_id = -1;
    if (end > start) job_id = atoi(tokens[start + 1].val);
    int job_idx = (job_id == -1 && job_count > 0) ? job_count - 1 : find_job_by_id(job_id);
    
    if (job_idx == -1) { printf("No such job\n"); return; }
    
    int pgid = jobs[job_idx].pgid;
    printf("%s\n", jobs[job_idx].command);
    
    if (strcmp(jobs[job_idx].status, "Stopped") == 0) {
        if(kill(-pgid, SIGCONT) < 0) perror("kill (SIGCONT)");
    }
    
    strcpy(foreground_command, jobs[job_idx].command);
    remove_job_by_pgid(pgid);
    foreground_pgid = pgid;
    
    tcsetpgrp(STDIN_FILENO, pgid);
    int status;
    waitpid(-pgid, &status, WUNTRACED);
    tcsetpgrp(STDIN_FILENO, shell_pgid);
    
    if (WIFSTOPPED(status)) {
        jobs[job_count].job_id = next_job_id++;
        jobs[job_count].pgid = pgid;
        strcpy(jobs[job_count].command, foreground_command);
        strcpy(jobs[job_count].status, "Stopped");
        job_count++;
        printf("\n[%d] Stopped %s\n", jobs[job_count-1].job_id, jobs[job_count-1].command);
    }
    
    foreground_pgid = 0;
    foreground_command[0] = '\0';
}

void execute_bg(int start, int end) {
    int job_id = -1;
    if (end > start) job_id = atoi(tokens[start + 1].val);
    int job_idx = (job_id == -1 && job_count > 0) ? job_count - 1 : find_job_by_id(job_id);
    
    if (job_idx == -1) { printf("bg: No such job\n"); return; }
    if (strcmp(jobs[job_idx].status, "Running") == 0) { printf("Job already running\n"); return; }
    
    if(kill(-jobs[job_idx].pgid, SIGCONT) < 0) perror("kill (SIGCONT)");
    strcpy(jobs[job_idx].status, "Running");
    printf("[%d] %s &\n", jobs[job_idx].job_id, jobs[job_idx].command);
}