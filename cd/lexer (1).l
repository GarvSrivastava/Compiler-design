%{
#include <stdio.h>
#include <string.h>

char symbol_table[100][50];
int symbol_count = 0;

void add_symbol(char *name)
{
    int i;

    for (i = 0; i < symbol_count; i++)
    {
        if (strcmp(symbol_table[i], name) == 0)
            return;
    }

    if (symbol_count < 100)
    {
        strcpy(symbol_table[symbol_count], name);
        symbol_count++;
    }
}

void display_symbol_table()
{
    int i;

    printf("\n\n========== SYMBOL TABLE ==========\n");
    printf("No.\tIdentifier\n");
    printf("----------------------------------\n");

    for (i = 0; i < symbol_count; i++)
    {
        printf("%d\t%s\n", i + 1, symbol_table[i]);
    }
}
%}

%%

"int"|"float"|"char"|"if"|"else"|"while"|"return" {
    printf("KEYWORD      %s\n", yytext);
}

[a-zA-Z_][a-zA-Z0-9_]* {
    printf("IDENTIFIER   %s\n", yytext);
    add_symbol(yytext);
}

[0-9]+ {
    printf("NUMBER       %s\n", yytext);
}

"=="|"!="|"<="|">="|"="|"+"|"-"|"*"|"/"|"<"|">" {
    printf("OPERATOR     %s\n", yytext);
}

";"|","|"("|")"|"{"|"}" {
    printf("SPECIAL      %s\n", yytext);
}

[ \t\n]+ {
}

"//".* {
    printf("COMMENT      %s\n", yytext);
}

. {
    printf("UNKNOWN      %s\n", yytext);
}

%%

int main()
{
    printf("========== TOKENS ==========\n\n");

    yylex();

    display_symbol_table();

    return 0;
}

int yywrap()
{
    return 1;
}
