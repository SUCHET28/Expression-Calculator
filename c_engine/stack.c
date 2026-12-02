#include "stack.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

void initializeStack(Stack *s, StackValueType type) {
    if (s == NULL) {
        return;
    }
    s->top = -1;
    s->valueType = type;
}

int isEmpty(const Stack *s) {
    if (s == NULL) {
        return 1;
    }
    return s->top == -1;
}

int isFull(const Stack *s) {
    if (s == NULL) {
        return 0;
    }
    return s->top >= MAX_STACK_SIZE - 1;
}

int push(Stack *s, StackElement elem) {
    if (s == NULL) {
        return STACK_ERR_INVALID;
    }
    if (isFull(s)) {
        return STACK_ERR_OVERFLOW;
    }
    s->top++;
    s->items[s->top] = elem;
    return STACK_OK;
}

int pop(Stack *s, StackElement *out) {
    if (s == NULL) {
        return STACK_ERR_INVALID;
    }
    if (isEmpty(s)) {
        return STACK_ERR_UNDERFLOW;
    }
    if (out != NULL) {
        *out = s->items[s->top];
    }
    s->top--;
    return STACK_OK;
}

int peek(const Stack *s, StackElement *out) {
    if (s == NULL) {
        return STACK_ERR_INVALID;
    }
    if (isEmpty(s)) {
        return STACK_ERR_UNDERFLOW;
    }
    if (out != NULL) {
        *out = s->items[s->top];
    }
    return STACK_OK;
}

void formatNumberClean(double num, char *buffer, size_t bufferSize) {
    if (buffer == NULL || bufferSize == 0) {
        return;
    }
    /* Normalize -0.0 to 0 */
    if (fabs(num) < 1e-12) {
        num = 0.0;
    }
    /* Print integers without trailing .000000 when exact */
    if (fabs(num - round(num)) < 1e-9 && fabs(num) < 1e15) {
        snprintf(buffer, bufferSize, "%.0f", round(num));
    } else {
        snprintf(buffer, bufferSize, "%.10g", num);
    }
}

void displayStack(const Stack *s, char *buffer, size_t bufferSize) {
    if (buffer == NULL || bufferSize == 0) {
        return;
    }
    if (s == NULL || isEmpty(s)) {
        snprintf(buffer, bufferSize, "[]");
        return;
    }

    size_t pos = 0;
    pos += (size_t)snprintf(buffer + pos, bufferSize - pos, "[");

    for (int i = 0; i <= s->top && pos < bufferSize - 4; i++) {
        if (i > 0) {
            pos += (size_t)snprintf(buffer + pos, bufferSize - pos, ", ");
        }
        if (s->items[i].type == STACK_CHAR) {
            if (s->items[i].data.op == '~') {
                pos += (size_t)snprintf(buffer + pos, bufferSize - pos, "u-");
            } else {
                pos += (size_t)snprintf(buffer + pos, bufferSize - pos, "%c", s->items[i].data.op);
            }
        } else {
            char numBuf[64];
            formatNumberClean(s->items[i].data.num, numBuf, sizeof(numBuf));
            pos += (size_t)snprintf(buffer + pos, bufferSize - pos, "%s", numBuf);
        }
    }

    if (pos < bufferSize - 1) {
        snprintf(buffer + pos, bufferSize - pos, "]");
    } else {
        buffer[bufferSize - 1] = '\0';
    }
}

StackElement makeCharElement(char op) {
    StackElement e;
    e.type = STACK_CHAR;
    e.data.op = op;
    return e;
}

StackElement makeDoubleElement(double num) {
    StackElement e;
    e.type = STACK_DOUBLE;
    e.data.num = num;
    return e;
}
