#include "grid.hpp"
#include <charconv>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string_view>
#include <vector>

std::uint32_t argument(const char* text, std::uint32_t minimum, std::uint32_t maximum) {
    const std::string_view value(text);
    std::uint32_t result = 0;
    const auto parsed = std::from_chars(value.data(), value.data() + value.size(), result);
    if (parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size() || result < minimum || result > maximum)
        throw std::invalid_argument("Argument is not an integer in the allowed range.");
    return result;
}

int main(int argc, char** argv) {
    try {
        if (argc != 1 && argc != 4) throw std::invalid_argument("Usage: spatial-bench [entities(1..200000) queries(1..5000) seed(0..1000000)]");
        const auto entities = argc == 4 ? argument(argv[1], 1, 200000) : 10000U;
        const auto queries = argc == 4 ? argument(argv[2], 1, 5000) : 300U;
        const auto seed = argc == 4 ? argument(argv[3], 0, 1000000) : 42U;
        std::mt19937 random(seed);
        std::uniform_real_distribution<double> coordinate(-1000., 1000.);
        spatial::Grid grid(50);
        for (std::uint32_t i = 0; i < entities; ++i) grid.upsert({i, coordinate(random), coordinate(random)});
        std::vector<spatial::Point> centers;
        for (std::uint32_t i = 0; i < queries; ++i) centers.push_back({i, coordinate(random), coordinate(random)});
        // Correctness checks deliberately live outside the timing blocks.
        for (const auto& center : centers) {
            if (grid.radius(center.x, center.y, 50).ids != grid.linear(center.x, center.y, 50).ids)
                throw std::runtime_error("Grid disagrees with the reference scan.");
        }
        std::cout << "algorithm,entities,queries,seed,candidates,elapsed_ms,checksum\n" << std::fixed << std::setprecision(3);
        for (const bool accelerated : {false, true}) {
            std::uint64_t checksum = 0;
            std::uint64_t candidates = 0;
            const auto begin = std::chrono::steady_clock::now();
            for (const auto& center : centers) {
                const auto result = accelerated ? grid.radius(center.x, center.y, 50) : grid.linear(center.x, center.y, 50);
                candidates += result.candidates;
                for (const auto id : result.ids) checksum += static_cast<std::uint64_t>(id) + center.id;
            }
            const double milliseconds = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begin).count();
            std::cout << (accelerated ? "grid" : "linear") << ',' << entities << ',' << queries << ',' << seed << ',' << candidates << ',' << milliseconds << ',' << checksum << '\n';
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "error: " << error.what() << '\n';
        return 2;
    }
}
