#ifndef STACK_H
#define STACK_H

#include <stddef.h>

#define MAX_STACK_SIZE 256

/* Status codes for Stack operations */
#define STACK_OK 0
#define STACK_ERR_OVERFLOW -1
#define STACK_ERR_UNDERFLOW -2
#define STACK_ERR_INVALID -3

typedef enum {
    STACK_CHAR = 0,
    STACK_DOUBLE = 1
} StackValueType;

typedef struct {
    StackValueType type;
    union {
        char op;
        double num;
    } data;
} StackElement;

typedef struct {
    StackElement items[MAX_STACK_SIZE];
    int top;
    StackValueType valueType;
} Stack;

/* Core Stack operations */
void initializeStack(Stack *s, StackValueType type);
int isEmpty(const Stack *s);
int isFull(const Stack *s);
int push(Stack *s, StackElement elem);
int pop(Stack *s, StackElement *out);
int peek(const Stack *s, StackElement *out);
void displayStack(const Stack *s, char *buffer, size_t bufferSize);

/* Convenience helpers */
StackElement makeCharElement(char op);
StackElement makeDoubleElement(double num);
void formatNumberClean(double num, char *buffer, size_t bufferSize);

#endif /* STACK_H */
