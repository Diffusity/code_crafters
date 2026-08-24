# Code-smell audit — `main` (commit 8a9aa60)

Scope: `gameLogic.h` (670 lines) + `main.cpp` (685 lines), the code as received.
Method: detect-code-smells catalog, report-only, every finding cited file:line,
confidence per review-accuracy-calibration (C4 certain … C1 speculative).
Line numbers refer to this commit's files.

## Findings

| # | Smell | Severity | Confidence | Site | Evidence |
|---|-------|----------|------------|------|----------|
| 1 | Long Method | HIGH | C3 | `gameLogic.h:555` (`SnakeGameLogic::update`, runs to :610) | 56 lines doing six jobs: input processing, three separate death checks, food handling, movement, win check, publishing |
| 2 | Duplicate Code | HIGH | C4 | `main.cpp:349` vs `main.cpp:363` | The score line is built twice, character for character (`drawFullScreen` and `updateGameBoard`) |
| 3 | Duplicate Code | HIGH | C4 | `gameLogic.h:653` vs `main.cpp:383` | Cell-to-display-character mapping exists twice: `renderSymbol()` and the renderer's switch |
| 4 | Large Class / Divergent Change | HIGH | C3 | `gameLogic.h:500` (`SnakeGameLogic`, to :668) | Owns board, snake, food, direction, scoring, publishing *and* display concerns (`renderSymbol` :653, `getCellType` :640) — changes for gameplay reasons and for rendering reasons |
| 5 | Dead Code | LOW | C4 | `gameLogic.h:630`, `:635`, `:640`, `:653` | `getScore()`, `isGameOver()`, `getCellType()`, `renderSymbol()` are defined but no call site exists in `main.cpp` (searched) |
| 6 | Speculative Generality | LOW-MED | C3 | `main.cpp:30` | Four of five `EventType` values (`FOOD_EATEN`, `SNAKE_GREW`, `GAME_OVER`, `HIGH_SCORE_BEATEN`) are never notified; only `SCORE_CHANGED` fires (`main.cpp:611`). EventManager supports many listeners, has one |
| 7 | Primitive Obsession | MEDIUM | C3 | `gameLogic.h:117`, `:128` | Cell types travel as raw `int`; positions as `pair<int,int>` everywhere; board is `vector<vector<int>>` (`GameState` `gameLogic.h:26`) |
| 8 | Data Clumps / Long Parameter List | MEDIUM | C4 | `gameLogic.h:463` | `publish(board, snake, foodManager, score, gameOver)` — the same 5-value clump is passed at all 8 call sites (`:540`, `:569`, `:575`, `:581`, `:603`, `:608`, plus ctor path) |
| 9 | Switch Statement | LOW-MED | C2 | `gameLogic.h:653`, `:414`, `:192`; `main.cpp:383` | Switches on type codes, but on small closed enums (Direction, CellType); polymorphism would be heavy machinery here |
| 10 | Comments (excessive) | LOW | C2 | `gameLogic.h:101`, `:205`, `:174` | Doxygen comments restate method names ("Gets the cell type at specified position") |
| 11 | Middle Man | LOW | C2 | `gameLogic.h:620`–`:638` | `getRows/getCols/getScore/isGameOver` are pure one-line forwards to the published snapshot |

## Reported but rejected on this codebase

| Smell reported | Site | Confidence | Why it does not hold |
|---|---|---|---|
| Temporary Field | `gameLogic.h:445`–`446` (`writeBuffer`/`readBuffer`) | C1 as filed | This is double buffering by design (README.md:107): both fields are used every publish cycle, neither lies dormant |
| Data Class | `gameLogic.h:25` (`GameState`) | C1 as filed | Intentional immutable snapshot handed across threads; behaviour lives in `SnakeGameLogic` precisely so the render thread can read without locks |
| Shotgun Surgery | "adding a second player will touch many places" | C1 | Speculative — there is no second player in this commit; a change that has not happened cannot be surgical |
