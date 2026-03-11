#pragma once

#include <vector>
#include <random>
#include <stdexcept>
#include <iostream>
#include <algorithm>
#include <numeric>
#include <string>

// ─────────────────────────────────────────────────────────────────────────────
//  Grid cell constants
//  The grid is a plain 2-D matrix of int:
//      0  →  free path
//      1  →  obstacle
//  Start and goal positions are stored separately in MazeResult and are
//  NOT written into the grid, keeping the grid a clean binary map.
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
//  MazeResult
//  ─────────────────────────────────────────────────────────────────────────────
//  grid            : 2-D matrix of int  (0=free, 1=obstacle)
//                    accessed as  grid[row][col]
//  startPositions  : one Position per agent  (sampled from bottom half)
//  goalPositions   : one Position per agent  (sampled from top    half)
//  rows / cols     : grid dimensions
// ─────────────────────────────────────────────────────────────────────────────
struct MazeResult {
    std::vector<std::vector<int>> grid;   // pure binary map: 0=free, 1=obstacle

    std::vector<Position> startPositions; // size == numAgents
    std::vector<Position> goalPositions;  // size == numAgents

    int rows{0};
    int cols{0};

    // ── pretty-print (S/G overlay for readability, grid itself untouched) ────
    void print() const {
        std::cout << "Grid (" << rows << "x" << cols
                  << ")  [0=free, 1=obstacle]:\n";

        std::vector<std::vector<char>> display(rows, std::vector<char>(cols));
        for (int r = 0; r < rows; ++r)
            for (int c = 0; c < cols; ++c)
                display[r][c] = (grid[r][c] == CELL_OBSTACLE) ? '#' : '.';

        for (auto& sp : startPositions)
            if (sp.row >= 0) display[sp.row][sp.col] = 'S';
        for (auto& gp : goalPositions)
            if (gp.row >= 0) display[gp.row][gp.col] = 'G';

        for (int r = 0; r < rows; ++r) {
            std::cout << "  ";
            for (int c = 0; c < cols; ++c)
                std::cout << ' ' << display[r][c];
            std::cout << '\n';
        }
        std::cout << '\n';

        for (int a = 0; a < static_cast<int>(startPositions.size()); ++a) {
            std::cout << "  Agent " << a
                      << "  start=" << startPositions[a].toString()
                      << "  goal="  << goalPositions[a].toString() << '\n';
        }
        std::cout << '\n';
    }

    // ── raw numeric dump — shows the actual 0/1 values ───────────────────────
    void printRaw() const {
        std::cout << "Raw grid (" << rows << "x" << cols
                  << ")  [0=free, 1=obstacle]:\n";
        for (int r = 0; r < rows; ++r) {
            std::cout << "  ";
            for (int c = 0; c < cols; ++c)
                std::cout << grid[r][c] << ' ';
            std::cout << '\n';
        }
        std::cout << '\n';
    }
};

// ─────────────────────────────────────────────────────────────────────────────
//  MazeGenerator
//
//  Constructor parameters
//  ───────────────────────
//  size       : number of rows AND columns (square grid), must be >= 2
//  numAgents  : number of agents to place  (default 1)
//  density    : ratio  #obstacles / #total_cells  in [0,1]  (default 0.4)
//  seed       : RNG seed for full reproducibility
//
//  generate() algorithm
//  ─────────────────────
//  1. Create size x size grid, all 0 (free).
//  2. Shuffle all cell indices; mark the first floor(density * size^2) as 1.
//  3. Divide grid at midRow = size/2:
//       top    half : rows [0      .. midRow-1]  -> goal   candidates
//       bottom half : rows [midRow .. size-1  ]  -> start  candidates
//  4. Collect free (0) cells from each half into separate pools.
//  5. Shuffle pools; take first numAgents entries from each -> unique positions.
//  6. Return MazeResult  (grid stays 0/1 only; positions stored separately).
// ─────────────────────────────────────────────────────────────────────────────
class MazeGenerator {
public:
    explicit MazeGenerator(int      size,
                           int      numAgents = 1,
                           double   density   = 0.4,
                           unsigned seed      = 0)
        : m_size(size)
        , m_numAgents(numAgents)
        , m_density(density)
        , m_seed(seed)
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

    // ── Generate ─────────────────────────────────────────────────────────────
    MazeResult generate() const {
        std::mt19937 rng(m_seed);

        // ── 1. Initialise grid: every cell = 0 (free) ─────────────────────
        MazeResult result;
        result.rows = m_size;
        result.cols = m_size;
        result.grid.assign(m_size, std::vector<int>(m_size, CELL_FREE));

        // ── 2. Place obstacles (set to 1) ─────────────────────────────────
        const int totalCells   = m_size * m_size;
        const int numObstacles = static_cast<int>(m_density * totalCells);

        std::vector<int> indices(totalCells);
        std::iota(indices.begin(), indices.end(), 0);
        std::shuffle(indices.begin(), indices.end(), rng);

        for (int i = 0; i < numObstacles; ++i) {
            int r = indices[i] / m_size;
            int c = indices[i] % m_size;
            result.grid[r][c] = CELL_OBSTACLE;   // 1
        }

        // ── 3. Split grid into top / bottom halves ────────────────────────
        //  midRow is the first row that belongs to the bottom half.
        //  Odd size -> bottom half has one extra row.
        //  Example: size=5 -> midRow=2 -> top [0,1], bottom [2,3,4]
        const int midRow = m_size / 2;

        std::vector<Position> bottomFree;   // start candidates
        std::vector<Position> topFree;      // goal  candidates

        for (int r = 0; r < m_size; ++r) {
            for (int c = 0; c < m_size; ++c) {
                if (result.grid[r][c] != CELL_FREE) continue;
                if (r >= midRow)
                    bottomFree.push_back({r, c});
                else
                    topFree.push_back({r, c});
            }
        }

        // ── 4. Validate that enough free cells exist ───────────────────────
        if (static_cast<int>(bottomFree.size()) < m_numAgents)
            throw std::runtime_error(
                "Bottom half has fewer than " + std::to_string(m_numAgents) +
                " free cell(s) for agent start(s). "
                "Reduce density or increase maze size.");

        if (static_cast<int>(topFree.size()) < m_numAgents)
            throw std::runtime_error(
                "Top half has fewer than " + std::to_string(m_numAgents) +
                " free cell(s) for agent goal(s). "
                "Reduce density or increase maze size.");

        // ── 5. Uniformly sample unique positions ──────────────────────────
        std::shuffle(bottomFree.begin(), bottomFree.end(), rng);
        std::shuffle(topFree.begin(),    topFree.end(),    rng);

        result.startPositions.reserve(m_numAgents);
        result.goalPositions.reserve(m_numAgents);

        for (int a = 0; a < m_numAgents; ++a) {
            result.startPositions.push_back(bottomFree[a]);
            result.goalPositions.push_back(topFree[a]);
        }

        // grid stays pure 0/1 — start/goal are NOT written into the grid
        return result;
    }

private:
    int      m_size;
    int      m_numAgents;
    double   m_density;
    unsigned m_seed;
};