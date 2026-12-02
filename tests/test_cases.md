# Test Cases — STACKCALC

| # | Input Expression | Expected Postfix | Expected Result / Error | Status |
|---|---|---|---|---|
| 1 | `10 + 20` | `10 20 +` | `30` | Verified in `test_expression.c` |
| 2 | `10 + 5 * 2` | `10 5 2 * +` | `20` | Verified in `test_expression.c` |
| 3 | `(10 + 5) * 2` | `10 5 + 2 *` | `30` | Verified in `test_expression.c` |
| 4 | `100 / 5` | `100 5 /` | `20` | Verified in `test_expression.c` |
| 5 | `2 ^ 3` | `2 3 ^` | `8` | Verified in `test_expression.c` |
| 6 | `25 % 4` | `25 4 %` | `1` | Verified in `test_expression.c` |
| 7 | `10 - 20` | `10 20 -` | `-10` | Verified in `test_expression.c` |
| 8 | `3.5 * 2` | `3.5 2 *` | `7` | Verified in `test_expression.c` |
| 9 | `((2 + 3) * 4)` | `2 3 + 4 *` | `20` | Verified in `test_expression.c` |
| 10 | `10 / 0` | — | Error: Division by zero | Verified in `test_expression.c` & `test_api.js` |
| 11 | `10 + abc` | — | Error: Invalid character | Verified in `test_expression.c` |
| 12 | `(10 + 5` / `10 + 5)` | — | Error: Unbalanced parentheses | Verified in `test_expression.c` |
| 13 | `10 + * 5` | — | Error: Consecutive operators | Verified in `test_expression.c` |
| 14 | `""` / `"   "` | — | Error: Empty input | Verified in `test_expression.c` |
| 15 | `-5 + 3` / `(-5) * 2` / `10 * -2` | `5 u- 3 +` / `5 u- 2 *` / `10 2 u- *` | `-2` / `-10` / `-20` | Verified in `test_expression.c` |
| 16 | `2 ^ 3 ^ 2` (Right-associative) | `2 3 2 ^ ^` | `512` | Verified in `test_expression.c` |
