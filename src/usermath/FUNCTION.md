# usermath: from a string to a grid of points

This file defines everything that happens between the text the user types
(`"sin(x) * cos(y)"`) and a grid of 3D points. If a decision changes, change
it here first.

It sits next to `PIPELINE.md` (mesh -> pixel) and `Convention.MD` (naming,
errors, ownership, types). The two meet at one place: `usermath` produces a
`PointGrid`, `surface` turns it into a `Mesh`, and the renderer takes over.
Where this file differs from PIPELINE.md step 10, this file wins.

Names: `usermath` is the math the **user types in**. `mathlib` is the
engine's own math (vectors, matrices). They are separate on purpose.

## 1. The flow at a glance

```
SETUP (once per function)
  text = "sin(x) * cos(y)"
  tokens = lexer(text)                  LEXER
  tree   = parser(tokens)               PARSER   (the Expr)

PER SAMPLE (many times)
  z = expr_eval(tree, {x, y, t})        EVALUATOR

SAMPLING (once per range)
  for each grid cell (i, j):
    x = x0 + i * dx
    y = y0 + j * dy
    z = expr_eval(tree, {x, y, t})
    points[j * nx + i] = (x, y, z)      SAMPLER

OUTPUT: PointGrid  ->  surface/  ->  Mesh  ->  renderer
```

Golden rule: **parse once, evaluate many times.** The text is only read in
setup. The grid loop never touches a string.

## 2. Layout

```
usermath/
  expr.h           public API: Expr, ExprError, expr_parse/eval/destroy
  expr.c           Node type, evaluator, glue (lexer -> parser)
  expr_internal.h  private: Token, Node, FuncEntry. Never installed or included outside usermath/
  lexer.c          text -> tokens
  parser.c         tokens -> tree (recursive descent)
  funcs.c          table: function names and constants
  sampler.h/.c     Expr + ranges -> PointGrid
surface/
  surface.h/.c     PointGrid -> Mesh   (the bridge)
```

Dependency rule: `usermath` -> `mathlib` (for `Vector3`) and libc `<math.h>`
only. `usermath` never includes `mesh`, `render` or `graphic`. `surface` ->
`usermath`, `mesh`. `mesh` never includes `usermath`.

## 3. Data types

```c
/* expr_internal.h : private */
typedef enum { TOK_NUM, TOK_NAME, TOK_PLUS, TOK_MINUS, TOK_STAR, TOK_SLASH,
               TOK_CARET, TOK_LPAREN, TOK_RPAREN, TOK_COMMA, TOK_END } TokenType;

typedef struct { TokenType type; float value; char name[16]; int pos; } Token;

typedef enum { NODE_NUM, NODE_VAR, NODE_NEG, NODE_ADD, NODE_SUB, NODE_MUL,
               NODE_DIV, NODE_POW, NODE_CALL } NodeType;

typedef struct Node {
    NodeType     type;
    float        value;            /* NODE_NUM */
    int          var;              /* NODE_VAR: 0 = x, 1 = y, 2 = t */
    const struct FuncEntry *fn;    /* NODE_CALL: resolved at parse time */
    struct Node *a, *b;            /* children (b unused for 1-arg nodes) */
} Node;
```

```c
/* funcs.c : private */
typedef struct FuncEntry {
    const char *name;
    int         argc;              /* 1 or 2 */
    float     (*f1)(float);
    float     (*f2)(float, float);
} FuncEntry;
```

```c
/* expr.h : public */
typedef struct Expr Expr;                       /* opaque, owns the tree */

typedef struct { char message[128]; int pos; } ExprError;   /* pos = char index */

enum { EXPR_VAR_X, EXPR_VAR_Y, EXPR_VAR_T, EXPR_VAR_COUNT };

Expr *expr_parse(const char *text, ExprError *err);   /* NULL on failure, err may be NULL */
float expr_eval(const Expr *e, const float vars[EXPR_VAR_COUNT]);
void  expr_destroy(Expr *e);                          /* accepts NULL */
```

```c
/* sampler.h : public */
typedef struct {
    Vector3 *points;     /* nx * ny points, row by row: index = j * nx + i */
    int      nx, ny;     /* samples along x and along y */
} PointGrid;

PointGrid *sampler_grid(const Expr *e, float x0, float x1, float y0, float y1,
                        int nx, int ny, float t);     /* NULL on failure */
void       grid_destroy(PointGrid *g);                /* accepts NULL */
```

Ownership (as in Convention.MD, whoever creates destroys): the caller of
`expr_parse` calls `expr_destroy`; the caller of `sampler_grid` calls
`grid_destroy`. A `PointGrid` does not keep a pointer to the `Expr`.

## 4. The stages

### Stage 1: Lexer (text -> tokens)

- **Takes:** the string. **Gives:** a token list ending with `TOK_END`.
- Skips spaces. Digits (and one `.`) make a number. Letters, digits and `_`
  starting with a letter make a name. Single characters `+ - * / ^ ( ) ,` make
  operator tokens.
- Every token remembers its character position, for error messages.
- Any other character is an error: `unexpected character '$'`.
- Numbers parse as `strtof`. `1e3` style exponents are allowed.

### Stage 2: Parser (tokens -> tree)

One function per precedence level. Weakest operators on top, each level calls
the next stronger one:

```
expr    = term   { ('+' | '-') term }
term    = unary  { ('*' | '/') unary }
unary   = '-' unary | power
power   = primary [ '^' unary ]
primary = NUMBER
        | NAME                       variable (x, y, t) or constant (pi, e)
        | NAME '(' expr {',' expr} ')'    function call
        | '(' expr ')'
```

- Precedence comes from the call order, with no special code.
- `+ - * /` are left-associative (the `while` loops). `^` is right-associative
  (`2^3^2` = `2^(3^2)`) because its right side is `unary`, which loops back to
  `power`.
- `-2^2` = `-4`, because `unary` takes the minus, then calls `power`.
- `2^-1` works because the right side of `^` is `unary`.
- Names are resolved **here, at parse time**, not at eval time:
  - `x`, `y`, `t` become `NODE_VAR` with an index.
  - `pi`, `e` become `NODE_NUM` with the value.
  - `name(` looks up `funcs.c`. Unknown name or wrong argument count is an
    error. The node stores the table pointer.
- After `expr` returns, the next token must be `TOK_END`, else error
  `unexpected ')'` or similar.
- Implicit multiplication (`2x`, `2(x+1)`) is **not** supported in v1. It is
  an error with a clear message.

### Stage 3: Evaluator (tree -> number)

- One recursive function with a `switch` on `node->type`.
- Leaves return a stored value or `vars[index]`. Other nodes evaluate their
  children first, then combine.
- Never allocates, never fails. Bad math (`sqrt(-1)`, `1/0`, `ln(0)`) returns
  NaN or inf as C does. The evaluator does not check.

### Stage 4: Function table (`funcs.c`)

- A static array of `FuncEntry`, plus a small constants table.
- Adding a function is one line: name, argument count, C function pointer.
- v1 functions:

| 1 argument | 2 arguments |
|------------|-------------|
| sin, cos, tan, asin, acos, atan | atan2, min, max, pow |
| sinh, cosh, tanh | |
| sqrt, abs, exp, ln, log10 | |
| floor, ceil, sign | |

- Constants: `pi`, `e`.
- Use the `f` versions (`sinf`, `sqrtf`, ...) so everything stays `float`.
- `sign` and `abs`-like helpers that C lacks are tiny static functions here.

### Stage 5: Sampler (Expr -> PointGrid)

- `nx` and `ny` must be at least 2, and `x0 != x1`, `y0 != y1`, else NULL.
- Step: `dx = (x1 - x0) / (nx - 1)`. Compute `x = x0 + i * dx`, never
  `x += dx`. This avoids drift, and the last sample hits `x1` exactly.
- For each cell: `vars = {x, y, t}`, `z = expr_eval(...)`, store
  `(x, y, z)`. World is z-up, so `z = f(x,y)` maps straight onto the world's
  z axis.
- Points are stored **row by row**. The grid remembers `nx` and `ny`, because
  the mesh builder needs them.
- Invalid points are **kept** as NaN or inf in `z`. The sampler does not hide
  them. The decision about what to do with them belongs to `surface`.
- `t` is a parameter (default 0) so a frame can be sampled at a given time
  later (GOAL.md objective 3). The sampler is the only thing that has to
  re-run per frame.

### Stage 6: Surface (PointGrid -> Mesh), in `surface/`

- Every grid point becomes a vertex: `vertex_count = nx * ny`. Vertex `(i, j)`
  is at index `j * nx + i`.
- Each cell with corners
  `v00 = j*nx + i`, `v10 = v00 + 1`, `v01 = v00 + nx`, `v11 = v01 + 1`
  becomes 2 triangles, counter-clockwise seen from +z (PIPELINE.md winding):

```
tri 1: v00, v10, v11
tri 2: v00, v11, v01
```

- `index_count = (nx - 1) * (ny - 1) * 6`.
- A cell touching a non-finite vertex is **skipped**. The mesh gets a hole.
  The vertex stays in the array (indices stay simple), it is just unused.
- Checkpoint: for `f = 0`, every triangle's normal should point up (+z).
- `surface` writes a normal `Mesh` (local-space vertices, two separate memory
  blocks), so the renderer does not change.

## 5. Decisions

- Variables: `x`, `y`, `t`. Case-sensitive, lowercase.
- Everything is `float`. The parser reads numbers with `strtof`.
- Parse errors return NULL and fill `ExprError` (message + character
  position). The caller shows or logs it. Never crash on bad input.
- Names are resolved at parse time. The evaluator has no string comparisons.
- The tree is built from individually allocated nodes. `expr_destroy` frees it
  recursively. (An arena is a later optimization, not needed now.)
- Maximum expression depth: guard the parser's recursion (for example 256) so
  a pathological string gives an error, not a stack overflow.
- The grid is `Vector3` points, same type as mesh vertices, so `surface` is a
  copy plus index generation.
- Only `z = f(x, y)` for now. Parametric surfaces `(x(u,v), y(u,v), z(u,v))`
  would reuse the same `Expr` three times and the same grid-to-mesh code,
  which is why the grid stores full 3D points and not just `z`.

## 6. Build order, starting now

Each step ends with something you can print.

| Step | Build | Done when |
|------|-------|-----------|
| 1 | `Node` + evaluator, trees built **by hand** in a test | hand-built `12 + 3*4/(2+1)` prints 16; `x*y + 1` at (2,3) prints 7 |
| 2 | Parser on a **hardcoded token array** | tokens for `1+2*3` give 7; `-2^2` gives -4; `2^3^2` gives 512; brackets work |
| 3 | Lexer | `"sin(x)*2"` prints its tokens with positions; `"3 $ 4"` reports the bad character |
| 4 | `funcs.c` table, name resolution in the parser | `sin(pi/2)` gives 1; `foo(x)` and `sin(x, y)` give clear errors |
| 5 | `expr_parse` / `expr_eval` / `expr_destroy` as the public API | a `main.c` test parses a string, evaluates at several points, destroys it, no leaks (valgrind or ASan) |
| 6 | Error cases | empty string, `1 +`, `(1+2`, `1+2)`, `*3`, 300 nested brackets: all return NULL with a position |
| 7 | `sampler_grid` | `x*y` on [0,1]x[0,1] with 3x3 samples prints 9 correct points in row order |
| 8 | `surface`: PointGrid -> Mesh | the same 3x3 grid gives 9 vertices, 24 indices; `sqrt(x)` on [-1,1] leaves a hole, not garbage |
| 9 | Hand it to the pipeline | PIPELINE.md step 10: `sin(x)*cos(y)` shows as a rotatable surface |

Steps 1 to 6 need no grid and no mesh, only the terminal. Steps 7 and 8 are
the first time `usermath` and `mesh` meet.

## 7. What stays out for now

User-defined names (`h = x^2 + y^2`), implicit multiplication, more than 3
variables, parametric and implicit surfaces, complex numbers, constant folding
(simplifying `2*3` once at parse time), compiling the tree to bytecode for
speed, adaptive sampling (more points where the surface bends). Each can be
added later without changing the stages above: user names are a lookup in the
parser, folding is a pass over the tree, bytecode replaces only the evaluator.
