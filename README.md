# STACKCALC – Stack-Based Expression Calculator Using C

## 1. Project Title
**STACKCALC – Stack-Based Expression Calculator Using C**

## 2. Project Overview
STACKCALC is a full-stack mathematical expression calculator built as a third-semester Data Structures and Applications (DSA) capstone project. All tokenization, infix-to-postfix conversion, and postfix evaluation are executed by a **manually implemented Stack data structure in C**, exposed through a **Node.js + Express** REST API with **SQLite** persistence and visualized in a responsive dark-themed web dashboard.

## 3. Problem Statement
Mathematical expressions written in human-readable **infix** notation (such as `(10 + 5) * 2`) cannot be evaluated directly in a single left-to-right pass because of operator precedence, associativity, and nested parentheses. Standard calculators hide these mechanics. STACKCALC demonstrates how a Stack data structure resolves precedence and nesting deterministically in C.

## 4. Objectives
- Implement an array-based Stack manually in C (`initializeStack`, `push`, `pop`, `peek`, `isEmpty`, `isFull`, `displayStack`).
- Tokenize, validate, convert (infix to postfix), and evaluate mathematical expressions in C.
- Emit a structured JSON execution trace directly from C for every Stack operation.
- Connect the compiled C executable to a Node.js/Express backend with SQLite history persistence.
- Visualize the live Stack state, `TOP` pointer, and step-by-step operations in a modern web UI without using JavaScript `eval()`.

## 5. Features
- **100% C-Powered Calculation Engine**: No JavaScript expression evaluation.
- **Operators Supported**: `+`, `-`, `*`, `/`, `%`, `^` (right-associative), parentheses `()`, multi-digit numbers, decimals, and unary minus.
- **Comprehensive Error Handling**: Division/modulo by zero, invalid characters, unbalanced parentheses, consecutive/misplaced operators, empty input, stack overflow, stack underflow, and numeric overflow.
- **Interactive Stack Visualizer**: Animated Stack column with `TOP` pointer, `Play`/`Pause`/`Next`/`Prev`/`Reset` controls, speed selector, and clickable execution trace table.
- **SQLite Calculation History**: Persistent calculation history with Reuse, Delete, and Clear All actions.

## 6. Technology Stack
- **Core Calculation Engine**: C (`gcc`, C99 standard)
- **Backend**: Node.js (v24.16.0), Express (`^4.21.2`), `cors` (`^2.8.5`)
- **Database**: SQLite (via Node.js built-in `node:sqlite` `DatabaseSync`)
- **Frontend**: HTML5, CSS3, Vanilla JavaScript
- **Compiler**: GCC (MinGW GCC 6.3.0)

## 7. Why Stack Was Selected
Operator precedence and nested parentheses require **Last-In, First-Out (LIFO)** ordering: the most recently opened `(` or highest-precedence operator must be resolved before outer or lower-precedence operators. A Queue (FIFO) would process older operators first and break mathematical precedence. A Stack provides `O(1)` `push`, `pop`, and `peek` operations, enabling `O(n)` conversion and `O(n)` evaluation.

## 8. Project Architecture
```text
Frontend (HTML/CSS/JS)
        |  HTTP / JSON
        v
Node.js + Express API (backend/server.js)
        |  child_process.spawn(--stdin, shell: false)
        v
Compiled C Engine (c_engine/stackcalc.exe)
   1. Tokenizer & Validator (expression.c)
   2. Infix -> Postfix Converter using Operator Stack (expression.c)
   3. Postfix Evaluator using Operand Stack (evaluator.c)
   4. JSON Trace & Result (main.c)
        |
        v
SQLite Database (backend/database/stackcalc.db)
```

## 9. Folder Structure
```text
d:\Expression Calculator\
├── frontend/
│   ├── index.html
│   ├── css/
│   │   └── style.css
│   ├── js/
│   │   ├── app.js
│   │   ├── calculator.js
│   │   └── visualization.js
│   └── assets/
├── backend/
│   ├── server.js
│   ├── routes/
│   │   └── calculatorRoutes.js
│   ├── services/
│   │   └── cEngineService.js
│   └── database/
│       └── historyStore.js
├── c_engine/
│   ├── main.c
│   ├── stack.c
│   ├── stack.h
│   ├── expression.c
│   ├── expression.h
│   ├── evaluator.c
│   ├── evaluator.h
│   └── Makefile
├── tests/
│   ├── test_stack.c
│   ├── test_expression.c
│   ├── test_api.js
│   └── test_cases.md
├── README.md
├── AI_USAGE_LOG.md
├── package.json
└── .gitignore
```

## 10. Stack Implementation
Implemented in `c_engine/stack.h` and `c_engine/stack.c` using a fixed-capacity array (`MAX_STACK_SIZE = 256`) and `int top` initialized to `-1`:
- `initializeStack(Stack *s, StackValueType type)` — Initializes `top = -1`.
- `isEmpty(const Stack *s)` — Returns `1` if `top == -1`.
- `isFull(const Stack *s)` — Returns `1` if `top >= MAX_STACK_SIZE - 1`.
- `push(Stack *s, StackElement elem)` — Checks `isFull()`, increments `top`, inserts element.
- `pop(Stack *s, StackElement *out)` — Checks `isEmpty()`, retrieves `items[top]`, decrements `top`.
- `peek(const Stack *s, StackElement *out)` — Checks `isEmpty()`, reads `items[top]` without modifying `top`.
- `displayStack(const Stack *s, char *buffer, size_t bufferSize)` — Formats stack contents from bottom to `top`.

## 11. Infix-to-Postfix Algorithm
1. Initialize an empty operator Stack (`STACK_CHAR`).
2. Scan tokens left-to-right:
   - **Number**: Append directly to postfix output.
   - **`(`**: Push onto operator Stack.
   - **`)`**: Pop operators to postfix until `(` is popped and discarded.
   - **Unary minus (`u-`)**: Push onto operator Stack.
   - **Binary operator**: Pop operators with higher precedence (or equal precedence if left-associative) to postfix, then push the current operator.
3. Pop all remaining operators from the Stack to postfix.

## 12. Postfix Evaluation Algorithm
1. Initialize an empty operand Stack (`STACK_DOUBLE`).
2. Scan postfix tokens left-to-right:
   - **Number**: Push `double` value onto Stack.
   - **`u-`**: Pop `a`, compute `-a`, push result.
   - **Binary operator**: Pop `b` (right operand), pop `a` (left operand), compute `a op b`, check for division/modulo by zero and non-finite overflow, and push result.
3. Pop the single remaining value as the final result.

## 13. Sample Inputs and Outputs

| Infix Input | Postfix Output | Result / Error |
|---|---|---|
| `10 + 20` | `10 20 +` | `30` |
| `10 + 5 * 2` | `10 5 2 * +` | `20` |
| `(10 + 5) * 2` | `10 5 + 2 *` | `30` |
| `2 ^ 3 ^ 2` | `2 3 2 ^ ^` | `512` |
| `3.5 * 2 + 25 % 4` | `3.5 2 * 25 4 % +` | `8` |
| `(-5 + 15) / 2` | `5 u- 15 + 2 /` | `5` |
| `10 / 0` | `—` | `Division by zero error.` |

## 14. Time Complexity
- `push()`, `pop()`, `peek()`, `isEmpty()`, `isFull()`: **O(1)**
- Infix-to-Postfix Conversion: **O(n)** (each operator is pushed and popped at most once)
- Postfix Evaluation: **O(n)** (single left-to-right pass over `n` tokens)

## 15. Space Complexity
- Auxiliary Space: **O(n)** for the operator/operand Stack and token lists in the worst case of deeply nested expressions.

## 16. Installation Instructions
Prerequisites: **GCC (MinGW)** (`gcc`, `mingw32-make`) and **Node.js** (v24+ for built-in `node:sqlite`).
```powershell
npm install
```

## 17. Compilation Instructions
```powershell
mingw32-make -C c_engine
```
*(Compiles `c_engine\stackcalc.exe` with `-std=c99 -Wall -Wextra -Werror -O2`.)*

## 18. Windows Execution Commands
```powershell
# Start the Express server
npm start
```
Open **http://localhost:3000** in a browser.

## 19. Testing Instructions
```powershell
# 1. Compile and run C Stack unit tests
gcc -std=c99 -Wall -Wextra -Werror c_engine/stack.c tests/test_stack.c -lm -o tests/test_stack.exe
.\tests\test_stack.exe

# 2. Compile and run C Expression Engine unit tests
gcc -std=c99 -Wall -Wextra -Werror c_engine/stack.c c_engine/expression.c c_engine/evaluator.c tests/test_expression.c -lm -o tests/test_expression.exe
.\tests\test_expression.exe

# 3. Run Backend & SQLite API integration tests
node tests/test_api.js
```

## 20. Team Member Details *(Editable Placeholders)*
| Name | USN | Role |
|---|---|---|
| `[Team Member 1]` | `[USN 1]` | C Stack & Expression Engine |
| `[Team Member 2]` | `[USN 2]` | Node.js, Express & SQLite Backend |
| `[Team Member 3]` | `[USN 3]` | Frontend UI & Stack Visualization |
| `[Team Member 4]` | `[USN 4]` | Testing & Documentation |
