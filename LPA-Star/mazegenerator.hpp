#pragma once

#include <vector>
#include <random>
#include <stdexcept>
#include <iostream>
#include <algorithm>
#include <numeric>
#include <string>

// ─────────────────────────────────────────────────────────────────────────────
//  Grid constants:  0 = free path,  1 = obstacle
// ─────────────────────────────────────────────────────────────────────────────
static constexpr int CELL_FREE     = 0;
static constexpr int CELL_OBSTACLE = 1;

// ─────────────────────────────────────────────────────────────────────────────
//  Position  {row, col}
// ─────────────────────────────────────────────────────────────────────────────
struct Position {
    int row{-1}, col{-1};

    bool operator==(const Position& o) const { return row == o.row && col == o.col; }
    bool operator!=(const Position& o) const { return !(*this == o); }

    std::string toString() const {
        return "(" + std::to_string(row) + ", " + std::to_string(col) + ")";
    }
};

// ─────────────────────────────────────────────────────────────────────────────
//  AgentPositions — returned by getAgentPositions()
//
//  starts[i]  →  start Position of agent i   (sampled from bottom half)
//  goals[i]   →  goal  Position of agent i   (sampled from top    half)
// ─────────────────────────────────────────────────────────────────────────────
struct AgentPositions {
    std::vector<Position> starts;
    std::vector<Position> goals;

    void print() const {
        for (int a = 0; a < static_cast<int>(starts.size()); ++a) {
            std::cout << "  Agent " << a
                      << "  start=" << starts[a].toString()
                      << "  goal="  << goals[a].toString()  << '\n';
        }
        std::cout << '\n';
    }
};

// ─────────────────────────────────────────────────────────────────────────────
//  MazeGenerator
//
//  Constructor
//  ────────────
//  size       : rows == cols of the square grid  (must be >= 2)
//  numAgents  : agents to place                  (default 1)
//  density    : #obstacles / #total_cells         (default 0.4, range [0,1])
//  seed       : RNG seed
//
//  Workflow
//  ────────
//    MazeGenerator gen(10, 3, 0.35, 42);
//    gen.generate();                        // build the maze once
//
//    auto grid = gen.getMaze();             // 2-D int matrix (0/1)
//    auto pos  = gen.getAgentPositions();   // starts[] and goals[]
//
//  generate() must be called before getMaze() or getAgentPositions().
//  Calling generate() again with fresh state rebuilds everything.
// ─────────────────────────────────────────────────────────────────────────────
class MazeGenerator {
public:
    // ── Constructor ──────────────────────────────────────────────────────────
    explicit MazeGenerator(int      size,
                           int      numAgents = 1,
                           double   density   = 0.4,
                           unsigned seed      = 0)
        : m_size(size)
        , m_numAgents(numAgents)
        , m_density(density)
        , m_seed(seed)
        , m_generated(false)
    {
        if (size < 2)
            throw std::invalid_argument("Maze size must be at least 2.");
        if (numAgents < 1)
            throw std::invalid_argument("numAgents must be at least 1.");
        if (density < 0.0 || density > 1.0)
            throw std::invalid_argument("density must be in [0.0, 1.0].");
    }

    // ── Getters ──────────────────────────────────────────────────────────────
    int      size()      const { return m_size;      }
    int      numAgents() const { return m_numAgents; }
    double   density()   const { return m_density;   }
    unsigned seed()      const { return m_seed;      }

    // ─────────────────────────────────────────────────────────────────────────
    //  generate()
    //  ──────────
    //  Builds the maze and agent positions internally.
    //  Must be called once before getMaze() or getAgentPositions().
    //
    //  Algorithm:
    //    1. Fill size×size grid with 0 (free).
    //    2. Shuffle all cell indices; mark first floor(density*size²) as 1.
    //    3. midRow = size/2  →  top half [0..midRow-1], bottom half [midRow..size-1]
    //    4. Collect free cells from each half into separate pools.
    //    5. Shuffle pools; assign first numAgents entries as start/goal.
    // ─────────────────────────────────────────────────────────────────────────
    void generate() {
        std::mt19937 rng(m_seed);

        // ── 1. Init grid: all 0 (free) ────────────────────────────────────
        m_grid.assign(m_size, std::vector<int>(m_size, CELL_FREE));

        // ── 2. Place obstacles (set to 1) ─────────────────────────────────
        const int totalCells   = m_size * m_size;
        const int numObstacles = static_cast<int>(m_density * totalCells);

        std::vector<int> indices(totalCells);
        std::iota(indices.begin(), indices.end(), 0);
        std::shuffle(indices.begin(), indices.end(), rng);

        for (int i = 0; i < numObstacles; ++i) {
            m_grid[indices[i] / m_size][indices[i] % m_size] = CELL_OBSTACLE;
        }

        // ── 3 & 4. Split and collect free cells ───────────────────────────
        const int midRow = m_size / 2;   // first row of bottom half

        std::vector<Position> bottomFree;  // start pool
        std::vector<Position> topFree;     // goal  pool

        for (int r = 0; r < m_size; ++r) {
            for (int c = 0; c < m_size; ++c) {
                if (m_grid[r][c] != CELL_FREE) continue;
                (r >= midRow ? bottomFree : topFree).push_back({r, c});
            }
        }

        if (static_cast<int>(bottomFree.size()) < m_numAgents)
            throw std::runtime_error(
                "Bottom half has fewer than " + std::to_string(m_numAgents) +
                " free cell(s). Reduce density or increase maze size.");

        if (static_cast<int>(topFree.size()) < m_numAgents)
            throw std::runtime_error(
                "Top half has fewer than " + std::to_string(m_numAgents) +
                " free cell(s). Reduce density or increase maze size.");

        // ── 5. Uniformly sample unique positions ──────────────────────────
        std::shuffle(bottomFree.begin(), bottomFree.end(), rng);
        std::shuffle(topFree.begin(),    topFree.end(),    rng);

        m_positions.starts.clear();
        m_positions.goals.clear();
        m_positions.starts.reserve(m_numAgents);
        m_positions.goals.reserve(m_numAgents);

        for (int a = 0; a < m_numAgents; ++a) {
            m_positions.starts.push_back(bottomFree[a]);
            m_positions.goals.push_back(topFree[a]);
        }

        m_generated = true;
    }

    // ─────────────────────────────────────────────────────────────────────────
    //  getMaze()
    //  ─────────
    //  Returns the 2-D grid as a  vector<vector<int>>.
    //      grid[row][col] == 0  →  free path
    //      grid[row][col] == 1  →  obstacle
    //
    //  The grid is a pure binary map; start/goal cells are NOT marked here.
    // ─────────────────────────────────────────────────────────────────────────
    std::vector<std::vector<int>> getMaze() const {
        checkGenerated("getMaze");
        return m_grid;
    }

    // ─────────────────────────────────────────────────────────────────────────
    //  getAgentPositions()
    //  ───────────────────
    //  Returns an AgentPositions struct with two parallel arrays:
    //      .starts[i]  →  start Position of agent i
    //      .goals[i]   →  goal  Position of agent i
    //
    //  Starts are drawn uniformly from the bottom half of the grid.
    //  Goals  are drawn uniformly from the top    half of the grid.
    //  All positions within each role are unique.
    // ─────────────────────────────────────────────────────────────────────────
    AgentPositions getAgentPositions() const {
        checkGenerated("getAgentPositions");
        return m_positions;
    }

    // ── Optional: pretty-print the maze with S/G overlay ─────────────────────
    void printMaze() const {
        checkGenerated("printMaze");

        std::cout << "Maze (" << m_size << "x" << m_size
                  << ")  [0=free, 1=obstacle]:\n";

        // overlay for display only — m_grid stays untouched
        std::vector<std::vector<char>> display(m_size,
                                               std::vector<char>(m_size));
        for (int r = 0; r < m_size; ++r)
            for (int c = 0; c < m_size; ++c)
                display[r][c] = (m_grid[r][c] == CELL_OBSTACLE) ? '#' : '.';

        for (auto& sp : m_positions.starts) display[sp.row][sp.col] = 'S';
        for (auto& gp : m_positions.goals)  display[gp.row][gp.col] = 'G';

        for (int r = 0; r < m_size; ++r) {
            std::cout << "  ";
            for (int c = 0; c < m_size; ++c)
                std::cout << ' ' << display[r][c];
            std::cout << '\n';
        }
        std::cout << '\n';
    }

private:
    // ── Check that generate() has been called ────────────────────────────────
    void checkGenerated(const char* caller) const {
        if (!m_generated)
            throw std::logic_error(
                std::string(caller) +
                "() called before generate(). Call generate() first.");
    }

    // ── Member data ──────────────────────────────────────────────────────────
    int      m_size;
    int      m_numAgents;
    double   m_density;
    unsigned m_seed;
    bool     m_generated;

    std::vector<std::vector<int>> m_grid;      // 2-D matrix: 0=free, 1=obstacle
    AgentPositions                m_positions; // starts[] and goals[]
};