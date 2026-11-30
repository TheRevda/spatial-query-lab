#include "grid.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <stdexcept>

namespace spatial {
namespace {
void position(double x, double y) {
    if (!std::isfinite(x) || !std::isfinite(y) || std::abs(x) > 1000000 || std::abs(y) > 1000000)
        throw std::invalid_argument("Coordinates must be finite and within +/-1,000,000.");
}
void query_input(double x, double y, double radius) {
    position(x, y);
    if (!std::isfinite(radius) || radius < 0 || radius > 2000000)
        throw std::invalid_argument("Radius must be finite and within [0,2,000,000].");
}
bool inside(const Point& point, double x, double y, double squared_radius) {
    const auto dx = point.x - x;
    const auto dy = point.y - y;
    return dx * dx + dy * dy <= squared_radius;
}
} // namespace

std::size_t CellHash::operator()(const Cell& cell) const noexcept {
    const auto a = std::hash<std::int64_t>{}(cell.x);
    const auto b = std::hash<std::int64_t>{}(cell.y);
    return a ^ (b + static_cast<std::size_t>(0x9e3779b9U) + (a << 6U) + (a >> 2U));
}

Grid::Grid(double size) : cell_size_(size) {
    if (!std::isfinite(size) || size < .01 || size > 1000000)
        throw std::invalid_argument("Cell size must be finite and within [0.01,1,000,000].");
}

Cell Grid::cell(double x, double y) const {
    return {static_cast<std::int64_t>(std::floor(x / cell_size_)), static_cast<std::int64_t>(std::floor(y / cell_size_))};
}

void Grid::upsert(Point point) {
    position(point.x, point.y);
    const auto next = cell(point.x, point.y);
    const auto found = points_.find(point.id);
    // Allocate the destination bucket before removing an existing membership.
    cells_[next].insert(point.id);
    if (found != points_.end()) {
        const auto previous = cell(found->second.x, found->second.y);
        if (!(previous == next)) {
            auto old = cells_.find(previous);
            old->second.erase(point.id);
            if (old->second.empty()) cells_.erase(old);
        }
        found->second = point;
    } else {
        points_.emplace(point.id, point);
    }
}

bool Grid::erase(Id id) {
    const auto found = points_.find(id);
    if (found == points_.end()) return false;
    auto bucket = cells_.find(cell(found->second.x, found->second.y));
    bucket->second.erase(id);
    if (bucket->second.empty()) cells_.erase(bucket);
    points_.erase(found);
    return true;
}

Query Grid::linear(double x, double y, double radius) const {
    query_input(x, y, radius);
    Query result;
    for (const auto& entry : points_) {
        ++result.candidates;
        if (inside(entry.second, x, y, radius * radius)) result.ids.push_back(entry.first);
    }
    std::sort(result.ids.begin(), result.ids.end());
    return result;
}

Query Grid::radius(double x, double y, double radius) const {
    query_input(x, y, radius);
    const auto minimum = cell(x - radius, y - radius);
    const auto maximum = cell(x + radius, y + radius);
    const long double count = static_cast<long double>(maximum.x - minimum.x + 1) * static_cast<long double>(maximum.y - minimum.y + 1);
    // A huge radius on a fine grid must not turn into billions of empty lookups.
    if (count > std::max<long double>(64, static_cast<long double>(points_.size()) * 4))
        return linear(x, y, radius);
    Query result;
    for (auto cx = minimum.x; cx <= maximum.x; ++cx) {
        for (auto cy = minimum.y; cy <= maximum.y; ++cy) {
            const auto bucket = cells_.find({cx, cy});
            if (bucket == cells_.end()) continue;
            for (const auto id : bucket->second) {
                ++result.candidates;
                if (inside(points_.at(id), x, y, radius * radius)) result.ids.push_back(id);
            }
        }
    }
    std::sort(result.ids.begin(), result.ids.end());
    return result;
}
} // namespace spatial
