#ifndef SHELL_H
#define SHELL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdbool.h>
#include <dirent.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>
#include <termios.h>
#include <string.h> 

#define HISTORY_FILE ".myshell_history"


typedef enum {
    TOKEN_NAME, TOKEN_PIPE, TOKEN_AMP, TOKEN_SEMI,
    TOKEN_INPUT, TOKEN_OUTPUT, TOKEN_OUTPUT_APPEND, TOKEN_END
} TokenType;

typedef struct token {
    TokenType type;
    char val[100];
} token;

struct Job {
    int job_id;
    pid_t pgid;
    char command[1000];
    char status[20];
};


extern token tokens[500];
extern int token_count;
extern int pos;

extern struct Job jobs[100];
extern int job_count;
extern int next_job_id;

extern int log_there;

extern pid_t shell_pgid;
extern pid_t foreground_pgid;
extern char foreground_command[1000];


// parser.c
bool tokenize(char* buffer);
bool parse_shellcmd();

// builtins.c
void evaluate_hop(char* shellhome, char* prev_cwd, int start, int end);
void evaluate_reveal(char* shellhome, char* prev_cwd, int start, int end);
// New function signature
void evaluate_log(char* history[], int* history_size, int* history_old, int start, int end, char* shell_home, char* prev_cwd);
void evaluate_activities();
void execute_fg(int start, int end);
void execute_bg(int start, int end);

// execute.c
void execute_sequence(char *buffer, char* history[], int *history_size, int *history_old, char* shell_home, char* prev_cwd);
void execute(char* history[], int *history_size, int *history_old, char* shell_home, char* prev_cwd, int is_background, char* full_command);

// jobs.c
void check_background_jobs();
void remove_job_by_pgid(pid_t pgid);
int find_job_by_id(int job_id);
int find_job_by_pgid(pid_t pgid);

// utils.c
void prompt(char* shellhome);
void setup_signal_handlers();
void save_history(char* history[], int history_size, int history_old);
void load_history(char* history[], int *history_size, int *history_old);
void handle_sigint(int sig);
void handle_sigtstp(int sig);

#endif // SHELL_H