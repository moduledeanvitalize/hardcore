#pragma once

/**
 * bloom_filter.hpp
 * Классический фильтр Блума.
 *
 * Параметризация через (n, eps):
 *   m = ceil(-n * ln(eps) / (ln2)^2)  — размер битового массива
 *   k = max(1, round(m/n * ln2))      — число хеш-функций
 *
 * Гарантии:
 *   - False negative невозможны (биты никогда не сбрасываются).
 *   - False positive возникают с вероятностью ≈ eps при n элементах.
 *
 * Формула ожидаемой вероятности FP: p = (1 - e^{-kn/m})^k
 */

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
#include <iostream>
#include <iomanip>

#include "bit_array.hpp"
#include <memory>
#include "hash_functions.hpp"

class BloomFilter {
public:
    /**
     * @param n    ожидаемое число вставляемых элементов (> 0)
     * @param eps  целевая вероятность ложноположительного (0 < eps < 1)
     */
    BloomFilter(size_t n, double eps) : m_n(n), m_eps(eps), m_count(0) {
        if (n == 0)
            throw std::invalid_argument("BloomFilter: n должно быть > 0");
        if (eps <= 0.0 || eps >= 1.0)
            throw std::invalid_argument("BloomFilter: eps должно быть в (0, 1)");

        // --- Вычисление m ---
        // m = -n * ln(eps) / (ln2)^2
        const double ln2    = std::log(2.0);
        const double ln2_sq = ln2 * ln2;
        const double m_exact = -static_cast<double>(n) * std::log(eps) / ln2_sq;

        size_t m_raw = static_cast<size_t>(std::ceil(m_exact));
        // Округляем вверх до кратного 64
        size_t rem = m_raw % 64;
        m_m = (rem == 0) ? m_raw : m_raw + (64 - rem);

        // --- Вычисление k ---
        // k = (m/n) * ln2
        const double k_exact = (static_cast<double>(m_m) / static_cast<double>(n)) * ln2;
        m_k = std::max(size_t{1}, static_cast<size_t>(std::round(k_exact)));

        // Битовый массив
        m_bits = std::make_unique<BitArray>(m_m);

        // Буфер под k индексов (переиспользуется при каждой операции)
        m_indices.resize(m_k);
    }

    // ----------------------------------------------------------------
    // Основные операции
    // ----------------------------------------------------------------

    /** Добавить ключ в фильтр. */
    void add(std::string_view key) {
        double_hashing(key, m_m, m_k, m_indices.data());
        for (size_t i = 0; i < m_k; ++i)
            m_bits->set(m_indices[i]);
        ++m_count;
    }

    /**
     * Проверить наличие ключа.
     * @return true  — «возможно присутствует» (возможен false positive)
     *         false — «точно отсутствует»     (false negative невозможен)
     */
    bool contains(std::string_view key) const {
        double_hashing(key, m_m, m_k, m_indices.data());
        for (size_t i = 0; i < m_k; ++i)
            if (!m_bits->test(m_indices[i]))
                return false;
        return true;
    }

    // ----------------------------------------------------------------
    // Информационные методы
    // ----------------------------------------------------------------

    size_t m()         const { return m_m; }    ///< размер битового массива
    size_t k()         const { return m_k; }    ///< число хеш-функций
    size_t n_expected()const { return m_n; }    ///< ожидаемое число элементов
    size_t n_actual()  const { return m_count; }///< фактически добавлено
    double eps_target()const { return m_eps; }  ///< целевая вероятность FP

    double fill_ratio() const {
        return static_cast<double>(m_bits->count_set_bits()) / static_cast<double>(m_m);
    }

    /**
     * Ожидаемая вероятность FP при заданном числе вставленных элементов.
     * p = (1 - e^{-k*inserted/m})^k
     */
    double false_positive_probability(size_t inserted) const {
        if (inserted == 0) return 0.0;
        double exp_val = std::exp(-static_cast<double>(m_k) *
                                   static_cast<double>(inserted) /
                                   static_cast<double>(m_m));
        return std::pow(1.0 - exp_val, static_cast<double>(m_k));
    }

    double false_positive_probability() const {
        return false_positive_probability(m_count);
    }

    /** Напечатать сводку параметров. */
    void print_stats(std::ostream& out = std::cout) const {
        out << std::fixed << std::setprecision(8);
        out << "=== BloomFilter Stats ===\n"
            << "  n_expected        : " << m_n       << "\n"
            << "  n_actual          : " << m_count   << "\n"
            << "  eps_target        : " << m_eps     << "\n"
            << "  m (bits)          : " << m_m       << "\n"
            << "  m (bytes)         : " << m_m / 8   << "\n"
            << "  k (hash funcs)    : " << m_k       << "\n"
            << "  fill_ratio        : " << fill_ratio() << "\n"
            << "  FP prob (n=n_exp) : "
                << false_positive_probability(m_n) << "\n"
            << "  FP prob (actual)  : "
                << false_positive_probability()    << "\n"
            << "=========================\n";
    }

private:
    size_t m_n;                        ///< ожидаемое n
    double m_eps;                      ///< целевой eps
    size_t m_m;                        ///< размер битового массива
    size_t m_k;                        ///< число хеш-функций
    size_t m_count;                    ///< добавлено элементов

    std::unique_ptr<BitArray>   m_bits;
    mutable std::vector<size_t> m_indices; ///< буфер (mutable для const contains)
};