/**
 * demo.cpp
 * Главный файл демонстраций.
 *
 * Запускает последовательно:
 *   1. Обзор параметров BloomFilter при разных eps.
 *   2. Демонстрацию Counting Bloom Filter (add / remove).
 *   3. Сценарий "фильтр перед дорогим хранилищем".
 */

#include <iostream>
#include <iomanip>
#include <string>
#include <vector>

#include "src/bloom_filter.hpp"
#include "src/counting_bloom.hpp"
#include "src/demo_app.hpp"

// ----------------------------------------------------------------
// Раздел 1: Параметры фильтра
// ----------------------------------------------------------------

static void demo_parameters() {
    std::cout << "\n";
    std::cout << "╔══════════════════════════════════════════════════════╗\n";
    std::cout << "║   Раздел 1: Параметры BloomFilter(n, eps)           ║\n";
    std::cout << "╚══════════════════════════════════════════════════════╝\n\n";

    std::cout << "Формулы:\n"
              << "  m = -n * ln(eps) / (ln 2)^2\n"
              << "  k = round((m / n) * ln 2)\n"
              << "  p = (1 - e^{-k*n/m})^k\n\n";

    std::cout << std::left
        << std::setw(10) << "eps"
        << std::setw(12) << "m (bits)"
        << std::setw(10) << "m (KB)"
        << std::setw(8)  << "k"
        << std::setw(16) << "FP теор."
        << "\n";
    std::cout << std::string(56, '-') << "\n";

    std::vector<double> eps_list = {0.1, 0.05, 0.01, 0.005, 0.001, 0.0001};
    constexpr size_t N = 100'000;

    for (double eps : eps_list) {
        BloomFilter bf(N, eps);
        std::cout << std::fixed
            << std::setw(10) << std::setprecision(4) << eps
            << std::setw(12) << bf.m()
            << std::setw(10) << std::setprecision(2) << bf.m() / 8.0 / 1024.0
            << std::setw(8)  << bf.k()
            << std::setw(16) << std::setprecision(8)
                             << bf.false_positive_probability(N)
            << "\n";
    }
}

// ----------------------------------------------------------------
// Раздел 2: Counting Bloom Filter
// ----------------------------------------------------------------

static void demo_counting() {
    std::cout << "\n";
    std::cout << "╔══════════════════════════════════════════════════════╗\n";
    std::cout << "║   Раздел 2: Counting Bloom Filter — add / remove    ║\n";
    std::cout << "╚══════════════════════════════════════════════════════╝\n\n";

    CountingBloomFilter cbf(1000, 0.01);

    std::vector<std::string> keys = {"alice", "bob", "charlie", "dave", "eve"};

    std::cout << "Добавляем ключи: alice, bob, charlie, dave, eve\n";
    for (const auto& k : keys) cbf.add(k);

    std::cout << "contains(alice)   = " << (cbf.contains("alice")   ? "true" : "false") << "\n";
    std::cout << "contains(mallory) = " << (cbf.contains("mallory") ? "true" : "false") << "\n\n";

    std::cout << "Удаляем alice...\n";
    cbf.remove("alice");
    std::cout << "contains(alice) после remove = "
              << (cbf.contains("alice") ? "true" : "false") << "\n";
    std::cout << "contains(bob)   после remove = "
              << (cbf.contains("bob")   ? "true" : "false") << "\n\n";

    std::cout << "Попытка удалить mallory (не добавлялся):\n";
    bool ok = cbf.remove("mallory");
    std::cout << "  remove(mallory) вернул: " << (ok ? "true" : "false (защита)") << "\n";

    std::cout << "\nПроблемы Counting Bloom Filter:\n";
    std::cout << "  1. Переполнение счётчика (4 бит → max=15):\n"
              << "     при > 15 вставок одного слота счётчик насыщается,\n"
              << "     последующее remove не восстановит 0 => FP навсегда.\n";
    std::cout << "  2. Удаление не добавлявшегося ключа портит счётчики\n"
              << "     других элементов => false negative для них.\n";
    std::cout << "  3. Память: ~4x по сравнению с классическим фильтром\n"
              << "     при 4-битных счётчиках.\n";

    cbf.print_stats();
}

// ----------------------------------------------------------------
// main
// ----------------------------------------------------------------

int main() {
    std::cout << "╔══════════════════════════════════════════════════════╗\n";
    std::cout << "║              Bloom Filter — Демонстрация            ║\n";
    std::cout << "╚══════════════════════════════════════════════════════╝\n";

    demo_parameters();
    demo_counting();
    run_demo_app();

    std::cout << "\n[Demo завершена]\n";
    return 0;
}