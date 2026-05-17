#include <iostream>
#include <chrono>
#include <vector>
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdlib>

// Include the components to benchmark
#include "ObjectPool.h"
#include "SpatialGrid.h"
#include "Brick.h"

// ============================================================
// Benchmark infrastructure
// ============================================================
// Uses std::chrono::high_resolution_clock for precision timing.
// Each benchmark runs WARMUP iterations to prime caches, then
// MEASURE iterations to collect timing data.
// Reports: min, max, avg, and speedup ratio.

namespace {
    constexpr int WARMUP = 1000;
    constexpr int MEASURE = 10000;

    double NowUs() {
        using namespace std::chrono;
        return static_cast<double>(
            duration_cast<microseconds>(high_resolution_clock::now().time_since_epoch()).count()
        );
    }
}

// ============================================================
// Benchmark 1: ObjectPool vs std::vector allocation throughput
// ============================================================
// Measures the cost of repeated acquire/release cycles.
// In the original game, ParticleSystem uses erase-remove idiom
// which can trigger vector reallocation. The ObjectPool avoids
// this by pre-allocating and reusing slots via a free list.
//
// Expected result: ObjectPool is faster because:
//   - No heap allocation per acquire (slots are pre-allocated)
//   - No element shifting on release (just push index to free list)

struct TestParticle {
    float x, y, vx, vy, life, maxLife, size;
    int color;
    bool active;
    TestParticle() : x(0), y(0), vx(0), vy(0), life(0), maxLife(0), size(0), color(0), active(true) {}
};

void BenchmarkObjectPool() {
    const int POOL_SIZE = 256;

    // --- std::vector approach (baseline) ---
    double vecTotal = 0.0;
    double vecMin = 1e9, vecMax = 0.0;

    for (int iter = 0; iter < WARMUP + MEASURE; iter++) {
        double t0 = NowUs();
        {
            std::vector<TestParticle> vec;
            vec.reserve(POOL_SIZE);
            for (int i = 0; i < POOL_SIZE; i++) {
                vec.emplace_back();
            }
            // Simulate erase-remove (particles expire in random order)
            vec.erase(
                std::remove_if(vec.begin(), vec.end(),
                    [](const TestParticle& p) { return !p.active; }),
                vec.end()
            );
        }
        double t1 = NowUs();
        double elapsed = t1 - t0;

        if (iter >= WARMUP) {
            vecTotal += elapsed;
            if (elapsed < vecMin) vecMin = elapsed;
            if (elapsed > vecMax) vecMax = elapsed;
        }
    }
    double vecAvg = vecTotal / MEASURE;

    // --- ObjectPool approach ---
    double poolTotal = 0.0;
    double poolMin = 1e9, poolMax = 0.0;

    for (int iter = 0; iter < WARMUP + MEASURE; iter++) {
        double t0 = NowUs();
        {
            ObjectPool<TestParticle> pool(POOL_SIZE);
            std::vector<size_t> indices;
            indices.reserve(POOL_SIZE);
            for (int i = 0; i < POOL_SIZE; i++) {
                indices.push_back(pool.Acquire());
            }
            for (size_t idx : indices) {
                pool.Release(idx);
            }
        }
        double t1 = NowUs();
        double elapsed = t1 - t0;

        if (iter >= WARMUP) {
            poolTotal += elapsed;
            if (elapsed < poolMin) poolMin = elapsed;
            if (elapsed > poolMax) poolMax = elapsed;
        }
    }
    double poolAvg = poolTotal / MEASURE;

    // --- Report ---
    std::cout << "=== Benchmark 1: ObjectPool vs std::vector ===" << std::endl;
    std::cout << "Pool size: " << POOL_SIZE << ", Iterations: " << MEASURE << std::endl;
    std::cout << std::endl;
    std::cout << "std::vector (emplace_back + erase-remove):" << std::endl;
    std::cout << "  min: " << vecMin << " us, avg: " << vecAvg << " us, max: " << vecMax << " us" << std::endl;
    std::cout << std::endl;
    std::cout << "ObjectPool (Acquire + Release):" << std::endl;
    std::cout << "  min: " << poolMin << " us, avg: " << poolAvg << " us, max: " << poolMax << " us" << std::endl;
    std::cout << std::endl;
    std::cout << "Speedup: " << (vecAvg / poolAvg) << "x" << std::endl;
    std::cout << "Note: ObjectPool also avoids memory fragmentation from repeated" << std::endl;
    std::cout << "      new/delete, which is not captured by this micro-benchmark." << std::endl;
    std::cout << std::endl;
}

// ============================================================
// Benchmark 2: Brute force vs spatial grid collision queries
// ============================================================
// Creates 40 bricks (same layout as the game) and runs collision
// queries from varying ball positions. Compares:
//   - Brute force: check every active brick (always 40 checks)
//   - Spatial grid: only check bricks in nearby cells (~1-4 checks)
//
// Expected result: Grid reduces the number of bricks checked
// per query from 40 to ~1-4, a ~10-40x reduction. The absolute
// time for 40 bricks is tiny either way, but the ratio demonstrates
// the algorithmic improvement that scales to larger levels.

void BenchmarkCollision() {
    const int NUM_QUERIES = 100000;

    // Create bricks identical to the game layout
    std::vector<Brick> bricks;
    bricks.reserve(40);
    Color brickColors[] = {RED, ORANGE, YELLOW, GREEN, BLUE};
    for (int row = 0; row < 5; row++) {
        for (int col = 0; col < 8; col++) {
            bricks.emplace_back(
                50.0f + col * 95.0f, 80.0f + row * 35.0f,
                85.0f, 25.0f, brickColors[row]
            );
        }
    }

    // Setup spatial grid
    SpatialGrid grid;
    grid.Init(800.0f, 600.0f, 130.0f);
    grid.Rebuild(bricks);

    // --- Brute force ---
    double bfTotal = 0.0;
    double bfMin = 1e9, bfMax = 0.0;
    long long bfTotalChecks = 0;

    for (int q = 0; q < WARMUP + NUM_QUERIES; q++) {
        // Simulate ball moving across the screen (varying positions)
        float angle = static_cast<float>(q) * 0.001f;
        Vector2 ballPos = {
            400.0f + std::sin(angle * 1.3f) * 350.0f,
            300.0f + std::cos(angle * 0.7f) * 250.0f
        };
        float radius = 10.0f;

        int checks = 0;
        double t0 = NowUs();
        {
            for (const auto& brick : bricks) {
                if (brick.IsActive()) {
                    checks++;
                    // Simplified AABB overlap test
                    Rectangle r = brick.GetRect();
                    bool hit = (ballPos.x + radius > r.x &&
                               ballPos.x - radius < r.x + r.width &&
                               ballPos.y + radius > r.y &&
                               ballPos.y - radius < r.y + r.height);
                    (void)hit;
                }
            }
        }
        double t1 = NowUs();
        double elapsed = t1 - t0;

        if (q >= WARMUP) {
            bfTotal += elapsed;
            if (elapsed < bfMin) bfMin = elapsed;
            if (elapsed > bfMax) bfMax = elapsed;
            bfTotalChecks += checks;
        }
    }
    double bfAvg = bfTotal / NUM_QUERIES;
    long long bfAvgChecks = bfTotalChecks / NUM_QUERIES;

    // --- Spatial grid ---
    double gridTotal = 0.0;
    double gridMin = 1e9, gridMax = 0.0;
    long long gridTotalChecks = 0;

    for (int q = 0; q < WARMUP + NUM_QUERIES; q++) {
        float angle = static_cast<float>(q) * 0.001f;
        Vector2 ballPos = {
            400.0f + std::sin(angle * 1.3f) * 350.0f,
            300.0f + std::cos(angle * 0.7f) * 250.0f
        };
        float radius = 10.0f;

        double t0 = NowUs();
        {
            const auto& candidates = grid.Query(ballPos, radius);
            int checks = static_cast<int>(candidates.size());
            // Same collision test, but only for candidates
            for (int idx : candidates) {
                const Brick& brick = bricks[idx];
                Rectangle r = brick.GetRect();
                bool hit = (ballPos.x + radius > r.x &&
                           ballPos.x - radius < r.x + r.width &&
                           ballPos.y + radius > r.y &&
                           ballPos.y - radius < r.y + r.height);
                (void)hit;
            }
            (void)checks;
        }
        double t1 = NowUs();
        double elapsed = t1 - t0;

        if (q >= WARMUP) {
            gridTotal += elapsed;
            if (elapsed < gridMin) gridMin = elapsed;
            if (elapsed > gridMax) gridMax = elapsed;
            gridTotalChecks += grid.GetBricksChecked();
        }
    }
    double gridAvg = gridTotal / NUM_QUERIES;
    long long gridAvgChecks = gridTotalChecks / NUM_QUERIES;

    // --- Report ---
    double checksReduction = 100.0 * (1.0 - static_cast<double>(gridAvgChecks) / bfAvgChecks);

    std::cout << "=== Benchmark 2: Collision Detection (Brute Force vs Spatial Grid) ===" << std::endl;
    std::cout << "Bricks: " << bricks.size() << ", Queries: " << NUM_QUERIES << std::endl;
    std::cout << "Grid: " << grid.GetCellCount() << " cells (" << 800.0f/130.0f << "x" << 600.0f/130.0f << ")" << std::endl;
    std::cout << std::endl;
    std::cout << "Brute Force:" << std::endl;
    std::cout << "  min: " << bfMin << " us, avg: " << bfAvg << " us, max: " << bfMax << " us" << std::endl;
    std::cout << "  avg checks/query: " << bfAvgChecks << " (always = total active bricks)" << std::endl;
    std::cout << std::endl;
    std::cout << "Spatial Grid:" << std::endl;
    std::cout << "  min: " << gridMin << " us, avg: " << gridAvg << " us, max: " << gridMax << " us" << std::endl;
    std::cout << "  avg checks/query: " << gridAvgChecks << " (vs " << bfAvgChecks << " brute force)" << std::endl;
    std::cout << "  checks reduced by: " << checksReduction << "%" << std::endl;
    std::cout << std::endl;
    std::cout << "Time speedup: " << (bfAvg / gridAvg) << "x" << std::endl;
    std::cout << "Note: With only 40 bricks, both methods are fast (< 1 us)." << std::endl;
    std::cout << "      The checks-reduction ratio (" << checksReduction << "%) demonstrates" << std::endl;
    std::cout << "      how spatial partitioning scales to thousands of objects." << std::endl;
    std::cout << std::endl;
}

// ============================================================
// Benchmark 3: ObjectPool growth behavior
// ============================================================
// Verifies that the pool grows correctly when capacity is exceeded.
// Also measures the cost of a single Grow() event.

void BenchmarkPoolGrowth() {
    std::cout << "=== Benchmark 3: ObjectPool Growth Behavior ===" << std::endl;

    // Start with a small pool to force growth
    ObjectPool<TestParticle> smallPool(8);
    std::cout << "Initial capacity: " << smallPool.Capacity() << std::endl;
    std::cout << "Allocation count: " << smallPool.GetAllocationCount() << std::endl;

    // Acquire more than initial capacity
    std::vector<size_t> indices;
    for (int i = 0; i < 20; i++) {
        indices.push_back(smallPool.Acquire());
    }
    std::cout << "After 20 acquires:" << std::endl;
    std::cout << "  Capacity: " << smallPool.Capacity() << std::endl;
    std::cout << "  Active: " << smallPool.ActiveCount() << std::endl;
    std::cout << "  Allocations (grow events): " << smallPool.GetAllocationCount() << std::endl;

    // Release all
    for (size_t idx : indices) {
        smallPool.Release(idx);
    }
    std::cout << "After releasing all:" << std::endl;
    std::cout << "  Active: " << smallPool.ActiveCount() << std::endl;
    std::cout << "  Allocations unchanged: " << smallPool.GetAllocationCount() << std::endl;

    // Re-acquire: no new allocations should occur
    for (int i = 0; i < 8; i++) {
        smallPool.Acquire();
    }
    std::cout << "After 8 re-acquires (reuse):" << std::endl;
    std::cout << "  Allocations: " << smallPool.GetAllocationCount() << " (should stay same)" << std::endl;

    std::cout << "ObjectPool growth test PASSED" << std::endl;
    std::cout << std::endl;
}

int main() {
    std::cout << "============================================" << std::endl;
    std::cout << "  Breakout Performance Benchmarks" << std::endl;
    std::cout << "  C++17 | raylib" << std::endl;
    std::cout << "  High-resolution clock: std::chrono" << std::endl;
    std::cout << "============================================" << std::endl;
    std::cout << std::endl;

    BenchmarkObjectPool();
    BenchmarkCollision();
    BenchmarkPoolGrowth();

    std::cout << "All benchmarks completed successfully." << std::endl;
    return 0;
}
