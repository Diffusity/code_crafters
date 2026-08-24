// gameLogic.h
#ifndef GAMELOGIC_H
#define GAMELOGIC_H

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <iostream>
#include <deque>
#include <vector>
#include <random>
#include <atomic>
#include <memory>
#include <chrono>

using namespace std;

/**
 * @brief Immutable snapshot of the game state at a specific point in time.
 * 
 * This structure is designed to be thread-safe when accessed through
 * shared_ptr with proper memory ordering. All fields are copied from
 * the game logic state during publishing.
 */

// ============================================================================
// FORWARD DECLARATIONS
// ============================================================================

class Board;
class Snake;
class FoodManager;
class CollisionDetector;
class DirectionController;

// ============================================================================
// ENUMERATIONS
// ============================================================================

/**
 * @brief Represents movement directions for the snake.
 */
enum Direction { 
    UP = 0, 
    DOWN = 1, 
    LEFT = 2, 
    RIGHT = 3, 
    NONE = 4 
};

// The number of snakes in the game is decided here and nowhere else.
constexpr int SNAKE_COUNT = 2;

/**
 * @brief Represents different types of cells on the game board.
 * Snake i occupies cell value i + 1; FOOD and WALL follow the last snake.
 */
enum CellType { 
    EMPTY = 0, 
    SNAKE1 = 1, 
    SNAKE2 = 2,
    FOOD = SNAKE_COUNT + 1, 
    WALL = SNAKE_COUNT + 2 
};

struct GameState {
    vector<vector<int>> board;      ///< 2D grid representing the game board
    int rows;                        ///< Number of rows in the board
    int cols;                        ///< Number of columns in the board
    vector<int> scores;              ///< Score per snake
    vector<bool> gameOvers;          ///< Game-over flag per snake
    int winner;                      ///< 0 = none/tie, 1 = Player 1, 2 = Player 2
    pair<int, int> food;            ///< Current food position
    bool foodExists;                 ///< Whether food is present on the board
    vector<deque<pair<int, int>>> snakes;  ///< Body segments per snake
    vector<int> lengths;             ///< Length per snake
};

// ============================================================================
// BOARD MANAGEMENT
// ============================================================================

/**
 * @brief Manages the game board state and cell operations.
 * 
 * Provides a clean interface for board manipulation including cell access,
 * modification, and initialization. This class encapsulates all board-related
 * logic and provides boundary checking.
 */
class Board {
private:
    vector<vector<int>> grid;
    int rows;
    int cols;

public:
    /**
     * @brief Initializes the board with specified dimensions.
     * @param rows Number of rows
     * @param cols Number of columns
     */
    void initialize(int rows, int cols) {
        this->rows = rows;
        this->cols = cols;
        grid = vector<vector<int>>(rows, vector<int>(cols, EMPTY));
    }

    /**
     * @brief Checks if a position is within board boundaries.
     * @param r Row index
     * @param c Column index
     * @return True if position is valid, false otherwise
     */
    bool isInBounds(int r, int c) const {
        return r >= 0 && r < rows && c >= 0 && c < cols;
    }

    /**
     * @brief Gets the cell type at specified position.
     * @param r Row index
     * @param c Column index
     * @return CellType at the position
     */
    int getCellType(int r, int c) const {
        if (!isInBounds(r, c)) return WALL;
        return grid[r][c];
    }

    /**
     * @brief Sets the cell type at specified position.
     * @param r Row index
     * @param c Column index
     * @param cellType Type to set
     */
    void setCellType(int r, int c, int cellType) {
        if (isInBounds(r, c)) {
            grid[r][c] = cellType;
        }
    }

    /**
     * @brief Gets all empty cell positions on the board.
     * @return Vector of empty cell coordinates
     */
    vector<pair<int, int>> getEmptyCells() const {
        vector<pair<int, int>> emptyCells;
        for (int r = 0; r < rows; r++) {
            for (int c = 0; c < cols; c++) {
                if (grid[r][c] == EMPTY) {
                    emptyCells.push_back({r, c});
                }
            }
        }
        return emptyCells;
    }

    int getRows() const { return rows; }
    int getCols() const { return cols; }
    const vector<vector<int>>& getGrid() const { return grid; }
};

// ============================================================================
// SNAKE MANAGEMENT
// ============================================================================

/**
 * @brief Manages the snake entity including movement, growth, and collision.
 * 
 * Encapsulates all snake-related behavior including body segment tracking,
 * movement mechanics, and growth logic. Provides a clean interface for
 * snake operations.
 */
class Snake {
private:
    deque<pair<int, int>> body;
    int growthPending;
    int myCellType;

public:
    Snake() : growthPending(0), myCellType(SNAKE1) {}

    void setCellType(int type) {
        myCellType = type;
    }

    /**
     * @brief Initializes the snake at a starting position.
     * @param startPos Initial head position
     * @param length Starting length of the snake
     * @param direction Initial movement direction
     * @param board Reference to the game board
     */
    void initialize(pair<int, int> startPos, int length, Direction direction, Board& board) {
        body.clear();
        growthPending = 0;
        
        int startRow = startPos.first;
        int startCol = startPos.second;
        
        for (int i = 0; i < length; i++) {
            int r = startRow;
            int c = startCol;
            
            switch (direction) {
                case RIGHT: c -= i; break;
                case LEFT:  c += i; break;
                case UP:    r += i; break;
                case DOWN:  r -= i; break;
                case NONE:  break;
            }
            
            body.push_back({r, c});
            board.setCellType(r, c, myCellType);
        }
    }

    /**
     * @brief Moves the snake to a new head position.
     * @param newHead New head position
     * @param board Reference to the game board
     */
    void move(pair<int, int> newHead, Board& board) {
        body.push_front(newHead);
        board.setCellType(newHead.first, newHead.second, myCellType);
        
        if (growthPending > 0) {
            growthPending--;
        } else {
            pair<int, int> tail = body.back();
            body.pop_back();
            board.setCellType(tail.first, tail.second, EMPTY);
        }
    }

    /**
     * @brief Adds growth to the snake.
     * @param amount Amount of segments to grow
     */
    void grow(int amount = 1) {
        growthPending += amount;
    }

    // Remove the snake from the board upon death
    void clearFromBoard(Board& board) {
        for (auto& segment : body) {
            if (board.getCellType(segment.first, segment.second) == myCellType) {
                board.setCellType(segment.first, segment.second, EMPTY);
            }
        }
        body.clear();
    }

    /**
     * @brief Checks if a position collides with the snake body.
     * @param pos Position to check
     * @return True if collision detected, false otherwise
     */
    bool checkSelfCollision(pair<int, int> pos) const {
        for (size_t i = 1; i < body.size(); i++) {
            if (body[i] == pos) return true;
        }
        return false;
    }

    // Collision with ANY part of this snake, head included
    bool checkOtherCollision(pair<int, int> pos) const {
        for (size_t i = 0; i < body.size(); i++) {
            if (body[i] == pos) return true;
        }
        return false;
    }

    pair<int, int> getHead() const { return body.empty() ? pair<int,int>{-1,-1} : body.front(); }
    const deque<pair<int, int>>& getBody() const { return body; }
    size_t getLength() const { return body.size(); }
    bool hasPendingGrowth() const { return growthPending > 0; }
};

// ============================================================================
// FOOD MANAGEMENT
// ============================================================================

/**
 * @brief Manages food placement and state on the game board.
 * 
 * Handles random food placement ensuring food appears only on empty cells.
 * Uses a random number generator for unpredictable food positions.
 */
class FoodManager {
private:
    pair<int, int> position;
    bool exists;
    mt19937& rng;

public:
    /**
     * @brief Constructs a food manager with a random number generator.
     * @param rng Reference to random number generator
     */
    FoodManager(mt19937& rng) : exists(false), rng(rng) {}

    /**
     * @brief Places food at a random empty location on the board.
     * @param board Reference to the game board
     */
    void placeRandom(Board& board) {
        vector<pair<int, int>> emptyCells = board.getEmptyCells();
        
        if (emptyCells.empty()) {
            exists = false;
            return;
        }
        
        uniform_int_distribution<int> dist(0, emptyCells.size() - 1);
        int idx = dist(rng);
        position = emptyCells[idx];
        board.setCellType(position.first, position.second, FOOD);
        exists = true;
    }

    /**
     * @brief Removes the current food from the board.
     * @param board Reference to the game board
     */
    void remove(Board& board) {
        if (exists) {
            board.setCellType(position.first, position.second, EMPTY);
            exists = false;
        }
    }

    pair<int, int> getPosition() const { return position; }
    bool isPresent() const { return exists; }
};

// ============================================================================
// COLLISION DETECTION
// ============================================================================

/**
 * @brief Handles all collision detection logic for the game.
 * 
 * Centralizes collision detection including boundary checks, wall collisions,
 * self-collisions, and food pickup detection.
 */
class CollisionDetector {
public:
    /**
     * @brief Checks if position is out of bounds.
     * @param pos Position to check
     * @param board Reference to the game board
     * @return True if out of bounds, false otherwise
     */
    static bool isOutOfBounds(pair<int, int> pos, const Board& board) {
        return !board.isInBounds(pos.first, pos.second);
    }

    /**
     * @brief Checks if position contains a wall.
     * @param pos Position to check
     * @param board Reference to the game board
     * @return True if wall detected, false otherwise
     */
    static bool isWall(pair<int, int> pos, const Board& board) {
        return board.getCellType(pos.first, pos.second) == WALL;
    }

    /**
     * @brief Checks if position matches food location.
     * @param pos Position to check
     * @param foodManager Reference to food manager
     * @return True if food is at position, false otherwise
     */
    static bool isFood(pair<int, int> pos, const FoodManager& foodManager) {
        return foodManager.isPresent() && pos == foodManager.getPosition();
    }
};

// ============================================================================
// DIRECTION CONTROL
// ============================================================================

/**
 * @brief Manages direction changes with validation.
 * 
 * Ensures direction changes follow game rules (e.g., cannot reverse 180 degrees).
 * Provides thread-safe direction updates through atomic operations.
 */
class DirectionController {
private:
    Direction current;
    Direction next;
    atomic<int> atomicInput;

public:
    DirectionController() : current(NONE), next(NONE) {
        atomicInput.store(static_cast<int>(NONE), memory_order_relaxed);
    }

    /**
     * @brief Validates if a direction change is allowed.
     * @param newDir Proposed new direction
     * @return True if change is valid, false otherwise
     */
    bool isValidChange(Direction newDir) const {
        if (current == UP && newDir == DOWN) return false;
        if (current == DOWN && newDir == UP) return false;
        if (current == LEFT && newDir == RIGHT) return false;
        if (current == RIGHT && newDir == LEFT) return false;
        return true;
    }

    /**
     * @brief Sets the next direction (thread-safe).
     * @param dir Direction to set
     */
    void setInput(Direction dir) {
        atomicInput.store(static_cast<int>(dir), memory_order_release);
    }

    /**
     * @brief Processes input and updates current direction.
     */
    void processInput() {
        int dirValue = atomicInput.exchange(static_cast<int>(NONE), memory_order_acquire);
        Direction inputDir = static_cast<Direction>(dirValue);
        
        if (inputDir != NONE && isValidChange(inputDir)) {
            next = inputDir;
        }
        
        current = next;
    }

    /**
     * @brief Calculates next position based on current direction.
     * @param currentPos Current position
     * @return Next position after move
     */
    pair<int, int> getNextPosition(pair<int, int> currentPos) const {
        int newRow = currentPos.first;
        int newCol = currentPos.second;
        
        switch (current) {
            case UP:    newRow--; break;
            case DOWN:  newRow++; break;
            case LEFT:  newCol--; break;
            case RIGHT: newCol++; break;
            case NONE:  break;
        }
        return {newRow, newCol};
    }

    void initialize(Direction initialDir) {
        current = initialDir;
        next = initialDir;
    }

    Direction getCurrent() const { return current; }
};

// ============================================================================
// STATE PUBLISHER
// ============================================================================

/**
 * @brief Manages thread-safe publishing of game state snapshots.
 * 
 * Uses double buffering and atomic operations to provide lock-free
 * state updates between game logic and rendering threads.
 */
class StatePublisher {
private:
    atomic<shared_ptr<const GameState>> currentState;
    shared_ptr<GameState> writeBuffer;
    shared_ptr<GameState> readBuffer;

public:
    StatePublisher() {
        writeBuffer = make_shared<GameState>();
        readBuffer = make_shared<GameState>();
        currentState.store(writeBuffer, memory_order_relaxed);
    }

    /**
     * @brief Publishes a new game state snapshot.
     * @param board Game board
     * @param snake Snake entity
     * @param foodManager Food manager
     * @param score Current score
     * @param gameOver Game over flag
     */
    void publish(const Board& board, const vector<Snake>& snakes, const FoodManager& foodManager,
                 const vector<int>& scores, const vector<bool>& gameOvers, int winner) {
        writeBuffer->rows = board.getRows();
        writeBuffer->cols = board.getCols();
        writeBuffer->scores = scores;
        writeBuffer->gameOvers = gameOvers;
        writeBuffer->winner = winner;
        writeBuffer->food = foodManager.getPosition();
        writeBuffer->foodExists = foodManager.isPresent();
        writeBuffer->snakes.resize(snakes.size());
        writeBuffer->lengths.resize(snakes.size());
        for (size_t i = 0; i < snakes.size(); i++) {
            writeBuffer->snakes[i] = snakes[i].getBody();
            writeBuffer->lengths[i] = static_cast<int>(snakes[i].getLength());
        }
        writeBuffer->board = board.getGrid();
        
        // Atomic swap with memory_order_release ensures visibility
        currentState.store(writeBuffer, memory_order_release);
        swap(writeBuffer, readBuffer);
    }

    /**
     * @brief Gets the current game state (thread-safe).
     * @return Shared pointer to immutable game state
     */
    shared_ptr<const GameState> getState() const {
        return currentState.load(memory_order_acquire);
    }
};

// ============================================================================
// MAIN GAME LOGIC
// ============================================================================

/**
 * @brief Main game logic controller coordinating all game systems.
 * 
 * Orchestrates the interaction between Board, Snake, FoodManager, and other
 * components. Manages game loop updates, scoring, and state publishing.
 * Designed for thread-safe operation with separate game and render threads.
 */
class SnakeGameLogic {
private:
    Board board;
    vector<Snake> snakes;
    FoodManager foodManager;
    vector<DirectionController> controllers;
    StatePublisher statePublisher;
    
    mt19937 rng;
    vector<int> scores;
    int pointsPerFood;
    vector<bool> gameOvers;
    int winner;

public:
    SnakeGameLogic() : snakes(SNAKE_COUNT), foodManager(rng), controllers(SNAKE_COUNT),
                       scores(SNAKE_COUNT, 0), pointsPerFood(10), gameOvers(SNAKE_COUNT, false),
                       winner(0) {
        auto seed = chrono::high_resolution_clock::now().time_since_epoch().count();
        rng.seed(static_cast<unsigned int>(seed));
        for (int i = 0; i < SNAKE_COUNT; i++) {
            snakes[i].setCellType(static_cast<int>(SNAKE1) + i);
        }
    }

    /**
     * @brief Initializes the game with specified parameters.
     * @param rows Number of board rows
     * @param cols Number of board columns
     * @param startingLength Initial snake length
     * @param pointsPerFood Points awarded per food
     * @param initialDirection Starting movement direction
     */
    void initializeBoard(int rows, int cols, int startingLength, 
                        int pointsPerFood, Direction initialDirection) {
        this->pointsPerFood = pointsPerFood;
        scores.assign(SNAKE_COUNT, 0);
        gameOvers.assign(SNAKE_COUNT, false);
        winner = 0;
        
        board.initialize(rows, cols);
        
        for (int i = 0; i < SNAKE_COUNT; i++) {
            pair<int, int> startPos;
            Direction startDir;
            if (i == 0) {
                startPos = {rows / 4, cols / 4};
                startDir = RIGHT;
            } else if (i == 1) {
                startPos = {rows * 3 / 4, cols * 3 / 4};
                startDir = LEFT;
            } else {
                startPos = {rows / 2, cols / 2};
                startDir = initialDirection;
            }
            controllers[i].initialize(startDir);
            snakes[i].initialize(startPos, startingLength, startDir, board);
        }
        
        foodManager.placeRandom(board);
        publishState();
    }

    /**
     * @brief Sets one snake's direction (thread-safe input).
     * @param playerIndex Which snake to steer
     * @param newDir Direction to move
     */
    void setDirection(int playerIndex, Direction newDir) {
        if (playerIndex >= 0 && playerIndex < SNAKE_COUNT) {
            controllers[playerIndex].setInput(newDir);
        }
    }

private:
    bool allDead() const {
        for (int i = 0; i < SNAKE_COUNT; i++) {
            if (!gameOvers[i]) return false;
        }
        return true;
    }

    bool anyAlive() const {
        return !allDead();
    }

    bool anyPendingGrowth() const {
        for (int i = 0; i < SNAKE_COUNT; i++) {
            if (snakes[i].hasPendingGrowth()) return true;
        }
        return false;
    }

    // Higher score wins; equal scores are a tie (winner stays 0)
    void evaluateWinner() {
        int bestIdx = 0;
        bool tie = false;
        for (int i = 1; i < SNAKE_COUNT; i++) {
            if (scores[i] > scores[bestIdx]) {
                bestIdx = i;
                tie = false;
            } else if (scores[i] == scores[bestIdx]) {
                tie = true;
            }
        }
        winner = tie ? 0 : bestIdx + 1;
    }

    void publishState() {
        statePublisher.publish(board, snakes, foodManager, scores, gameOvers, winner);
    }

public:
    /**
     * @brief Updates the game state by one tick.
     * @return True if game continues, false if game over
     */
    bool update() {
        if (allDead()) {
            return false;
        }
        
        for (int i = 0; i < SNAKE_COUNT; i++) {
            if (!gameOvers[i]) {
                controllers[i].processInput();
            }
        }
        
        vector<pair<int, int>> newHeads(SNAKE_COUNT);
        for (int i = 0; i < SNAKE_COUNT; i++) {
            newHeads[i] = {-1, -1};
            if (!gameOvers[i]) {
                newHeads[i] = controllers[i].getNextPosition(snakes[i].getHead());
            }
        }
        
        vector<bool> justDied(SNAKE_COUNT, false);
        
        // 1. Environment and self collisions
        for (int i = 0; i < SNAKE_COUNT; i++) {
            if (gameOvers[i]) continue;
            if (CollisionDetector::isOutOfBounds(newHeads[i], board) ||
                CollisionDetector::isWall(newHeads[i], board) ||
                snakes[i].checkSelfCollision(newHeads[i])) {
                justDied[i] = true;
                // A snake that dies on its own leaves its opponent the win
                for (int j = 0; j < SNAKE_COUNT; j++) {
                    if (j != i && !gameOvers[j] && !justDied[j]) {
                        winner = j + 1;
                    }
                }
            }
        }
        
        // 2. Head-to-head collisions
        for (int i = 0; i < SNAKE_COUNT; i++) {
            for (int j = i + 1; j < SNAKE_COUNT; j++) {
                if (!gameOvers[i] && !gameOvers[j] && !justDied[i] && !justDied[j]
                    && newHeads[i] == newHeads[j]) {
                    justDied[i] = true;
                    justDied[j] = true;
                    evaluateWinner();
                }
            }
        }
        
        // 3. Cross collisions: a head running into the other snake's body
        for (int i = 0; i < SNAKE_COUNT; i++) {
            for (int j = 0; j < SNAKE_COUNT; j++) {
                if (i == j || gameOvers[i] || gameOvers[j] || justDied[i] || justDied[j]) continue;
                bool s_i_hits_s_j = snakes[j].checkOtherCollision(newHeads[i]);
                bool s_j_hits_s_i = snakes[i].checkOtherCollision(newHeads[j]);
                if (s_i_hits_s_j || s_j_hits_s_i) {
                    justDied[i] = true;
                    justDied[j] = true;
                    evaluateWinner();
                }
            }
        }
        
        for (int i = 0; i < SNAKE_COUNT; i++) {
            if (justDied[i]) {
                gameOvers[i] = true;
                snakes[i].clearFromBoard(board);
            }
        }
        
        if (allDead() && winner == 0) {
            evaluateWinner();
        }
        
        for (int i = 0; i < SNAKE_COUNT; i++) {
            if (gameOvers[i] || justDied[i]) continue;
            
            if (CollisionDetector::isFood(newHeads[i], foodManager)) {
                snakes[i].grow();
                scores[i] += pointsPerFood;
                foodManager.remove(board);
            }
            
            snakes[i].move(newHeads[i], board);
        }
        
        if (!foodManager.isPresent() && anyAlive()) {
            foodManager.placeRandom(board);
        }
        
        // Check win condition (board full)
        if (!foodManager.isPresent() && !anyPendingGrowth()) {
            for (int i = 0; i < SNAKE_COUNT; i++) {
                gameOvers[i] = true;
            }
            evaluateWinner();
            publishState();
            return false;
        }
        
        publishState();
        return !allDead();
    }

    // ========================================================================
    // THREAD-SAFE ACCESSORS (for render thread)
    // ========================================================================

    shared_ptr<const GameState> getGameState() const {
        return statePublisher.getState();
    }

    int getRows() const {
        auto state = statePublisher.getState();
        return state->rows;
    }

    int getCols() const {
        auto state = statePublisher.getState();
        return state->cols;
    }

    // Static direction accessors
    static Direction getDirectionUp() { return UP; }
    static Direction getDirectionDown() { return DOWN; }
    static Direction getDirectionLeft() { return LEFT; }
    static Direction getDirectionRight() { return RIGHT; }
};

#endif // GAMELOGIC_H
