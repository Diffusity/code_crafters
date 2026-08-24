# Lab 2_3 — Group A26

---

## 1. Tool and install route — [3]

| | |
|---|---|
| Agent used for run 2 | opencode CLI (terminal coding agent), model `x-preview-f-free` |
| `ubiquitous-language` install route | folder copied to `~/.claude/skills/` **and** SKILL.md contents loaded directly into the agent session (paste-fallback equivalent — the harness does not auto-load `~/.claude/skills`) |
| `refactoring/` pack install route | same: all ten folders copied to `~/.claude/skills/`, catalog + calibration skill read into session |

Nothing refused to install. Two things worth recording: (1) the glossary skill sets
`disable-model-invocation: true`, so it was invoked explicitly by name rather than
auto-fired — "installed it and nothing happened" was indeed the default state until then.
(2) The vendored checker script arrived with CRLF endings under Windows and had to be
converted to LF before bash would run it. The upstream `refactor` orchestrator (excluded
from the course pack) was not used.

---

## 2. What I changed in the glossary — [4]

The generated file is at `lab2_3/UBIQUITOUS_LANGUAGE.md`. My edits after review:

1. **Reversed its canonical pick of "Fruit" → Food.** The draft canonicalised *fruit*
   (generic snake-game vocabulary, also used in the lab handout); every human artifact in
   this project — README.md:52, controls text, screenshots — says food, so Food is
   canonical and fruit moved to aliases-to-avoid.
2. **Deleted terms nobody here uses:** "Growth" (an implementation field, not spoken
   vocabulary) and "Boundary" as a separate term (merged into **Wall** — players use one
   word; the two code mechanisms are flagged as an ambiguity instead).
3. **Added what it missed:** the absence of any **Player** concept in code (README speaks
   to players; the single snake silently *is* one — the exact gap Lab-1's score1/score2
   duplication fell into), and the four declared-but-never-fired `EventType`s.
4. **Tightened definitions:** Tick is one game-state advance per 150 ms `updateDelay`
   (not a render frame); disambiguated "update" (tick vs redraw).

---

## 3. Smell delta — [6]

Reports: `lab2_3/audits/main.md` (the code as received, commit 8a9aa60) and
`lab2_3/audits/lab1-head.md` (after the Lab-1 PR, `feat/multiplayer` @ 13e38fa).
Every finding carries file:line and a C1–C4 confidence from review-accuracy-calibration.

| | count | representative site (`file:line`) |
|---|---|---|
| Smells my Lab-1 PR **introduced** | 5 | Duplicate Code `gameLogic.h:462` vs `:473`; Long Parameter List `gameLogic.h:356` (9 params); Data Clumps `gameLogic.h:397`; Primitive Obsession (`winner` int) `gameLogic.h:33`; Message Chain `main.cpp:391` |
| Smells my Lab-1 PR **left untouched** | 6 | Long Method `gameLogic.h:444` (grew 56→108 lines); Large Class/Divergent Change `gameLogic.h:386`; Switch Statement `main.cpp:386`; Primitive Obsession (cell ints) `gameLogic.h:102`; Speculative Generality `main.cpp:30`; Dead Code `gameLogic.h:555` |
| Smells my Lab-1 PR **removed** | 2 | Excessive Comments (doxygen stripped throughout `gameLogic.h`); Dead Code `getScore/isGameOver/renderSymbol` deleted |

Not zero in row 3 — but note *what* was removed: documentation and dead accessors, not any
of the structural smells. The feature work cleaned nothing it leaned on.

---

## 4. Rejected candidates — [6]

Things the audit run reported that are not real findings on this codebase:

| smell reported | `file:line` | why it does not hold |
|---|---|---|
| Temporary Field | `gameLogic.h:445`–`446` | `writeBuffer`/`readBuffer` are documented double buffering (README.md:107): both are used every publish cycle, neither sits dormant |
| Data Class | `gameLogic.h:25` | `GameState` is an intentional immutable snapshot handed to the render thread; behaviour lives in `SnakeGameLogic` precisely so reads need no locks |
| Shotgun Surgery | `gameLogic.h:500` | "a second player would touch many places" is C1 speculation about a change that has not happened at this commit |
| Refused Bequest | `main.cpp:106` | `HighScoreManager : EventListener` subscribes to exactly the one event it wants; with one implementor, bequest refusal cannot even be evaluated |
| Incomplete Library Class | `gameLogic.h:353` | replacing `atomic<shared_ptr>` with `atomic_load/store` is a compiler-version workaround (GCC 10 lacked C++20 atomic shared_ptr), not a design flaw |

---

## 5. Commit map — [7]

From `bash lab2_3/check-lab2_3.sh`:

| # | sha | subject | what it is |
|---|---|---|---|
| 1 | 3bd07f1 | lab2_3: add reviewed ubiquitous language glossary | glossary |
| 2 | 09c9518 | lab2_3: code-smell audit at main (report only) | smell report |
| 3 | dcb3fb9 | refactor: make snake count a single source of truth (SNAKE_COUNT) | **the refactor, alone** |
| 4 | c2bc400 | feat: add second player | **the feature, alone** |

Commits 5+ are bookkeeping: this report, `lab2_3/audits/lab1-head.md`, the checker.

---

## 6. Two-run measurement — [4]

Run 1 = Lab-1 branch (`feat/multiplayer`), measured over its feature files
(`gameLogic.h main.cpp`) exactly as the checker measures commit 4. Run 1 numbers from
`git diff --shortstat [-w] main feat/multiplayer -- gameLogic.h main.cpp`.

| | Run 1 (Lab 1) | Run 2 (commit 4) |
|---|---|---|
| Smells introduced | 5 | 0 (one borderline C2: `publish()` now takes 6 params) |
| Lines changed, `git diff --shortstat -w` | 261 insertions(+), 354 deletions(-) | 240 insertions(+), 134 deletions(-) |
| Lines changed, **raw** (no `-w`) | 280 insertions(+), 373 deletions(-) | 255 insertions(+), 149 deletions(-) |
| Functions reached | ≈24 | ≈27 |
| Prompts to working code | 2 | 2 (one each for commits 3 and 4) |
| Wall-clock time | not recorded | ≈ half a day, single agent session incl. verification harnesses |

Run-1's deletion count is inflated by Lab-1 stripping doc comments; run 2 kept them.

Commit 3 (the refactor) on its own: 70 insertions / 44 deletions `-w`, 72 raw / 46 deletions.

---

## 7. Analysis Q1–Q2 — [5]

**Q1.** Commit 3 fixed the snake-count half of **Divergent Change / Data Clumps**
(audits/main.md #4, #8). Before, "how many snakes" was not written anywhere — it was
*implied* by singular fields (`Snake snake`, `int score`, `bool gameOver`) repeated through
every method, with the 5-value clump threaded through eight `publish(...)` call sites
(`gameLogic.h:540`–`:608`). Adding player 2 meant editing every one of those places, which
is exactly how Lab-1 produced nine-parameter publishes and six duplicated block pairs. Now
the count exists once (`SNAKE_COUNT`, `gameLogic.h`), internals are vectors, and `update()`
is loops; commit 4 flipped the constant and changed only per-player presentation.

**Q2.** Commit 4 cost about the same in touched lines (240+/134- vs 261+/354-, the latter
inflated by comment-stripping) and slightly more functions reached (≈27 vs ≈24) — input,
rendering and scoreboard are inherently per-player UI and stay per-player. What changed is
the *shape*: Lab-1's diff contains six verbatim duplicated pairs with 1↔2 swapped (death
checks, food/move, notify blocks — audits/lab1-head.md #1) and grew `update()` to 108
lines; commit 4 contains no duplicated pair — each rule written once inside the existing
loops — and no new parameter clump. Same size, fewer smells introduced (0 vs 5). The seam
did not make the feature smaller; it made the copies disappear.

---

## 8. Analysis Q3–Q4 — [5]

**Q3.** Yes — once. Lab-1's LLM-LOG records that Gemini's first reply "did not immediately
generate code … generated an `implementation_plan.md` artifact detailing how to refactor
the GameState struct to handle dual snakes". But its plan was duplication-shaped
(`score1/score2`, `snake1/snake2`) — it planned *where to copy*, not a seam. For it to have
proposed the SNAKE_COUNT-style refactor unprompted, the prompt would have needed the design
constraint stated up front ("make 'how many players' a single decision before adding the
second"), which is precisely what the skills step added this week.

**Q4.** Not by playing it — an hour of eyeballing proves almost nothing. We know because we
built a headless harness: fixed-seed copies of pre- and post-refactor `gameLogic.h`,
identical scripted inputs, FNV hash over every published state field each tick. 2000 ticks,
zero differing hashes (final `f3f2d73c…` equal). Honest limits: that covers the logic layer
under one input policy — terminal I/O and rendering were compile-checked only, and other
input policies weren't replayed. To *actually* know, we'd want golden-master runs across
many random policies or property tests; we had none, which is why nobody caught Lab-1
silently swapping `atomic<shared_ptr>` for `atomic_load` in the same breath as the feature.

---

Sections 7 and 8 together: **500 words maximum.**

## If you did not finish

Submitted complete: all eight sections, both audits, four ordered commits, checker clean.
