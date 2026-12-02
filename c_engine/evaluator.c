#include "evaluator.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

int evaluatePostfix(
    const TokenList *postfix,
    const char *postfixStr,
    double *result,
    ExecutionTrace *trace,
    char *errorMsg,
    size_t errorSize
) {
    if (postfix == NULL || result == NULL) {
        snprintf(errorMsg, errorSize, "Internal error: null arguments to evaluatePostfix.");
        return -1;
    }

    Stack evalStack;
    initializeStack(&evalStack, STACK_DOUBLE);

    addTraceStep(
        trace,
        "evaluation",
        "START",
        &evalStack,
        postfixStr,
        "INIT_STACK",
        "Initialized empty operand Stack for postfix evaluation.",
        ""
    );

    for (int i = 0; i < postfix->count; i++) {
        const Token *tok = &postfix->items[i];

        if (tok->type == TOKEN_NUMBER) {
            if (push(&evalStack, makeDoubleElement(tok->value)) != STACK_OK) {
                snprintf(errorMsg, errorSize, "Stack overflow during postfix evaluation.");
                return -1;
            }
            char numBuf[64];
            formatNumberClean(tok->value, numBuf, sizeof(numBuf));
            char expBuf[MAX_EXPLANATION_LEN];
            snprintf(expBuf, sizeof(expBuf), "Pushed operand %s onto evaluation stack.", numBuf);
            addTraceStep(trace, "evaluation", tok->text, &evalStack, postfixStr, "PUSH", expBuf, "");
        } else if (tok->type == TOKEN_OPERATOR) {
            if (tok->op == '~') {
                StackElement aElem;
                if (pop(&evalStack, &aElem) != STACK_OK) {
                    snprintf(errorMsg, errorSize, "Stack underflow: missing operand for unary minus.");
                    return -1;
                }
                double res = -(aElem.data.num);
                if (push(&evalStack, makeDoubleElement(res)) != STACK_OK) {
                    snprintf(errorMsg, errorSize, "Stack overflow during unary minus evaluation.");
                    return -1;
                }
                char aBuf[64], rBuf[64];
                formatNumberClean(aElem.data.num, aBuf, sizeof(aBuf));
                formatNumberClean(res, rBuf, sizeof(rBuf));
                char expBuf[MAX_EXPLANATION_LEN];
                snprintf(expBuf, sizeof(expBuf), "Popped %s, applied unary minus (-%s = %s), pushed %s.", aBuf, aBuf, rBuf, rBuf);
                addTraceStep(trace, "evaluation", "u-", &evalStack, postfixStr, "EVAL_OP", expBuf, rBuf);
                continue;
            }

            StackElement bElem, aElem;
            if (pop(&evalStack, &bElem) != STACK_OK || pop(&evalStack, &aElem) != STACK_OK) {
                snprintf(errorMsg, errorSize, "Stack underflow: missing operands for operator '%s'.", tok->text);
                return -1;
            }

            double a = aElem.data.num;
            double b = bElem.data.num;
            double res = 0.0;

            switch (tok->op) {
                case '+':
                    res = a + b;
                    break;
                case '-':
                    res = a - b;
                    break;
                case '*':
                    res = a * b;
                    break;
                case '/':
                    if (fabs(b) < 1e-15) {
                        snprintf(errorMsg, errorSize, "Division by zero error.");
                        return -1;
                    }
                    res = a / b;
                    break;
                case '%':
                    if (fabs(b) < 1e-15) {
                        snprintf(errorMsg, errorSize, "Modulo by zero error.");
                        return -1;
                    }
                    res = fmod(a, b);
                    break;
                case '^':
                    res = pow(a, b);
                    break;
                default:
                    snprintf(errorMsg, errorSize, "Unknown operator '%s'.", tok->text);
                    return -1;
            }

            if (!isfinite(res)) {
                snprintf(errorMsg, errorSize, "Numeric overflow or undefined mathematical result.");
                return -1;
            }

            if (push(&evalStack, makeDoubleElement(res)) != STACK_OK) {
                snprintf(errorMsg, errorSize, "Stack overflow while pushing intermediate result.");
                return -1;
            }

            char aBuf[64], bBuf[64], rBuf[64];
            formatNumberClean(a, aBuf, sizeof(aBuf));
            formatNumberClean(b, bBuf, sizeof(bBuf));
            formatNumberClean(res, rBuf, sizeof(rBuf));

            char expBuf[MAX_EXPLANATION_LEN];
            snprintf(expBuf, sizeof(expBuf), "Popped %s and %s, computed %s %s %s = %s, pushed %s.", bBuf, aBuf, aBuf, tok->text, bBuf, rBuf, rBuf);
            addTraceStep(trace, "evaluation", tok->text, &evalStack, postfixStr, "EVAL_OP", expBuf, rBuf);
        }
    }

    StackElement finalElem;
    if (pop(&evalStack, &finalElem) != STACK_OK) {
        snprintf(errorMsg, errorSize, "Stack underflow: no final result on stack.");
        return -1;
    }

    if (!isEmpty(&evalStack)) {
        snprintf(errorMsg, errorSize, "Invalid expression: extra operands remaining on stack.");
        return -1;
    }

    *result = finalElem.data.num;
    char finalBuf[64];
    formatNumberClean(*result, finalBuf, sizeof(finalBuf));
    char expBuf[MAX_EXPLANATION_LEN];
    snprintf(expBuf, sizeof(expBuf), "Popped final evaluated result: %s.", finalBuf);
    addTraceStep(trace, "evaluation", "DONE", &evalStack, postfixStr, "RESULT", expBuf, finalBuf);

    return 0;
}
