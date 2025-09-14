#include "include/shell.h"

char* get_path(char *cwd, char* shellhome){
    if (strncmp(shellhome, cwd, strlen(shellhome)) == 0) {
        char* disp = malloc(1024);
        snprintf(disp, 1024, "~%s", cwd + strlen(shellhome));
        return disp;
    } else {
        return strdup(cwd);
    }
}

void prompt(char* shellhome) {
    char hostname[1024], *username, *current_dir, *path;
    gethostname(hostname, 1024);
    username = getenv("USER") ? getenv("USER") : "Unknown";
    current_dir = getcwd(NULL, 0);
    path = get_path(current_dir, shellhome);
    
    printf("<%s@%s:%s> ", username, hostname, path);
    fflush(stdout);
    
    free(current_dir);
    free(path);
}

void handle_sigint(int sig) {
    if (foreground_pgid > 0) {
        kill(-foreground_pgid, SIGINT);
    }
    printf("\n");
}

void handle_sigtstp(int sig) {
    if (foreground_pgid > 0) {
        kill(-foreground_pgid, SIGTSTP);
    }
}

void setup_signal_handlers() {
    struct sigaction sa_int, sa_tstp;
    sa_int.sa_handler = handle_sigint;
    sigemptyset(&sa_int.sa_mask);
    sa_int.sa_flags = SA_RESTART;

    sa_tstp.sa_handler = handle_sigtstp;
    sigemptyset(&sa_tstp.sa_mask);
    sa_tstp.sa_flags = SA_RESTART;

    if (sigaction(SIGINT, &sa_int, NULL) == -1) { perror("sigaction"); }
    if (sigaction(SIGTSTP, &sa_tstp, NULL) == -1) { perror("sigaction"); }
}

void save_history(char* history[], int history_size, int history_old) {
    FILE *file = fopen(HISTORY_FILE, "w");
    if (!file) return;
    for (int i = 0; i < history_size; i++) {
        int index = (history_old + i) % 15;
        if (history[index]) fprintf(file, "%s\n", history[index]);
    }
    fclose(file);
}

void load_history(char* history[], int *history_size, int *history_old) {
    FILE *file = fopen(HISTORY_FILE, "r");
    if (!file) return;
    char line[1024];
    while (fgets(line, sizeof(line), file) != NULL) {
        line[strcspn(line, "\n")] = 0;
        if (*history_size < 15) {
            history[*history_size] = strdup(line);
            (*history_size)++;
        } else {
            free(history[*history_old]);
            history[*history_old] = strdup(line);
            *history_old = (*history_old + 1) % 15;
        }
    }
    fclose(file);
}