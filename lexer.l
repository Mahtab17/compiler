%{
#include <stdio.h>
%}

%option noyywrap yylineno

%%

"//".*  {
    /* wrap in markers so Python can parse easily */
    printf("<<COMMENT %d>>%s<<END>>\n", yylineno, yytext);
}

"/*"([^*]|\*+[^*/])*\*+"/"  {
    printf("<<COMMENT %d>>%s<<END>>\n", yylineno, yytext);
}

.|\n    { /* ignore everything else */ }

%%
int main() {
    yylex();
    return 0;
}
