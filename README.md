**Luin (Silex) Programming Language**

**Version:** 2.6
**Date:** 17th Nov 2026.  
**Author:** Xcort Team by Ars Platforms Inc. 

**New Update Feature On v2.6:** v2.6 brings temporal cascades (`cascade` / `retro` / `commit`) and a large set of C++-inspired language features with a short Luin syntax: `switch`/`match`, `enum`, `struct`, lambdas, default arguments, inheritance, operator overloading, `with`/`defer`, optionals, generators, even Raylib support for functions and more. 

**NOTE**: We has Ars Platforms, Inc know that we said on our youtube channel (http://youtube.com/@Ars-Platforms-Inc) about Luin IDE, it's still under building,
It's taking longer than has expected, we are trully, sorry for people using Luin.🙏
And, use our own Luin highlighting at https://github.com/silencekid14-dev/Luin-Syntax-Highlighting

Luin (also known as Silex) is a modern, simple, and powerful programming language designed for both beginners and experienced developers. It combines clean syntax with powerful features, making it suitable for real-world software development.

**Community & Contributing**

Luin is licensed under GNU AGPLv3, and contributions, bug reports, and feature ideas are always welcome.
 > Join the Ars Platforms, Inc Discord: https://discord.gg/9W97Zrnshk (ask questions, report bugs, or chat with us)
 > Contribute on GitHub: Fork the repo, test your changes against tests/run_tests.sh, and open a Pull Request!


## Goals & Vision

Luin aims to be a **versatile general-purpose language** capable of powering:
- **Frontend** development
- **Backend** systems
- **High-performance Math computation**
- **PCB hardware design & embedded systems**
- **Operating System architecture** and low-level programming

Our mission is to create one language that can be used across the entire technology stack — from user interfaces to hardware and operating systems.

## Key Features

### 1. Clean & Expressive Syntax
Luin has a simple, readable syntax that reduces boilerplate while maintaining power.

**Example:**
```sx
name = "Lyan"
age = 15
ready = true

show(f"Hello, my name is {name} and I am {age} years old.")

if age >= 18:
    show("Adult")
elf age >= 13:
    show("Teenager")
els:
    show("Child")
```

### 2. Built-in Interactive Input (`ask`)
Easy user input without complex code.

```sx
ask("Enter your name and age: " >> name, age)
show(f"Welcome {name}, you are {age} years old.")
```

### 3. Object-Oriented Programming with Classes
Support for classes, methods, and `self` for real-world modeling.

```sx
cls Player {
    fn init(playerName, hp) {
        self.playerName = playerName
        self.hp = hp
    }

    fn takeDamage(amount) {
        self.hp = self.hp - amount
        show(f"{self.playerName} took {amount} damage. HP now: {self.hp}")
    }
}

p = Player("Hero", 100)
p.takeDamage(30)
```


### 4. Try Feature & get( )
Support for error handling and making files
```sx
# ---------- get(value, "filename") : write a variable to a file ----------
name = "anna"
get(name, "file_name.txt")
show("wrote name to file_name.txt")

score = 97
get(score, "score.py")
show("wrote score to score.py")

# ---------- try { ... } + get(e) : catch errors instead of crashing ----------
try {
    x = 10 / 0
    show("this line never runs")
}
show(f"caught error: {get(e)}")
show("program kept running after the error")

# a try block with no error leaves get(e) empty
try {
    y = 5 + 5
    show(f"y = {y}")
}
show(f"error after clean try: '{get(e)}'")

# an undefined-variable error also gets caught
try {
    show(doesNotExist)
}
show(f"second error: {get(e)}")

```

### 5. Get( ) expansion & modules
Supports math module(cin,pow & upto 15 more!) 
```sx
# ============================================================
# demo_v2_features.sx — math module, get() read mode, del(), crt()
# ============================================================

# ---------- import math ----------
import math
show(math.sqrt(16))
show(math.pow(2, 10))
show(math.sin(math.pi / 2))
show(math.max(3, 9))

# ---------- crt(): create a file and a folder ----------
crt("notes.txt")
crt("data")                      # folder (no extension)
crt("nested.txt", "data/sub")    # data/sub/nested.txt, creating the path

# ---------- get() WRITE: value -> file ----------
name = "Luin"
get(name, "notes.txt")
get("hello from data/sub", "data/sub/nested.txt")

# ---------- get() READ: file -> variable ----------
get("notes.txt", loadedName)
get("data/sub/nested.txt", loadedNested)
show(f"notes.txt contains: {loadedName}")
show(f"nested file contains: {loadedNested}")

# ---------- try/get(e) protecting a bad read ----------
try {
    get("this_file_does_not_exist.txt", missing)
}
show(f"read error safely caught: {get(e)}")

# ---------- del(): clean everything up ----------
del("notes.txt")
del("data")     # removes the whole folder tree, including nested.txt
show("cleanup done, program did not crash")

```

### 6. Bug Fixes and Extended capabilities.
Now supports indexing and fixed bugs, has shown in the code below
```sx
# ============================================================
# EMPLOYEE MANAGEMENT SYSTEM - Luin v2.1.2 & 2.1 only!
# Corrected Syntax - Based on Official Examples
# Demonstrates: Classes, File I/O, Error Handling, Math, Loops
# ============================================================

import math

# ---------- Employee Class ----------
cls Employee {
    fn init(id, name, salary, department) {
        self.id = id
        self.name = name
        self.salary = salary
        self.department = department
        self.bonus = 0
    }

    fn giveBonus(percent) {
        self.bonus = self.salary * (percent / 100)
        self.salary = self.salary + self.bonus
        show(f"Bonus of {percent}% given to {self.name}")
        show(f"New salary: {self.salary} (Bonus: {self.bonus})")
    }

    fn display() {
        show(f"ID: {self.id} | Name: {self.name} | Dept: {self.department} | Salary: {self.salary}")
    }

    fn getAnnualSalary() {
        rtn self.salary * 12
    }
}

# ---------- Company Class ----------
cls Company {
    fn init(name) {
        self.name = name
        self.employees = []
        self.employeeCount = 0
    }

    fn hire(employee) {
        self.employees = self.employees + [employee]
        self.employeeCount = self.employeeCount + 1
        show(f"Hired: {employee.name}")
        try {
            get(f"Hired: {employee.name} at {self.name}", "hire_log.txt")
        }
        show(f"Log written to hire_log.txt")
    }

    fn fire(employeeId) {
        try {
            newList = []
            i = 0
            while i < len(self.employees) {
                emp = self.employees[i]
                if emp.id != employeeId: newList = newList + [emp]
                els: show(f"Fired: {emp.name}")
                i = i + 1
            }
            self.employees = newList
            self.employeeCount = self.employeeCount - 1
        }
        show(f"Fire operation completed. Error: {get(e)}")
    }

    fn listAll() {
        show(f"=== {self.name} - Employee List ({self.employeeCount} employees) ===")
        i = 0
        while i < len(self.employees) {
            self.employees[i].display()
            i = i + 1
        }
    }

    fn getTotalPayroll() {
        total = 0
        i = 0
        while i < len(self.employees) {
            total = total + self.employees[i].getAnnualSalary()
            i = i + 1
        }
        rtn total
    }

    fn getAverageSalary() {
        if self.employeeCount > 0: rtn self.getTotalPayroll() / self.employeeCount
        rtn 0
    }

    fn saveToFile(filename) {
        try {
            data = f"Company: {self.name}\n"
            data = data + f"Employees: {self.employeeCount}\n"
            data = data + "---\n"
            i = 0
            while i < len(self.employees) {
                emp = self.employees[i]
                data = data + f"{emp.id},{emp.name},{emp.salary},{emp.department}\n"
                i = i + 1
            }
            get(data, filename)
            show(f"Saved company data to {filename}")
        }
        show(f"Save error: {get(e)}")
    }

    fn loadFromFile(filename) {
        try {
            get(filename, fileData)
            show(f"Loaded data from {filename}")
            show(f"File contents: {fileData}")
        }
        show(f"Load error: {get(e)}")
    }

    fn findHighestPaid() {
        if self.employeeCount == 0: {
            show("No employees")
            rtn
        }
        highest = self.employees[0]
        i = 1
        while i < len(self.employees) {
            if self.employees[i].salary > highest.salary: highest = self.employees[i]
            i = i + 1
        }
        show(f"Highest paid employee:")
        highest.display()
        rtn highest
    }

    fn findDepartmentStats() {
        # Simple department counter (limited to 3 depts for demo)
        dept1 = ""
        dept2 = ""
        dept3 = ""
        count1 = 0
        count2 = 0
        count3 = 0

        i = 0
        while i < len(self.employees) {
            dept = self.employees[i].department
            if dept1 == "": {
                dept1 = dept
                count1 = 1
            } elf dept == dept1: {
                count1 = count1 + 1
            } elf dept2 == "": {
                dept2 = dept
                count2 = 1
            } elf dept == dept2: {
                count2 = count2 + 1
            } elf dept3 == "": {
                dept3 = dept
                count3 = 1
            } elf dept == dept3: {
                count3 = count3 + 1
            }
            i = i + 1
        }

        show("=== Department Statistics ===")
        if count1 > 0: show(f"{dept1}: {count1} employees")
        if count2 > 0: show(f"{dept2}: {count2} employees")
        if count3 > 0: show(f"{dept3}: {count3} employees")
    }
}

# ---------- Helper Functions ----------
fn createEmployee(id, name, salary, department) {
    try {
        if salary <= 0: {
            show("Error: Salary must be positive!")
            rtn
        }
        emp = Employee(id, name, salary, department)
        show(f"Created employee: {name}")
        rtn emp
    }
    show(f"Error creating employee: {get(e)}")
    rtn
}

fn calculateStats(numbers) {
    show("=== Math Stats ===")
    sum = 0
    i = 0
    while i < len(numbers) {
        sum = sum + numbers[i]
        i = i + 1
    }
    avg = sum / len(numbers)
    show(f"Sum: {sum}")
    show(f"Average: {avg}")
    show(f"Max: {math.max(numbers)}")
    show(f"Square root of sum: {math.sqrt(sum)}")
}

# ============================================================
# MAIN PROGRAM
# ============================================================

show("========================================")
show("   EMPLOYEE MANAGEMENT SYSTEM v2.1")
show("   Built with Luin (SILEX)")
show("========================================")

# ---------- Create Company ----------
company = Company("Xcort Industries")
show(f"Welcome to {company.name}!")

# ---------- Hire Employees ----------
show("\n--- Hiring Employees ---")
emp1 = createEmployee(101, "Alice Johnson", 75000, "Engineering")
if emp1: company.hire(emp1)

emp2 = createEmployee(102, "Bob Smith", 68000, "Marketing")
if emp2: company.hire(emp2)

emp3 = createEmployee(103, "Carol White", 92000, "Engineering")
if emp3: company.hire(emp3)

emp4 = createEmployee(104, "David Brown", 54000, "Sales")
if emp4: company.hire(emp4)

emp5 = createEmployee(105, "Eva Green", 81000, "Engineering")
if emp5: company.hire(emp5)

# ---------- List All Employees ----------
show("\n--- Employee Directory ---")
company.listAll()

# ---------- Give Bonus to Engineering Team ----------
show("\n--- Giving Bonuses ---")
i = 0
while i < len(company.employees) {
    emp = company.employees[i]
    if emp.department == "Engineering": emp.giveBonus(10)  # 10% bonus
    i = i + 1
}

# ---------- Company Statistics ----------
show("\n--- Company Statistics ---")
show(f"Total Annual Payroll: ${company.getTotalPayroll()}")
show(f"Average Annual Salary: ${company.getAverageSalary()}")

# ---------- Find Highest Paid ----------
show("\n--- Top Employee ---")
company.findHighestPaid()

# ---------- Department Stats ----------
company.findDepartmentStats()

# ---------- Save to File ----------
show("\n--- Saving Data ---")
company.saveToFile("company_data.txt")

# ---------- Load from File (with error handling) ----------
show("\n--- Loading Data ---")
company.loadFromFile("company_data.txt")

# ---------- Try loading a non-existent file (error handling demo) ----------
show("\n--- Error Handling Demo ---")
try {
    get("non_existent_file.txt", missingData)
    show("This line won't run")
}
show(f"Error caught: {get(e)}")

# ---------- Math Module Demo ----------
show("\n--- Math Module Demo ---")
numbers = [10, 25, 30, 45, 50]
calculateStats(numbers)

# ---------- File Creation Demo ----------
show("\n--- File Creation Demo ---")
crt("reports")
crt("summary.txt", "reports")
show("Created reports folder and summary.txt inside it")

# ---------- Cleanup ----------
show("\n--- Cleanup ---")
del("company_data.txt")
del("hire_log.txt")
del("reports")
show("Cleanup complete!")

# ---------- Program End ----------
show("\n========================================")
show("   Program completed successfully!")
show("   Thank you for using Luin v2.1")
show("========================================")
```

### 7. Old code supported with and without Len( )
Supports Len( ), also added ***else*** has an alias of **els** , and supporting if statements with {...} and with ":" etc.
```sx
# ============================================================
# EMPLOYEE MANAGEMENT SYSTEM - Luin v2.1.2 Compatible and 2.1 only!
# No len(), no null, no indexing, no array concat.
# ============================================================

import math

# ---------- Employee Class ----------
cls Employee {
    fn init(id, name, salary, department) {
        self.id = id
        self.name = name
        self.salary = salary
        self.department = department
        self.bonus = 0
    }

    fn giveBonus(percent) {
        self.bonus = self.salary * (percent / 100)
        self.salary = self.salary + self.bonus
        show(f"Bonus of {percent}% given to {self.name}")
        show(f"New salary: {self.salary} (Bonus: {self.bonus})")
    }

    fn display() {
        show(f"ID: {self.id} | Name: {self.name} | Dept: {self.department} | Salary: {self.salary}")
    }

    fn getAnnualSalary() {
        rtn self.salary * 12
    }
}

# ---------- Company Class ----------
cls Company {
    fn init(name, employees) {
        self.name = name
        self.employees = employees
        # Count employees manually (no len)
        self.employeeCount = 0
        for emp employees {
            self.employeeCount = self.employeeCount + 1
        }
    }

    fn listAll() {
        show(f"=== {self.name} - Employee List ({self.employeeCount} employees) ===")
        for emp self.employees {
            emp.display()
        }
    }

    fn getTotalPayroll() {
        total = 0
        for emp self.employees {
            total = total + emp.getAnnualSalary()
        }
        rtn total
    }

    fn getAverageSalary() {
        if self.employeeCount > 0 :  rtn self.getTotalPayroll() / self.employeeCount
        rtn 0
    }

    fn findHighestPaid() {
        if self.employeeCount == 0 {
            show("No employees")
            rtn
        }
        # Use indexing (now supported) to grab the first employee, then
        # compare the rest against it.
        highest = self.employees[0]
        i = 1
        while i < len(self.employees) {
            if self.employees[i].salary > highest.salary {
                highest = self.employees[i]
            }
            i = i + 1
        }
        show("Highest paid employee:")
        highest.display()
        rtn highest
    }

    # Department stats using only for loops
    fn findDepartmentStats() {
        dept1 = ""
        dept2 = ""
        dept3 = ""
        count1 = 0
        count2 = 0
        count3 = 0

        for emp in self.employees {
            dept = emp.department
            if dept1 == "" {
                dept1 = dept
                count1 = 1
            } elf dept == dept1 {
                count1 = count1 + 1
            } elf dept2 == "" {
                dept2 = dept
                count2 = 1
            } elf dept == dept2 {
                count2 = count2 + 1
            } elf dept3 == "" {
                dept3 = dept
                count3 = 1
            } elf dept == dept3 {
                count3 = count3 + 1
            }
        }

        show("=== Department Statistics ===")
        if count1 > 0 { show(f"{dept1}: {count1} employees") }
        if count2 > 0 { show(f"{dept2}: {count2} employees") }
        if count3 > 0 { show(f"{dept3}: {count3} employees") }
    }

    fn saveToFile(filename) {
        try {
            data = f"Company: {self.name}\n"
            data = data + f"Employees: {self.employeeCount}\n"
            data = data + "---\n"
            for emp in self.employees {
                data = data + f"{emp.id},{emp.name},{emp.salary},{emp.department}\n"
            }
            get(data, filename)
            show(f"Saved company data to {filename}")
        }
        show(f"Save error: {get(e)}")
    }

    fn loadFromFile(filename) {
        try {
            get(filename, fileData)
            show(f"Loaded data from {filename}")
            show(f"File contents: {fileData}")
        }
        show(f"Load error: {get(e)}")
    }
}

# ---------- Helper Functions ----------
fn createEmployee(id, name, salary, department) {
    try {
        if salary <= 0 {
            show("Error: Salary must be positive!")
            rtn
        }
        emp = Employee(id, name, salary, department)
        show(f"Created employee: {name}")
        rtn emp
    }
    show(f"Error creating employee: {get(e)}")
    rtn
}

# Compute stats without len and without math.max(array)
fn calculateStats(numbers) {
    show("=== Math Stats ===")
    sum = 0
    count = 0
    maxVal = -999999999   # a very small number (or use a flag)
    minVal = 999999999
    first = true
    for n in numbers {
        sum = sum + n
        count = count + 1
        if first {
            maxVal = n
            minVal = n
            first = false
        } else {
            if n > maxVal { maxVal = n }
            if n < minVal { minVal = n }
        }
    }
    avg = sum / count
    show(f"Sum: {sum}")
    show(f"Average: {avg}")
    show(f"Max: {maxVal}")
    show(f"Min: {minVal}")
    show(f"Square root of sum: {math.sqrt(sum)}")
}

# ============================================================
# MAIN PROGRAM
# ============================================================

show("========================================")
show("   EMPLOYEE MANAGEMENT SYSTEM v2.1")
show("   Built with Luin (SILEX)")
show("========================================")

# ---------- Create Employees ----------
emp1 = createEmployee(101, "Alice Johnson", 75000, "Engineering")
emp2 = createEmployee(102, "Bob Smith", 68000, "Marketing")
emp3 = createEmployee(103, "Carol White", 92000, "Engineering")
emp4 = createEmployee(104, "David Brown", 54000, "Sales")
emp5 = createEmployee(105, "Eva Green", 81000, "Engineering")

# Put them in an array literal (no dynamic addition)
employees = [emp1, emp2, emp3, emp4, emp5]

# ---------- Create Company ----------
company = Company("Xcort Industries", employees)
show(f"Welcome to {company.name}!")

# ---------- List All Employees ----------
show("\n--- Employee Directory ---")
company.listAll()

# ---------- Give Bonus to Engineering Team ----------
show("\n--- Giving Bonuses ---")
for emp in company.employees {
    if emp.department == "Engineering" {
        emp.giveBonus(10)   # 10% bonus
    }
}

# ---------- Company Statistics ----------
show("\n--- Company Statistics ---")
show(f"Total Annual Payroll: ${company.getTotalPayroll()}")
show(f"Average Annual Salary: ${company.getAverageSalary()}")

# ---------- Find Highest Paid ----------
show("\n--- Top Employee ---")
company.findHighestPaid()

# ---------- Department Stats ----------
company.findDepartmentStats()

# ---------- Save to File ----------
show("\n--- Saving Data ---")
company.saveToFile("company_data.txt")

# ---------- Load from File (with error handling) ----------
show("\n--- Loading Data ---")
company.loadFromFile("company_data.txt")

# ---------- Try loading a non-existent file (error handling demo) ----------
show("\n--- Error Handling Demo ---")
try {
    get("non_existent_file.txt", missingData)
    show("This line won't run")
}
show(f"Error caught: {get(e)}")

# ---------- Math Module Demo ----------
show("\n--- Math Module Demo ---")
numbers = [10, 25, 30, 45, 50]
calculateStats(numbers)

# ---------- File Creation Demo ----------
show("\n--- File Creation Demo ---")
crt("reports")
crt("summary.txt", "reports")
show("Created reports folder and summary.txt inside it")

# ---------- Cleanup ----------
show("\n--- Cleanup ---")
del("company_data.txt")
del("reports")
show("Cleanup complete!")

# ---------- Program End ----------
show("\n========================================")
show("   Program completed successfully!")
show("   Thank you for using Luin v2.1")
show("========================================")
```

### 8. THE CHANGES OF V2.3
# Luin v2.2 → v2.3

## Major additions

### 1. Compiled form (.sxc)
- `Luin_v2.3 program.sx -b`   produces `program.sxc`
- `Luin_v2.3 program.sxc -r`  (or just `Luin_v2.3 program.sxc`) runs it
- Format: binary token stream only. Original source text is never stored.
  Magic "LUINSXC1", version, count, then (type, line, lexeme) records.
- This is the "instructions that Luin understands" requested by the user.

### 2. Native `app` module (`import app`)
UI primitives that make interactive console programs short and readable:
- app.banner(text)
- app.menu(title, options_array) → chosen index or -1
- app.table(headers, rows)
- app.confirm(prompt) → bool
- app.clear()
- app.pause([msg])
- app.create / add_screen / set_start / title (foundation for richer apps)

The control-flow loop stays in pure Luin so behaviour is transparent.

### 3. Package foundation
- Import of `.sx` files already existed; search paths and `.sxp` archives
  are the next incremental step (see roadmap).

### 4. Roadmap of the remaining ~45 features
See the detailed list in the original analysis. Priorities after this release:
- Dictionary type
- map / filter / reduce
- Default & rest parameters
- Package directory search + install
- JSON module
- Stronger error objects

## Files added
- sxc.h / sxc.cpp
- app_module.h / app_module.cpp
- app_demo.sx

## Compatibility
Existing v2.2 scripts continue to run unchanged.


### 9. CHANGES FROM V2.3 -> V2.4
# Version checking enhancement!.
Now Luin, also known has **Silex** checks for new updates for you. When you run **.\Luin_v2.4 file_name.sx**,
Luin checks for updates then runs your files.
# Luin v2.3 → v2.4

## Version checker

New files: `version.h` / `version.cpp` / `version.txt`

On every launch the interpreter calls `luin::checkForUpdates()`:

- Fetches `https://xluin.netlify.app/version.txt` **at most once per hour**.
- Compares the remote version number with the compile-time constant
  `LUIN_VERSION` (`"2.4"`).
- If the remote version is **strictly newer**, prints a short update notice
  (plus any news text that follows the version line in the remote file) to
  **stderr**.
- While this binary is still the old version the notice is repeated on later
  runs (even inside the 1-hour network cooldown), so the user keeps seeing
  the reminder until they upgrade.
- State (last check timestamp, last seen remote version, last notified
  version, platform tag, cached news) is stored in a small JSON file:
  - Linux / macOS: `~/.luin/version_state.json`
  - Windows: `%USERPROFILE%\.luin\version_state.json`
  - Fallback: `./luin_version_state.json`
- Network or parse failures are silent; the program continues normally.
- Platform tag (`windows` / `macos` / `linux`) is recorded in the state
  file so mixed installs stay distinguishable.

### Remote `version.txt` format

```
2.4
Optional multi-line news / changelog text.
Please download from https://xluin.netlify.app
```

Only the first non-empty token of the first non-empty line is treated as the
version number; everything after that becomes the news body.

### Build

`build.sh` now produces `./Luin_v2.4` and includes `version.cpp`.

## Compatibility

Existing v2.3 scripts continue to run unchanged.


### 10. CHANGES FROM V2.5 -> V2.6
# What's new in Luin v2.6

Luin v2.6 brings temporal cascades (`cascade` / `retro` / `commit`) and a large set of C++-inspired language
features with a short Luin syntax: `switch`/`match`, `enum`, `struct`, lambdas, default arguments, inheritance,
operator overloading, `with`/`defer`, optionals, generators and more.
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

This package is the v2.6 source with bug fixes. The programs below did not work (or worked wrongly) in the first v2.6 build. The complete list is in `docs/CHANGES_fixes.md`; `bash tests/run_tests.sh` checks everything.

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


## How to Compile and Run

### Requirements
- g++ (GCC C++ compiler) installed

### Compilation Steps

1. Save your code in a file with `.sx` extension (e.g. `program.sx`)

2. Compile using g++:
```bash
g++ -std=c++17 *.cpp resource.res -o Luin_version_name.exe
```

3. Run your program:
```bash
./Luin_version_name.exe program.sx
```

### Example Workflow
```bash
# Compile the compiler once
g++ -std=c++17 *.cpp resource.res -o Luin_version_name.exe

# Run your Luin program
./Luin_version_name.exe mygame.sx
```

## Current Status

Luin is under active development. Version 2.6 supports:
- Variables and basic types
- Control flow (if/elf/els, while, for, loop)
- Functions and classes
- f-strings and interactive input
- Version Checking.
- SXC binary
- Temporal cascades: cascade / retro / commit
- Control flow and declarations (switch / match with multiple values and guards)
- Functions (Default arguments, lambdas, type annotations, fold, inline, attributes, move)
-  i++ / i-- and compound assignment on fields, slots and statics
- imports and more.

More features (Advance import system,more modules, hardware support, math computation etc.) are coming soon.

---

**Made with passion All over the world**  
**Xcort Team** — Building the future, one line at a time.
              **Ars Platforms Inc**
