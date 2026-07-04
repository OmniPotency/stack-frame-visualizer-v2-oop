# Stack Frame Visualizer (OOP Edition) — Build & Run Manual

**Author:** Haider Jalil Malik

This manual covers everything needed to actually compile, run, and
troubleshoot `sfvisual_oop.cpp` — the practical details the research
paper doesn't go into, since the paper focuses on design, not setup.

---

## 1. Requirements

- **Operating system:** Linux (native or WSL on Windows). This program
  depends on x86-64 stack layout and GCC-specific behavior — it will
  not behave correctly on macOS (different ABI/frame behavior) or on
  Windows without WSL.
- **Compiler:** GCC or Clang with C++11 support or later (`g++` is
  assumed throughout this manual).
- **Architecture:** x86-64 only. The pointer arithmetic and frame
  layout assumptions do not hold on ARM or 32-bit systems.
- No special libraries are required — only the C++ standard library.

Check your compiler is available:
```bash
g++ --version
```

---

## 2. Build Commands

Three separate builds are useful, matching the three purposes
described in the paper's Section 13:

### Demo build (the one that actually corrupts memory)
```bash
g++ -O0 -fno-stack-protector -g -Wall sfvisual_oop.cpp -o sfvisual_oop
```

### Safe build (for comparison — detects the invalid write instead)
```bash
g++ -O0 -fsanitize=address -g -Wall sfvisual_oop.cpp -o sfvisual_safe
```

### Reference/release build (normal optimized build, will NOT crash predictably)
```bash
g++ -O2 sfvisual_oop.cpp -o sfvisual_release
```

**Flag meanings:**
| Flag | Why it's needed |
|---|---|
| `-O0` | Stops the compiler from reordering, inlining, or removing the local variables the demo depends on. Without it, the stack layout becomes unpredictable and the demo may not work at all. |
| `-fno-stack-protector` | Disables the stack canary. Without this, GCC inserts a canary check that detects the overflow and aborts the program *before* the corrupted return address is ever used — the whole demonstration disappears. |
| `-g` | Adds debug symbols, useful if you want to inspect the crash in GDB. |
| `-Wall` | Shows compiler warnings, including the expected `-Wframe-address` warning (see Section 5). |
| `-fsanitize=address` | AddressSanitizer — turns the same overflow into an immediate, clearly-reported error instead of a silent corruption. Good for showing what "safe" tooling looks like. |

You will see one warning during the demo build:
```
warning: calling 'void* __builtin_frame_address(unsigned int)' with a nonzero argument is unsafe [-Wframe-address]
```
This is **expected and intentional** — the whole point of the program
is to walk up the stack frame chain, which is exactly what this
warning is cautioning about. Ignore it for the demo build.

---

## 3. Running the Program

```bash
./sfvisual_oop
```

No arguments, no input, no special permissions (do **not** run with
`sudo` — it isn't needed and doesn't change the behavior).

### What a successful run looks like
1. **Phase 1** prints a table of every stack slot from the vulnerable
   buffer up to the return address, including the two fake secrets.
2. **Phase 2** calculates the "jump distance" and overwrites the
   return address with `0x0FADEDFADEDFADED`.
3. **Phase 3** confirms the corruption by re-reading the return
   address and printing `(: Return Address Manipulated :)`.
4. The program then **crashes with a segmentation fault** when the
   corrupted return address is actually used — this is the intended
   outcome, not a bug.

Check the exit code to confirm the crash happened as expected:
```bash
./sfvisual_oop; echo "Exit code: $?"
```
An exit code of **139** (128 + SIGSEGV's signal number 11) confirms
the demonstration worked correctly. If you instead see a clean exit
code of **0**, see the Troubleshooting section below — something
prevented the corruption from taking effect.

---

## 4. Why the Crash Might *Not* Happen (Read This Before Reporting a "Bug")

This program relies on assumptions about how your specific compiler
and OS lay out the stack. It is normal — and expected per the paper's
own honesty about disabled protections (Section 10) — for it to
behave differently across environments. Common causes:

- **Position Independent Executables (PIE).** Modern Linux distributions
  compile with PIE by default, which can change how frame pointers
  chain together. If the crash doesn't happen, try adding `-no-pie`:
  ```bash
  g++ -O0 -fno-stack-protector -no-pie -g -Wall sfvisual_oop.cpp -o sfvisual_oop
  ```
- **ASLR (Address Space Layout Randomization).** This does not stop
  the *corruption* (a fixed nonsense value is written either way), but
  it can occasionally affect how the stack is laid out at a low level.
  You can check whether it's enabled with:
  ```bash
  cat /proc/sys/kernel/randomize_va_space
  ```
  (0 = off, 1 or 2 = on). You do not need to disable it for this
  demo, but it's useful to know it's there — see Section 10.3 of the
  paper.
- **Compiler version differences.** Newer GCC versions occasionally
  change default hardening flags. If in doubt, check what flags your
  compiler applies by default:
  ```bash
  g++ -Q --help=common | grep -E "stack-protector|pie"
  ```
- **Running the release build (`-O2`) and expecting a crash.** Don't —
  that build exists only to show what "normal" compilation looks
  like; optimization removes the predictable layout the demo needs.

---

## 5. Reading the Output

- **`Array[0]` / `Array[1]`** — the two slots of the vulnerable buffer.
- **`Secret: Password` / `Secret: Bank Pin`** — the fake sensitive data,
  shown here specifically to prove they sit in memory right next to
  the buffer that gets overflowed.
- **`Stack Padding`** — any slot not otherwise identified (compiler
  bookkeeping, saved registers, alignment, etc.).
- **`Base Pointer`** — the saved frame pointer (RBP) of the function
  that owns the buffer.
- **`Return Address`** — the address execution will jump to once that
  function returns. This is the value the demo overwrites.

---

## 6. Debugging With GDB (Optional)

If you built with `-g`, you can step through the crash directly:
```bash
gdb ./sfvisual_oop
(gdb) run
(gdb) bt        # backtrace — shows the corrupted return address
```

---

## 7. Quick Reference

```bash
# Build
g++ -O0 -fno-stack-protector -g -Wall sfvisual_oop.cpp -o sfvisual_oop

# Run
./sfvisual_oop

# Confirm the crash
echo $?          # should print 139

# If it doesn't crash, retry with:
g++ -O0 -fno-stack-protector -no-pie -g -Wall sfvisual_oop.cpp -o sfvisual_oop
```
