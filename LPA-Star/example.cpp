#include "MazeGenerator.hpp"
#include <iostream>

int main() {
    // ── Example 1: defaults (1 agent, density 0.4) ────────────────────────
    std::cout << "=== Example 1: 8x8, 1 agent, density=0.40, seed=42 ===\n\n";
    {
        MazeGenerator gen(60, 3, 0.40, 42);
        MazeResult r = gen.generate();
        r.print();
        r.printRaw();
    }

    // ── Example 2: 3 agents ───────────────────────────────────────────────
    std::cout << "=== Example 2: 10x10, 3 agents, density=0.30, seed=7 ===\n\n";
    {
        MazeGenerator gen(10, 3, 0.30, 7);
        MazeResult r = gen.generate();
        r.print();
        r.printRaw();
    }

    // ── Example 3: access grid values directly ────────────────────────────
    std::cout << "=== Example 3: direct access, 6x6, 2 agents, seed=99 ===\n\n";
    {
        MazeGenerator gen(6, 2, 0.35, 99);
        MazeResult r = gen.generate();

        // Access a cell
        std::cout << "  grid[0][0] = " << r.grid[0][0]
                  << "  (0=free, 1=obstacle)\n\n";

        for (int a = 0; a < static_cast<int>(r.startPositions.size()); ++a) {
            std::cout << "  Agent " << a
                      << "  start=" << r.startPositions[a].toString()
                      << "  goal="  << r.goalPositions[a].toString()  << '\n';
            // Confirm the underlying grid values are still 0 (not 2 or 3)
            std::cout << "    grid value at start = "
                      << r.grid[r.startPositions[a].row][r.startPositions[a].col]
                      << "  (0=free)\n";
            std::cout << "    grid value at goal  = "
                      << r.grid[r.goalPositions[a].row][r.goalPositions[a].col]
                      << "  (0=free)\n";
        }
        std::cout << '\n';
        r.printRaw();
    }

    return 0;
}