#pragma once
/**
 * bit_array.hpp
 * Битовый массив поверх массива uint64_t.
 *
 * Операции:
 *   set(i)   — установить бит i в 1
 *   clear(i) — сбросить бит i в 0
 *   test(i)  — проверить бит i
 *
 * Размер всегда кратен 64 (для удобства работы с uint64_t).
 */

#include <cstdint>
#include <cstddef>
#include <vector>
#include <stdexcept>
#include <string>

class BitArray {
public:
    static constexpr size_t WORD_SIZE = 64; // бит в одном слове

    /**
     * @param size  желаемое число битов.
     *              Округляется вверх до кратного 64.
     */
    explicit BitArray(size_t size) {
        if (size == 0)
            throw std::invalid_argument("BitArray: размер должен быть > 0");

        // Округляем вверх до кратного 64
        size_t rem = size % WORD_SIZE;
        m_size = (rem == 0) ? size : size + (WORD_SIZE - rem);
        m_words.assign(m_size / WORD_SIZE, 0ULL);
    }

    // ----------------------------------------------------------------
    // Основные операции
    // ----------------------------------------------------------------

    /** Установить бит index в 1. */
    void set(size_t index) {
        auto [word, mask] = locate(index);
        m_words[word] |= mask;
    }

    /** Сбросить бит index в 0. */
    void clear(size_t index) {
        auto [word, mask] = locate(index);
        m_words[word] &= ~mask;
    }

    /** Вернуть true, если бит index установлен. */
    bool test(size_t index) const {
        auto [word, mask] = locate(index);
        return (m_words[word] & mask) != 0;
    }

    /** Сбросить все биты в 0. */
    void reset_all() {
        std::fill(m_words.begin(), m_words.end(), 0ULL);
    }

    /** Подсчитать число установленных битов (popcount). */
    size_t count_set_bits() const {
        size_t count = 0;
        for (uint64_t w : m_words)
            count += static_cast<size_t>(__builtin_popcountll(w));
        return count;
    }

    /** Реальный размер массива в битах (кратен 64). */
    size_t size() const { return m_size; }

private:
    size_t               m_size;   // размер в битах
    std::vector<uint64_t> m_words; // хранилище

    struct Location { size_t word; uint64_t mask; };

    Location locate(size_t index) const {
        if (index >= m_size)
            throw std::out_of_range(
                "BitArray: индекс " + std::to_string(index) +
                " >= размера " + std::to_string(m_size));
        return { index / WORD_SIZE, 1ULL << (index % WORD_SIZE) };
    }
};