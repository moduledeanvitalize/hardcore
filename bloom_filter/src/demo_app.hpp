#pragma once
/**
 * demo_app.hpp
 * Демонстрационный сценарий: фильтр Блума перед «дорогим» источником данных.
 *
 * Симулируем B-tree / SSTable: lookup в нём стоит дорого (задержка).
 * Фильтр Блума стоит перед ним и отсекает заведомо отсутствующие ключи.
 *
 * Метрика: на сколько % снижается число обращений к источнику при разных eps.
 */

#include <algorithm>
#include <chrono>
#include <iostream>
#include <iomanip>
#include <string>
#include <unordered_set>
#include <vector>
#include <random>

#include "bloom_filter.hpp"

// ----------------------------------------------------------------
// Имитация «дорогого» хранилища (B-tree / SSTable)
// ----------------------------------------------------------------

class FakeStorage {
public:
    void insert(const std::string& key) { m_data.insert(key); }
    bool lookup(const std::string& key) {
        ++m_total_lookups;
        return m_data.count(key) > 0;
    }
    size_t total_lookups() const { return m_total_lookups; }
    void   reset_counter() { m_total_lookups = 0; }
    size_t size() const { return m_data.size(); }

private:
    std::unordered_set<std::string> m_data;
    size_t m_total_lookups = 0;
};

// ----------------------------------------------------------------
// Генератор строк
// ----------------------------------------------------------------

static std::string random_string(std::mt19937& rng, size_t len = 12) {
    static const char charset[] =
        "abcdefghijklmnopqrstuvwxyz0123456789";
    static const size_t charset_size = sizeof(charset) - 1;
    std::string s(len, '\0');
    for (char& c : s)
        c = charset[rng() % charset_size];
    return s;
}

// ----------------------------------------------------------------
// Основная демонстрация
// ----------------------------------------------------------------

inline void run_demo_app(std::ostream& out = std::cout) {
    out << "\n";
    out << "╔══════════════════════════════════════════════════════╗\n";
    out << "║   Demo: Bloom filter перед «дорогим» хранилищем     ║\n";
    out << "╚══════════════════════════════════════════════════════╝\n\n";

    constexpr size_t N_STORED   = 100'000;  // ключей в хранилище
    constexpr size_t N_QUERIES  = 500'000;  // запросов
    // 80% запросов — отсутствующие ключи (именно их отсекает фильтр)
    constexpr double ABSENT_RATIO = 0.80;

    std::mt19937 rng(42);

    // Заполняем «хранилище»
    FakeStorage storage;
    std::vector<std::string> stored_keys;
    stored_keys.reserve(N_STORED);

    out << "Генерация " << N_STORED << " ключей в хранилище...\n";
    while (stored_keys.size() < N_STORED) {
        std::string key = random_string(rng);
        if (storage.lookup(key)) continue; // дубль
        storage.insert(key);
        stored_keys.push_back(key);
    }
    storage.reset_counter();

    // Генерируем запросы
    std::vector<std::string> queries;
    queries.reserve(N_QUERIES);
    size_t absent_count = 0;

    for (size_t i = 0; i < N_QUERIES; ++i) {
        if ((double)rng() / rng.max() < ABSENT_RATIO) {
            // Отсутствующий ключ — добавляем суффикс _Q чтобы гарантировать отсутствие
            queries.push_back(random_string(rng) + "_Q");
            ++absent_count;
        } else {
            queries.push_back(stored_keys[rng() % N_STORED]);
        }
    }

    out << "Запросов всего : " << N_QUERIES  << "\n";
    out << "Из них absent  : " << absent_count
        << " (" << std::fixed << std::setprecision(1)
        << 100.0 * absent_count / N_QUERIES << "%)\n\n";

    // --- Baseline: без фильтра ---
    storage.reset_counter();
    size_t baseline_hits = 0;
    for (const auto& q : queries)
        if (storage.lookup(q)) ++baseline_hits;
    size_t baseline_lookups = storage.total_lookups();

    out << "--- Без фильтра ---\n";
    out << "  Обращений к хранилищу : " << baseline_lookups << "\n\n";

    // --- С фильтром при разных eps ---
    std::vector<double> eps_values = {0.01, 0.001, 0.0001};

    out << std::left
        << std::setw(8)  << "eps"
        << std::setw(12) << "m(bits)"
        << std::setw(6)  << "k"
        << std::setw(14) << "Обращений"
        << std::setw(14) << "Снижение(%)"
        << std::setw(14) << "FP теор."
        << std::setw(14) << "FP факт.\n";
    out << std::string(82, '-') << "\n";

    for (double eps : eps_values) {
        BloomFilter bf(N_STORED, eps);

        // Заполняем фильтр
        for (const auto& k : stored_keys)
            bf.add(k);

        // Прогоняем запросы
        storage.reset_counter();

        for (const auto& q : queries) {
            if (bf.contains(q)) {
                storage.lookup(q); // идём в хранилище только если фильтр пропустил
            }
        }

        size_t total_lookups = storage.total_lookups();
        double reduction = 100.0 * (1.0 - (double)total_lookups / baseline_lookups);

        // Точный подсчёт FP среди absent-запросов
        size_t fp = 0, total_absent = 0;
        for (const auto& q : queries) {
            bool in_storage = storage.lookup(q);
            if (!in_storage) {
                ++total_absent;
                if (bf.contains(q)) ++fp;
            }
        }
        storage.reset_counter();

        double fp_actual   = total_absent > 0 ? (double)fp / total_absent : 0.0;
        double fp_theory   = bf.false_positive_probability(N_STORED);

        out << std::fixed
            << std::setw(8)  << std::setprecision(4) << eps
            << std::setw(12) << bf.m()
            << std::setw(6)  << bf.k()
            << std::setw(14) << total_lookups
            << std::setw(14) << std::setprecision(2) << reduction
            << std::setw(14) << std::setprecision(6) << fp_theory
            << std::setw(14) << std::setprecision(6) << fp_actual
            << "\n";
    }

    out << "\nВывод: чем меньше eps, тем больше памяти занимает фильтр,\n"
        << "но тем меньше ложных обращений к дорогому хранилищу.\n";
}