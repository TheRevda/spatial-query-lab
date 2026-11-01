#pragma once
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace spatial {
using Id = std::uint32_t;
struct Point { Id id; double x; double y; };
struct Query { std::vector<Id> ids; std::size_t candidates = 0; };
struct Cell {
    std::int64_t x;
    std::int64_t y;
    bool operator==(const Cell& other) const { return x == other.x && y == other.y; }
};
struct CellHash {
    std::size_t operator()(const Cell& cell) const noexcept;
};

// Single-threaded, ground-plane index. A successful upsert replaces an existing ID.
class Grid {
public:
    explicit Grid(double cell_size);
    void upsert(Point point);
    bool erase(Id id);
    Query radius(double x, double y, double radius) const;
    Query linear(double x, double y, double radius) const;
    std::size_t size() const { return points_.size(); }
private:
    Cell cell(double x, double y) const;
    double cell_size_;
    std::unordered_map<Id, Point> points_;
    std::unordered_map<Cell, std::unordered_set<Id>, CellHash> cells_;
};
} // namespace spatial
