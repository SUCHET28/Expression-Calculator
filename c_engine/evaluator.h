#ifndef EVALUATOR_H
#define EVALUATOR_H

#include "expression.h"

/* Evaluate a postfix TokenList using a manual numeric Stack */
int evaluatePostfix(
    const TokenList *postfix,
    const char *postfixStr,
    double *result,
    ExecutionTrace *trace,
    char *errorMsg,
    size_t errorSize
);

#endif /* EVALUATOR_H */
