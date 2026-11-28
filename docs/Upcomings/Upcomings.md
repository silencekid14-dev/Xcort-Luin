
 **Written by Xcort Team by Ars Platforms, Inc**

### The ***Upcoming*** Features for Luin_v2.6.1

> **Status of this document**
> - **Section 2 - the `then` function** doesnt work in the current build (`src/Parser.cpp` of this package). Every example there was run, and the output shown is real.
> - **Section 1 - Rules method code** is still *upcoming* (the `rules` word is not implemented yet).
> - **Section 3 - 50 features** is the plan for rewriting the Luin C++ code in Luin: **20 for the GUI** and **30 for the system**. They are *proposals*: the syntax shown is what we want to build, not what runs today.

## 1. Rules method code
- This Feature is called **Rule Method** which means writing a rule code function and defining rules in  it that must be followed by whatever block of code calling it.
- This rules code function can be re-used like functions `fn` in Luin.
- A rule code must contain 3 things ;
    * Rules name
       - Its an assinged name in a specific rules block of code, just like functions `fn`.
       - The rule name can be anything you want, make sure it's meaningfull and good for you and other people to understand, not optional but!.
       - The rule name has `()` that are when inputting when calling and re-using, dont put anything like `(a,b)` when defining them  , it's different from functions. 
       - Only add arguments like `(a,b)` when calling.
       - Example ;
           ``` sx
             rules rule_name_here() {   # The rules name is written infront after defining the `rules` block
                       # This is where the rules are written.
             }
            ```
        - You can write `rule` or `rules` like `fn` for functions.

    * Rules Assignment
        - Its the second part where the rules are assigned, using numbers like `1. ...`.
        - The numbers and dot `1.` represent each one rule, and can many rules can be written aslong they have number `x` and dot, meaning `x.` even if its rule number `100. ...` .
        - The rules are written in arthimetic way , if-statements way, and many moreways but aslong the rules are Luin correct syntax and make sense.
        - Example ;
             * Let's write a rules for small binary addition that if its `1 + 1` then output `10` and other possibilities too, and will use Arthimetic way (Straight Forward Math) like a formular to follow.
             ``` sx
              rules rule_name_here() {
                1. 1 + 1 = 10
                2. 1 + 0 = 1
                3. 0 + 1 = 1
                4. 0 + 0 = 0
              }
              ```

              NOTE: 'In the rules we defined `0 + 1` and `1 + 0` rules, they might be the same but there not, simply you need to define every possibility of your rules, because if maybe we wrote only `1 + 0` rule, and you inputted `0` first, then `1` making `0 + 1` Luin will print exactly `I dont know what to do, no rule defined to evaluate f{'0 + 1'} in the rules block code.`. Why? : Because it doesn't know what to do when dealing with `0` being the first in addition, there is simply no specific rule that says what to do with that input. The `f{...}` is used to display the evaluation in the error printed , in this case its `0 + 1`. '

             * If-Statements way - In future version 2.6.1, if-statements will have `then` function in rules block code, it's like 'if something is true `then` do this ', and `then` can be written outside of rules block code in other if-statements also, and when using `then` function instead of symbols like `==, =!, etc` dont add `:` like `if 6 < 10: then show("its less!")` , just write like this `if 6 < 10 then show("its less!")`, also dont add curl brackets `{...}` if you use `then`, dont write `if 2 > 1 then { show("its greater!") }` just write `if 2 > 1 then show("its greater!")` so dont add those two if you're working (using) `then` but if not working (using) `then` you can write that old-style of if-statements.
              - Example ;
               ``` sx
                rules rule_name_here() {
                 1. if 1 + 1 then 10 # first if-way rule corresponds to `1 + 1 = 10`
                 2. if 1 + 0 then 1  # second if-way rule corresponds to `1 + 0 = 1`
                 3. if 0 + 1 then 1  # third if-way rule corresponds to `0 + 1 = 1`
                 4. if 0 + 0 then 0  # fourth if-way rule corresponds to `0 + 0 = 0`
                }
               ```

              NOTE: 'In version 2.6 the closet way to write something like `if 1 + 1 then 10` and runs and works well, is this way below.
              - Example ;
               ``` sx
                instruction = ""
                ask("Enter instruction: ">>instruction)
                if "1 + 1" {
                    show(10)
                }
               ```
                   or use `if instruction == "1 + 1" {...}` and  output and input in terminal is like this down below.
              - Example ;
               ``` ps1
                 PS C:\Users\PC\Desktop\teach> .\Luin_v2.6.exe your_file.sx
                 Enter instruction: 1+1
                 10
                 PS C:\Users\PC\Desktop\teach> 
               ```
                  do not leave space like `1 + 1` , it will print in terminal error `Runtime error: ask: expected 1 inputs, got 3` , it's not a bug or failure, its how Luin `ask` statement for multi-inputs so input `1+1`.

     * Instruction-Follow up 
         - This is the part that you give instructions to what happens when following those rules written, because our rules are for small binary addition we will write instruction for let's say track of data, because ones, tens etc for decimal is different from binary.
         - We are going to write instruction for carrying, because without instruction something like binary `11 + 1` when following the rules, it will output `110` instead of carrying the `1` into `1` then outputing `10` making `100` which is a `4`.
         - Here you can write using If-statements or switch statements in proper-clever way inorder to work, so let's write instruction that what happen when `11 + 1` addition, we will write instruction that if its `1 + 1` check if in next part is `1` in `11`, if yes then `1 + 1` write `0` then the `1` carry to the `1` in left of `11` and add normally to get a `10` then we get `100`.
         - Example ;
          ``` sx
           rules rule_name_here() { # the rule_name stays here
              # the rules 
            1. if 1 + 1 then 10 # first if-way rule corresponds to `1 + 1 = 10`
            2. if 1 + 0 then 1  # second if-way rule corresponds to `1 + 0 = 1`
            3. if 0 + 1 then 1  # third if-way rule corresponds to `0 + 1 = 1`
            4. if 0 + 0 then 0  # fourth if-way rule corresponds to `0 + 0 = 0`

              # our instructions here
                # here you write the instruction in you're way very correctly
                # if 1 + 1 {.....} or
                # if 1 + 1 then .... or
                # switch ... 
           }

- After writing the rules block of code, you call it just like a function `fn`.
- Down below is a illustration of a *Rules method code* that has simple rule and instruction.
- Example ;
  ``` sx
   rules add() { # the rules name is `add`
    1. 1 + 1 = 0 # one rule that 1 plus 1 is and must be 0

    if 1 + 0 or 0 + 1 then 1  # instruction that if its `1 + 0` or `0 + 1` then it must be 1
    if 0 + 0 then 1 + 1 = 1  # instruction that `1 + 1 = 1` only if `0 + 0`, like re-writting rule 1.

    # The other way to write `if 0 + 0 then 1 + 1 = 1` is like `if 0 + 0 then add[1.(1)]`
    # This `add[1.(1)]` means this , the `add` is the rules name , the `[1.(1)]` means first rule `1.`  # change its output from ` = 0` to ` = 1` only when `0 + 0` happen, if `0 + 0` happen change it to  # ` = 1` then after execution back again to ` = 0` change it back to ` = 1` only if `0 + 0` happens # again. 

    # To understand well, assume the rules name is changed from `add` to `combine` and rule `1 + 1 = 0` # is rule number 3, being like `3. 1 + 1 = 0` t, and with same 2 instructions of before,   now       #  to write instruction `if 0 + 0 then 1 + 1 = 1 ` in the other way we write we look at rules name, # rule number, so other way is `if 0 + 0 then combine[3.(1)]` with the same meaning and work has  #   before and if you write that other way to be `combine[3.(1 + 1 = 1)]` or previous one which was
    # `add[1.(1 + 1 = 1)]` means instead of changing only ` = 0` to ` = 1` it changes the whole rule
    # from `1 + 1 = 0` to `1 + 1 = 1`, and will change back to `1 + 1 = 0` after execution of `0 + 0` is 
    # over, if you dont want to change back add a `$` to be `add[1.($1)]` , `add[1.($1 + 1 = 1)]` ,
    # `combine[3.($1)]`, `combine[3.($1 + 1 = 1)] meaning rewriting rulw forever.
   }
   ```
      * To call that rules block of code to addition of numbers to follow that rule, you write has shown.
          - Example ;
            ``` sx
             rules add() { 
             1. 1 + 1 = 0 

             if 1 + 0 or 0 + 1 then 1 
             if 0 + 0 then 1 + 1 = 1
             }

             # you call that add rule code 
             num1 = 1
             num2 = 1
             total = add(num1 + num2)
             show(total)
             ```
          - Output ;
            ``` ps1
              PS C:\Users\PC\Desktop\teach> .\Luin_v2.6.1.exe your_file.sx
              0
              PS C:\Users\PC\Desktop\teach> 
             ```
          - If both num1 and num2 are `0` then output is `0` because in execution ` 0 + 0` from `num1 = 0, num2 = 0` are recognized making `1 + 1 = 1` , then looks at `0 + 0` with no rule, so in math `0 + 0 is 0`. If you want `0 + 0` to be `1` , we have two ways ;

              * First Way - Add rule 2 `2.` that is `2. 0 + 0 = 1` so after `1 + 1 = 1` is triggered from ` if 0 + 0 then 1 + 1 = 1` it notice that there is a rule that ` 0 + 0 = 1` and does it.
                 - Example ;
                  ``` sx
                   rules add() {
                    1. 1 + 1 = 0
                    2. 0 + 0 = 1

                    if 1 + 0 or 0 + 1 then 1 
                    if 0 + 0 then 1 + 1 = 1
                   }
                   ```

              * Second way - Add `and` in  if-statement `if 0 + 0 then 1 + 1 = 1` to be `if 0 + 0 then 1 + 1 = 1 and 0 + 0 = 1` , which means after `0 + 0` trigger, it must also write a new rule that `0 + 0 = 1` then ` 0 + 0` from `num1 & num2` becomes and outputs `1` then when execution is over the new rule 2 `0 + 0 = 1` is removed or deleted , not physical deletation in code `if 0 + 0 then 1 + 1 = 1 and 0 + 0 = 1` but in background, only loaded when program runs, if you want `0 + 0 = 1` to not delete you add `$` it be's `if 0 + 0 then 1 + 1 = 1 and $0 + 0 = 1` being rule 2 `2. 0 + 0 = 1` but physically written in code, but in background when loaded.

---

## 2. The `then` function

`then` lets you write a whole `if` on **one line**:

``` sx
if CONDITION then STATEMENT
```

The team calls it the *then function*. Technically it is a clause of the `if` / `elf` statement, so you never call it with `()` - nothing like `then(...)` exists.

**In one sentence:** *if the condition is true, run the ONE statement written after `then`; if it is false, skip it.*

### 2.1 The shape

``` sx
if 6 < 10 then show("its less!")
if 2 > 1 then show("its greater!")
if 5 < 1 then show("this is never printed")
```

Output:
``` ps1
its less!
its greater!
```

Read it like English: *if 6 is less than 10, then show "its less!"*. The third line has a false condition, so its `show` is skipped.

### 2.2 IMPORTANT - `then "ok"` does **not** print `ok`

This is the most common surprise, so read it twice.


``` sx
if "anna" then "ok"
show("---- nothing was printed above this line ----")
if "anna" then show("ok")
```

Output:
``` ps1
---- nothing was printed above this line ----
ok
```

Why:

1. `"anna"` is the **condition**. A non-empty string counts as *true* (see the table in 2.5), so the part after `then` runs.
2. The part after `then` is just the value `"ok"`. Luin *evaluates* it - and then throws it away. **Luin never prints a value by itself.**
3. The only things that print are `show(...)` (and output functions such as the `app` module ones). So you must write the printing yourself:

   - `if "anna" then "ok"`  ->  **prints nothing**
   - `if "anna" then show("ok")`  ->  **prints `ok`**

The same is true for numbers and calculations: `if 1 + 1 then 10` computes `10` and does not show it; `if 1 + 1 then show(10)` prints `10`. In the upcoming `rules` blocks (section 1) a line such as `if 1 + 1 then 10` means "the *result* of this rule is 10" - the rule hands the value back to your program, and it is shown only when your program does `show(total)`.

### 2.3 What can come after `then`

Any **one** statement: showing, assigning, calling a function, returning from a function, asking input...


``` sx
x = 1
if x == 1 then x = 99            # assignment
show(x)

fn check(n) {
  if n < 0 then rtn "negative"   # return from the function
  rtn "not negative"
}
show(check(-5))
show(check(5))
```

Output:
``` ps1
99
negative
not negative
```

Asking for input works too (you type `Sam` and press Enter):

``` sx
x = 99
name = ""
if x > 50 then ask("Your name: " >> name)   # input (waits for you to type)
show("Hello " + name)
show(f"Hello {name}")
```

What you see in the terminal:
``` ps1
Your name: Sam
Hello Sam
```

### 2.4 `elf` and `els` with `then`

`elf` (else-if) takes its own `then`. `els` (else) takes the next single statement - with or without braces:


``` sx
fn grade(n) {
  if n >= 90 then show("A")
  elf n >= 80 then show("B")
  elf n >= 70 then show("C")
  els show("F")
}
grade(95)
grade(85)
grade(72)
grade(10)

# you can mix styles
if 1 == 2 then show("no")
els { show("classic block after a then-style if") }
```

Output:
``` ps1
A
B
C
F
classic block after a then-style if
```

### 2.5 Conditions: `and`, `or`, and what counts as true

The condition is any expression, so `and` / `or` / `==` / `<` work as always:


``` sx
a = 1
b = 0
if a == 1 and b == 0 then show("and works")
if a == 5 or b == 0 then show("or works")
```

Output:
``` ps1
and works
or works
```

What counts as true or false (this table was produced by running each value):

| Value | In an `if` |
|---|---|
| `""` | **false** |
| `"anna"` | **true** |
| `0` | **false** |
| `7` | **true** |
| `null (or none)` | **false** |
| `[] (empty list)` | **false** |
| `[0] (list with an item)` | **true** |
| `true` | **true** |
| `false` | **false** |

So `if "anna" then ...` runs the `then` part, and `if "" then ...` does not.

### 2.6 `then` runs exactly ONE statement

``` sx
if 1 > 2 then show("A") show("B (this one always runs)")
```

Output:
``` ps1
B (this one always runs)
```

Only the first statement (`show("A")`) belongs to `then`. The second `show` is a separate line of the program, so it always runs. **If you need several statements, use the classic block style and do not use `then`:**

``` sx
if 1 > 2 {
  show("A")
  show("B")
}
```

### 2.7 The two "don't" rules

When you use `then`, **do not** add `:` before it and **do not** add `{ }` after it. Luin refuses both, and tells you what to write:

``` sx
if 2 > 1 then { show("its greater!") }      # wrong: braces after then
```
``` ps1
[line 1] Error at '{': 'then' takes ONE statement without { } or ':' -- write:  if cond then show("x")   (for several statements use the { } style without 'then')
Parsing failed for 'your_file.sx'.
```
``` sx
if 2 > 1: then show("its greater!")          # wrong: colon before then
```
``` ps1
[line 1] Error at ':': Do not put ':' before 'then' -- write:  if cond then statement
Parsing failed for 'your_file.sx'.
```

Correct: `if 2 > 1 then show("its greater!")`.

### 2.8 The old styles still work, and `then` is still a normal name elsewhere

``` sx
if 1 == 1 { show("old style with braces") }
if 1 == 1: show("old style with a colon")
then = 7                       # `then` is only special right after an if / elf condition
show(then + 1)
```

Output:
``` ps1
old style with braces
old style with a colon
8
```

### 2.9 Summary

| You write | What happens |
|---|---|
| `if cond then show("x")` | prints `x` when `cond` is true |
| `if cond then "x"` | evaluates `"x"` and **prints nothing** |
| `if cond then a = 5` | assigns when true |
| `if cond then rtn v` | returns from the function when true |
| `if cond then show("a") show("b")` | only `show("a")` is conditional |
| `if cond: then ...` / `if cond then { ... }` | **error** (use one or the other style) |
| `elf cond then ...` / `els ...` | works as in the classic style |

---

## 3. Fifty features to rewrite the Luin C++ code in Luin

**Goal:** the Luin interpreter is about **7,800 lines of C++** (lexer, parser, evaluator, `.sxc` writer, modules, GUI). To rewrite it in Luin itself, Luin must be able to do everything that C++ code does. These 50 features are what is missing: **20 for the GUI** and **30 for the system**.

How to read each entry: *What it adds*, a *proposed syntax example* (planned - it does not run today), and *Needed to rewrite* - the C++ code that the feature replaces.

**How the two groups fit together.** The 30 system features give Luin the tools a compiler needs. Feature **S26** (calling C libraries) is the bridge for the GUI: once Luin can call raylib directly, `gui.cpp` shrinks to nothing and the **20 GUI features become a normal Luin library** (`gui.sx`) built on raylib - written in Luin instead of C++.

**What already exists (so it is not on the list):** `string.ord / chr / to_number`; `arrays.append / keys / values / has_key / remove_key`; `for` over strings and dicts; `try / catch`; closures (by value); static members; `os.exists / cwd / listdir / mkdir / isFile / isFolder`; `pkg.read_file / write_file`; `.sxc` with token names; `then`. The `gui` module has these 40 functions today: `init close is_open begin end clear fps delta time width height set_title rect rect_lines circle circle_lines line pixel text text_width key_down key_pressed key_released mouse_x mouse_y mouse_down mouse_pressed mouse_wheel triangle ellipse load_texture draw_texture unload_texture load_sound play_sound set_camera camera_off set_cursor screenshot random_color` and 11 key constants (`KEY_SPACE`, `KEY_ENTER`, `KEY_ESC`, arrows, `A W S D`).

### The 50 at a glance

| # | GUI features (20) | # | System features (30) |
|---|---|---|---|
| G1 | One-value colours and named colours | S1 | 64-bit and fixed-width integers |
| G2 | Window control | S2 | `bytes` type |
| G3 | Complete keyboard and typed text | S3 | UTF-8 aware strings and character tests |
| G4 | More mouse control | S4 | String builder and formatting |
| G5 | Gamepad and touch input | S5 | Method syntax, mutable lists, flexible dictionaries |
| G6 | More shapes | S6 | Set, stack and queue types |
| G7 | Fonts and text layout | S7 | Tuples, multiple returns, destructuring in `for` |
| G8 | Images in memory | S8 | Complete file I/O (text and binary) |
| G9 | Textures and sprite sheets | S9 | Path module and folder tools |
| G10 | Off-screen canvases | S10 | Standard input, output and error streams |
| G11 | Transform stack | S11 | Command line, exit code, platform, environment |
| G12 | Full 2D camera | S12 | Run other programs |
| G13 | 3D basics | S13 | Web requests |
| G14 | Audio: music, volume, pitch, pan | S14 | JSON module |
| G15 | Basic widgets (immediate mode) | S15 | Regular expressions |
| G16 | Layout and containers | S16 | Hashing and checksums |
| G17 | Menus, lists, dropdowns, tooltips, themes | S17 | System integration: clipboard, file dialogs, notifications |
| G18 | Events, callbacks and a main-loop helper | S18 | Exceptions: `throw`, typed `catch`, `finally`, stack trace |
| G19 | Animation and tweens | S19 | `type()`, conversions and the `is` test |
| G20 | Collision and geometry helpers | S20 | Pattern matching on classes and structs |
|  |  | S21 | Real scoping: `local`, `global`, block scope |
|  |  | S22 | Shared closures and named lambdas |
|  |  | S23 | Variadic and named arguments |
|  |  | S24 | Classes: interfaces, `__str__`, `__iter__`, typed fields |
|  |  | S25 | Module system: `export`, `import ... as` |
|  |  | S26 | Foreign functions: call C / C++ libraries |
|  |  | S27 | Faster variable access (resolved slots) |
|  |  | S28 | Real bytecode for `.sxc` and tail calls |
|  |  | S29 | Safety limits and memory information |
|  |  | S30 | Testing and debugging: `assert`, `test` blocks, `trace` |

---

### Part A - 20 GUI features (to rewrite `gui.cpp` in Luin)

#### G1. One-value colours and named colours

**What it adds:** Today every drawing call takes colour as separate numbers (`gui.rect(x, y, w, h, r, g, b, a)`). A colour becomes a single value you can store, pass around and reuse, with named colours and hex strings.

``` sx
RED = gui.color(255, 0, 0)
ORANGE = gui.hex("#FF8000")
gui.rect(10, 10, 100, 50, ORANGE)
gui.rect(10, 70, 100, 50, gui.fade(gui.BLUE, 0.5))   # 50% see-through
```

**Needed to rewrite:** `gui.cpp` colour conversion (`rgba(...)`) and every shape wrapper that unpacks 3-4 numbers.

#### G2. Window control

**What it adds:** Change the window after it is open: size, position, fullscreen, minimum size, icon, frame-rate cap, vsync, resizable flag. Today you can only `init`, `set_title` and read `width` / `height`.

``` sx
gui.init(800, 600, "My app")
gui.set_icon("icon.png")
gui.set_fps(60)
gui.set_min_size(400, 300)
if gui.key_pressed(gui.KEY_F11) then gui.fullscreen(true)
```

**Needed to rewrite:** `gui.cpp` window setup (`InitWindow`, `SetTargetFPS`, window flags).

#### G3. Complete keyboard and typed text

**What it adds:** All keys as constants (`KEY_F1` ... `KEY_Z`, digits, punctuation, modifiers) and `gui.typed_text()` that returns the characters typed this frame. Today there are only 11 key constants, and no way to read text a user types.

``` sx
name = ""
while gui.is_open() {
  name = name + gui.typed_text()
  if gui.key_pressed(gui.KEY_BACKSPACE) then name = name[0:len(name) - 1]
}
```

**Needed to rewrite:** `gui.cpp` key table and `GetCharPressed`; required by the text box widget (G15).

#### G4. More mouse control

**What it adds:** Mouse position as one value, movement since last frame, left / middle / right buttons by name, hide or lock the cursor. Today: `mouse_x`, `mouse_y`, `mouse_down`, `mouse_pressed`, `mouse_wheel`, `set_cursor`.

``` sx
pos = gui.mouse_pos()                     # [x, y]
move = gui.mouse_delta()                  # [dx, dy]
if gui.mouse_pressed("right") then show("right click")
gui.lock_mouse(true)                      # for camera look
```

**Needed to rewrite:** `gui.cpp` mouse wrappers (`GetMousePosition`, `GetMouseDelta`, `DisableCursor`).

#### G5. Gamepad and touch input

**What it adds:** Read game controllers (buttons, sticks, triggers) and touch points, so apps work on pads and tablets.

``` sx
if gui.pad_pressed(0, "a") then jump()
x = gui.pad_axis(0, "left_x")             # -1.0 ... 1.0
if gui.touch_count() > 0 then show(gui.touch_x(0))
```

**Needed to rewrite:** `gui.cpp` input section (gamepad / touch wrappers).

#### G6. More shapes

**What it adds:** Rounded rectangles, polygons from a list of points, arcs, rings, gradient rectangles, thick lines and curves. Today: rect, rect_lines, circle, circle_lines, line, pixel, triangle, ellipse.

``` sx
gui.round_rect(20, 20, 200, 80, 12, gui.WHITE)          # corner radius 12
gui.polygon([[100,100], [160,120], [140,180]], gui.GREEN)
gui.gradient_rect(0, 0, 300, 200, gui.BLUE, gui.BLACK)
gui.curve([[0,0], [50,100], [100,0]], 3, gui.RED)
```

**Needed to rewrite:** `gui.cpp` shape section (`DrawRectangleRounded`, `DrawPoly`, `DrawSplineBezier...`).

#### G7. Fonts and text layout

**What it adds:** Load fonts, draw text with a font and size, measure it, wrap it inside a width, and use Unicode text. Today there is one built-in font (`gui.text`, `gui.text_width`).

``` sx
font = gui.load_font("fonts/ui.ttf", 32)
gui.text(font, "Hello éè", 20, 20, gui.WHITE)
w = gui.measure(font, "Hello")
gui.text_wrap(font, long_text, 20, 60, 300, gui.GRAY)
```

**Needed to rewrite:** `gui.cpp` text drawing; needed by every widget (G15-G17).

#### G8. Images in memory

**What it adds:** Load an image, read and change pixels, resize, crop, flip, create a blank image, save it, and turn it into a texture. Useful for tools, sprites and screenshots.

``` sx
img = gui.load_image("photo.png")
img = gui.image_resize(img, 128, 128)
c = gui.image_get(img, 10, 10)             # colour of one pixel
gui.save_image(img, "small.png")
tex = gui.to_texture(img)
```

**Needed to rewrite:** `gui.cpp` texture loading (`LoadImage`, `LoadTextureFromImage`).

#### G9. Textures and sprite sheets

**What it adds:** Draw part of a texture, with rotation, scale and tint; cut sprite sheets into frames; nine-patch stretching. Today `gui.draw_texture` draws the whole texture only.

``` sx
sheet = gui.load_texture("hero.png")
frame = gui.sprite(sheet, 2, 0, 32, 32)    # column 2, row 0, 32x32 cells
gui.draw_sprite(frame, 100, 100, {"scale": 2, "rotation": 15, "tint": gui.WHITE})
```

**Needed to rewrite:** `gui.cpp` texture drawing (`DrawTexturePro`).

#### G10. Off-screen canvases

**What it adds:** Draw into an invisible texture first, then draw that texture on screen. Needed for minimaps, effects, caching a complex drawing.

``` sx
canvas = gui.canvas(256, 256)
gui.begin_canvas(canvas)
  gui.clear(gui.BLACK)
  gui.circle(128, 128, 50, gui.RED)
gui.end_canvas()
gui.draw_canvas(canvas, 10, 10)
```

**Needed to rewrite:** `gui.cpp` (`LoadRenderTexture`, `BeginTextureMode`).

#### G11. Transform stack

**What it adds:** Move, rotate and scale everything drawn between `push` and `pop`, so you draw an object around (0, 0) and place it anywhere.

``` sx
gui.push()
gui.translate(400, 300)
gui.rotate(angle)
gui.rect(-50, -50, 100, 100, gui.GREEN)   # spins around its centre
gui.pop()
```

**Needed to rewrite:** `gui.cpp` camera / matrix helpers (`rlPushMatrix`, `rlRotatef`).

#### G12. Full 2D camera

**What it adds:** A camera value with target, offset, rotation and zoom, plus conversion between screen and world positions. Today there is `set_camera` / `camera_off` only.

``` sx
cam = gui.camera2d(player_x, player_y)
cam.zoom = 2.0
gui.begin_camera(cam)
  draw_world()
gui.end_camera()
world = gui.screen_to_world(cam, gui.mouse_x(), gui.mouse_y())
```

**Needed to rewrite:** `gui.cpp` camera section (`Camera2D`, `GetScreenToWorld2D`).

#### G13. 3D basics

**What it adds:** A 3D camera, cubes, spheres, planes, loading a model file, and simple lighting.

``` sx
cam = gui.camera3d([4, 4, 4], [0, 0, 0])
gui.begin3d(cam)
  gui.cube(0, 0, 0, 2, 2, 2, gui.RED)
  gui.sphere(3, 1, 0, 1, gui.BLUE)
gui.end3d()
```

**Needed to rewrite:** `gui.cpp` 3D drawing (`BeginMode3D`, `DrawCube`, `LoadModel`).

#### G14. Audio: music, volume, pitch, pan

**What it adds:** Stream music, stop / pause sounds, set volume, pitch and pan, master volume. Today: `load_sound`, `play_sound`.

``` sx
music = gui.load_music("theme.ogg")
gui.play_music(music)
gui.set_volume(music, 0.5)
click = gui.load_sound("click.wav")
gui.set_pitch(click, 1.2)
gui.play_sound(click)
```

**Needed to rewrite:** `gui.cpp` audio section (`InitAudioDevice`, `LoadMusicStream`).

#### G15. Basic widgets (immediate mode)

**What it adds:** Ready-made buttons, labels, check boxes, radio buttons, sliders, progress bars and text boxes. A widget is a function that draws itself and returns what the user did - which fits `then` perfectly.

``` sx
if gui.button("Play", 20, 20, 120, 40) then start_game()
music_on = gui.checkbox("Music", 20, 80, music_on)
volume = gui.slider(20, 120, 200, volume, 0, 100)
name = gui.textbox(20, 160, 200, name)
```

**Needed to rewrite:** Replaces the hand-drawn UI code in `gui.cpp` and the `app_module.cpp` console menus' visual twin.

#### G16. Layout and containers

**What it adds:** Panels, windows, rows, columns, grids, scroll areas and tabs, with anchors such as `center` / `right`, so you stop calculating x and y by hand.

``` sx
gui.panel("Settings", 100, 100, 300, 200)
  gui.row()
    gui.label("Volume")
    volume = gui.slider(0, 0, 120, volume, 0, 100)
  gui.end_row()
gui.end_panel()
```

**Needed to rewrite:** New Luin-side library; needs G7 (fonts) and G15 (widgets).

#### G17. Menus, lists, dropdowns, tooltips, themes

**What it adds:** Drop-down boxes, scrolling lists, menu bars, tooltips, colour pickers and one-line themes (`dark`, `light`) that restyle every widget.

``` sx
gui.theme("dark")
choice = gui.dropdown(20, 20, 160, ["Easy", "Normal", "Hard"], choice)
gui.menu_bar(["File", "Edit", "Help"])
gui.tooltip("Saves the file")
```

**Needed to rewrite:** New Luin-side library; builds on G15 and G16.

#### G18. Events, callbacks and a main-loop helper

**What it adds:** Instead of writing the `while gui.is_open()` loop yourself, hand Luin an update function and a draw function; register callbacks for keys and clicks; run something after or every N milliseconds.

``` sx
gui.on("key_down", fn(key) { show(key) })
gui.after(2000, fn() { show("2 seconds later") })
gui.run(
  fn(dt) { update(dt) },
  fn() { draw() }
)
```

**Needed to rewrite:** `gui.cpp` frame loop (`begin` / `end` / `is_open` handling) and `app_module.cpp` screens.

#### G19. Animation and tweens

**What it adds:** Smoothly change a number over time with easing curves, and play frame animations from sprite sheets.

``` sx
t = gui.tween(0, 300, 1.5, "ease_out")      # from 0 to 300 in 1.5 seconds
x = t.value()
walk = gui.animation(frames, 8)             # 8 frames per second
gui.draw_animation(walk, 100, 100)
```

**Needed to rewrite:** New Luin-side library; uses time from `gui.delta()`.

#### G20. Collision and geometry helpers

**What it adds:** Tests for overlapping rectangles and circles, point inside a shape, line crossings, distance - the maths every game and UI needs.

``` sx
if gui.rect_hit([px, py, 32, 32], [ex, ey, 32, 32]) then game_over()
if gui.point_in_rect(gui.mouse_x(), gui.mouse_y(), [0, 0, 100, 40]) then show("hover")
d = gui.distance(x1, y1, x2, y2)
```

**Needed to rewrite:** Raylib collision functions (`CheckCollisionRecs`, `CheckCollisionCircleRec`) used by `gui.cpp` callers.

---

### Part B - 30 system features (to rewrite everything else)

#### S1. 64-bit and fixed-width integers

**What it adds:** Luin integers are 32-bit today (overflow is an error). Add 64-bit integers and fixed-width unsigned types (`u8`, `u16`, `u32`) that wrap around like C++. Hashes, checksums, file formats and a fast lexer need them.

``` sx
big = 5_000_000_000i64
h = 2166136261u32
h = (h ^ 97u32) * 16777619u32      # wraps at 32 bits, like C++
show(h)
```

**Needed to rewrite:** `sxc.cpp` (`uint16_t` / `uint32_t` reads and writes), `Lexer.cpp` number parsing, hashing.

#### S2. `bytes` type

**What it adds:** A list of bytes (0-255) with indexing, slicing, conversion to and from strings, and reading / writing numbers in binary. It is how Luin will read and write `.sxc` files without strings corrupting binary data.

``` sx
b = bytes(4)                     # 4 zero bytes
b[0] = 255
b = bytes_from("Luin")           # [76, 117, 105, 110]
text = bytes_to_string(b)
n = bytes_u32(b, 0)              # read a 32-bit number at offset 0
```

**Needed to rewrite:** `sxc.cpp` (the whole read / write code), `version.cpp` state file.

#### S3. UTF-8 aware strings and character tests

**What it adds:** `len` and indexing by characters (not bytes), `is_digit`, `is_alpha`, `is_space`, `is_upper`, upper / lower for non-English letters. Today `ord` / `chr` exist, but classifying characters needs string comparisons.

``` sx
import string
for ch in "a1 b" {
  if string.is_digit(ch) then show("digit " + ch)
  elf string.is_alpha(ch) then show("letter " + ch)
}
```

**Needed to rewrite:** `Lexer.cpp` (`std::isdigit`, `std::isalpha`, `std::isspace` on every character).

#### S4. String builder and formatting

**What it adds:** Adding to a string with `+` copies it every time. A string builder appends in constant time, and `string.fmt` formats numbers with width, padding and decimals.

``` sx
sb = string.builder()
sb.add("line 1")
sb.add("line 2")
show(sb.text())
show(string.fmt("{:08.3f}", 3.14159))      # 0003.142
```

**Needed to rewrite:** `Lexer.cpp` / `Interpreter.cpp` string building, `valueToString`, error messages.

#### S5. Method syntax, mutable lists, flexible dictionaries

**What it adds:** Call functions on values: `list.push(x)`, `list.pop()`, `list.sort(fn)`, `text.upper()`, `dict.get(key, default)`, `dict.keys()`. Dict keys can be numbers, booleans or arrays too, and `in` tells whether a key or item exists.

``` sx
tokens = []
tokens.push("let")
tokens.push("x")
if "let" in tokens then show("found")
counts = {}
counts[42] = "forty-two"                 # number key
show(counts.get(7, "none"))
```

**Needed to rewrite:** `Parser.cpp` and `Interpreter.cpp` use `std::vector` / `std::unordered_map` everywhere.

#### S6. Set, stack and queue types

**What it adds:** A `set` (unique items, union / intersection), a stack and a double-ended queue. Compilers use them for keyword tables, visited lists and work queues.

``` sx
keywords = set(["if", "while", "fn"])
if "fn" in keywords then show("keyword")
q = deque()
q.push_back(1)
q.push_front(0)
show(q.pop_front())
```

**Needed to rewrite:** `Lexer.cpp` keyword table (`std::unordered_map`), `Interpreter.cpp` cascade and environment stacks.

#### S7. Tuples, multiple returns, destructuring in `for`

**What it adds:** Return two or more values from a function and loop over pairs without indexes.

``` sx
fn min_max(list) { rtn min(list), max(list) }
(lo, hi) = min_max([4, 9, 2])
for (key, value) in {"a": 1, "b": 2} { show(key + "=" + str(value)) }
```

**Needed to rewrite:** `Parser.cpp` returns token + position pairs everywhere; dictionary iteration.

#### S8. Complete file I/O (text and binary)

**What it adds:** Read, write, append, rename, copy, delete files; read a whole file as text, as lines or as bytes; get size and modification time. Today only `pkg.read_file` / `pkg.write_file` exist (for package data) and `os` can check existence and list folders.

``` sx
text = os.read_file("a.sx")
lines = os.read_lines("a.sx")
os.write_file("out.txt", "hello")
os.append_file("log.txt", "line\n")
data = os.read_bytes("a.sxc")
os.write_bytes("b.sxc", data)
```

**Needed to rewrite:** `main.cpp` (reads the .sx file), `sxc.cpp`, `version.cpp` (state file), `pkg_module.cpp`.

#### S9. Path module and folder tools

**What it adds:** Join and split paths, find the extension, make a path absolute, home / temp folders; walk folders recursively and remove them.

``` sx
import path
p = path.join("src", "Parser.cpp")
show(path.ext(p))              # .cpp
show(path.basename(p))
for f in os.walk("src") { show(f) }
```

**Needed to rewrite:** `main.cpp` output names (`file.sx` -> `file.sxc`), `version.cpp` (`~/.luin`), `pkg_module.cpp` (folders).

#### S10. Standard input, output and error streams

**What it adds:** Write to stdout or stderr without newline rules, read one line or all of stdin, flush. Today `show` prints with a newline and `ask` reads into variables.

``` sx
stdout.write("no newline")
stderr.write("warning: something\n")
line = stdin.read_line()
all = stdin.read_all()
```

**Needed to rewrite:** `main.cpp` and `Interpreter.cpp` (`std::cout`, `std::cerr`, `std::getline`).

#### S11. Command line, exit code, platform, environment

**What it adds:** `sys.args` (the program arguments), `sys.exit(code)`, `sys.platform` ("windows" / "linux"), and `sys.env("HOME")`.

``` sx
import sys
if len(sys.args) < 2 then sys.exit(1)
file = sys.args[1]
show(sys.platform)
show(sys.env("LUIN_NO_UPDATE_CHECK"))
```

**Needed to rewrite:** `main.cpp` (`argc` / `argv`, flags like `-b`, `--no-update-check`, return codes), `version.cpp` (`getenv`).

#### S12. Run other programs

**What it adds:** Start a command and get its output and exit code back, without a shell string you must escape by hand.

``` sx
result = sys.run(["curl", "-s", "https://xluin.netlify.app/version.txt"])
if result.code == 0 then show(result.output)
```

**Needed to rewrite:** `version.cpp` (`popen` + `curl`), `pkg_module.cpp` installers.

#### S13. Web requests

**What it adds:** `net.get(url)` and `net.post(url, body)` with timeout, so Luin checks versions and downloads packages itself instead of starting `curl`.

``` sx
import net
reply = net.get("https://xluin.netlify.app/version.txt", 3000)
if reply.ok then show(reply.body)
```

**Needed to rewrite:** `version.cpp` (the update check), future package downloads.

#### S14. JSON module

**What it adds:** Turn a dict / list into JSON text and back. Config, package metadata and tools all use JSON.

``` sx
import json
text = json.write({"name": "demo", "deps": ["math"]})
data = json.read(text)
show(data["deps"][0])
```

**Needed to rewrite:** `pkg_module.cpp` (`write_meta`, `read_meta`, `export_json` are hand-written JSON code), `version.cpp` state file.

#### S15. Regular expressions

**What it adds:** Match, search and replace with patterns - for tools, tests and quick text processing.

``` sx
import regex
if regex.match("[0-9]+", "123") then show("number")
show(regex.replace("a1b22", "[0-9]+", "#"))   # a#b#
```

**Needed to rewrite:** Not needed by the core interpreter, but by the compiler tools, test runner and package scanner you will write in Luin.

#### S16. Hashing and checksums

**What it adds:** `hash.crc32`, `hash.fnv1a`, `hash.sha256` for files and text: detect a changed `.sx`, verify a download, cache compiled files.

``` sx
import hash
show(hash.crc32("Luin"))
show(hash.sha256(os.read_bytes("a.sxc")))
```

**Needed to rewrite:** `sxc.cpp` (add a checksum to .sxc), `pkg_module.cpp` (`compare_version`, integrity).

#### S17. System integration: clipboard, file dialogs, notifications

**What it adds:** Read / write the clipboard, show the system Open / Save dialog, send a desktop notification, open a URL or folder in the default program.

``` sx
text = sys.clipboard()
sys.set_clipboard("copied")
path = sys.open_dialog("Open a file", ["*.sx"])
sys.open_url("https://example.com")
```

**Needed to rewrite:** `gui.cpp` / `app_module.cpp` helpers; the future editor.

#### S18. Exceptions: `throw`, typed `catch`, `finally`, stack trace

**What it adds:** Today any error is just a message. Add `throw` with a kind, `catch` that selects by kind, `finally`, and the line number and call chain in the error. The C++ interpreter throws and catches many different errors.

``` sx
fn open_file(name) {
  if not os.exists(name) then throw FileError("missing: " + name)
  rtn os.read_file(name)
}
try { open_file("x.sx") }
catch FileError e { show(e.message) }
finally { show("done") }
```

**Needed to rewrite:** `Interpreter.cpp` (`std::runtime_error`, `ReturnException`, `SloopException`), `Parser.cpp` (parse errors).

#### S19. `type()`, conversions and the `is` test

**What it adds:** `type(x)` returns "int", "float", "string", "list", ...; `int(x)`, `float(x)`, `str(x)`, `bool(x)` convert; `x is Point` tests the class of an object.

``` sx
show(type(3.5))                  # float
n = int("42") + 1
if node is BinaryExpr then show("binary")
text = str(n) + "!"
```

**Needed to rewrite:** `Interpreter.cpp` (`std::holds_alternative`, `dynamic_cast` checks on every value / AST node).

#### S20. Pattern matching on classes and structs

**What it adds:** `match` can take an object apart by its class and fields. This replaces the long `dynamic_cast` chains in the C++ evaluator.

``` sx
match node {
  case Number(v): rtn v
  case Binary(l, op, r): rtn apply(op, eval(l), eval(r))
  case Variable(name): rtn lookup(name)
}
```

**Needed to rewrite:** `Interpreter.cpp` `evaluate()` / `execute()` (about 40 node kinds), `Parser.cpp` AST building.

#### S21. Real scoping: `local`, `global`, block scope

**What it adds:** Assigning a name that already exists as a global changes the global (even from inside a function). Add `local x = 1` and block scope, so large programs cannot overwrite each other's variables by accident.

``` sx
counter = 0
fn f() {
  local counter = 5        # new variable, global untouched
  rtn counter
}
show(f())
show(counter)            # still 0
```

**Needed to rewrite:** Everything: a rewritten interpreter has hundreds of functions with the same local names (`i`, `result`, `tok`).

#### S22. Shared closures and named lambdas

**What it adds:** Lambdas capture variables by value today, so a counter inside a lambda cannot change the outer one. Make captured variables shared, and let a lambda call itself by name.

``` sx
fn make_counter() {
  n = 0
  rtn fn() { n += 1
             rtn n }       # changes the SAME n every call
}
c = make_counter()
c()
show(c())                  # 2
```

**Needed to rewrite:** Visitor-style code in `Parser.cpp` / `Interpreter.cpp`; callbacks (G18).

#### S23. Variadic and named arguments

**What it adds:** `fn f(*args)` receives any number of arguments, `f(x = 1, y = 2)` names them, `f(*list)` spreads a list.

``` sx
fn sum_all(*nums) { rtn fold(nums, 0, fn(a, b) { rtn a + b }) }
show(sum_all(1, 2, 3, 4))
fn point(x = 0, y = 0) { rtn [x, y] }
show(point(y = 5))
```

**Needed to rewrite:** `Interpreter.cpp` native calls (`std::vector<Value>& args`) and AST node constructors.

#### S24. Classes: interfaces, `__str__`, `__iter__`, typed fields

**What it adds:** `trait` (an interface that classes promise to implement), `__str__` used by `show`, `__iter__` so objects work in `for`, and field types with defaults.

``` sx
trait Expr { fn eval() }
cls Number : Expr {
  value: int = 0
  fn eval() { rtn self.value }
  fn __str__() { rtn str(self.value) }
}
show(Number(5))          # prints 5
```

**Needed to rewrite:** `AST.h` (534 lines: one C++ class per node), `Interpreter.h` value types.

#### S25. Module system: `export`, `import ... as`

**What it adds:** Only export what you want, import with a name, load each file once, detect circular imports, and search `libs/` folders. Today `import "file.sx"` runs the whole file in place.

``` sx
# lexer.sx
export fn tokenize(src) { ... }

# main.sx
import "lexer.sx" as lexer
tokens = lexer.tokenize(text)
```

**Needed to rewrite:** Splitting the 7,789 lines of C++ into `lexer.sx`, `parser.sx`, `interp.sx`, ... one file per `.cpp`.

#### S26. Foreign functions: call C / C++ libraries

**What it adds:** `extern fn` loads a function from a shared library (`.dll` / `.so`) and calls it with the C calling convention. This is the bridge: raylib, the operating system and any C library can be used from Luin without a C++ wrapper.

``` sx
lib = sys.load_lib("raylib.dll")
extern fn InitWindow(w: int, h: int, title: string) from lib
extern fn WindowShouldClose() -> bool from lib
InitWindow(800, 450, "from Luin")
```

**Needed to rewrite:** `gui.cpp` (all 472 lines become a thin Luin file), `os_module.cpp`, `time.cpp`, `math.cpp`.

#### S27. Faster variable access (resolved slots)

**What it adds:** Variables are looked up by name in hash tables on every use. A pass before running turns each name into a slot number, so reads and writes are array accesses. Large speed-up for loops and calls.

``` sx
# no new syntax: the same programs just run 3-10x faster
i = 0
while i < 10000000 { i++ }
```

**Needed to rewrite:** `Interpreter.cpp` environment code; a Luin-written compiler must not be 100x slower than the C++ one.

#### S28. Real bytecode for `.sxc` and tail calls

**What it adds:** `.sxc` today stores the token list and is parsed again at start. Store compiled bytecode instead, run it on a small VM, and turn `rtn f(...)` at the end of a function into a jump so deep recursion needs no stack.

``` sx
luin -b program.sx            # writes program.sxc with bytecode
luin program.sxc              # starts instantly, no parsing
fn loop(n) { if n == 0 then rtn 0
             rtn loop(n - 1) }      # tail call: runs with any n
```

**Needed to rewrite:** `sxc.cpp`, `Interpreter.cpp`, `Parser.cpp`: the compiler written in Luin emits this bytecode.

#### S29. Safety limits and memory information

**What it adds:** A recursion-depth limit with a clear error instead of crashing, `sys.stack_depth()`, `sys.memory()`, `sys.gc()`, and limits that can be raised for compilers.

``` sx
sys.set_max_depth(5000)
fn deep(n) { rtn deep(n + 1) }
try { deep(0) } catch e { show("stopped: " + e.message) }
show(sys.memory())
```

**Needed to rewrite:** `Interpreter.cpp` (stack use), long-running tools.

#### S30. Testing and debugging: `assert`, `test` blocks, `trace`

**What it adds:** `assert cond, "message"`, `test "name" { ... }` blocks run by `luin --test`, and `trace` to print every call. Rewriting 7,789 lines of C++ needs a safety net.

``` sx
test "lexer finds numbers" {
  tokens = tokenize("12 + 3")
  assert tokens[0].type == "NUMBER", "first token"
  assert len(tokens) == 4
}
# luin --test lexer_test.sx
```

**Needed to rewrite:** Every rewritten file; the `tests/` folder of this package is the seed.

---

### Which C++ file needs which features

| C++ file | Lines | What it does | Features needed |
|---|---:|---|---|
| `main.cpp` | 177 | command line, reads the file, compiles / runs | S8 S9 S10 S11 S18 |
| `Lexer.cpp + Token.cpp` | 501 | characters -> tokens | S1 S3 S4 S6 S8 |
| `Parser.cpp` | 1056 | tokens -> AST, precedence, error messages | S5 S7 S18 S19 S20 S22 |
| `AST.h` | 534 | one class per node kind | S19 S20 S24 S25 |
| `Interpreter.cpp + .h` | 2408 | evaluates the AST, scopes, cascades, calls | S5 S6 S18 S19 S20 S21 S22 S23 S27 S28 S29 |
| `sxc.cpp` | 164 | writes / reads compiled `.sxc` | S1 S2 S8 S16 S28 |
| `version.cpp` | 389 | update check, `~/.luin` state | S2 S8 S9 S11 S12 S13 S14 |
| `math.cpp, random_module.cpp` | 364 | math and random functions | S1 S26 (or plain Luin once S1 exists) |
| `time.cpp` | 281 | dates, clocks, timers | S4 S26 (or `sys.clock`) |
| `string_module.cpp, arrays_module.cpp` | 493 | string and list helpers | S3 S4 S5 S23 (most become plain Luin) |
| `os_module.cpp, pkg_module.cpp` | 448 | folders, files, packages | S8 S9 S12 S14 S16 |
| `app_module.cpp` | 483 | console menus, boxes, tables | S4 S10 S17 |
| `gui.cpp (+ gui_stub.cpp)` | 491 | raylib window, drawing, input, sound | S26 + G1-G20 |

### Suggested order (the bootstrap path)

1. **Bytes and files** - S1, S2, S8, S10, S11: enough to read a `.sx` and write a `.sxc` from Luin.
2. **Data tools** - S3, S4, S5, S6, S7: strings, lists, dicts, sets, tuples. A **lexer written in Luin** becomes possible here.
3. **Language strength** - S18, S19, S21, S22, S23: exceptions, types, safe scope, shared closures, argument forms. A **parser written in Luin** becomes possible.
4. **Structure** - S20, S24, S25: pattern matching, interfaces, modules. The **evaluator written in Luin** becomes possible, one file per C++ file.
5. **Speed and safety** - S27, S28, S29, S30: faster variables, bytecode, limits, tests. Now the Luin-written Luin is fast enough and safe to trust.
6. **Foreign calls, then the GUI** - S26, then G1-G20: the GUI library in Luin on top of raylib; remaining modules (`math`, `time`, `os`) follow the same way.

Keep the C++ version as the *stage-0* compiler: it compiles the Luin-written Luin, which can then compile itself.
