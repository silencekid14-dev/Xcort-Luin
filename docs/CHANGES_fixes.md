# Fixes on top of Luin v2.6 (source release)

Every item below has a test in `tests/` (run `bash tests/run_tests.sh` after building).
The interpreter was also run under AddressSanitizer + UBSan over all tests and examples: clean.

## Language semantics
1. **Function scope** - a function sees only its own variables + globals (it used to see, and overwrite,
   its caller's locals, which broke recursion). Frames are popped on every exit path, so a caught error no
   longer leaves a dead frame behind. Assigning to a name that exists as a GLOBAL still updates the global.
2. **Closures** - a lambda created inside a function captures that function's variables BY VALUE, so
   `fn make_adder(k) { rtn fn(x) { rtn x + k } }` works. (Captured copies are not shared: changing a
   captured variable inside the lambda does not change the original.)
3. **Lambdas** can be evaluated any number of times (the body used to be consumed on first use);
   lambda default parameters work.
4. **Namespaces** - functions inside `ns` can call each other by bare name and read/write namespace variables.
5. **Static members** - `Counter.count`, `Counter.count = 1`, `+=`, `++`, `Counter.make()`; inherited by subclasses.
6. **`case NAME:`** compares by value when `NAME` already exists; only `case x if guard:` / an undefined name binds.
7. **Cascades** - a successful inner cascade is now rolled back when the OUTER cascade fails; `rtn` / `sloop`
   / `yield` inside a cascade are control flow (they used to trigger `retro` + rollback); snapshots keep their
   objects alive (no dangling pointers); dict writes are tracked and rolled back too.
8. **`try`** no longer swallows `yield`; new `try { } catch name { }` (name defaults to `e`; `get(e)` still works).
9. **Generators** - a plain call still stops at the first `yield` (as documented); `for x in gen()` now
   iterates ALL yielded values.
10. **Integers are 32-bit** and overflow in `+ - * // unary-  ++ --` is now an error instead of undefined
    behaviour; shifts outside 0..31 are errors; `INT_MIN % -1` is safe.

## Syntax
11. `i++ i-- ++i --i` on variables, fields, array slots, dict slots and statics (same-line rule for postfix).
12. `obj.f += v`, `arr[i] *= v`, `d["k"] -= v` for `+= -= *= /= %= //=` (object / index evaluated once).
13. Dict assignment `d["k"] = v`; dicts keep insertion order.
14. `fold(arr, init, fn)` parses (it was lexed as a keyword and never reached the builtin).
15. Literals: `0xFF`, `0b1010`, `0o17`, `1_000_000`; out-of-range literals give a clear error.
16. `//` integer (floor) division and `//=`.
17. f-strings: nested quotes and braces work: `f"{d["k"]}"`, `f"{fold(a, 0, fn(x, y) { rtn x + y })}"`, `f"{"}"}"`.
18. Enum values may be negative or constant expressions (`-1`, `1 << 3`, `A | B`).
19. A line that starts with `(` or `[` is a new statement (it used to be glued onto the previous line's call).
20. Parse errors are printed once (not twice).
21b. **`ask("prompt" >> variable)`** parses. `>>` is also the right-shift operator, and the prompt was read as a
    full expression, so the separator was swallowed (`Expected '>>' after prompt`). The prompt is now read at a
    precedence that stops before `>>` (use parentheses for looser operators inside a prompt). The variable must
    already exist before `ask` runs.

## Library / runtime
21. `for` iterates arrays (live, safe if the body appends), strings (characters), dicts (keys) and generator calls.
22. Strings compare with `< > <= >= <=>`; new `string.ord`, `string.chr`, `string.to_number`.
23. `show(null)` prints `null`; dicts print `{a: 1}`; `some(5)` / `either(1, 2)` print readably; `len(dict)`.
24. `arrays.append` (in-place, O(1)); `arrays.keys / values / has_key / remove_key`.
25. Evaluation is ~1.5x faster (node kinds are cached instead of a dynamic_cast chain on every node).

## Tooling
26. `.sxc` files now store token NAMES (format v2), so adding tokens can no longer corrupt compiled files;
    v1 files from the original v2.6 still load.
27. `--no-update-check` or `LUIN_NO_UPDATE_CHECK=1` skips the hourly version check (`curl`).
28. docs/FEATURES_40.md corrected where it described syntax that does not exist
    (`Point{10, 20}`, `{1,2,3}` lists, `(x, y) = Point{...}`).

## Known limits that remain (by design or out of scope)
- Closures capture by value (not shared); a lambda cannot refer to itself by a variable defined after it.
- Generators are eager (no lazy infinite generators); `for x in gen()` stops after 1,000,000 values.
- Integers are 32-bit (overflow is an error, there is no 64-bit type).
- `arrays.push` still returns a copy (use `arrays.append` to build big arrays).
- Assigning to a name that is also a global updates the global (no local shadowing).
