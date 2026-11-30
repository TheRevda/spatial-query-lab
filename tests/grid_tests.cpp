#include "grid.hpp"
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>

void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}

int main() {
    try {
        spatial::Grid grid(10);
        grid.upsert({1, -10, -10});
        grid.upsert({2, 0, 0});
        grid.upsert({3, 3, 4});
        require(grid.radius(0, 0, 5).ids == std::vector<spatial::Id>({2, 3}), "Circle edge is inclusive.");
        require(grid.radius(0, 0, 0).ids == std::vector<spatial::Id>({2}), "Zero radius matches an exact point.");
        grid.upsert({2, -10, -10});
        require(grid.size() == 3, "Upsert must not duplicate an ID.");
        require(grid.radius(0, 0, 0).ids.empty(), "Moving across cells must remove old membership.");
        require(grid.erase(2) && !grid.erase(2), "Erase should report whether an ID existed.");
        require(grid.radius(-10, -10, 0).ids == std::vector<spatial::Id>({1}), "Negative cell coordinates must work.");
        bool rejected = false;
        try { grid.upsert({1, std::numeric_limits<double>::quiet_NaN(), 0}); } catch (const std::invalid_argument&) { rejected = true; }
        require(rejected && grid.radius(-10, -10, 0).ids.size() == 1, "Invalid updates must leave existing data intact.");
        rejected = false;
        try { grid.radius(0, 0, -1); } catch (const std::invalid_argument&) { rejected = true; }
        require(rejected, "Negative radii must be rejected.");
        spatial::Grid fine(.01);
        fine.upsert({1, 0, 0});
        require(fine.radius(0, 0, 2000000).ids.size() == 1, "Huge queries must fall back without iterating empty cells.");
        spatial::Grid randomized(23);
        std::mt19937 random(42);
        std::uniform_real_distribution<double> coordinate(-500, 500);
        for (spatial::Id i = 0; i < 2000; ++i) randomized.upsert({i, coordinate(random), coordinate(random)});
        for (unsigned i = 0; i < 300; ++i) {
            const auto x = coordinate(random), y = coordinate(random);
            const double radius = static_cast<double>(i % 101);
            require(randomized.radius(x, y, radius).ids == randomized.linear(x, y, radius).ids, "Randomized query disagrees with reference.");
        }
        for (spatial::Id i = 0; i < 1000; ++i) randomized.upsert({i, coordinate(random), coordinate(random)});
        for (spatial::Id i = 0; i < 100; ++i) randomized.erase(i);
        for (unsigned i = 0; i < 100; ++i) {
            const auto x = coordinate(random), y = coordinate(random);
            require(randomized.radius(x, y, 45).ids == randomized.linear(x, y, 45).ids, "Updated index disagrees with reference.");
        }
        std::cout << "PASS: boundaries, negative cells, updates, removal, invalid inputs, fallback and 400 reference comparisons\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
