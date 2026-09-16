#include "lob/order_book.hpp"

#include <chrono>
#include <cstdint>
#include <iostream>
#include <string>

namespace {

struct Stats {
    double avg_ns{0};
    double min_ns{0};
    double max_ns{0};
};

Stats run_match_bench(std::uint64_t iterations) {
    lob::OrderBook book;

    // Seed a thin book so each iteration crosses the spread.
    book.add_order(lob::Side::Sell, 100, iterations);

    double min_ns = 1e300;
    double max_ns = 0;
    double total_ns = 0;

    for (std::uint64_t i = 0; i < iterations; ++i) {
        const auto start = std::chrono::steady_clock::now();
        auto trades = book.add_order(lob::Side::Buy, 100, 1);
        const auto end = std::chrono::steady_clock::now();

        const double ns =
            std::chrono::duration<double, std::nano>(end - start).count();
        total_ns += ns;
        if (ns < min_ns) {
            min_ns = ns;
        }
        if (ns > max_ns) {
            max_ns = ns;
        }

        if (trades.size() != 1 || trades[0].quantity != 1) {
            std::cerr << "unexpected match result at iteration " << i << "\n";
            std::exit(1);
        }
    }

    return Stats{total_ns / static_cast<double>(iterations), min_ns, max_ns};
}

}  // namespace

int main(int argc, char** argv) {
    std::uint64_t iterations = 100000;
    if (argc > 1) {
        iterations = std::stoull(argv[1]);
    }

    // Warmup
    (void)run_match_bench(1000);

    const Stats stats = run_match_bench(iterations);
    std::cout << "match_latency iterations=" << iterations
              << " avg_ns=" << stats.avg_ns
              << " min_ns=" << stats.min_ns
              << " max_ns=" << stats.max_ns << "\n";
    return 0;
}
