#include "include/shell.h"


void add_token(TokenType type, char* arr, int len) {
    if (token_count >= 499) return;
    tokens[token_count].type = type;
    if (arr) {
        strncpy(tokens[token_count].val, arr, len);
        tokens[token_count].val[len] = '\0';
    } else {
        tokens[token_count].val[0] = '\0';
    }
    token_count++;
}

bool is_delim_char(int c) {
    return c == '|' || c == '&' || c == '>' || c == '<' || c == ';';
}

bool tokenize(char* buffer) {
    token_count = 0;
    int n = strlen(buffer);
    int i = 0;
    while(i < n) {
        if(buffer[i]==' ' || buffer[i] == '\t'){ i++; continue; }
        if(buffer[i]=='|'){ add_token(TOKEN_PIPE, &buffer[i], 1); i++; continue; }
        if(buffer[i]=='<'){ add_token(TOKEN_INPUT, &buffer[i], 1); i++; continue; }
        if(buffer[i]=='>'){
            if(i+1 < n && buffer[i+1]=='>') { add_token(TOKEN_OUTPUT_APPEND, &buffer[i], 2); i+=2; }
            else { add_token(TOKEN_OUTPUT, &buffer[i], 1); i++; }
            continue;
        }
        if(buffer[i]=='&'){ add_token(TOKEN_AMP, &buffer[i], 1); i++; continue; }
        if(buffer[i]==';'){ add_token(TOKEN_SEMI, &buffer[i], 1); i++; continue; }
        int j = i;
        while (j < n && buffer[j]!=' ' && buffer[j] != '\t' && !is_delim_char(buffer[j])) j++;
        if (j > i) { add_token(TOKEN_NAME, buffer + i, j - i); i = j; }
    }
    add_token(TOKEN_END, NULL, 0);
    return true;
}

// --- Parser Functions ---
bool parse_atomize(){
    if(tokens[pos].type != TOKEN_NAME) return false;
    if(!strcmp(tokens[pos].val,"log") && pos > 0 && tokens[pos-1].type != TOKEN_NAME) log_there=1;
    pos++;
    for (;;) {
        TokenType tt = tokens[pos].type;
        if (tt == TOKEN_NAME) { pos++; continue; }
        else if (tt == TOKEN_INPUT) { pos++; if (tokens[pos++].type !=TOKEN_NAME) return false; continue; }
        else if (tt == TOKEN_OUTPUT || tt == TOKEN_OUTPUT_APPEND) { pos++; if (tokens[pos++].type!=TOKEN_NAME) return false; continue; }
        else break;
    }
    return true;
}

bool parse_cmdgroup() {
    if(!parse_atomize()) return false;
    while(tokens[pos].type == TOKEN_PIPE){ pos++; if(!parse_atomize()) return false; }
    return true;
}

bool parse_shellcmd() {
    pos = 0;
    if(!parse_cmdgroup()) return false;
    while(tokens[pos].type == TOKEN_SEMI || (tokens[pos].type == TOKEN_AMP && tokens[pos+1].type != TOKEN_END)){
        pos++;
        if(!parse_cmdgroup()) return false;
    }
    if (tokens[pos].type == TOKEN_AMP) pos++;
    return tokens[pos].type == TOKEN_END;
}