#include "MazeGenerator.hpp"
#include <iostream>

// Helper: print a raw 0/1 grid
void printRawGrid(const std::vector<std::vector<int>>& grid) {
    std::cout << "  Raw grid [0=free, 1=obstacle]:\n";
    for (auto& row : grid) {
        std::cout << "    ";
        for (int v : row) std::cout << v << ' ';
        std::cout << '\n';
    }
    std::cout << '\n';
}

int main() {
    // ── Example 1: 1 agent ────────────────────────────────────────────────
    std::cout << "=== Example 1: 8x8, 1 agent, density=0.40, seed=42 ===\n\n";
    {
        MazeGenerator gen(8, 1, 0.40, 42);
        gen.generate();

        // ① getMaze() — pure 2-D int matrix
        auto grid = gen.getMaze();
        printRawGrid(grid);

        // ② getAgentPositions() — starts[] and goals[]
        auto pos = gen.getAgentPositions();
        pos.print();

        // Visual overlay (optional helper)
        gen.printMaze();
    }

    // ── Example 2: 3 agents ───────────────────────────────────────────────
    std::cout << "=== Example 2: 10x10, 3 agents, density=0.30, seed=7 ===\n\n";
    {
        MazeGenerator gen(10, 3, 0.30, 7);
        gen.generate();

        auto grid = gen.getMaze();
        printRawGrid(grid);

        auto pos = gen.getAgentPositions();
        pos.print();

        gen.printMaze();
    }

    // ── Example 3: direct element access ─────────────────────────────────
    std::cout << "=== Example 3: direct element access, 6x6, 2 agents ===\n\n";
    {
        MazeGenerator gen(6, 2, 0.35, 99);
        gen.generate();

        auto grid = gen.getMaze();
        auto pos  = gen.getAgentPositions();

        std::cout << "  grid[0][0] = " << grid[0][0] << "\n\n";

        for (int a = 0; a < static_cast<int>(pos.starts.size()); ++a) {
            std::cout << "  Agent " << a
                      << "  start=" << pos.starts[a].toString()
                      << "  goal="  << pos.goals[a].toString()  << '\n';
            // Confirm grid values at these positions are still 0 (not mutated)
            std::cout << "    grid at start = " << grid[pos.starts[a].row][pos.starts[a].col] << '\n';
            std::cout << "    grid at goal  = " << grid[pos.goals[a].row ][pos.goals[a].col ] << '\n';
        }
        std::cout << '\n';
    }

    return 0;
}