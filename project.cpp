#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_TOKENS 10000
#define MAX_ERRORS 1000
#define MAX_CODE   100000

typedef struct {
    char type[32];
    char value[256];
    int line;
} Token;

void printToken(const Token *t) {
    printf("Token(%s, %s, line=%d)\n", t->type, t->value, t->line);
}

const char *keywords[] = {
    "auto","break","case","char","const","continue","default","do","double",
    "else","enum","extern","float","for","goto","if","int","long","register",
    "return","short","signed","sizeof","static","struct","switch","typedef",
    "union","unsigned","void","volatile","while","printf","scanf","main"
};
const int keywordCount = (int)(sizeof(keywords) / sizeof(keywords[0]));

const char symbolChars[] = { '(', ')', '{', '}', '[', ']', ';', ',', '.', '"', '\'' };
const int symbolCount = (int)(sizeof(symbolChars) / sizeof(symbolChars[0]));

const char *operatorsList[] = {
    "+", "-", "*", "/", "%", "++", "--", "=", "+=", "-=", "*=", "/=", "%=",
    "==", "!=", ">", "<", ">=", "<=", "&&", "||", "!", "&", "|", "^", "~",
    "<<", ">>"
};
const int operatorCount = (int)(sizeof(operatorsList) / sizeof(operatorsList[0]));

int isKeyword(const char *w) {
    int i;
    for (i = 0; i < keywordCount; ++i) {
        if (strcmp(w, keywords[i]) == 0) return 1;
    }
    return 0;
}

int isSymbol(char ch) {
    int i;
    for (i = 0; i < symbolCount; ++i) {
        if (ch == symbolChars[i]) return 1;
    }
    return 0;
}

int isOperator(const char *op) {
    int i;
    for (i = 0; i < operatorCount; ++i) {
        if (strcmp(op, operatorsList[i]) == 0) return 1;
    }
    return 0;
}

int tokenize(const char *code,
             Token tokens[], int *tokenCount,
             char lexErrors[][256], int *lexErrorCount) {
    int line = 1;
    int n = (int)strlen(code);
    int openBraces = 0, openParens = 0;

    int i;

    *tokenCount = 0;
    *lexErrorCount = 0;

    for (i = 0; i < n; ++i) {
        char ch = code[i];

        if (ch == '\n') { line++; continue; }
        if (isspace((unsigned char)ch)) continue;

        /* Single-line and multi-line comments */
        if (ch == '/' && i + 1 < n) {
            if (code[i + 1] == '/') {
                char comment[512];
                int idx = 0;

                comment[idx++] = '/';
                comment[idx++] = '/';
                i += 2;

                while (i < n && code[i] != '\n' && idx < (int)sizeof(comment) - 1) {
                    comment[idx++] = code[i++];
                }
                comment[idx] = '\0';

                if (*tokenCount < MAX_TOKENS) {
                    Token t;
                    strcpy(t.type, "COMMENT");
                    strncpy(t.value, comment, sizeof(t.value) - 1);
                    t.value[sizeof(t.value) - 1] = '\0';
                    t.line = line;
                    tokens[(*tokenCount)++] = t;
                }
                continue;
            }
            else if (code[i + 1] == '*') {
                char comment[1024];
                int idx = 0;
                int closed = 0;

                comment[idx++] = '/';
                comment[idx++] = '*';
                i += 2;

                while (i + 1 < n && idx < (int)sizeof(comment) - 1) {
                    if (code[i] == '*' && code[i + 1] == '/') {
                        comment[idx++] = '*';
                        comment[idx++] = '/';
                        i += 2;
                        closed = 1;
                        break;
                    }
                    if (code[i] == '\n') line++;
                    comment[idx++] = code[i++];
                }
                comment[idx] = '\0';

                if (!closed && *lexErrorCount < MAX_ERRORS) {
                    snprintf(lexErrors[(*lexErrorCount)++], 256,
                             "Error: Unclosed multi-line comment.");
                }

                if (*tokenCount < MAX_TOKENS) {
                    Token t;
                    strcpy(t.type, "MULTILINE COMMENT");
                    strncpy(t.value, comment, sizeof(t.value) - 1);
                    t.value[sizeof(t.value) - 1] = '\0';
                    t.line = line;
                    tokens[(*tokenCount)++] = t;
                }
                continue;
            }
        }

        /* Preprocessor */
        if (ch == '#') {
            char preproc[512];
            int idx = 0;

            preproc[idx++] = '#';
            i++;

            while (i < n && code[i] != '\n' && idx < (int)sizeof(preproc) - 1) {
                preproc[idx++] = code[i++];
            }
            preproc[idx] = '\0';

            if (*tokenCount < MAX_TOKENS) {
                Token t;
                strcpy(t.type, "PREPROCESSOR");
                strncpy(t.value, preproc, sizeof(t.value) - 1);
                t.value[sizeof(t.value) - 1] = '\0';
                t.line = line;
                tokens[(*tokenCount)++] = t;
            }
            continue;
        }

        /* Identifiers / keywords */
        if (isalpha((unsigned char)ch) || ch == '_') {
            char word[128];
            int idx = 0;

            while (i < n && (isalnum((unsigned char)code[i]) || code[i] == '_') &&
                   idx < (int)sizeof(word) - 1) {
                word[idx++] = code[i++];
            }
            word[idx] = '\0';
            i--;

            if (*tokenCount < MAX_TOKENS) {
                Token t;
                if (isKeyword(word)) strcpy(t.type, "KEYWORD");
                else strcpy(t.type, "IDENTIFIER");
                strncpy(t.value, word, sizeof(t.value) - 1);
                t.value[sizeof(t.value) - 1] = '\0';
                t.line = line;
                tokens[(*tokenCount)++] = t;
            }
            continue;
        }

        /* Numbers */
        if (isdigit((unsigned char)ch)) {
            char number[64];
            int idx = 0;

            while (i < n && isdigit((unsigned char)code[i]) &&
                   idx < (int)sizeof(number) - 1) {
                number[idx++] = code[i++];
            }
            number[idx] = '\0';
            i--;

            if (*tokenCount < MAX_TOKENS) {
                Token t;
                strcpy(t.type, "NUMBER");
                strncpy(t.value, number, sizeof(t.value) - 1);
                t.value[sizeof(t.value) - 1] = '\0';
                t.line = line;
                tokens[(*tokenCount)++] = t;
            }
            continue;
        }

        /* String literal */
        if (ch == '"') {
            char str[256];
            int idx = 0;
            int closed = 0;

            str[idx++] = '"';
            i++;

            while (i < n && idx < (int)sizeof(str) - 1) {
                if (code[i] == '"' && (idx == 0 || str[idx - 1] != '\\')) {
                    str[idx++] = '"';
                    i++;
                    closed = 1;
                    break;
                }
                str[idx++] = code[i++];
            }
            str[idx] = '\0';

            if (!closed && *lexErrorCount < MAX_ERRORS) {
                snprintf(lexErrors[(*lexErrorCount)++], 256,
                         "Error: Unclosed string literal on line %d", line);
            }

            if (*tokenCount < MAX_TOKENS) {
                Token t;
                strcpy(t.type, "STRING");
                strncpy(t.value, str, sizeof(t.value) - 1);
                t.value[sizeof(t.value) - 1] = '\0';
                t.line = line;
                tokens[(*tokenCount)++] = t;
            }
            i--;
            continue;
        }

        /* Character literal */
        if (ch == '\'') {
            char chr[16];
            int idx = 0;

            chr[idx++] = '\'';
            i++;

            if (i < n && i + 1 < n && code[i + 1] == '\'') {
                chr[idx++] = code[i++];
                chr[idx++] = '\'';
                i++;
            } else {
                if (*lexErrorCount < MAX_ERRORS) {
                    snprintf(lexErrors[(*lexErrorCount)++], 256,
                             "Error: Invalid character literal on line %d", line);
                }
            }

            chr[idx] = '\0';

            if (*tokenCount < MAX_TOKENS) {
                Token t;
                strcpy(t.type, "CHARACTER");
                strncpy(t.value, chr, sizeof(t.value) - 1);
                t.value[sizeof(t.value) - 1] = '\0';
                t.line = line;
                tokens[(*tokenCount)++] = t;
            }
            continue;
        }

        /* Symbols */
        if (isSymbol(ch)) {
            if (*tokenCount < MAX_TOKENS) {
                Token t;
                char val[2];
                val[0] = ch;
                val[1] = '\0';

                strcpy(t.type, "SYMBOL");
                strncpy(t.value, val, sizeof(t.value) - 1);
                t.value[sizeof(t.value) - 1] = '\0';
                t.line = line;
                tokens[(*tokenCount)++] = t;
            }
            if (ch == '{') openBraces++;
            if (ch == '}') openBraces--;
            if (ch == '(') openParens++;
            if (ch == ')') openParens--;
            continue;
        }

        /* Two-char operators */
        if (i + 1 < n) {
            char op2[3];
            op2[0] = ch;
            op2[1] = code[i + 1];
            op2[2] = '\0';

            if (isOperator(op2)) {
                if (*tokenCount < MAX_TOKENS) {
                    Token t;
                    strcpy(t.type, "OPERATOR");
                    strncpy(t.value, op2, sizeof(t.value) - 1);
                    t.value[sizeof(t.value) - 1] = '\0';
                    t.line = line;
                    tokens[(*tokenCount)++] = t;
                }
                i++;
                continue;
            }
        }

        /* One-char operator */
        {
            char op1[2];
            op1[0] = ch;
            op1[1] = '\0';

            if (isOperator(op1)) {
                if (*tokenCount < MAX_TOKENS) {
                    Token t;
                    strcpy(t.type, "OPERATOR");
                    strncpy(t.value, op1, sizeof(t.value) - 1);
                    t.value[sizeof(t.value) - 1] = '\0';
                    t.line = line;
                    tokens[(*tokenCount)++] = t;
                }
                continue;
            }
        }

        /* Unknown character */
        if (*lexErrorCount < MAX_ERRORS) {
            snprintf(lexErrors[(*lexErrorCount)++], 256,
                     "Unknown character '%c' at line %d", ch, line);
        }
    }

    if (openBraces != 0 && *lexErrorCount < MAX_ERRORS) {
        snprintf(lexErrors[(*lexErrorCount)++], 256, "Mismatched curly braces.");
    }
    if (openParens != 0 && *lexErrorCount < MAX_ERRORS) {
        snprintf(lexErrors[(*lexErrorCount)++], 256, "Mismatched parentheses.");
    }

    return 0;
}

void printDetectedComments(Token tokens[], int tokenCount) {
    int found = 0;
    int i;

    printf("\nCOMMENTS DETECTED\n=================\n");
    for (i = 0; i < tokenCount; ++i) {
        if (strcmp(tokens[i].type, "COMMENT") == 0 ||
            strcmp(tokens[i].type, "MULTILINE COMMENT") == 0) {
            printf("Line %d: %s\n\n", tokens[i].line, tokens[i].value);
            found = 1;
        }
    }
    if (!found) {
        printf("No comments found.\n");
    }
}

int main(void) {
    char code[MAX_CODE];
    char lineBuf[512];
    int codeLen = 0;

    Token tokens[MAX_TOKENS];
    int tokenCount;

    char lexErrors[MAX_ERRORS][256];
    int lexErrorCount;

    int i;

    printf("C Compiler Phase Simulation (Comments Feature)\n");
    printf("=============================================\n");
    printf("Enter your C code (end input with Ctrl+Z on Windows / Ctrl+D on Unix):\n");

    code[0] = '\0';

    while (fgets(lineBuf, sizeof(lineBuf), stdin) != NULL) {
        int len = (int)strlen(lineBuf);
        if (codeLen + len >= MAX_CODE - 1) break;

        memcpy(code + codeLen, lineBuf, (size_t)len);
        codeLen += len;
        code[codeLen] = '\0';
    }

    tokenize(code, tokens, &tokenCount, lexErrors, &lexErrorCount);

    printf("\nPhase 1: Lexical Analysis\n----------------------------\n");
    for (i = 0; i < tokenCount; ++i) {
        printToken(&tokens[i]);
    }
    printf("Total tokens: %d\n", tokenCount);

    if (lexErrorCount > 0) {
        printf("\nLexical Errors:\n");
        for (i = 0; i < lexErrorCount; ++i) {
            printf("%s\n", lexErrors[i]);
        }
    }

    // NEW: Print comments
    printDetectedComments(tokens, tokenCount);

    return 0;
}
