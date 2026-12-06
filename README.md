<div align="center">

# 细菌模拟 · Bacteria Simulation

**FDU homework of C language · 细菌模拟 · 纯控制台 · 不用图形交互界面**

FDU《C 程序设计》2026 秋季学期大作业

</div>

---

一个 `行 × 列` 的字符矩阵。每一代，每个格子只看周围 8 格里的活菌数，按固定规则决定「死 / 繁殖 / 不变」，然后整盘同步更新。全部交互在控制台完成：`scanf` 读三个整数，`printf` 打字符画，**无图形界面、无第三方库**。

## 1. 规则

邻域 8 格，方向编号 `0` 左上 → 顺时针 → `7` 左。

| `x` 周围活菌数 | `x` 的状态 |
|:---:|---|
| **0, 1** | 过于孤独而死 |
| **2, 3** | 生出 **1** 个新菌，位置为其周围随机一个空白格 |
| **4, 5, 6** | 不变 |
| **7, 8** | 过于拥挤而亡 |

另有两种死亡：**自然死亡**（活满 15 代）、**意外死亡**（每代概率 0.1）。

四个状态符号：`● ALIVE`、`□ BLANK`、`- WILLDIE`、`+ WILLBIRTH`。控制台不便显示 `●` 和 `□`，故用 `*` 代替 `●`、`.` 代替 `□`。后两个状态另有两条计数规定：

- 数邻居时 **`-` 要算**（这一代它还活着）；
- 数邻居时 **`+` 不能算**（还没出生）。

这两条等价于要求**整盘同步更新**：一代之内所有判决必须基于「这一代开始时」的盘面。这是全部设计的核心矛盾。

工程约束：启动时输入行数、列数、演变代数；初始每格有菌概率 `0.2`；**每行代码必须加注解（缺一行扣 1 分）**。

## 2. 运行

```bash
gcc -std=c99 -O2 -o bacteria.exe bacteria_simulation.c
./bacteria.exe
# Enter rows, columns and generations (separated by spaces): 10 10 5
```

源文件为 **UTF-8（无 BOM）**。`bacteria_simulation.c` 已是纯 ASCII，任何编码的控制台都能正确显示；中文输出的 `C程序设计秋季大作业.c` 建议在 UTF-8 终端运行，或在 GBK 控制台下编译时加 `-fexec-charset=GBK`。行、列必须 `≤ 100`（`#define N 100`）。

## 3. 我的方案

### 3.1 状态编码：一个 int 同时表达生死和年龄

```c
int germ[N][N] = {0};   // 0 = 空/死；1~14 = 活菌剩余年龄；15 = 本轮刚出生
```

- 一个数组同时回答「有没有菌」（`>0`）和「多老 / 是否刚生」（具体值）；
- 衰老只需自减一次：`if (germ[i][j] > 0) germ[i][j]--;`
- **自然死亡是自减的自然结果**：`15 → 14 → … → 1 → 0`，正好活 15 代，不需要任何「是否到 15 代」的分支；
- 初始种子和新生儿共用 `15`，初始化代码与繁殖代码完全一致。

### 3.2 三个数组

| 数组 | 含义 | 谁写 | 谁读 | 生命周期 |
|---|---|---|---|---|
| **`germ[N][N]`** | 每格状态 + 年龄 | 初始化、`birth_surround` | `check_surround`、`birth_surround`、`printf_germ` | **跨代持久**，唯一真状态 |
| **`num_surround[N][N]`** | 8 邻居中活菌的**个数** `0~8` | `check_surround` | `birth_surround` | 每代重算，代末清零 |
| **`location_surround[N][N][8]`** | 8 个方向**各自**有没有菌（`1`/`0`） | `check_surround` | `birth_surround` | 每代重算，代末清零 |

为什么不只留一个？`num_surround` 是**标量摘要**，够 `switch` 用；`location_surround` 是**矢量明细**，出生时得知道「具体哪 6 个方向是空的」才能随机挑一个。否则 `birth_surround` 里还得把 8 个邻居重扫一遍——**这里是空间换时间**：一次扫描同时产出数量和位置。

正因为后两个是「每代重算的缓存」，`empty()` 每代必须清零，否则 `+=` 会把上一代结果累加进来。这就是 `empty()` 存在的唯一理由。

另有一个辅助标记数组：

```c
int newborn[N][N] = {0};   // 标记本轮刚生成的 15，防止同一轮被重复处理
```

### 3.3 四个函数

| 函数 | 职责 | 读 | 写 |
|---|---|---|---|
| `check_surround` | 扫描 8 邻居，统计数量并记录方向 | `germ` | `num_surround`、`location_surround` |
| `birth_surround` | 按邻居数决定生 / 死 / 不变，再处理年龄与意外死亡 | `num_surround`、`location_surround`、`germ` | `germ`、`newborn` |
| `printf_germ` | 打印一代盘面并统计 | `germ` | 屏幕 |
| `empty` | 把两张辅助表清零 | —— | `num_surround`、`location_surround` |

`birth_surround` 内部顺序刻意写成 **繁殖 → 年龄 → 意外**：先按规则定生死，再让活着的变老，最后掷骰子。

### 3.4 函数之间怎么通信

**四条特点：**

1. **没有一条信息靠 `return` 传。** 四个函数全是 `void`，数据走**共享全局数组**：调用方把某格的**地址**传进去，被调函数直接改那块内存。
2. **参数传的是「位置」不是「数据」。** 每个函数只处理**一格**，遍历由 `main` 的两层 `for` 驱动——**循环归 `main`，函数只管一格**，所以函数里没有循环。
3. **真正的协议是「谁读谁写」这条隐式契约：**

```text
check_surround   生产者   读 germ            → 写 num_surround / location_surround
birth_surround   消费者   读 num / location  → 写 germ
printf_germ      观察者   读 germ            → 写屏幕
empty            复位     ——                 → 写 num_surround / location_surround

同一代内顺序固定：清 newborn → ① → ② → ③ → ④，不可调换
```

4. **`location_surround` 的方向编号必须与 `birth_surround` 里 `if(j==0)…if(j==7)` 的分支严格一一对应**——这是第二个隐式契约，一旦错位，出生位置就会整体偏一格。

用全局数组而非层层传参，是因为三张表一共 10 万个 `int`（约 400 KB），每层拷贝会直接爆栈；全局数组 + 指针参数既避免拷贝，又让签名保持简洁。

### 3.5 关键：两趟扫描

如果边遍历边改盘面，后面的格子看到的是被前面改过的「未来」盘面，`-`/`+` 两条约定就没法实现了——你分不清一个邻居是「这代本来就在」还是「刚生出来的」。

所以先完整扫一遍，把每格的邻居情况固化成快照，**然后**再统一改写 `germ`。

**收益：`-` 和 `+` 根本不需要单独的符号。**

- `-` 要算进邻居数？死亡发生在第二趟，第一趟看到的它还是活的，自动算进去了；
- `+` 不能算？出生也在第二趟，第一趟时它还不是细菌，自动没算。

> 题目用两个额外状态提示「小心同步更新」。我没有真的实现这两个符号，而是用**两趟扫描的结构**把坑从设计上绕开——结构对了，规则自然满足。

### 3.6 为什么需要 newborn

第二趟是逐格遍历的。若 A 格把一个空位 B 变成 `15`，而 B 排在 A 后面，B 马上会被当成本轮正常细菌再处理一次——当场衰老成 `14`，甚至当场意外死亡，「刚出生」这个状态在盘面上几乎看不到。

做法是出生时打标 `newborn[B] = 1`，`birth_surround` 一进门就判：

```c
if (newborn[row][col] == 1) return;   // 本轮刚生成，不处理
if (germ[row][col]  <= 0)   return;   // 空格不参与繁殖
```

这个 `return` 必须放在**函数内部**，而不是只在 `main` 里写 `if (!newborn[i][j]) ...`——放函数里才真正把「跳过新生菌」变成函数自身的约束。

另外，八个方向**各自独立**判断边界——角上要同时判行和列、边上只判一个，任何一句写错都会让方向重复或缺失；出生位置用 `rand() % (8 - num)` 防止对 0 取模，再「跳过有菌方向、数到第 i 个空位」落子；意外死亡用 `rand() % 10 == 0`，概率正好 0.1。

## 4. 输出样例

6 行 × 6 列、演化 1 代的真实运行结果（随机盘面，每次不同）：

```text
Enter rows, columns and generations (separated by spaces): Generation: 000000, Count: 14

Time: 2026-12-06 15:42:26

   *      .      *      .      .      *
   .      .      *      .      .      *
   .      *      .      .      .      *
   .      .      *      .      *      *
   .      .      .      .      *      *
   *      *      .      .      .      .



Generation: 000001, Count: 12

Time: 2026-12-06 15:42:26

   .      .      .      .      .      .
   .      .      *      *      *      *
   .      *      .      .      .      *
   .      *      .      *      *      .
   .      .      .      .      *      *
   .      .      .      .      .      *
```

格式：`Generation: %06d, Count: %d` + 空行 + `Time: …` + 空行 + 矩阵。**每格固定 7 字符宽**（`"   *   "` / `"   .   "`），保证整盘永远是一个对齐的方阵。

> 中文注释版 `C程序设计秋季大作业.c` 输出的是同样的结构，只是表头用 `代次：` / `计数：` / `时间：`。

## 5. 文件

| 文件 | 说明 |
|---|---|
| **`bacteria_simulation.c`** | **全英文版（240 行，纯 ASCII）**：文件名、注释、`printf` 里的提示与表头全部为英文，代码逻辑与下一份完全相同。本文描述的即此文件。 |
| `C程序设计秋季大作业.c` | **最终提交版（238 行）**，中文注释、中文输出，逻辑与上一份完全相同。 |
| `秋季大作业.png` | 运行截图。 |

## 6. 参考

- Conway's Game of Life —— 本题规则的原型
- C99 标准库：`stdio.h`、`stdlib.h`、`time.h`

---

# Bacteria Simulation

> **FDU homework of C language · Bacteria simulation · Pure console · No GUI**

A colony lives on a character matrix. Each generation every cell looks only at the 8 cells around it and decides — by a fixed rule table — whether to die, reproduce, or stay unchanged; then the whole board updates at once. Everything runs in a console: three integers in via `scanf`, a character grid out via `printf`. **No graphics, no GUI, no third-party libraries.**

## Rules

| Live neighbours of `x` | Fate of `x` |
|:---:|---|
| **0, 1** | dies of loneliness |
| **2, 3** | gives birth to **one** new bacterium at a random empty neighbour |
| **4, 5, 6** | unchanged |
| **7, 8** | dies of overcrowding |

Plus **natural death** (after 15 generations) and **accidental death** (probability 0.1 per generation).

Four state symbols: `● ALIVE`, `□ BLANK`, `- WILLDIE`, `+ WILLBIRTH` — printed on the console as `*` and `.`. These definitions imply two counting conventions: **`-` counts** as a neighbour (still alive this generation), **`+` does not count** (not born yet). Together they demand a **synchronous update**: every decision in a generation must be based on the board as it was at the start of that generation.

Startup input: rows, columns, number of generations. Initial probability `0.2`. **Every line of code must carry a comment.**

## Build and run

```bash
gcc -std=c99 -O2 -o bacteria.exe bacteria_simulation.c
./bacteria.exe
# Enter rows, columns and generations (separated by spaces): 10 10 5
```

Both sources are **UTF-8 (no BOM)**. `bacteria_simulation.c` is pure ASCII, so any console renders it correctly; for the Chinese-output `C程序设计秋季大作业.c`, use a UTF-8 terminal or build with `-fexec-charset=GBK`. Rows and columns must be `≤ 100` (`#define N 100`).

## Design

### One `int` carries both "alive or dead" and "age"

```c
int germ[N][N] = {0};   // 0 = empty/dead ; 1..14 = live, remaining age ; 15 = just born
```

One array answers two questions — `> 0` means alive, the value means age. Ageing is a single decrement, and **natural death falls out for free**: `15 → 14 → … → 1 → 0` is exactly 15 generations, with no "have we reached 15?" branch anywhere. Initial seeds and newborns share `15`, so initialization and reproduction are the same code.

### The three arrays

| Array | Meaning | Written by | Read by | Lifetime |
|---|---|---|---|---|
| **`germ[N][N]`** | state + age of every cell | init, `birth_surround` | `check_surround`, `birth_surround`, `printf_germ` | **persists** — the only real state |
| **`num_surround[N][N]`** | number of live neighbours, `0..8` | `check_surround` | `birth_surround` | recomputed each generation |
| **`location_surround[N][N][8]`** | which of the 8 directions are occupied | `check_surround` | `birth_surround` | recomputed each generation |

Why not just one? `num_surround` is a **scalar summary** — enough for the `switch`. `location_surround` is a **vector detail** — reproduction must know *which* directions are empty to pick one at random; without it, `birth_surround` would have to rescan all 8 neighbours. This is a deliberate **space-for-time** trade: one scan yields both the count and the mask.

Because those two are per-generation scratch, `empty()` must zero them — the `+=` accumulation would otherwise carry stale values forward. That is the entire reason `empty()` exists.

A fourth, auxiliary array:

```c
int newborn[N][N] = {0};   // marks the 15s created this generation
```

### The four functions

| Function | Role | Reads | Writes |
|---|---|---|---|
| `check_surround` | scan 8 neighbours, count them, record directions | `germ` | `num_surround`, `location_surround` |
| `birth_surround` | decide birth / death / unchanged, then ageing and accident | `num_surround`, `location_surround`, `germ` | `germ`, `newborn` |
| `printf_germ` | print one generation and the count | `germ` | the screen |
| `empty` | clear the two scratch tables | — | `num_surround`, `location_surround` |

### How the functions communicate

1. **Nothing is passed back through `return`.** All four are `void`; data flows through **shared global arrays**. The caller passes the *address* of one cell and the callee mutates that memory.
2. **The parameters carry a position, not data.** Each function handles exactly **one cell**; the traversal lives in `main`'s nested `for` loops. The callee never needs to know which row it is on, so it never needs a loop.
3. **The protocol is an implicit read/write contract:**

```text
check_surround   producer   reads germ           -> writes num_surround / location_surround
birth_surround   consumer   reads num / location -> writes germ
printf_germ      observer   reads germ           -> writes the screen
empty            reset      ----                 -> writes num_surround / location_surround

fixed order within one generation: clear newborn -> (1) -> (2) -> (3) -> (4)
```

4. **The direction numbering in `location_surround` must match the `if (j==0) … if (j==7)` branches exactly** — a second implicit contract, and precisely where the original code broke.

Globals rather than layered parameters, because the three tables hold 100 000 `int`s (about 400 KB); copying at each call level would blow the stack.

### Why the two-pass sweep matters

Updating while scanning means later cells see a "future" board, and the `-`/`+` conventions become impossible to honour — you can no longer tell whether a neighbour was already there or was just born.

So sweep once, freeze each cell's neighbourhood into the two scratch tables, and **only then** rewrite `germ`.

**The payoff: the `-` and `+` symbols are never needed at all.**

- `-` must count as a neighbour? Death happens in pass 2, so pass 1 still sees it alive — counted automatically.
- `+` must not count? Birth also happens in pass 2, so pass 1 has not seen it — not counted automatically.

> Rather than implementing two extra states, the structure makes the tricky part impossible to get wrong.

### Why `newborn` is needed

Pass 2 walks cells one by one. If cell A turns an empty slot B into `15` and B comes *after* A, B would immediately be processed as an ordinary cell — ageing to `14` on the spot, possibly dying of an accident, so the "just born" state would never be visible.

So births stamp `newborn[B] = 1`, and `birth_surround` starts with:

```c
if (newborn[row][col] == 1) return;   // created this generation, skip
if (germ[row][col]  <= 0)   return;   // empty cells do not reproduce
```

This `return` belongs **inside the function**, not merely as `if (!newborn[i][j]) …` in `main` — only inside does it become the function's own invariant.

Each of the eight directions is bounds-checked **independently** (the original shared one test across all eight, duplicating some directions and dropping others entirely). A birthplace is drawn with `rand() % (8 - num)` — guarded against modulo by zero — then "skip occupied directions, count to the i-th empty one". `rand() % 10 == 0` gives exactly 0.1.

## Output format

```text
Enter rows, columns and generations (separated by spaces): Generation: 000000, Count: 14

Time: 2026-12-06 15:42:26

   *      .      *      .      .      *
   .      .      *      .      .      *
   .      *      .      .      .      *
   .      .      *      .      *      *
   .      .      .      .      *      *
   *      *      .      .      .      .
```

`Generation: %06d, Count: %d`, a blank line, `Time: …`, a blank line, then the grid. Every cell is padded to a **fixed 7 characters**, which keeps the board a perfectly aligned square.

## Files

| File | Description |
|---|---|
| **`bacteria_simulation.c`** | **Fully English version (240 lines, pure ASCII)**: file name, comments, and every `printf` prompt and header are in English. Identical code logic. This document describes it. |
| `C程序设计秋季大作业.c` | Final submission (238 lines) — Chinese comments and Chinese output; same logic. |
| `秋季大作业.png` | Screenshot of a real run. |

## References

- Conway's Game of Life — the ancestor of these rules
- C99 standard library: `stdio.h`, `stdlib.h`, `time.h`
