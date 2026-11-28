# What's new in Luin v2.6

Luin v2.6 brings temporal cascades (`cascade` / `retro` / `commit`) and a large set of C++-inspired language
features with a short Luin syntax: `switch`/`match`, `enum`, `struct`, lambdas, default arguments, inheritance,
operator overloading, `with`/`defer`, optionals, generators, `then` function and more.
Every example below is a complete program: it is stored in `tests/whats_new/` and the output shown is what
it prints when you run it (`bin/<your build> tests/whats_new/v26_01_cascade.sx`).

More small programs are in `examples/`. Reference: `docs/FEATURES_40.md` (syntax of the 40 features),
`docs/CASCADE_AND_LIMITS.md` (cascade safety and limits).

## Headline: temporal cascades

### 1. Temporal cascades: cascade / retro / commit

A `cascade { }` block runs normally, but if anything inside fails, every variable, object field, array element and dict entry it changed is rolled back. `retro { }` runs after the rollback as a fallback. `commit` makes the changes so far permanent.

```luin
balance = 100
status = "OK"
cascade {
  balance = 40
  status = "VIP"
  retro {
    show("retro: rolled back, running fallback")
    status = "PENDING_REVIEW"
  }
  show(1 / 0)        # fails -> rollback
}
show(f"balance={balance} status={status}")
```

Output:
```
retro: rolled back, running fallback
balance=100 status=PENDING_REVIEW
```

### 2. cascade: commit and named errors

`retro (Runtime, Division) { }` only handles errors whose message mentions those names. `commit` keeps what was done before it.

```luin
a = 0
b = 0
cascade {
  a = 10
  commit             # keep a = 10
  b = 20
  retro (Runtime, Division) { show("handled") }
  show(1 / 0)
}
show(f"a={a} b={b}")
```

Output:
```
handled
a=10 b=0
```

## Control flow and declarations

### 3. switch / match with multiple values and guards

`switch` and `match` are the same statement. A case can list several values, and `case x if cond:` binds the value to `x` and tests a guard.

```luin
day = 4
switch day {
  case 1, 2, 3: show("early week")
  case 4, 5: show("almost weekend")
  default: show("other")
}
n = 15
match n {
  case x if x > 10: show(f"big: {x}")
  case x if x > 5: show(f"mid: {x}")
  default: show("small")
}
```

Output:
```
almost weekend
big: 15
```

### 4. enum, struct, const, auto, constexpr, using

Named constants, lightweight records, constants, inferred declarations and type aliases.

```luin
enum Color {
  Red = 1
  Green = 2
  Blue = 3
}
struct Point {
  x
  y
}
p = Point(10, 20)
const PI = 314
auto n = 42
constexpr LIMIT = 100
using Vec2 = Point        # Vec2 is another name for Point
v = Vec2(1, 2)
show(f"{Color.Blue} {p.x},{p.y} {PI} {n} {LIMIT} {v.x}")
```

Output:
```
3 10,20 314 42 100 1
```

### 5. null, some / none / either

`null`, an optional value (`some(x)` / `none`) and a simple either/variant value.

```luin
p = null
if p == null { show("null works") }
opt = some(42)
show(f"is_some={is_some(opt)} unwrap={unwrap(opt)}")
empty = none
show(f"none is_some={is_some(empty)}")
v = either(1, "hi")
show(f"either={v}")
```

Output:
```
null works
is_some=true unwrap=42
none is_some=false
either=either(1, hi)
```

## Functions

### 6. Default arguments, lambdas, type annotations, fold, inline, attributes, move

```luin
fn greet(name = "world") { show(f"Hello {name}") }
greet()
greet("Luin")

add = fn(a, b) { rtn a + b }                  # anonymous function
show(add(2, 3))

fn typed(a: num, b: num) { rtn a * b }        # type annotations
show(typed(4, 5))

show(fold([1, 2, 3, 4], 0, fn(a, b) { rtn a + b }))   # reduce

inline fn twice(x) { rtn x * 2 }              # inline hint
show(twice(5))

@deprecated                                   # attribute
fn old_api() { show("old api called") }
old_api()

x = 10
y = move(x)                                   # ownership hint
show(f"y={y} x={x}")
```

Output:
```
Hello world
Hello Luin
5
20
10
10
[warning] deprecated: attribute noted
old api called
y=10 x=null
```

### 7. yield (simple generators)

A plain call of a function that uses `yield` returns its first yielded value.

```luin
fn count_to(n) {
  i = 0
  while i < n {
    yield i
    i = i + 1
  }
}
first = count_to(3)
show(f"first yield = {first}")
```

Output:
```
first yield = 0
```

## Classes and operators

### 8. Inheritance, override / final, operator overloading, friend

`cls Dog : Animal` inherits. `__add__`, `__eq__` and friends overload operators. `override`, `final` and `friend` are accepted markers.

```luin
cls Animal {
  fn init(name) { self.name = name }
  fn speak() { show(f"{self.name} makes a sound") }
}
cls Dog : Animal {
  fn speak() override { show(f"{self.name} says woof") }
}
d = Dog("Rex")
d.speak()

cls Vec {
  fn init(x, y) {
    self.x = x
    self.y = y
  }
  fn __add__(other) { rtn Vec(self.x + other.x, self.y + other.y) }
  fn __eq__(other) { rtn self.x == other.x and self.y == other.y }
}
v3 = Vec(1, 2) + Vec(3, 4)
show(f"Vec add -> ({v3.x}, {v3.y})")

cls Box {
  friend helper
  fn init(v) { self.v = v }
}
show("friend declared")
```

Output:
```
Rex says woof
Vec add -> (4, 6)
friend declared
```

### 9. Ternary, compound assignment, bitwise, spaceship

```luin
age = 20
show(age >= 18 ? "adult" : "minor")     # ternary

x = 10
x += 5
x *= 2
++x
show(x)

flags = 10
show(flags & 8)                         # bitwise: & | ^ ~ << >>
show(flags << 1)
show(~flags)

show(3 <=> 5)                           # spaceship: -1, 0 or 1
show(7 <=> 7)
```

Output:
```
adult
31
8
20
-11
-1
0
```

## Safety, modules and data

### 10. with (RAII), defer, try

`with` calls the object's `close()` when the block ends. `defer` runs a statement when the enclosing block exits. `try` keeps the program running after an error.

```luin
cls File {
  fn init(name) {
    self.name = name
    show(f"open {name}")
  }
  fn close() { show(f"close {self.name}") }
}
with File("demo.txt") as f {
  show(f"using {f.name}")
}

fn demo_defer() {
  defer show("deferred cleanup")
  show("work")
}
demo_defer()

try { show(1 / 0) }
show(get(e))                 # message of the last error
```

Output:
```
open demo.txt
using demo.txt
close demo.txt
work
deferred cleanup
Division by zero
```

### 11. Namespaces and modules

`ns` groups functions under a name. `import` loads a built-in module (math, time, string, random, arrays, os ...) or a `.sx` file.

```luin
ns mathx {
  fn square(n) { rtn n * n }
}
show(mathx.square(5))

import math
show(math.sqrt(16))
```

Output:
```
25
4
```

### 12. Dictionaries, slices, unpacking

```luin
m = {"name": "Luin", "ver": 2.6}
show(m["name"])
missing = m["nope"]
if missing == null { show("missing key -> null") }

arr = [1, 2, 3, 4, 5]
show(arr[1:4])                # slice
txt = "Hello"
show(txt[1:4])
(a, b) = [10, 20]             # unpack
show(f"a={a} b={b}")
```

Output:
```
Luin
missing key -> null
[2, 3, 4]
ell
a=10 b=20
```

## Fixes and additions in this package

This package is the v2.6 source with bug fixes. The programs below did not work (or worked wrongly) in the
first v2.6 build. The complete list is in `docs/CHANGES_fixes.md`; `bash tests/run_tests.sh` checks everything.

### 13. i++ / i-- and compound assignment on fields, slots and statics

```luin
i = 0
i++
i++
show(i)
cls Acc {
  static total = 0
  fn init() { self.n = 0 }
  fn add() {
    self.n += 5
    Acc.total++
  }
}
a = Acc()
a.add()
a.add()
show(f"{a.n} {Acc.total}")
arr = [1, 2, 3]
arr[0] += 10
arr[2]++
show(arr)
```

Output:
```
2
10 2
[11, 2, 4]
```

### 14. Hex / binary / octal literals, digit separators, integer division

```luin
show(0xFF)
show(0b1010)
show(0o17)
show(1_000_000)
show(7 // 2)         # floor division
show(-7 // 2)
show(7 / 2)          # / always gives a float
```

Output:
```
255
10
15
1000000
3
-4
3.5
```

### 15. Dictionaries you can change and loop over

```luin
import arrays
d = {}
d["x"] = 1
d["y"] = 2
d["x"] += 10
for k in d { show(f"{k}={d[k]}") }
show(len(d))
show(arrays.keys(d))
show(d)
for ch in "abc" { show(ch) }
```

Output:
```
x=11
y=2
2
[x, y]
{x: 11, y: 2}
a
b
c
```

### 16. Closures and generators in for loops

```luin
fn make_adder(k) { rtn fn(x) { rtn x + k } }
add5 = make_adder(5)
show(add5(1))

fn count_to(n) {
  i = 0
  while i < n {
    yield i
    i++
  }
}
for v in count_to(3) { show(v) }
```

Output:
```
6
0
1
2
```

### 17. try / catch, string comparison, ord / chr

```luin
import string
try { show(1 / 0) } catch err { show(f"caught: {err}") }
show("apple" < "banana")
show(string.ord("A"))
show(string.chr(98))
show(string.to_number("42") + 1)
```

Output:
```
caught: Division by zero
true
65
b
43
```

### 18. ask(prompt >> variable)

The variable must already exist. With input `Sam` this prints `Hello: Sam`.

```luin
name = ""
ask("Hello: " >> name)
show(name)
```

Output:
```
Hello: Sam
```

### Also fixed

- Function scope: a function no longer sees (or overwrites) its caller's variables.
- `case NAME:` compares with the constant instead of always matching.
- Nested cascades: an inner cascade that succeeded is rolled back if the outer cascade fails.
- `rtn` / `sloop` inside a `cascade` no longer count as errors.
- Lambdas can be created and called repeatedly; lambdas keep the variables of the function that made them.
- Functions in a `ns` can call each other; static members work (`Counter.count`, `Counter.make()`).
- `fold(...)` parses; enum values may be negative; nested quotes in f-strings (`f"{d["k"]}"`).
- Integer overflow is an error instead of silently wrapping; parse errors print once.
- `.sxc` files store token names, so they survive new keywords; `--no-update-check` skips the version check.
- `ask("prompt" >> variable)` parses (the `>>` used to be read as a right shift).
