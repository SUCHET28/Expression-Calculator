#include "../c_engine/stack.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static int tests_passed = 0;

static void test_char_stack_basic(void) {
    Stack s;
    StackElement out;
    char buf[128];

    initializeStack(&s, STACK_CHAR);
    assert(isEmpty(&s) == 1);
    assert(isFull(&s) == 0);
    assert(pop(&s, &out) == STACK_ERR_UNDERFLOW);
    assert(peek(&s, &out) == STACK_ERR_UNDERFLOW);

    displayStack(&s, buf, sizeof(buf));
    assert(strcmp(buf, "[]") == 0);

    assert(push(&s, makeCharElement('+')) == STACK_OK);
    assert(push(&s, makeCharElement('*')) == STACK_OK);
    assert(push(&s, makeCharElement('^')) == STACK_OK);
    assert(isEmpty(&s) == 0);
    assert(s.top == 2);

    displayStack(&s, buf, sizeof(buf));
    assert(strcmp(buf, "[+, *, ^]") == 0);

    assert(peek(&s, &out) == STACK_OK);
    assert(out.data.op == '^');
    assert(s.top == 2);

    assert(pop(&s, &out) == STACK_OK);
    assert(out.data.op == '^');
    assert(pop(&s, &out) == STACK_OK);
    assert(out.data.op == '*');
    assert(pop(&s, &out) == STACK_OK);
    assert(out.data.op == '+');
    assert(isEmpty(&s) == 1);
    assert(pop(&s, &out) == STACK_ERR_UNDERFLOW);

    tests_passed++;
}

static void test_double_stack_basic(void) {
    Stack s;
    StackElement out;
    char buf[128];

    initializeStack(&s, STACK_DOUBLE);
    assert(push(&s, makeDoubleElement(10.0)) == STACK_OK);
    assert(push(&s, makeDoubleElement(3.5)) == STACK_OK);

    displayStack(&s, buf, sizeof(buf));
    assert(strcmp(buf, "[10, 3.5]") == 0);

    assert(peek(&s, &out) == STACK_OK);
    assert(fabs(out.data.num - 3.5) < 1e-9);

    assert(pop(&s, &out) == STACK_OK);
    assert(fabs(out.data.num - 3.5) < 1e-9);
    assert(pop(&s, &out) == STACK_OK);
    assert(fabs(out.data.num - 10.0) < 1e-9);
    assert(isEmpty(&s) == 1);

    tests_passed++;
}

static void test_stack_overflow(void) {
    Stack s;
    StackElement out;

    initializeStack(&s, STACK_DOUBLE);
    for (int i = 0; i < MAX_STACK_SIZE; i++) {
        assert(push(&s, makeDoubleElement((double)i)) == STACK_OK);
    }
    assert(isFull(&s) == 1);
    assert(push(&s, makeDoubleElement(999.0)) == STACK_ERR_OVERFLOW);

    assert(pop(&s, &out) == STACK_OK);
    assert(fabs(out.data.num - (double)(MAX_STACK_SIZE - 1)) < 1e-9);
    assert(isFull(&s) == 0);

    tests_passed++;
}

int main(void) {
    printf("Running Stack unit tests...\n");
    test_char_stack_basic();
    test_double_stack_basic();
    test_stack_overflow();
    printf("All %d Stack unit test suites passed!\n", tests_passed);
    return 0;
}
