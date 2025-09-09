#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<unistd.h>
#include <stdbool.h>
#include <dirent.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h> 
#include<signal.h>
typedef enum {
    TOKEN_NAME, TOKEN_PIPE, TOKEN_AMP, TOKEN_SEMI,
    TOKEN_INPUT, TOKEN_OUTPUT, TOKEN_OUTPUT_APPEND, TOKEN_END
} TokenType;
typedef struct token{
TokenType type;
char val[100]; 
}token;
token tokens[500];
int token_count;
int pos;
 typedef struct Job {
    int job_id;
    int pid;
    char command[1000];
    int active;
}Job;

Job jobs[100];
int job_count = 0;
int next_job_id = 1;
int pgid = 0;
int fg_pgid = -1;
const char* token_type_to_str(TokenType type) {
    switch (type) {
        case TOKEN_NAME:          return "NAME";
        case TOKEN_PIPE:          return "PIPE";
        case TOKEN_AMP:           return "AMP";
        case TOKEN_SEMI:          return "SEMI";
        case TOKEN_INPUT:         return "INPUT";
        case TOKEN_OUTPUT:        return "OUTPUT";
        case TOKEN_OUTPUT_APPEND: return "OUTPUT_APPEND";
        case TOKEN_END:           return "END";
        default:                  return "UNKNOWN";
    }
}
char* get_user()
{
    char *user = getenv("USER");  
    if (user)
        return user;
    else   
    return "Unknown";
}
char* get_cwd()
{char* cwd = malloc(1000);
  return getcwd(cwd,1000);

}
char* get_host(){
    char* temp = malloc(1000);
    if (gethostname(temp, 1000) == 0) {
        return temp;
    }
    else{
        return "Unknown";
    }
}
char* get_path(char *cwd){
    char shell_home[1000];
    getcwd(shell_home, sizeof(shell_home));
    int len = strlen(shell_home);
    if (strncmp(shell_home, cwd, len-1) == 0) {
        char* disp = malloc(1000); 
        disp[0] = '~';
        disp[1] = '\0';
        strcat(disp, cwd + len);
        return disp;
    } else {
        return strdup(cwd); 
    }
}
void prompt()
{

char* hostname = get_host();
char* username= get_user();
char* path= get_path(get_cwd());
printf("<%s:%s:%s> ",username,hostname,path);
fflush(stdout);
return;
}
void sigint_handler(int signo) {
    if (fg_pgid != 0) {
        printf("%d\n",fg_pgid);
        kill(-fg_pgid, SIGINT);  // send SIGINT to the foreground process group
    }
    // do nothing else; shell keeps running
}

void add_token(TokenType type,char* arr,int len)
{
tokens[token_count].type = type;
if (arr) {
    int i;
    for (i = 0; i < len; i++)
    {
        tokens[token_count].val[i] = arr[i];
    }
    tokens[token_count].val[i] = '\0';
}

token_count++;
}
 bool is_delim_char(int c) {
    return c == '|' || c == '&' || c == '>' || c == '<' || c == ';';
}
bool tokenize(char* buffer)
{
    token_count = 0;
    pos=0;
   
    int n = strlen(buffer);
    for(int i =0;i<n;i++)
    {
        if(buffer[i]==' ')continue;
        else if(buffer[i]=='|'){add_token(TOKEN_PIPE,buffer+i,1);continue;}
        else if(buffer[i]=='<'){add_token(TOKEN_INPUT,buffer+i,1);continue;}
        else if(buffer[i]=='>'){
            if(buffer[i+1]=='>')
            {
                add_token(TOKEN_OUTPUT_APPEND,buffer+i,2);
                i++;
                continue;
            }
                else {
                add_token(TOKEN_OUTPUT, buffer+i, 1);
                continue;
            }
        }
        else if(buffer[i]=='&'){add_token(TOKEN_AMP,buffer+i,1);continue;}
        else if(buffer[i]==';'){add_token(TOKEN_SEMI,buffer+i,1);continue;}
        int j = i;
        while (j < n && buffer[j]!=' ' && !is_delim_char((unsigned char)buffer[j]))
        {
            j++;
        }
        if (j > i)
        {
            add_token(TOKEN_NAME, buffer + i, j - i);
            i = j;
            continue;
        }
    }
     add_token(TOKEN_END, "", 0);
     return true;
}
bool parse_atomize(){
    if(tokens[pos].type != TOKEN_NAME)return false;
    else{
       pos++;
        for (;;) {
        TokenType tt = tokens[pos].type;
        if (tt == TOKEN_NAME) {
            pos++;
            continue;
        } else if (tt == TOKEN_INPUT) {
            pos++;
            if (tokens[pos++].type !=TOKEN_NAME) return false; 
            continue;
        } else if (tt == TOKEN_OUTPUT || tt == TOKEN_OUTPUT_APPEND) {
            pos++;
            if (!tokens[pos++].type==TOKEN_NAME) return false;  
            continue;
        } else {
            break;
        }
    }
    return true;
    }
}
bool parse_cmdgroup()
{
    if(!parse_atomize())return false;
    while(tokens[pos].type == TOKEN_PIPE){
        pos++;
        if(!parse_atomize())return false;
    }
    return true;
}
bool parse_shellcmd()
{
    if(!parse_cmdgroup())return false;
    while(tokens[pos].type == TOKEN_SEMI || (tokens[pos].type == TOKEN_AMP && tokens[pos+1].type==TOKEN_NAME)){
        pos++;
        if(!parse_cmdgroup())return false;
     }
    if (tokens[pos].type == TOKEN_AMP) {
        pos++;
    }
    return tokens[pos].type == TOKEN_END;

}
void print_tokens(){
    int i =0;
while(tokens[i].type != TOKEN_END){
    printf("%s ",token_type_to_str(tokens[i].type));
i++;
}
printf("\n");
return;
}
void evaluate_hop(char* shellhome, char* prev_cwd,int start,int end) {
    char curr_cwd[1000];
    getcwd(curr_cwd, sizeof(curr_cwd));
    if (end - start +1 == 1) 
    {
        if (chdir(shellhome) == 0) 
        {
            strcpy(prev_cwd, curr_cwd);
        }
        return;
    }
    for (int i = start+1; i <=end; i++) 
    {
        if (strcmp(tokens[i].val, ".") == 0) 
        {
            continue;
        }
        else if (strcmp(tokens[i].val, "~") == 0) 
        {
            if (chdir(shellhome) == 0) {
                strcpy(prev_cwd, curr_cwd);
            }
        }
        else if (strcmp(tokens[i].val, "..") == 0) 
        {
            if (chdir("..") == 0) {
                strcpy(prev_cwd, curr_cwd);
            }
        }
        else if (strcmp(tokens[i].val, "-") == 0) 
        {
            if (strlen(prev_cwd) > 0) {
                char temp[1000];
                getcwd(temp, sizeof(temp));   
                if (chdir(prev_cwd) == 0) {
                    strcpy(prev_cwd, temp);   
                }
            }
        }
        else 
        {
            if (chdir(tokens[i].val) == 0) 
            {
                strcpy(prev_cwd, curr_cwd);
            } else 
            {
                printf("No such directory!\n");
            }
        }

       
    }
}
void evaluate_reveal(char* shellhome, char* prev_cwd,int start,int end) {

    char curr_cwd[1000];
    char* real = NULL;

    getcwd(curr_cwd, sizeof(curr_cwd));
    int flag_a = 0;
    int flag_l = 0;
    int path = 0;
    int dir = 0;

    for (int i = start+1; i <=end; i++) {
        if (tokens[i].val[0] == '-') {
            if (strchr(tokens[i].val, 'a')) flag_a = 1;
            if (strchr(tokens[i].val, 'l')) flag_l = 1;
            
        } else {
            path++;
            dir = i;
            if (path >= 2) {
                printf("reveal: Invalid Syntax!\n");
                return;
            }
        }
    }

    if (path == 0) {
        real = strdup(curr_cwd);
    } else {
        if (strcmp(tokens[dir].val, ".") == 0) {
            real = strdup(curr_cwd);
        } else if (strcmp(tokens[dir].val, "~") == 0) {
            real = strdup(shellhome);
        } else if (strcmp(tokens[dir].val, "..") == 0) {
            real = malloc(strlen(curr_cwd) + 4);
            strcpy(real, curr_cwd);
            strcat(real, "/..");
        } else if (tokens[dir].val[0] == '~') {
            real = malloc(strlen(shellhome) + strlen(tokens[dir].val));
            strcpy(real, shellhome);
            strcat(real, tokens[dir].val + 1);
        } else {
            real = strdup(tokens[dir].val);
        }
    }

    DIR* dir_ptr = opendir(real);
    if (!dir_ptr) {
        printf("No such directory!\n");
        free(real);
        return;
    }

    char* res[1000];
    struct dirent* f;
    int count = 0;

    while ((f = readdir(dir_ptr))) {
        if (flag_a == 0 && f->d_name[0] == '.') continue;
        res[count] = strdup(f->d_name);
        count++;
    }

    closedir(dir_ptr);

    for (int i = 0; i < count; i++)
    {
        if (flag_l) {
            printf("%s\n", res[i]);
        } else {
            printf("%s ", res[i]);
        }
        free(res[i]);
    }

    if (!flag_l) printf("\n");

    free(real);
}
void cleanup_jobs(int print_status) {
    int status;
    int i = 0;
    while (i < job_count) {
        if (jobs[i].active) {
            int result = waitpid(jobs[i].pid, &status, WNOHANG | WUNTRACED);

            if (result > 0) {
                if (WIFEXITED(status) || WIFSIGNALED(status)) {
                    if (print_status) {
                        if (WIFEXITED(status)) {
                            printf("%s with pid %d exited normally\n", jobs[i].command, jobs[i].pid);
                        } else {
                            printf("%s with pid %d exited abnormally\n", jobs[i].command, jobs[i].pid);
                        }
                    }

                    for (int j = i; j < job_count - 1; j++) {
                        jobs[j] = jobs[j + 1];
                    }
                    job_count--;   
                    continue;      
                }
            }
        }
        i++;
    }
}

void evaluate_activities()
{
    cleanup_jobs(0);
    int check[100];
    for (int i = 0; i < job_count; i++) {
        if (jobs[i].active) {
            check[i] = i;
        }
    }
    for (int i = 0; i < job_count; i++) 
    {
        for (int j = i + 1; j < job_count; j++) {
            if (strcmp(jobs[check[i]].command, jobs[check[j]].command) > 0) {
                int tmp = check[i];
                check[i] = check[j];
                check[j] = tmp;
            }
        }
    }

    for (int i = 0; i < job_count; i++)
    {
        int st;
        char *state = "Running";
        if (waitpid(jobs[check[i]].pid, &st, WNOHANG | WUNTRACED) > 0 && WIFSTOPPED(st)) 
        {
            state = "Stopped";
        }
        printf("[%d] : %s - %s\n", jobs[check[i]].pid, jobs[check[i]].command, state);
    }
}
void execute(char* history[], char* shell_home, char* prev_cwd, int flag) {
    int cmd_divs[100][2];
    cmd_divs[0][0] = 0;
    int n_cmds = 0;

    // Split tokens into pipeline commands
    for (int i = 0; tokens[i].type != TOKEN_END; i++) {
        if (tokens[i].type == TOKEN_PIPE) {
            cmd_divs[n_cmds++][1] = i - 1;
            cmd_divs[n_cmds][0] = i + 1;
        }
        if (tokens[i + 1].type == TOKEN_END) {
            cmd_divs[n_cmds][1] = i;
            n_cmds++;
            break;
        }
    }

    // === Builtins (only if single command, no pipes) ===
    if (n_cmds == 1) {
        char *cmd = tokens[cmd_divs[0][0]].val;

        if (strcmp(cmd, "hop") == 0) {
            evaluate_hop(shell_home, prev_cwd, cmd_divs[0][0], cmd_divs[0][1]);
            return;
        } else if (strcmp(cmd, "reveal") == 0) {
            evaluate_reveal(shell_home, prev_cwd, cmd_divs[0][0], cmd_divs[0][1]);
            return;
        } else if (strcmp(cmd, "log") == 0) {
            if (tokens[1].val[0] >= '0' && tokens[1].val[0] <= '9') {
                int l = tokens[1].val[0] - '0';
                if (l < 15) {
                    tokenize(history[l]);
                    execute(history, shell_home, prev_cwd, 1);
                }
            } else if (strcmp(tokens[1].val, "purge") == 0) {
                for (int i = 0; i < 15; i++) free(history[i]);
            }
            return;
        } else if (strcmp(cmd, "activities") == 0) {
            evaluate_activities();
            return;
        } else if (strcmp(cmd, "ping") == 0) { 
            if (token_count != 3) 
            { printf("Invalid syntax!\n");
             return; } 
             // Convert args 
             int pid = atoi(tokens[1].val); int signal; // Check if signal_number is numeric 
             int valid = 1; 
             for (int i = 0; tokens[2].val[i] != '\0'; i++)
              { if (tokens[2].val[i] < '0' || tokens[2].val[i] > '9') 
              { valid = 0; break; } 
              } 
              if (!valid) 
              { printf("Invalid syntax!\n");
               return; } 
               signal = atoi(tokens[2].val);
                int actual_sig = signal % 32;
                 // Try sending signal
                  if (kill(pid, actual_sig) < 0) 
                  { printf("No such process found\n"); }
                   else{ printf("Sent signal %d to process with pid %d\n", signal, pid); 
                   } return; } 
    }

    // === Case 2: External command(s) ===
    int pipes[n_cmds - 1][2];
    for (int i = 0; i < n_cmds - 1; i++) {
        if (pipe(pipes[i]) < 0) {
            perror("pipe failed");
            return;
        }
    }

    pid_t pgid = 0;

    for (int a = 0; a < n_cmds; a++) {
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork failed");
            return;
        }

        if (pid == 0) {
            // Child process
            if (pgid == 0) pgid = getpid();
            setpgid(0, pgid);

            // I/O redirection + args
            char *args[100];
            int n_args = 0;
            int input_redirected = 0, output_redirected = 0;

            for (int i = cmd_divs[a][0]; i <= cmd_divs[a][1]; i++) {
                if (tokens[i].type == TOKEN_NAME) {
                    args[n_args++] = tokens[i].val;
                } else if (tokens[i].type == TOKEN_INPUT) {
                    input_redirected = 1;
                    int fd = open(tokens[++i].val, O_RDONLY);
                    if (fd < 0) { perror("open"); _exit(1); }
                    dup2(fd, STDIN_FILENO);
                    close(fd);
                } else if (tokens[i].type == TOKEN_OUTPUT) {
                    output_redirected = 1;
                    int fd = open(tokens[++i].val, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                    if (fd < 0) { perror("open"); _exit(1); }
                    dup2(fd, STDOUT_FILENO);
                    close(fd);
                } else if (tokens[i].type == TOKEN_OUTPUT_APPEND) {
                    output_redirected = 1;
                    int fd = open(tokens[++i].val, O_WRONLY | O_CREAT | O_APPEND, 0644);
                    if (fd < 0) { perror("open"); _exit(1); }
                    dup2(fd, STDOUT_FILENO);
                    close(fd);
                }
            }
            args[n_args] = NULL;

            // Setup pipes
            if (a > 0 && !input_redirected) dup2(pipes[a - 1][0], STDIN_FILENO);
            if (a < n_cmds - 1 && !output_redirected) dup2(pipes[a][1], STDOUT_FILENO);

            for (int j = 0; j < n_cmds - 1; j++) {
                close(pipes[j][0]);
                close(pipes[j][1]);
            }

            execvp(args[0], args);
            perror("execvp");
            _exit(1);
        } else {
            // Parent
            if (pgid == 0) pgid = pid;
            setpgid(pid, pgid);
        }
    }

    // Parent closes all pipes
    for (int i = 0; i < n_cmds - 1; i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }

    if (flag == 1) {
        // Foreground: wait for completion
        fg_pgid = pgid;
        int status;
        while (waitpid(-pgid, &status, WUNTRACED) > 0) {
            if (WIFSTOPPED(status)) break; // handle Ctrl-Z later
        }
        fg_pgid = 0; // reset foreground pgid
    } else {
        // Background: don't wait (already stored in jobs[] by caller)
    }
}

void execute_sequence(char *buffer, char* history[], char* shell_home, char* prev_cwd) {
    char cmds[100][1000];  
    int n = 0;             
    int j = 0;     

    // Split by ';'
    
    for (int i = 0; buffer[i] != '\0'; i++)
    {
        if (buffer[i] == ';' || buffer[i] == '&') {
            cmds[n][j] = '\0';  
            n++;
            j = 0;              
        } else {
            cmds[n][j++] = buffer[i];
        }
    }

    cmds[n][j] = '\0';  
    n++;

    for (int k = 0; k < n; k++) 
    {
        tokenize(cmds[k]);

        int is_background = 0;

        // detect &
        if (token_count > 0 && tokens[token_count - 2].type == TOKEN_AMP) {
            // printf("\nbroooo\n");
            is_background = 1;
            tokens[token_count - 1].type = TOKEN_END;
        }

        if (is_background) 
        {
            int pid = fork();
            if (pid == 0) 
            {
                // CHILD
                int dev_null = open("/dev/null", O_RDONLY);
                dup2(dev_null, STDIN_FILENO);
                close(dev_null);

                execute(history, shell_home, prev_cwd,0);
                _exit(0);
            } 
            else if (pid > 0) {
                // PARENT
                jobs[job_count].job_id = next_job_id++;
                jobs[job_count].pid = pid;

                // Save original command
                int c = 0;
                while (cmds[k][c] != '\0') {
                    jobs[job_count].command[c] = cmds[k][c];
                    c++;
                }
                jobs[job_count].command[c] = '\0';
                job_count++;

                printf("[%d] %d\n", next_job_id - 1, pid);
            } else {
                perror("fork failed");
            }
        } else {
            execute(history, shell_home, prev_cwd,1);
            pgid =0;
        }
    }
}


int main(){
    char* shell_home= get_path(get_cwd());
    char* prev_cwd= malloc(1000);
    char* history[15];
    int history_size=0;
    int history_old;
    signal(SIGINT, sigint_handler);
    while(1){
        prompt();
        fflush(stdout);
        char* buffer=malloc(1000);
        scanf("%[^\n]", buffer);
        
        // printf("%s\n",buffer);
        cleanup_jobs(1);
        if(!tokenize(buffer)){
            printf("Invalid Syntax!\n");
            getchar();
        fflush(stdout);
            continue;}
        if(!parse_shellcmd()){printf("Invalid Syntax!\n");
        getchar();
        fflush(stdout);
        continue;}
        else
        {
            if(history_size ==0)history_old=0;
            if(history_size <15)
            {
                history[history_size]=strdup(buffer);
                history_size++;            
            }
            else
            {
                free(history[history_old]);
                history[history_old]= strdup(buffer);
                history_old = (history_old+1)%15;
            }
        }
        // print_tokens();
        // printf("\n%d\n",token_count);
        execute_sequence(buffer,history,shell_home,prev_cwd);
        getchar();
        fflush(stdout);
}
    }

