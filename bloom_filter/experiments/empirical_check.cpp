/**
 * empirical_check.cpp
 * Этап 4: Эмпирическая проверка частоты ложных срабатываний.
 *
 * Алгоритм:
 *  1. Генерируем n = 100 000 уникальных строк, добавляем в BloomFilter.
 *  2. Генерируем 1 000 000 заведомо отсутствующих ключей.
 *  3. Считаем долю contains == true среди отсутствующих.
 *  4. Сравниваем с теоретической формулой p = (1 - e^{-kn/m})^k.
 *  5. Повторяем для eps ∈ {0.01, 0.001, 0.0001}.
 */

#include <cmath>
#include <iostream>
#include <iomanip>
#include <string>
#include <unordered_set>
#include <vector>
#include <random>
#include <chrono>

#include "../src/bloom_filter.hpp"

// ----------------------------------------------------------------
// Генератор уникальных строк
// ----------------------------------------------------------------

static std::string random_key(std::mt19937_64& rng) {
    // Используем 64-битное число как ключ — гарантирует уникальность
    return "k_" + std::to_string(rng());
}

// ----------------------------------------------------------------
// Один прогон для заданного eps
// ----------------------------------------------------------------

struct EmpiricalResult {
    double eps_target;
    size_t m;
    size_t k;
    double fp_theoretical;
    double fp_empirical;
    double relative_error_pct;
    double time_ms;
};

static EmpiricalResult run_experiment(double eps,
                                      size_t n_stored  = 100'000,
                                      size_t n_probes  = 1'000'000)
{
    BloomFilter bf(n_stored, eps);

    // --- Заполнение ---
    std::mt19937_64 rng_fill(12345);
    std::unordered_set<std::string> inserted;
    inserted.reserve(n_stored);

    while (inserted.size() < n_stored) {
        auto key = random_key(rng_fill);
        if (inserted.insert(key).second)
            bf.add(key);
    }

    // --- Измерение FP ---
    auto t_start = std::chrono::high_resolution_clock::now();

    std::mt19937_64 rng_probe(99999); // другой seed!
    size_t fp_count = 0;

    for (size_t i = 0; i < n_probes; ++i) {
        // Ключи вида "absent_<число>" — гарантированно не в inserted
        std::string absent_key = "absent_" + std::to_string(rng_probe());
        if (bf.contains(absent_key))
            ++fp_count;
    }

    auto t_end = std::chrono::high_resolution_clock::now();
    double time_ms = std::chrono::duration<double, std::milli>(t_end - t_start).count();

    double fp_empirical  = static_cast<double>(fp_count) / n_probes;
    double fp_theory     = bf.false_positive_probability(n_stored);
    double rel_err       = std::abs(fp_empirical - fp_theory) / fp_theory * 100.0;

    return { eps, bf.m(), bf.k(), fp_theory, fp_empirical, rel_err, time_ms };
}

// ----------------------------------------------------------------
// main
// ----------------------------------------------------------------

int main() {
    constexpr size_t N_STORED = 100'000;
    constexpr size_t N_PROBES = 1'000'000;

    std::cout << "\n";
    std::cout << "╔══════════════════════════════════════════════════════════════╗\n";
    std::cout << "║         Эмпирическая проверка фильтра Блума                 ║\n";
    std::cout << "║  n_stored = " << N_STORED << ",  n_probes = " << N_PROBES << "              ║\n";
    std::cout << "╚══════════════════════════════════════════════════════════════╝\n\n";

    // Заголовок таблицы
    std::cout << std::left
        << std::setw(9)  << "eps"
        << std::setw(12) << "m (bits)"
        << std::setw(6)  << "k"
        << std::setw(16) << "FP теор."
        << std::setw(16) << "FP факт."
        << std::setw(14) << "Откл. (%)"
        << std::setw(12) << "Время (мс)"
        << "\n";
    std::cout << std::string(85, '-') << "\n";

    std::vector<double> eps_list = {0.01, 0.001, 0.0001};

    for (double eps : eps_list) {
        auto res = run_experiment(eps, N_STORED, N_PROBES);

        std::cout << std::fixed
            << std::setw(9)  << std::setprecision(4) << res.eps_target
            << std::setw(12) << res.m
            << std::setw(6)  << res.k
            << std::setw(16) << std::setprecision(8) << res.fp_theoretical
            << std::setw(16) << std::setprecision(8) << res.fp_empirical
            << std::setw(14) << std::setprecision(2) << res.relative_error_pct
            << std::setw(12) << std::setprecision(1) << res.time_ms
            << "\n";
    }

    std::cout << "\n--- Интерпретация ---\n";
    std::cout << "  Отклонение < 20% считается хорошим результатом\n";
    std::cout << "  (случайные флуктуации при 1M проб ~ sqrt(p*(1-p)/N) ≈ 1-10%)\n\n";

    // Дополнительно: динамика при разном n_actual
    std::cout << "--- Влияние перезаполнения (eps=0.01, m и k фиксированы) ---\n";
    std::cout << std::left
        << std::setw(16) << "n_actual/n_exp"
        << std::setw(16) << "FP теор."
        << "\n";
    std::cout << std::string(32, '-') << "\n";

    BloomFilter bf_ref(N_STORED, 0.01);
    for (double ratio : {0.5, 1.0, 1.5, 2.0, 3.0}) {
        size_t n_actual = static_cast<size_t>(N_STORED * ratio);
        double fp = bf_ref.false_positive_probability(n_actual);
        std::cout << std::fixed << std::setprecision(4)
            << std::setw(16) << ratio
            << std::setw(16) << std::setprecision(8) << fp
            << "\n";
    }
    std::cout << "\nВывод: при недооценке n (ratio > 1) реальная FP резко растёт!\n\n";

    return 0;
}