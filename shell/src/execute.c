#include "include/shell.h"

void execute(char* history[], int *history_size, int *history_old, char* shell_home, char* prev_cwd, int is_background, char* full_command) {
    int cmd_divs[100][2];
    cmd_divs[0][0] = 0;
    int n_cmds = 0;
    
    for (int i = 0; tokens[i].type != TOKEN_END; i++) {
        if (tokens[i].type == TOKEN_PIPE) {
            cmd_divs[n_cmds++][1] = i - 1;
            cmd_divs[n_cmds][0] = i + 1;
        }
        if (tokens[i+1].type == TOKEN_END) {
            cmd_divs[n_cmds][1] = i;
            n_cmds++;
            break;
        }
    }

    // In execute.c

if (n_cmds == 1) {
    char* cmd = tokens[0].val;

    // Check if it's a built-in that prints output (and thus can be redirected)
    if (strcmp(cmd, "reveal") == 0 || strcmp(cmd, "activities") == 0) {
        int saved_stdout = -1;
        int token_end = cmd_divs[0][1];

        // Loop through the command's tokens to find a redirection operator
        for (int k = 0; k <= cmd_divs[0][1]; k++) {
            if (tokens[k].type == TOKEN_OUTPUT || tokens[k].type == TOKEN_OUTPUT_APPEND) {
                
                // 1. SAVE the original standard output
                saved_stdout = dup(STDOUT_FILENO);

                int flags = O_WRONLY | O_CREAT;
                if (tokens[k].type == TOKEN_OUTPUT_APPEND) {
                    flags |= O_APPEND;
                } else {
                    flags |= O_TRUNC;
                }
                
                int fd = open(tokens[k + 1].val, flags, 0644);

                if (fd < 0) {
                    fprintf(stderr, "Unable to create file for writing\n");
                    close(saved_stdout); // Close the saved descriptor
                    return; // Return to prompt without crashing
                }
                
                // 2. REDIRECT stdout to the file
                dup2(fd, STDOUT_FILENO);
                close(fd);

                token_end = k - 1; // The actual command ends before the '>' token
                break; // Stop after finding the first redirect
            }
        }

        // 3. RUN the built-in command (output goes to file if redirected)
        if (strcmp(cmd, "reveal") == 0) {
            evaluate_reveal(shell_home, prev_cwd, 0, token_end);
        } else {
            evaluate_activities();
        }

        // 4. RESTORE standard output if it was saved
        if (saved_stdout != -1) {
            fflush(stdout); // Important: flush the buffer to the file first
            dup2(saved_stdout, STDOUT_FILENO);
            close(saved_stdout);
        }
        return; // This built-in is handled, so we're done.
    }

    // Handle other built-ins that DON'T get redirected (hop, fg, bg, etc.)
    if (strcmp(cmd, "hop") == 0) { evaluate_hop(shell_home, prev_cwd, 0, cmd_divs[0][1]); return; }
    if (strcmp(cmd, "fg") == 0) { execute_fg(0, cmd_divs[0][1]); return; }
    if (strcmp(cmd, "bg") == 0) { execute_bg(0, cmd_divs[0][1]); return; }
    if (strcmp(cmd, "log") == 0) { evaluate_log(history, history_size, history_old, 0, cmd_divs[0][1], shell_home, prev_cwd); return; }
   if (strcmp(cmd, "ping")==0) {
if (token_count != 4) { printf("Invalid syntax!\n"); return; }
pid_t pid = atoi(tokens[1].val);
int sig = atoi(tokens[2].val);
if (kill(pid, sig) < 0) printf("No such process found\n");
else printf("Sent signal %d to pid %d\n", sig, pid);
return;
} 
}

// If the command was not a built-in handled above, the function will continue
// to the forking logic below to run it as an external command.

    pid_t pgid = 0;
    int pipes[n_cmds - 1][2];
    pid_t child_pids[n_cmds];
    
    for (int i = 0; i < n_cmds - 1; i++) {
        if (pipe(pipes[i]) < 0) { perror("pipe"); return; }
    }
    
    for (int i = 0; i < n_cmds; i++) {
        pid_t pid = fork();
        if (pid < 0) { perror("fork"); return; }
        
        if (pid == 0) { // Child
            signal(SIGINT, SIG_DFL); signal(SIGTSTP, SIG_DFL);
            signal(SIGTTIN, SIG_DFL); signal(SIGTTOU, SIG_DFL);
            
            pgid = (i == 0) ? getpid() : pgid;
            setpgid(0, pgid);
            
            if (i > 0) dup2(pipes[i-1][0], STDIN_FILENO);
            if (i < n_cmds - 1) dup2(pipes[i][1], STDOUT_FILENO);
            
            for (int j = 0; j < n_cmds - 1; j++) { close(pipes[j][0]); close(pipes[j][1]); }
            
            char *args[100];
            int n_args = 0;
            for (int k = cmd_divs[i][0]; k <= cmd_divs[i][1]; k++) {
                if (tokens[k].type == TOKEN_NAME) args[n_args++] = tokens[k].val;
                else if (tokens[k].type == TOKEN_INPUT) { int fd=open(tokens[++k].val, O_RDONLY); if(fd<0){perror("No such file or directory!\n");_exit(1);} dup2(fd, STDIN_FILENO); close(fd); }
                // In execute.c, inside the forked child process logic

else if (tokens[k].type == TOKEN_OUTPUT) {
    k++; // Move to the filename token
    int fd = open(tokens[k].val, O_WRONLY|O_CREAT|O_TRUNC, 0644);
    // Inside the fork() loop in execute.c

if (fd < 0) {
    // Print the specific error message to the standard error stream
    fprintf(stderr, "Unable to create file for writing\n");
    
    // CRITICAL: Still must exit immediately to prevent the shell from hanging
    _exit(1);
}
    dup2(fd, STDOUT_FILENO);
    close(fd);
}
                else if (tokens[k].type == TOKEN_OUTPUT_APPEND) { int fd=open(tokens[++k].val, O_WRONLY|O_CREAT|O_APPEND, 0644); if(fd<0){perror("No such file or directory!");_exit(1);} dup2(fd, STDOUT_FILENO); close(fd); }
            }
            args[n_args] = NULL;
            
            if (strcmp(args[0], "reveal")==0) { evaluate_reveal(shell_home, prev_cwd, cmd_divs[i][0], cmd_divs[i][1]); exit(0); }
            else if (strcmp(args[0], "activities")==0) { evaluate_activities(); exit(0); }

            execvp(args[0], args);
            fprintf(stderr, "Command not found!\n");
            _exit(127);
        } else { // Parent
            child_pids[i] = pid;
            if (i == 0) pgid = pid;
            setpgid(pid, pgid);
        }
    }
    
    for (int i = 0; i < n_cmds - 1; i++) { close(pipes[i][0]); close(pipes[i][1]); }
    
    if (is_background) {
        jobs[job_count].job_id = next_job_id++;
        jobs[job_count].pgid = pgid;
        strcpy(jobs[job_count].command, full_command);
        strcpy(jobs[job_count].status, "Running");
        job_count++;
        printf("[%d] %d\n", jobs[job_count - 1].job_id, pgid);
    } else {
        foreground_pgid = pgid;
        strcpy(foreground_command, full_command);
        tcsetpgrp(STDIN_FILENO, pgid);
        
        int status;
        for (int i = 0; i < n_cmds; i++) {
             waitpid(child_pids[i], &status, WUNTRACED);
             if (WIFSTOPPED(status)) {
                if (find_job_by_pgid(pgid) == -1) {
                    jobs[job_count].job_id = next_job_id++;
                    jobs[job_count].pgid = pgid;
                    strcpy(jobs[job_count].command, full_command);
                    strcpy(jobs[job_count].status, "Stopped");
                    job_count++;
                    printf("\n[%d] Stopped %s\n", jobs[job_count - 1].job_id,jobs[job_count-1].command);
                }
                break;
            }
        }
        
        tcsetpgrp(STDIN_FILENO, shell_pgid);
        foreground_pgid = 0;
        foreground_command[0] = '\0';
    }
}

void execute_sequence (char *buffer, char* history[], int *history_size, int *history_old, char* shell_home, char* prev_cwd) {
    char *cmd_str = strtok(buffer, ";");
    while (cmd_str != NULL) {
        char command_copy[1024];
        strcpy(command_copy, cmd_str);
        
        // Trim leading whitespace
        int start = 0;
        while(command_copy[start] == ' ' || command_copy[start] == '\t') start++;
        
        if (strlen(command_copy + start) == 0) {
            cmd_str = strtok(NULL, ";");
            continue;
        }
        
        tokenize(command_copy + start);
        if (token_count <= 1) {
            cmd_str = strtok(NULL, ";");
            continue;
        }

        int is_background = 0;
        if (tokens[token_count - 2].type == TOKEN_AMP) {
            is_background = 1;
            tokens[token_count - 2].type = TOKEN_END;
            
            // Trim the '&' from the command string for history
            int len = strlen(command_copy + start);
            for(int i = len - 1; i >= 0; i--) {
                if((command_copy + start)[i] == '&' || (command_copy + start)[i] == ' ' || (command_copy + start)[i] == '\t') {
                    (command_copy + start)[i] = '\0';
                } else {
                    break;
                }
            }
        }
        // if(prev_cwd )printf("lol");
        execute(history, history_size, history_old, shell_home, prev_cwd, is_background, command_copy + start);
        cmd_str = strtok(NULL, ";");
    }
}