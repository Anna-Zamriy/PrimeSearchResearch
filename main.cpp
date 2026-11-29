#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <future>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <vector>

using Number = std::uint64_t;
using Primes = std::vector<Number>;

bool isPrime(Number n) {
    if (n < 2) {
        return false;
    }
    if (n == 2) {
        return true;
    }
    if (n % 2 == 0) {
        return false;
    }
    for (Number d = 3; d <= n / d; d += 2) {
        if (n % d == 0) {
            return false;
        }
    }
    return true;
}

Primes sequential(Number L, Number U) {
    Primes result;
    for (Number n = L; n < U; ++n) {
        if (isPrime(n)) {
            result.push_back(n);
        }
    }
    return result;
}

Primes parallel(Number L, Number U, unsigned N) {
    if (!N || U < L) {
        throw std::invalid_argument("Invalid range or tasks");
    }

    const Number q = (U - L) / N;
    std::vector<std::future<Primes>> futures;

    for (unsigned i = 0; i < N; ++i) {
        const Number begin = L + i * q;
        const Number end = (i == N - 1) ? U : L + (i + 1) * q;
        futures.push_back(std::async(std::launch::async, sequential, begin, end));
    }

    Primes result;
    for (auto& f : futures) {
        auto local = f.get();
        result.insert(result.end(), local.begin(), local.end());
    }
    return result;
}

double median(std::vector<double> x) {
    std::sort(x.begin(), x.end());
    return x[x.size() / 2];
}

int main() try {
    using Clock = std::chrono::steady_clock;

    const std::array<Number, 3> bounds{ 100001, 500001, 1000001 };
    const std::array<std::size_t, 3> counts{ 9592, 41538, 78498 };
    const std::array<unsigned, 5> tasks{ 1, 2, 4, 8, 16 };
    constexpr int repeats = 7;

    if (sequential(0, 12) != Primes{ 2, 3, 5, 7, 11 } ||
        parallel(0, 12, 5) != sequential(0, 12) ||
        !parallel(4, 4, 2).empty() ||
        parallel(2, 5, 16) != Primes{ 2, 3 }) {
        throw std::runtime_error("Self-test failed");
    }

    std::cout << "Self-tests: PASS\nLogical concurrency hint: "
        << std::thread::hardware_concurrency() << '\n';

    std::ofstream raw("measurements.csv"), summary("summary.csv");
    if (!raw || !summary) {
        throw std::runtime_error("Cannot write CSV");
    }

    raw << "upper_exclusive,tasks,repeat,time_ms,prime_count,check\n";
    summary << "upper_exclusive,tasks,median_ms,min_ms,max_ms,speedup,efficiency_pct,prime_count\n";

    raw << std::fixed << std::setprecision(6);
    summary << std::fixed << std::setprecision(6);
    std::cout << std::fixed << std::setprecision(3);

    for (size_t b = 0; b < bounds.size(); ++b) {
        const auto U = bounds[b];
        const auto reference = sequential(2, U);
        if (reference.size() != counts[b]) {
            throw std::runtime_error("Reference count mismatch");
        }

        for (auto n : tasks) {
            const auto warm = (n == 1) ? sequential(2, U) : parallel(2, U, n);
            if (warm != reference) {
                throw std::runtime_error("Warmup mismatch");
            }
        }

        std::array<std::vector<double>, 5> times;
        for (int r = 0; r < repeats; ++r) {
            for (size_t k = 0; k < tasks.size(); ++k) {
                const size_t j = (k + r) % tasks.size();
                const auto n = tasks[j];

                const auto start = Clock::now();
                const auto result = (n == 1) ? sequential(2, U) : parallel(2, U, n);
                const auto stop = Clock::now();

                const double ms = std::chrono::duration<double, std::milli>(stop - start).count();
                if (result != reference) {
                    throw std::runtime_error("Result mismatch");
                }

                times[j].push_back(ms);
                raw << U << ',' << n << ',' << r + 1 << ',' << ms << ',' << result.size() << ",PASS\n";
            }
        }

        const double base = median(times[0]);
        std::cout << "\nRange [2," << U << ") | primes: " << reference.size() << " | 7 runs\n"
            << "Tasks  Median(ms)  Speedup  Efficiency(%)\n";

        for (size_t j = 0; j < tasks.size(); ++j) {
            const double m = median(times[j]);
            const double s = base / m;
            const double e = 100 * s / tasks[j];

            summary << U << ',' << tasks[j] << ',' << m << ','
                << *std::min_element(times[j].begin(), times[j].end()) << ','
                << *std::max_element(times[j].begin(), times[j].end()) << ','
                << s << ',' << e << ',' << reference.size() << '\n';

            std::cout << std::setw(5) << tasks[j]
                << std::setw(12) << m
                << std::setw(9) << s
                << std::setw(15) << e << '\n';
        }
    }

    std::cout << "ALL CHECKS PASSED\nSaved measurements.csv and summary.csv\n";
    return 0;
}
catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}