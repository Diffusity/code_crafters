# Ubiquitous Language

Domain glossary for the terminal Snake game (`main.cpp`, `gameLogic.h`), extracted from the
README, the code, and our session conversation. Terms are domain words, not class names:
classes like `FoodManager` appear only as evidence.

## Board and entities

| Term         | Definition                                                  | Aliases to avoid       | In code                                    |
| ------------ | ----------------------------------------------------------- | ---------------------- | ------------------------------------------ |
| **Board**    | The rectangular playing area the snake moves on             | Grid, arena, map       | `Board` — `gameLogic.h:83`                 |
| **Cell**     | One square of the board; empty, snake, food, or wall        | Tile, square           | `CellType` — `gameLogic.h:65`              |
| **Snake**    | The creature the player steers; a chain of segments         | Worm                   | `Snake` — `gameLogic.h:166`                |
| **Segment**  | One body part of the snake                                  | Node, link             | `body` deque — `gameLogic.h:168`; README.md:66 |
| **Food**     | The item (`*`) a snake eats to score and grow               | Fruit, pellet, apple   | `food` — `gameLogic.h:31`, `FoodManager` — `gameLogic.h:259` |
| **Wall**     | The border of the board; touching it kills the snake        | Boundary, edge, rim    | `WALL` — `gameLogic.h:69`; README.md:68    |

## Lifecycle

| Term          | Definition                                                     | Aliases to avoid    | In code                              |
| ------------- | -------------------------------------------------------------- | ------------------- | ------------------------------------ |
| **Tick**      | One advance of the game state, every `updateDelay` ms (150)    | Frame, step, loop   | `update()` — `gameLogic.h:555`; `updateDelay` — `main.cpp:97` |
| **Direction** | Where the snake is heading; 180° turns are refused             | Heading             | `Direction` — `gameLogic.h:54`; `isValidChange` — `gameLogic.h:375` |
| **Collision** | Fatal contact between a head and something lethal              | Crash, hit          | `CollisionDetector` — `gameLogic.h:316` |
| **Game Over** | The terminal state of a run                                    | Death, loss         | `gameOver` — `gameLogic.h:30`; `showGameOver()` — `main.cpp:412` |
| **Replay**    | Starting a new run after game over by pressing R               | Restart, retry      | README.md:70                         |

## Scoring

| Term           | Definition                                            | Aliases to avoid | In code                            |
| -------------- | ----------------------------------------------------- | ---------------- | ---------------------------------- |
| **Score**      | Points accumulated in the current run                  | Result           | `score` — `gameLogic.h:29`         |
| **Points**     | The unit a food is worth (10 each)                     | PTS, marks       | `pointsPerFood = 10` — `gameLogic.h:510`; README.md:65 |
| **High Score** | Best score ever, persisted to `game_highest.txt`       | Record, best     | `HighScoreManager` — `main.cpp:106`; README.md:74 |

## Relationships

- A **Snake** is made of **Segments**, each occupying one **Cell** of the **Board**
- A **Board** holds exactly one **Food** at a time
- Each **Tick** the snake's head moves one **Cell** in its **Direction**
- Eating **Food** adds **Points** to the **Score** and grows the snake by one **Segment**
- A **Collision** (wall or own segment) causes **Game Over**
- A **High Score** survives across runs via `game_highest.txt`

## Example dialogue

> **Dev:** "If the head goes past the last **cell**, does the **snake** hit the **wall**?"
> **Domain expert:** "Players call both things 'hit the wall' — leaving the board and hitting
> its edge look identical. In the code they are two different checks, but to a player it is
> one death."
> **Dev:** "And eating **food** grows the snake and adds **points**?"
> **Domain expert:** "Ten points per food, shown as the **score**; the best **score** ever
> is the **high score** and stays after you quit."

## Flagged ambiguities

- **"fruit" vs food** — generic snake-game vocabulary (including the lab handout) says *fruit*;
  every human artifact in this project (README.md:52, screenshots, controls text) says **food**.
  Canonical here: **Food**.
- **One "collision", three lethal contacts** — the word covers leaving the board
  (`isOutOfBounds` — `gameLogic.h:567`), hitting a wall cell (`isWall` — `gameLogic.h:573`),
  and hitting your own segment (`checkSelfCollision` — `gameLogic.h:579`). Players see one
  event; the code has three mechanisms. If a second snake arrives, "collision" would silently
  cover a fourth case — name them separately when that day comes.
- **"update" means two things** — advancing the game one tick (`update()`,
  `gameLogic.h:555`) and redrawing the screen (`updateGameBoard()`, `main.cpp:360`).
  One word, two concepts; the tick meaning is canonical.
- **Declared events nobody speaks** — `EventType` names `FOOD_EATEN`, `SNAKE_GREW`,
  `GAME_OVER`, `HIGH_SCORE_BEATEN` (`main.cpp:30-36`), but only `SCORE_CHANGED` is ever
  notified (`main.cpp:611`). The code's vocabulary promises behaviour that does not exist.

## Code drift

| Canonical term | Called in code      | Location              | Note                                                        |
| -------------- | ------------------- | --------------------- | ------------------------------------------------------------ |
| **Tick**       | `update()`          | `gameLogic.h:555`     | The domain word appears nowhere in code                      |
| **Segment**    | `body` element      | `gameLogic.h:168`     | Humans say segment; code says body                           |
| **High Score** | `game_highest.txt`  | `main.cpp:108`        | File says "highest", UI says "high score"                    |
| **Player**     | *(absent)*          | —                     | README addresses players (README.md:7) and controls map keys to
                |                     |                       | a human, but no Player concept exists — the single snake *is*
                |                     |                       | the player. Any second-player work will have to invent this  |
