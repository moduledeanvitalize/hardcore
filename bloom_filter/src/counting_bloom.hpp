#pragma once
/**
 * counting_bloom.hpp
 * Counting Bloom Filter — расширение классического фильтра.
 *
 * Вместо одного бита каждая ячейка хранит 4-битный счётчик (nibble),
 * упакованный в массив uint8_t (два счётчика на байт).
 *
 * Добавлена операция remove(key):
 *   - уменьшает счётчики на 1
 *   - если все счётчики > 0 до удаления — ключ удаляется корректно
 *   - если счётчик уже 0 — возможна ситуация «фантомного удаления»
 *     (попытка удалить то, чего нет); в production-коде нужна защита.
 *
 * Проблемы Counting Bloom Filter:
 *   1. Переполнение счётчика: при 4 бит максимум 15 вставок одного
 *      «слота». При overflow счётчик насыщается (saturate), т.е. не
 *      уменьшается ниже максимума — false negative невозможны, но
 *      удаление этого элемента станет некорректным.
 *   2. Удаление ключа, который не был добавлен, портит счётчики
 *      других элементов => false negative для них.
 *   3. Память: в 4 раза больше классического фильтра при 4-битных
 *      счётчиках.
 */

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string_view>
#include <vector>
#include <iostream>
#include <iomanip>

#include "hash_functions.hpp"

class CountingBloomFilter {
public:
    static constexpr uint8_t MAX_COUNT = 15u; // 4 бита => максимум 15

    /**
     * @param n    ожидаемое число элементов
     * @param eps  целевая вероятность ложноположительного
     */
    CountingBloomFilter(size_t n, double eps) : m_n(n), m_m(0), m_k(0), m_eps(eps), m_count(0) {
        if (n == 0)
            throw std::invalid_argument("CountingBloomFilter: n > 0");
        if (eps <= 0.0 || eps >= 1.0)
            throw std::invalid_argument("CountingBloomFilter: eps in (0,1)");

        const double ln2    = std::log(2.0);
        const double ln2_sq = ln2 * ln2;
        const double m_exact = -static_cast<double>(n) * std::log(eps) / ln2_sq;

        size_t m_raw = static_cast<size_t>(std::ceil(m_exact));
        size_t rem   = m_raw % 64;
        m_m = (rem == 0) ? m_raw : m_raw + (64 - rem);

        const double k_exact =
            (static_cast<double>(m_m) / static_cast<double>(n)) * ln2;
        m_k = std::max(size_t{1}, static_cast<size_t>(std::round(k_exact)));

        // Два 4-битных счётчика на байт => ceil(m/2) байт
        m_counters.assign((m_m + 1) / 2, 0u);
        m_indices.resize(m_k);
    }

    // ----------------------------------------------------------------
    // Основные операции
    // ----------------------------------------------------------------

    void add(std::string_view key) {
        double_hashing(key, m_m, m_k, m_indices.data());
        for (size_t i = 0; i < m_k; ++i)
            increment(m_indices[i]);
        ++m_count;
    }

    bool contains(std::string_view key) const {
        double_hashing(key, m_m, m_k, m_indices.data());
        for (size_t i = 0; i < m_k; ++i)
            if (get_counter(m_indices[i]) == 0)
                return false;
        return true;
    }

    /**
     * Удалить ключ из фильтра.
     * @return true  — удаление выполнено (все счётчики были > 0)
     *         false — ключ, вероятно, не был добавлен (защита от underflow)
     *
     * ВАЖНО: удаление ключа, которого нет в фильтре, испортит счётчики
     * других элементов. Всегда проверяйте contains() перед remove().
     */
    bool remove(std::string_view key) {
        double_hashing(key, m_m, m_k, m_indices.data());

        // Сначала убеждаемся, что все счётчики > 0
        for (size_t i = 0; i < m_k; ++i)
            if (get_counter(m_indices[i]) == 0)
                return false; // ключа нет — не трогаем

        // Уменьшаем счётчики
        for (size_t i = 0; i < m_k; ++i)
            decrement(m_indices[i]);

        if (m_count > 0) --m_count;
        return true;
    }

    // ----------------------------------------------------------------
    // Информационные методы
    // ----------------------------------------------------------------

    size_t m()          const { return m_m; }
    size_t k()          const { return m_k; }
    size_t n_expected() const { return m_n; }
    size_t n_actual()   const { return m_count; }

    /** Сколько раз произошло насыщение счётчика (overflow). */
    size_t overflow_count() const { return m_overflows; }

    void print_stats(std::ostream& out = std::cout) const {
        out << std::fixed << std::setprecision(8);
        out << "=== CountingBloomFilter Stats ===\n"
            << "  n_expected    : " << m_n               << "\n"
            << "  n_actual      : " << m_count           << "\n"
            << "  eps_target    : " << m_eps             << "\n"
            << "  m (slots)     : " << m_m               << "\n"
            << "  m (bytes)     : " << m_counters.size() << "\n"
            << "  k (hashes)    : " << m_k               << "\n"
            << "  overflows     : " << m_overflows       << "\n"
            << "=================================\n";
    }

private:
    size_t   m_n, m_m, m_k;
    double   m_eps;
    size_t   m_count;
    size_t   m_overflows = 0;

    std::vector<uint8_t>  m_counters; // пара nibble: [7:4]=нечётный, [3:0]=чётный
    mutable std::vector<size_t> m_indices;

    // ----------------------------------------------------------------
    // Работа с nibble-массивом
    // ----------------------------------------------------------------

    uint8_t get_counter(size_t idx) const {
        uint8_t byte = m_counters[idx / 2];
        return (idx % 2 == 0) ? (byte & 0x0Fu) : (byte >> 4);
    }

    void set_counter(size_t idx, uint8_t val) {
        uint8_t& byte = m_counters[idx / 2];
        if (idx % 2 == 0)
            byte = (byte & 0xF0u) | (val & 0x0Fu);
        else
            byte = (byte & 0x0Fu) | (static_cast<uint8_t>(val & 0x0Fu) << 4);
    }

    void increment(size_t idx) {
        uint8_t v = get_counter(idx);
        if (v < MAX_COUNT)
            set_counter(idx, v + 1);
        else
            ++m_overflows; // насыщение: не увеличиваем сверх 15
    }

    void decrement(size_t idx) {
        uint8_t v = get_counter(idx);
        if (v > 0)
            set_counter(idx, v - 1);
    }
};