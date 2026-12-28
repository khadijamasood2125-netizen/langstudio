# LANGSTUDIO
Windows: open this folder in VS Code and run `.\start.bat`. Needs only GCC (MinGW-w64). Backend: server.c. Projects are stored in projects.dat.

| Phase | Common problem | Solution used here |
|---|---|---|
| Lexical | Custom keyword clashes with names; open strings | Validated unique keywords; line-numbered errors |
| Parsing | Left recursion breaks recursive descent | E -> T {(+,-) T}, T -> F {(*,/) F} |
| Semantic | Undeclared, duplicate, wrong type | Scoped symbol table |
| TAC | Temp names clash with user names | Temps use %1, %2 |
| Optimization | Removing code that loops or errors need | Work per basic block; keep risky division |
| Execution | Infinite loop, divide by zero | Step limit, timeout, runtime errors |

## Language features
int, float, string, bool; arithmetic, comparison, and/or/not; if/else, while, `for i = 1 to 5 { }`; your own keywords and syntax.
Convert to C, Python, JavaScript. View tokens, AST, TAC, optimized code.
Also: whole-number arrays (`int a[5]`), `input` (values from the Input box), step-through execution.
Functions: `func add(a, b) { return a + b }` (whole numbers, recursion up to 200 deep).
Not included: breakpoints, login, fine-tuned AI.
