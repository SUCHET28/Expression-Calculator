#ifndef EXPRESSION_H
#define EXPRESSION_H

#include "stack.h"

#define MAX_TOKENS 512
#define MAX_TOKEN_LEN 64
#define MAX_EXPR_LEN 1024
#define MAX_TRACE_STEPS 1024
#define MAX_EXPLANATION_LEN 256
#define MAX_STACK_STR_LEN 512

typedef enum {
    TOKEN_NUMBER = 0,
    TOKEN_OPERATOR = 1,
    TOKEN_LPAREN = 2,
    TOKEN_RPAREN = 3
} TokenType;

typedef struct {
    TokenType type;
    char text[MAX_TOKEN_LEN];
    double value;
    char op; /* '+', '-', '*', '/', '%', '^', or '~' for unary minus */
    int position;
} Token;

typedef struct {
    Token items[MAX_TOKENS];
    int count;
} TokenList;

typedef struct {
    int stepNumber;
    char phase[16]; /* "conversion" or "evaluation" */
    char token[MAX_TOKEN_LEN];
    char stackState[MAX_STACK_STR_LEN];
    char postfixSoFar[MAX_EXPR_LEN];
    char operation[32];
    char explanation[MAX_EXPLANATION_LEN];
    char intermediateResult[64];
} TraceStep;

typedef struct {
    TraceStep steps[MAX_TRACE_STEPS];
    int count;
} ExecutionTrace;

/* Operator metadata helpers */
int isSupportedOperator(char c);
int getPrecedence(char op);
int isRightAssociative(char op);

/* Trace helper */
void addTraceStep(
    ExecutionTrace *trace,
    const char *phase,
    const char *token,
    const Stack *s,
    const char *postfixSoFar,
    const char *operation,
    const char *explanation,
    const char *intermediateResult
);

/* Tokenization & validation */
int tokenizeExpression(
    const char *expr,
    TokenList *tokens,
    char *errorMsg,
    size_t errorSize
);

/* Infix to Postfix conversion using manual Stack */
int infixToPostfix(
    const TokenList *infix,
    TokenList *postfix,
    char *postfixStr,
    size_t postfixStrSize,
    ExecutionTrace *trace,
    char *errorMsg,
    size_t errorSize
);

#endif /* EXPRESSION_H */
