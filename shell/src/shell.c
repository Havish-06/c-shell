#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<unistd.h>
#include <stdbool.h>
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
int len=strlen(shell_home);
if(strncmp(shell_home,get_cwd(),len))
{
    char disp[1000];
    disp[0]='~';
    disp[1]='\0';
    strcat(disp,get_cwd()+len);
    return disp;
}
else{
    return get_cwd();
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
            if (!tokens[pos++].type !=TOKEN_NAME) return false; 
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
int main(){
    while(1){
        prompt();
        fflush(stdout);
        char* buffer=malloc(1000);
        scanf("%[^\n]", buffer);
        if(!tokenize(buffer))printf("Invalid Syntax!\n");
        print_tokens();
        if(!parse_shellcmd())printf("Invalid Syntax!\n");
        else printf("valid\n");
        getchar();
        prompt();
        
        fflush(stdout);

    }

}