# AI Usage Log — STACKCALC

This log records the actual AI-assisted development activities performed during the creation of **STACKCALC – Stack-Based Expression Calculator Using C**.

---

### Entry 1: Project Planning & Folder Structure
- **Date:** 2026-12-02
- **AI Tool Used:** Antigravity
- **Task Instruction Summary:** Inspect Windows environment (MinGW GCC 6.3.0, Node.js v24.16.0, npm 11.13.0) and establish modular folder structure (`frontend/`, `backend/`, `c_engine/`, `tests/`).
- **Purpose:** Set up clean separation between the C engine, Express backend, frontend UI, and tests.
- **Files Generated:** Directory structure and `.gitignore`.
- **Manual Modifications:** None.
- **Testing & Verification:** Verified folder creation and compiler/Node availability via terminal commands.
- **Errors Encountered & Fixes:** `gcc.exe` failed inside the sandbox due to `{Illegal System DLL Relocation}`; resolved by running MinGW GCC outside the sandbox.

---

### Entry 2: Architecture Design
- **Date:** 2026-12-02
- **AI Tool Used:** Antigravity
- **Task Instruction Summary:** Design the end-to-end architecture connecting Frontend → Express API → C executable (`--stdin`) → SQLite → Frontend.
- **Purpose:** Ensure all expression parsing and evaluation happens strictly in C without JavaScript `eval()` or shell command concatenation.
- **Files Generated:** Architecture implemented across `backend/services/cEngineService.js` and `c_engine/main.c`.
- **Manual Modifications:** None.
- **Testing & Verification:** Verified end-to-end process spawning via `tests/test_api.js`.
- **Errors Encountered & Fixes:** None.

---

### Entry 3: C Stack Implementation
- **Date:** 2026-12-02
- **AI Tool Used:** Antigravity
- **Task Instruction Summary:** Implement a manual array-based Stack in C with `initializeStack()`, `push()`, `pop()`, `peek()`, `isEmpty()`, `isFull()`, and `displayStack()`.
- **Purpose:** Provide the core LIFO data structure for both infix-to-postfix conversion and postfix evaluation.
- **Files Generated:** `c_engine/stack.h`, `c_engine/stack.c`, `tests/test_stack.c`.
- **Code/Features Generated:** `Stack` struct (`MAX_STACK_SIZE = 256`), `StackElement` union (`STACK_CHAR`, `STACK_DOUBLE`), overflow/underflow status codes.
- **Manual Modifications:** None.
- **Testing & Verification:** Compiled with `-std=c99 -Wall -Wextra -Werror` and ran `tests/test_stack.exe` — all 3 Stack unit test suites passed.
- **Errors Encountered & Fixes:** None.

---

### Entry 4: Infix-to-Postfix Conversion
- **Date:** 2026-12-02
- **AI Tool Used:** Antigravity
- **Task Instruction Summary:** Implement expression tokenization, validation, and Shunting-Yard infix-to-postfix conversion in C.
- **Purpose:** Convert infix expressions supporting `+`, `-`, `*`, `/`, `%`, `^`, `()`, decimals, multi-digit numbers, and unary minus into postfix notation.
- **Files Generated:** `c_engine/expression.h`, `c_engine/expression.c`.
- **Code/Features Generated:** `tokenizeExpression()`, `infixToPostfix()`, `getPrecedence()`, `isRightAssociative()`, `addTraceStep()`.
- **Manual Modifications:** None.
- **Testing & Verification:** Tested in `tests/test_expression.exe` across 25 test cases.
- **Errors Encountered & Fixes:** MinGW GCC 6.3.0 (`msvcrt.dll`) rejected `%zu` in `snprintf` under `-Werror=format=`; fixed by replacing `%zu` with `%lu` and `(unsigned long)` casts.

---

### Entry 5: Postfix Evaluation
- **Date:** 2026-12-02
- **AI Tool Used:** Antigravity
- **Task Instruction Summary:** Implement postfix expression evaluation using a numeric `Stack` in C.
- **Purpose:** Compute exact results from postfix tokens and record intermediate evaluation steps.
- **Files Generated:** `c_engine/evaluator.h`, `c_engine/evaluator.c`.
- **Code/Features Generated:** `evaluatePostfix()` handling binary operators, unary minus (`u-`), and `fmod`/`pow`.
- **Manual Modifications:** None.
- **Testing & Verification:** Verified via `tests/test_expression.exe` (all 25 tests passed).
- **Errors Encountered & Fixes:** None.

---

### Entry 6: Error Handling & Execution Traces
- **Date:** 2026-12-02
- **AI Tool Used:** Antigravity
- **Task Instruction Summary:** Implement comprehensive C error handling and structured JSON trace generation.
- **Purpose:** Catch division/modulo by zero, invalid characters, unbalanced parentheses, consecutive operators, empty input, stack overflow/underflow, and numeric overflow, while returning step-by-step traces to the backend.
- **Files Generated:** `c_engine/main.c`, `c_engine/Makefile`.
- **Code/Features Generated:** `printSuccessJson()`, `printErrorJson()`, `printJsonEscaped()`, `--stdin` and `--convert-only` CLI flags.
- **Manual Modifications:** None.
- **Testing & Verification:** Verified JSON output with `.\c_engine\stackcalc.exe --expr "(10 + 5) * 2"` and error cases in `tests/test_expression.exe`.
- **Errors Encountered & Fixes:** Allocating large `ExecutionTrace` structs on the Windows call stack caused a silent stack overflow (exit code 1) in `test_expression.exe`; fixed by allocating `TokenList` and `ExecutionTrace` on the heap with `calloc`/`free` in `main.c` and `test_expression.c`.

---

### Entry 7: Backend Development
- **Date:** 2026-12-02
- **AI Tool Used:** Antigravity
- **Task Instruction Summary:** Build Node.js + Express REST API and safely spawn `c_engine/stackcalc.exe`.
- **Purpose:** Expose `/api/health`, `/api/calculate`, `/api/convert`, and `/api/history` endpoints without shell evaluation.
- **Files Generated:** `package.json`, `backend/server.js`, `backend/routes/calculatorRoutes.js`, `backend/services/cEngineService.js`.
- **Manual Modifications:** None.
- **Testing & Verification:** Installed `express` and `cors` via `npm install` (0 vulnerabilities) and verified all endpoints via `node tests/test_api.js`.
- **Errors Encountered & Fixes:** None.

---

### Entry 8: SQLite Database Integration
- **Date:** 2026-12-02
- **AI Tool Used:** Antigravity
- **Task Instruction Summary:** Persist calculation history in SQLite (`backend/database/stackcalc.db`).
- **Purpose:** Store infix, postfix, result, execution time, and timestamps in SQLite with CRUD operations.
- **Files Generated/Modified:** `backend/database/historyStore.js` (migrated from initial JSON file store to Node.js built-in `node:sqlite` `DatabaseSync`), `.gitignore`.
- **Manual Modifications:** None.
- **Testing & Verification:** Verified `node:sqlite` support in Node v24.16.0 and ran `node tests/test_api.js` (all 5 integration test suites passed).
- **Errors Encountered & Fixes:** None.

---

### Entry 9: Frontend Development & Stack Visualization
- **Date:** 2026-12-02
- **AI Tool Used:** Antigravity
- **Task Instruction Summary:** Build a responsive dark-themed dashboard with calculator keypad, results panel, step-by-step execution table, calculation history, and animated Stack visualizer driven by the C engine trace.
- **Purpose:** Demonstrate Stack push/pop/peek operations and `TOP` pointer updates interactively.
- **Files Generated/Modified:** `frontend/index.html`, `frontend/css/style.css`, `frontend/js/calculator.js`, `frontend/js/visualization.js`, `frontend/js/app.js`.
- **Manual Modifications:** None.
- **Testing & Verification:** Static files served by Express; API communication verified via `test_api.js`. *(Live browser rendering to be verified by the user at `http://localhost:3000`.)*
- **Errors Encountered & Fixes:** Updated badge label in `frontend/index.html` from `Persistent JSON Store` to `SQLite Database` after SQLite migration.

---

### Entry 10: Testing, Bug Fixing & Final Verification
- **Date:** 2026-12-02
- **AI Tool Used:** Antigravity
- **Task Instruction Summary:** Execute full C unit tests, backend SQLite API integration tests, and finalize `README.md` and `AI_USAGE_LOG.md`.
- **Files Generated/Modified:** `tests/test_stack.c`, `tests/test_expression.c`, `tests/test_api.js`, `tests/test_cases.md`, `README.md`, `AI_USAGE_LOG.md`. Removed unrequested `docs/` files to strictly match deliverable requirements.
- **Verification Results:**
  - `.\tests\test_stack.exe`: **3/3 Stack test suites passed**
  - `.\tests\test_expression.exe`: **25/25 Expression Engine tests passed**
  - `node tests/test_api.js`: **5/5 Backend + SQLite API test suites passed**

---

### Summary of AI Contributions & Verification
Antigravity was used to scaffold and implement the C Stack engine, Express + SQLite backend, responsive frontend Stack visualizer, automated test suites, `README.md`, and this `AI_USAGE_LOG.md`. All C source files compiled cleanly under `gcc -std=c99 -Wall -Wextra -Werror`, and all 33 automated tests/suites (3 C Stack + 25 C Expression + 5 Node/SQLite API) were executed and passed after the final code changes.
