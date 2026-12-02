#include "expression.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int isSupportedOperator(char c) {
    return (c == '+' || c == '-' || c == '*' || c == '/' || c == '%' || c == '^');
}

int getPrecedence(char op) {
    switch (op) {
        case '^':
            return 4;
        case '~': /* Unary minus */
            return 3;
        case '*':
        case '/':
        case '%':
            return 2;
        case '+':
        case '-':
            return 1;
        default:
            return 0;
    }
}

int isRightAssociative(char op) {
    return (op == '^' || op == '~');
}

void addTraceStep(
    ExecutionTrace *trace,
    const char *phase,
    const char *token,
    const Stack *s,
    const char *postfixSoFar,
    const char *operation,
    const char *explanation,
    const char *intermediateResult
) {
    if (trace == NULL || trace->count >= MAX_TRACE_STEPS) {
        return;
    }
    TraceStep *step = &trace->steps[trace->count];
    step->stepNumber = trace->count + 1;
    snprintf(step->phase, sizeof(step->phase), "%s", phase ? phase : "");
    snprintf(step->token, sizeof(step->token), "%s", token ? token : "");
    if (s != NULL) {
        displayStack(s, step->stackState, sizeof(step->stackState));
    } else {
        snprintf(step->stackState, sizeof(step->stackState), "[]");
    }
    snprintf(step->postfixSoFar, sizeof(step->postfixSoFar), "%s", postfixSoFar ? postfixSoFar : "");
    snprintf(step->operation, sizeof(step->operation), "%s", operation ? operation : "");
    snprintf(step->explanation, sizeof(step->explanation), "%s", explanation ? explanation : "");
    snprintf(step->intermediateResult, sizeof(step->intermediateResult), "%s", intermediateResult ? intermediateResult : "");
    trace->count++;
}

static void appendPostfixText(char *postfixStr, size_t size, const char *tokenText) {
    size_t len = strlen(postfixStr);
    if (len > 0 && len < size - 1) {
        snprintf(postfixStr + len, size - len, " %s", tokenText);
    } else if (len == 0) {
        snprintf(postfixStr, size, "%s", tokenText);
    }
}

int tokenizeExpression(
    const char *expr,
    TokenList *tokens,
    char *errorMsg,
    size_t errorSize
) {
    if (expr == NULL || tokens == NULL) {
        snprintf(errorMsg, errorSize, "Internal error: null expression or token list.");
        return -1;
    }

    tokens->count = 0;
    size_t len = strlen(expr);
    size_t i = 0;
    int parenDepth = 0;

    while (i < len) {
        char c = expr[i];

        if (isspace((unsigned char)c)) {
            i++;
            continue;
        }

        if (tokens->count >= MAX_TOKENS) {
            snprintf(errorMsg, errorSize, "Expression too long: exceeds maximum token limit (%d).", MAX_TOKENS);
            return -1;
        }

        /* Number (integer or decimal) */
        if (isdigit((unsigned char)c) || c == '.') {
            if (tokens->count > 0) {
                TokenType prevType = tokens->items[tokens->count - 1].type;
                if (prevType == TOKEN_NUMBER || prevType == TOKEN_RPAREN) {
                    snprintf(errorMsg, errorSize, "Missing operator before number at position %lu.", (unsigned long)i);
                    return -1;
                }
            }

            size_t start = i;
            int dotCount = 0;
            int digitCount = 0;
            while (i < len && (isdigit((unsigned char)expr[i]) || expr[i] == '.')) {
                if (expr[i] == '.') {
                    dotCount++;
                } else {
                    digitCount++;
                }
                i++;
            }

            size_t numLen = i - start;
            if (dotCount > 1 || digitCount == 0 || expr[i - 1] == '.' || numLen >= MAX_TOKEN_LEN) {
                snprintf(errorMsg, errorSize, "Invalid number format at position %lu.", (unsigned long)start);
                return -1;
            }

            Token *t = &tokens->items[tokens->count];
            memcpy(t->text, expr + start, numLen);
            t->text[numLen] = '\0';
            t->type = TOKEN_NUMBER;
            t->value = strtod(t->text, NULL);
            t->op = '\0';
            t->position = (int)start;
            tokens->count++;
            continue;
        }

        /* Left parenthesis */
        if (c == '(') {
            if (tokens->count > 0) {
                TokenType prevType = tokens->items[tokens->count - 1].type;
                if (prevType == TOKEN_NUMBER || prevType == TOKEN_RPAREN) {
                    snprintf(errorMsg, errorSize, "Missing operator before '(' at position %lu.", (unsigned long)i);
                    return -1;
                }
            }
            Token *t = &tokens->items[tokens->count];
            t->type = TOKEN_LPAREN;
            snprintf(t->text, sizeof(t->text), "(");
            t->value = 0.0;
            t->op = '(';
            t->position = (int)i;
            tokens->count++;
            parenDepth++;
            i++;
            continue;
        }

        /* Right parenthesis */
        if (c == ')') {
            if (parenDepth <= 0) {
                snprintf(errorMsg, errorSize, "Unbalanced parentheses: unexpected ')' at position %lu.", (unsigned long)i);
                return -1;
            }
            if (tokens->count == 0) {
                snprintf(errorMsg, errorSize, "Unbalanced parentheses: unexpected ')' at start.");
                return -1;
            }
            TokenType prevType = tokens->items[tokens->count - 1].type;
            if (prevType == TOKEN_LPAREN) {
                snprintf(errorMsg, errorSize, "Empty parentheses '()' at position %lu.", (unsigned long)(i - 1));
                return -1;
            }
            if (prevType == TOKEN_OPERATOR) {
                snprintf(errorMsg, errorSize, "Invalid operator placement before ')' at position %lu.", (unsigned long)i);
                return -1;
            }

            Token *t = &tokens->items[tokens->count];
            t->type = TOKEN_RPAREN;
            snprintf(t->text, sizeof(t->text), ")");
            t->value = 0.0;
            t->op = ')';
            t->position = (int)i;
            tokens->count++;
            parenDepth--;
            i++;
            continue;
        }

        /* Operators */
        if (isSupportedOperator(c)) {
            int isUnary = 0;
            if (c == '-') {
                if (tokens->count == 0) {
                    isUnary = 1;
                } else {
                    TokenType prevType = tokens->items[tokens->count - 1].type;
                    if (prevType == TOKEN_LPAREN || prevType == TOKEN_OPERATOR) {
                        /* Allow unary minus after '(' or binary operator only if not chaining unary minus endlessly */
                        if (tokens->items[tokens->count - 1].op != '~') {
                            isUnary = 1;
                        }
                    }
                }
            }

            if (!isUnary) {
                if (tokens->count == 0) {
                    snprintf(errorMsg, errorSize, "Invalid expression: cannot start with binary operator '%c'.", c);
                    return -1;
                }
                TokenType prevType = tokens->items[tokens->count - 1].type;
                if (prevType == TOKEN_OPERATOR || prevType == TOKEN_LPAREN) {
                    snprintf(errorMsg, errorSize, "Invalid operator placement: consecutive or misplaced operator '%c' at position %lu.", c, (unsigned long)i);
                    return -1;
                }
            }

            Token *t = &tokens->items[tokens->count];
            t->type = TOKEN_OPERATOR;
            if (isUnary) {
                t->op = '~';
                snprintf(t->text, sizeof(t->text), "u-");
            } else {
                t->op = c;
                snprintf(t->text, sizeof(t->text), "%c", c);
            }
            t->value = 0.0;
            t->position = (int)i;
            tokens->count++;
            i++;
            continue;
        }

        snprintf(errorMsg, errorSize, "Invalid character '%c' at position %lu.", c, (unsigned long)i);
        return -1;
    }

    if (tokens->count == 0) {
        snprintf(errorMsg, errorSize, "Empty expression: please enter a mathematical expression.");
        return -1;
    }

    if (parenDepth != 0) {
        snprintf(errorMsg, errorSize, "Unbalanced parentheses: missing %d closing ')'.", parenDepth);
        return -1;
    }

    Token *last = &tokens->items[tokens->count - 1];
    if (last->type == TOKEN_OPERATOR) {
        snprintf(errorMsg, errorSize, "Invalid expression: unexpected end after operator '%s'.", last->text);
        return -1;
    }

    return 0;
}

int infixToPostfix(
    const TokenList *infix,
    TokenList *postfix,
    char *postfixStr,
    size_t postfixStrSize,
    ExecutionTrace *trace,
    char *errorMsg,
    size_t errorSize
) {
    if (infix == NULL || postfix == NULL || postfixStr == NULL) {
        snprintf(errorMsg, errorSize, "Internal error: invalid arguments to infixToPostfix.");
        return -1;
    }

    Stack opStack;
    initializeStack(&opStack, STACK_CHAR);
    postfix->count = 0;
    postfixStr[0] = '\0';

    addTraceStep(
        trace,
        "conversion",
        "START",
        &opStack,
        postfixStr,
        "INIT_STACK",
        "Initialized empty operator Stack for infix-to-postfix conversion.",
        ""
    );

    for (int i = 0; i < infix->count; i++) {
        const Token *tok = &infix->items[i];

        if (tok->type == TOKEN_NUMBER) {
            if (postfix->count >= MAX_TOKENS) {
                snprintf(errorMsg, errorSize, "Postfix output exceeds maximum token limit.");
                return -1;
            }
            postfix->items[postfix->count++] = *tok;
            appendPostfixText(postfixStr, postfixStrSize, tok->text);

            char expBuf[MAX_EXPLANATION_LEN];
            snprintf(expBuf, sizeof(expBuf), "Operand '%s' appended directly to postfix output.", tok->text);
            addTraceStep(trace, "conversion", tok->text, &opStack, postfixStr, "APPEND_OUTPUT", expBuf, "");
        } else if (tok->type == TOKEN_LPAREN) {
            if (push(&opStack, makeCharElement('(')) != STACK_OK) {
                snprintf(errorMsg, errorSize, "Stack overflow while pushing '('.");
                return -1;
            }
            addTraceStep(trace, "conversion", "(", &opStack, postfixStr, "PUSH", "Pushed '(' onto operator stack.", "");
        } else if (tok->type == TOKEN_RPAREN) {
            StackElement topElem;
            int foundLeftParen = 0;

            while (!isEmpty(&opStack)) {
                peek(&opStack, &topElem);
                if (topElem.data.op == '(') {
                    pop(&opStack, &topElem);
                    foundLeftParen = 1;
                    addTraceStep(trace, "conversion", ")", &opStack, postfixStr, "POP", "Popped matching '(' from operator stack and discarded.", "");
                    break;
                }
                pop(&opStack, &topElem);
                Token opTok;
                opTok.type = TOKEN_OPERATOR;
                opTok.op = topElem.data.op;
                opTok.value = 0.0;
                opTok.position = tok->position;
                if (topElem.data.op == '~') {
                    snprintf(opTok.text, sizeof(opTok.text), "u-");
                } else {
                    snprintf(opTok.text, sizeof(opTok.text), "%c", topElem.data.op);
                }
                postfix->items[postfix->count++] = opTok;
                appendPostfixText(postfixStr, postfixStrSize, opTok.text);

                char expBuf[MAX_EXPLANATION_LEN];
                snprintf(expBuf, sizeof(expBuf), "Popped '%s' from stack until '(' and appended to postfix.", opTok.text);
                addTraceStep(trace, "conversion", ")", &opStack, postfixStr, "POP", expBuf, "");
            }

            if (!foundLeftParen) {
                snprintf(errorMsg, errorSize, "Unbalanced parentheses: missing '('.");
                return -1;
            }
        } else if (tok->type == TOKEN_OPERATOR) {
            if (tok->op == '~') {
                /* Unary prefix operator is pushed directly without popping binary operators */
                if (push(&opStack, makeCharElement('~')) != STACK_OK) {
                    snprintf(errorMsg, errorSize, "Stack overflow while pushing unary minus.");
                    return -1;
                }
                addTraceStep(trace, "conversion", "u-", &opStack, postfixStr, "PUSH", "Pushed unary minus (u-) onto operator stack.", "");
                continue;
            }

            StackElement topElem;
            while (!isEmpty(&opStack)) {
                peek(&opStack, &topElem);
                char topOp = topElem.data.op;
                if (topOp == '(') {
                    break;
                }

                int topPrec = getPrecedence(topOp);
                int curPrec = getPrecedence(tok->op);
                int shouldPop = (!isRightAssociative(tok->op) && topPrec >= curPrec) ||
                                (isRightAssociative(tok->op) && topPrec > curPrec);

                if (!shouldPop) {
                    break;
                }

                pop(&opStack, &topElem);
                Token opTok;
                opTok.type = TOKEN_OPERATOR;
                opTok.op = topOp;
                opTok.value = 0.0;
                opTok.position = tok->position;
                if (topOp == '~') {
                    snprintf(opTok.text, sizeof(opTok.text), "u-");
                } else {
                    snprintf(opTok.text, sizeof(opTok.text), "%c", topOp);
                }
                postfix->items[postfix->count++] = opTok;
                appendPostfixText(postfixStr, postfixStrSize, opTok.text);

                char expBuf[MAX_EXPLANATION_LEN];
                snprintf(expBuf, sizeof(expBuf), "Popped '%s' (precedence %d >= %d) from stack to postfix.", opTok.text, topPrec, curPrec);
                addTraceStep(trace, "conversion", tok->text, &opStack, postfixStr, "POP", expBuf, "");
            }

            if (push(&opStack, makeCharElement(tok->op)) != STACK_OK) {
                snprintf(errorMsg, errorSize, "Stack overflow while pushing operator '%s'.", tok->text);
                return -1;
            }
            char expBuf[MAX_EXPLANATION_LEN];
            snprintf(expBuf, sizeof(expBuf), "Pushed operator '%s' onto operator stack.", tok->text);
            addTraceStep(trace, "conversion", tok->text, &opStack, postfixStr, "PUSH", expBuf, "");
        }
    }

    /* Pop remaining operators from stack */
    while (!isEmpty(&opStack)) {
        StackElement topElem;
        pop(&opStack, &topElem);
        if (topElem.data.op == '(') {
            snprintf(errorMsg, errorSize, "Unbalanced parentheses: unclosed '('.");
            return -1;
        }
        Token opTok;
        opTok.type = TOKEN_OPERATOR;
        opTok.op = topElem.data.op;
        opTok.value = 0.0;
        opTok.position = -1;
        if (topElem.data.op == '~') {
            snprintf(opTok.text, sizeof(opTok.text), "u-");
        } else {
            snprintf(opTok.text, sizeof(opTok.text), "%c", topElem.data.op);
        }
        postfix->items[postfix->count++] = opTok;
        appendPostfixText(postfixStr, postfixStrSize, opTok.text);

        char expBuf[MAX_EXPLANATION_LEN];
        snprintf(expBuf, sizeof(expBuf), "End of expression: popped remaining '%s' to postfix.", opTok.text);
        addTraceStep(trace, "conversion", "END", &opStack, postfixStr, "POP", expBuf, "");
    }

    return 0;
}
