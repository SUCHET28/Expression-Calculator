#include "evaluator.h"
#include "expression.h"
#include "stack.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void printJsonEscaped(const char *str) {
    putchar('"');
    if (str != NULL) {
        for (const char *p = str; *p != '\0'; p++) {
            unsigned char c = (unsigned char)*p;
            switch (c) {
                case '"':  printf("\\\""); break;
                case '\\': printf("\\\\"); break;
                case '\b': printf("\\b");  break;
                case '\f': printf("\\f");  break;
                case '\n': printf("\\n");  break;
                case '\r': printf("\\r");  break;
                case '\t': printf("\\t");  break;
                default:
                    if (c < 0x20) {
                        printf("\\u%04x", c);
                    } else {
                        putchar(c);
                    }
                    break;
            }
        }
    }
    putchar('"');
}

static void printErrorJson(const char *infix, const char *errorMsg) {
    printf("{\n");
    printf("  \"success\": false,\n");
    printf("  \"infix\": "); printJsonEscaped(infix ? infix : ""); printf(",\n");
    printf("  \"error\": "); printJsonEscaped(errorMsg); printf("\n");
    printf("}\n");
}

static void printSuccessJson(
    const char *infix,
    const char *postfix,
    int hasResult,
    double result,
    const ExecutionTrace *trace
) {
    char resBuf[64];
    if (hasResult) {
        formatNumberClean(result, resBuf, sizeof(resBuf));
    } else {
        resBuf[0] = '\0';
    }

    printf("{\n");
    printf("  \"success\": true,\n");
    printf("  \"infix\": "); printJsonEscaped(infix); printf(",\n");
    printf("  \"postfix\": "); printJsonEscaped(postfix); printf(",\n");
    if (hasResult) {
        printf("  \"result\": %s,\n", resBuf);
        printf("  \"resultText\": "); printJsonEscaped(resBuf); printf(",\n");
    } else {
        printf("  \"result\": null,\n");
        printf("  \"resultText\": null,\n");
    }
    printf("  \"steps\": [\n");
    for (int i = 0; i < trace->count; i++) {
        const TraceStep *s = &trace->steps[i];
        printf("    {\n");
        printf("      \"step\": %d,\n", s->stepNumber);
        printf("      \"phase\": "); printJsonEscaped(s->phase); printf(",\n");
        printf("      \"token\": "); printJsonEscaped(s->token); printf(",\n");
        printf("      \"stack\": "); printJsonEscaped(s->stackState); printf(",\n");
        printf("      \"postfix\": "); printJsonEscaped(s->postfixSoFar); printf(",\n");
        printf("      \"operation\": "); printJsonEscaped(s->operation); printf(",\n");
        printf("      \"explanation\": "); printJsonEscaped(s->explanation); printf(",\n");
        printf("      \"intermediateResult\": "); printJsonEscaped(s->intermediateResult); printf("\n");
        printf("    }%s\n", (i + 1 < trace->count) ? "," : "");
    }
    printf("  ]\n");
    printf("}\n");
}

int main(int argc, char *argv[]) {
    char exprBuffer[MAX_EXPR_LEN] = {0};
    int convertOnly = 0;
    int readFromStdin = 0;
    int hasExprArg = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--convert-only") == 0) {
            convertOnly = 1;
        } else if (strcmp(argv[i], "--stdin") == 0) {
            readFromStdin = 1;
        } else if (strcmp(argv[i], "--expr") == 0 && i + 1 < argc) {
            snprintf(exprBuffer, sizeof(exprBuffer), "%s", argv[++i]);
            hasExprArg = 1;
        }
    }

    if (readFromStdin || !hasExprArg) {
        if (fgets(exprBuffer, sizeof(exprBuffer), stdin) == NULL) {
            exprBuffer[0] = '\0';
        }
        /* Strip trailing newline/CR */
        size_t len = strlen(exprBuffer);
        while (len > 0 && (exprBuffer[len - 1] == '\n' || exprBuffer[len - 1] == '\r')) {
            exprBuffer[--len] = '\0';
        }
    }

    TokenList *infixTokens = (TokenList *)calloc(1, sizeof(TokenList));
    TokenList *postfixTokens = (TokenList *)calloc(1, sizeof(TokenList));
    ExecutionTrace *trace = (ExecutionTrace *)calloc(1, sizeof(ExecutionTrace));
    if (!infixTokens || !postfixTokens || !trace) {
        free(infixTokens);
        free(postfixTokens);
        free(trace);
        printErrorJson(exprBuffer, "Internal error: memory allocation failed.");
        return 1;
    }

    char postfixStr[MAX_EXPR_LEN] = {0};
    char errorMsg[256] = {0};

    if (tokenizeExpression(exprBuffer, infixTokens, errorMsg, sizeof(errorMsg)) != 0) {
        printErrorJson(exprBuffer, errorMsg);
        free(infixTokens);
        free(postfixTokens);
        free(trace);
        return 1;
    }

    if (infixToPostfix(infixTokens, postfixTokens, postfixStr, sizeof(postfixStr), trace, errorMsg, sizeof(errorMsg)) != 0) {
        printErrorJson(exprBuffer, errorMsg);
        free(infixTokens);
        free(postfixTokens);
        free(trace);
        return 1;
    }

    if (convertOnly) {
        printSuccessJson(exprBuffer, postfixStr, 0, 0.0, trace);
        free(infixTokens);
        free(postfixTokens);
        free(trace);
        return 0;
    }

    double result = 0.0;
    if (evaluatePostfix(postfixTokens, postfixStr, &result, trace, errorMsg, sizeof(errorMsg)) != 0) {
        printErrorJson(exprBuffer, errorMsg);
        free(infixTokens);
        free(postfixTokens);
        free(trace);
        return 1;
    }

    printSuccessJson(exprBuffer, postfixStr, 1, result, trace);
    free(infixTokens);
    free(postfixTokens);
    free(trace);
    return 0;
}
