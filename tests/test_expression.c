#include "../c_engine/evaluator.h"
#include "../c_engine/expression.h"
#include "../c_engine/stack.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int tests_run = 0;

static void assert_eval_ok(const char *expr, const char *expectedPostfix, double expectedVal) {
    TokenList *infix = (TokenList *)calloc(1, sizeof(TokenList));
    TokenList *postfix = (TokenList *)calloc(1, sizeof(TokenList));
    ExecutionTrace *trace = (ExecutionTrace *)calloc(1, sizeof(ExecutionTrace));
    assert(infix && postfix && trace);

    char postfixStr[MAX_EXPR_LEN];
    char errorMsg[256];
    double result = 0.0;

    int tokRc = tokenizeExpression(expr, infix, errorMsg, sizeof(errorMsg));
    if (tokRc != 0) {
        printf("FAIL [tokenize] '%s': %s\n", expr, errorMsg);
        assert(tokRc == 0);
    }

    int convRc = infixToPostfix(infix, postfix, postfixStr, sizeof(postfixStr), trace, errorMsg, sizeof(errorMsg));
    if (convRc != 0) {
        printf("FAIL [convert] '%s': %s\n", expr, errorMsg);
        assert(convRc == 0);
    }

    if (expectedPostfix != NULL && strcmp(postfixStr, expectedPostfix) != 0) {
        printf("FAIL [postfix] '%s': expected '%s', got '%s'\n", expr, expectedPostfix, postfixStr);
        assert(strcmp(postfixStr, expectedPostfix) == 0);
    }

    int evalRc = evaluatePostfix(postfix, postfixStr, &result, trace, errorMsg, sizeof(errorMsg));
    if (evalRc != 0) {
        printf("FAIL [eval] '%s': %s\n", expr, errorMsg);
        assert(evalRc == 0);
    }

    if (fabs(result - expectedVal) > 1e-6) {
        printf("FAIL [value] '%s': expected %g, got %g\n", expr, expectedVal, result);
        assert(fabs(result - expectedVal) <= 1e-6);
    }

    assert(trace->count > 0);
    free(infix);
    free(postfix);
    free(trace);
    tests_run++;
}

static void assert_eval_error(const char *expr) {
    TokenList *infix = (TokenList *)calloc(1, sizeof(TokenList));
    TokenList *postfix = (TokenList *)calloc(1, sizeof(TokenList));
    ExecutionTrace *trace = (ExecutionTrace *)calloc(1, sizeof(ExecutionTrace));
    assert(infix && postfix && trace);

    char postfixStr[MAX_EXPR_LEN];
    char errorMsg[256];
    double result = 0.0;

    int rc = tokenizeExpression(expr, infix, errorMsg, sizeof(errorMsg));
    if (rc == 0) {
        rc = infixToPostfix(infix, postfix, postfixStr, sizeof(postfixStr), trace, errorMsg, sizeof(errorMsg));
    }
    if (rc == 0) {
        rc = evaluatePostfix(postfix, postfixStr, &result, trace, errorMsg, sizeof(errorMsg));
    }

    if (rc == 0) {
        printf("FAIL [expected error] '%s' unexpectedly succeeded with %g\n", expr, result);
        assert(rc != 0);
    }
    free(infix);
    free(postfix);
    free(trace);
    tests_run++;
}

int main(void) {
    printf("Running Expression Engine unit tests...\n");

    /* Section 9 required test cases */
    assert_eval_ok("10 + 20", "10 20 +", 30.0);
    assert_eval_ok("10 + 5 * 2", "10 5 2 * +", 20.0);
    assert_eval_ok("(10 + 5) * 2", "10 5 + 2 *", 30.0);
    assert_eval_ok("100 / 5", "100 5 /", 20.0);
    assert_eval_ok("2 ^ 3", "2 3 ^", 8.0);
    assert_eval_ok("25 % 4", "25 4 %", 1.0);
    assert_eval_ok("10 - 20", "10 20 -", -10.0);
    assert_eval_ok("3.5 * 2", "3.5 2 *", 7.0);
    assert_eval_ok("((2 + 3) * 4)", "2 3 + 4 *", 20.0);

    /* Error cases */
    assert_eval_error("10 / 0");          /* Division by zero */
    assert_eval_error("10 % 0");          /* Modulo by zero */
    assert_eval_error("10 + abc");        /* Invalid expression / characters */
    assert_eval_error("(10 + 5");         /* Unbalanced parentheses */
    assert_eval_error("10 + 5)");         /* Unbalanced parentheses */
    assert_eval_error("10 + * 5");        /* Consecutive operators */
    assert_eval_error("");                /* Empty input */
    assert_eval_error("   ");             /* Whitespace-only input */
    assert_eval_error("()");              /* Empty parentheses */
    assert_eval_error("10 +");            /* Trailing operator */
    assert_eval_error("* 10 + 2");        /* Leading binary operator */

    /* Unary negative numbers & associativity */
    assert_eval_ok("-5 + 3", "5 u- 3 +", -2.0);
    assert_eval_ok("(-5) * 2", "5 u- 2 *", -10.0);
    assert_eval_ok("10 * -2", "10 2 u- *", -20.0);
    assert_eval_ok("2 ^ 3 ^ 2", "2 3 2 ^ ^", 512.0);
    assert_eval_ok("-(2 + 3)", "2 3 + u-", -5.0);

    printf("All %d Expression Engine tests passed!\n", tests_run);
    return 0;
}
