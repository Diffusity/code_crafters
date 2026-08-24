# Code-smell audit — Lab-1 branch head (`feat/multiplayer`, commit 13e38fa)

Scope: `gameLogic.h` (564 lines) + `main.cpp` (698 lines) after the Lab-1 PR
("feat: implement multiplayer mechanics"). Same method and confidence model as
`main.md`. Line numbers refer to this commit's files.

## Findings

| # | Smell | Severity | Confidence | Site | Evidence |
|---|-------|----------|------------|------|----------|
| 1 | Duplicate Code | HIGH | C4 | `gameLogic.h:462` vs `:473`; `:520` vs `:529`; `main.cpp:620` vs `:624` | Every per-snake block exists twice with 1↔2 swapped: death checks, food/move blocks, score-notify blocks. This is the smell the feature was built out of |
| 2 | Long Method | HIGH | C4 | `gameLogic.h:444` (`update()`, to :551) | Grew from 56 to 108 lines while gaining winner bookkeeping — measured, not felt |
| 3 | Long Parameter List | MEDIUM-HIGH | C4 | `gameLogic.h:356` (`publish(...)`) | Now 9 parameters; called with all 9 at three sites (`:438`, `:546`, `:550`) |
| 4 | Data Clumps | MEDIUM | C3 | `gameLogic.h:397`–`:402`, `:452`–`:459` | `score1/score2`, `gameOver1/gameOver2`, `newHead1/newHead2`, `justDied1/justDied2` travel together through every method — the missing abstraction is "player" |
| 5 | Large Class / Divergent Change | HIGH | C3 | `gameLogic.h:386` (`SnakeGameLogic`, to :562) | Now also owns winner evaluation (:404); display concerns still mixed in |
| 6 | Primitive Obsession | MEDIUM | C3 | `gameLogic.h:33`, `:402`, `:468`; `:215`, `:452` | `winner` is a raw int with magic values 0/1/2; dead snakes are signalled by a `{-1,-1}` sentinel position instead of a state |
| 7 | Message Chain | LOW-MED | C2 | `main.cpp:391`, `:398` | Renderer reaches `state->snake1.front().first` deep into the snapshot to decide head-vs-body glyphs |
| 8 | Switch Statement | LOW-MED | C2 | `main.cpp:386`–`:412` | Cell switch now hides two head-detection branches inside glyph selection |
| 9 | Dead Code | LOW | C4 | `gameLogic.h:555`–`:556` | `getRows()/getCols()` on the logic class remain uncalled (renderers read the snapshot directly) |
| 10 | Speculative Generality | LOW-MED | C3 | `main.cpp:30`; fired only at `main.cpp:621`, `:625` | Unchanged from main: four of five event types still never notified, now notified twice for the same listener |

Note: this commit *removed* most doxygen comments from `gameLogic.h` and deleted the
unused `getScore/isGameOver/renderSymbol` trio — see delta table in REPORT.md.

## Reported but rejected on this codebase

| Smell reported | Site | Confidence | Why it does not hold |
|---|---|---|---|
| Temporary Field | `gameLogic.h:346`–`347` (`writeBuffer`/`readBuffer`) | C1 as filed | Same double-buffering pattern as at main; fields alternate every publish, never dormant |
| Refused Bequest | `HighScoreManager : EventListener` (`main.cpp:106`) | C1 as filed | It subscribes to exactly the one event it cares about; an interface with one implementor cannot show bequest refusal |
| Incomplete Library Class | `atomic<shared_ptr>` replaced by `atomic_load/store` (`gameLogic.h:353`) | C1 | A compiler-constraint workaround, not a design flaw; the fix is idiomatic C++11 |
