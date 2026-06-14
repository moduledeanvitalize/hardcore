#pragma once

/**
 * hash_functions.hpp
 * Некриптографические хеш-функции, реализованные вручную.
 *
 *  - MurmurHash3 (32-bit), Austin Appleby
 *  - FNV-1a      (32-bit), Fowler–Noll–Vo
 *
 * Double hashing для k различных позиций из двух базовых:
 *   h_i(x) = (h1(x) + i * h2(x)) mod m,   i = 0 .. k-1
 *
 * Теоретическое обоснование: Kirsch & Mitzenmacher (2006) доказали,
 * что эта схема не ухудшает асимптотическую точность фильтра Блума.
 */

#include <cstdint>
#include <cstddef>
#include <cstring>   // memcpy
#include <string>
#include <string_view>
#include <functional> // std::function

// ============================================================
// Вспомогательные макросы
// ============================================================

static inline uint32_t rotl32(uint32_t x, int8_t r) {
    return (x << r) | (x >> (32 - r));
}

// ============================================================
// MurmurHash3 — 32-bit
// ============================================================

/**
 * Финальная лавинообразная функция (fmix) MurmurHash3.
 * Гарантирует лавинный эффект: каждый бит входа влияет на каждый бит выхода.
 */
static inline uint32_t fmix32(uint32_t h) {
    h ^= h >> 16;
    h *= 0x85eb'ca6bu;
    h ^= h >> 13;
    h *= 0xc2b2'ae35u;
    h ^= h >> 16;
    return h;
}

/**
 * MurmurHash3 32-bit.
 * @param data   указатель на данные
 * @param len    длина в байтах
 * @param seed   начальное зерно
 * @return 32-битный хеш
 */
inline uint32_t murmur3_32(const void* data, size_t len, uint32_t seed = 0) {
    const uint8_t* bytes = static_cast<const uint8_t*>(data);

    constexpr uint32_t c1 = 0xcc9e'2d51u;
    constexpr uint32_t c2 = 0x1b87'3593u;

    uint32_t h1 = seed;

    // Блоки по 4 байта
    const size_t num_blocks = len / 4;
    for (size_t i = 0; i < num_blocks; ++i) {
        uint32_t k1;
        std::memcpy(&k1, bytes + i * 4, sizeof(k1)); // безопасное чтение

        k1 *= c1;
        k1  = rotl32(k1, 15);
        k1 *= c2;

        h1 ^= k1;
        h1  = rotl32(h1, 13);
        h1  = h1 * 5 + 0xe654'6b64u;
    }

    // Хвост (оставшиеся байты)
    const uint8_t* tail = bytes + num_blocks * 4;
    uint32_t k1 = 0;
    switch (len & 3) {
        case 3: k1 ^= static_cast<uint32_t>(tail[2]) << 16; [[fallthrough]];
        case 2: k1 ^= static_cast<uint32_t>(tail[1]) << 8;  [[fallthrough]];
        case 1:
            k1 ^= static_cast<uint32_t>(tail[0]);
            k1 *= c1;
            k1  = rotl32(k1, 15);
            k1 *= c2;
            h1 ^= k1;
    }

    // Финализация
    h1 ^= static_cast<uint32_t>(len);
    h1  = fmix32(h1);

    return h1;
}

// ============================================================
// FNV-1a — 32-bit
// ============================================================

static constexpr uint32_t FNV1A_PRIME_32  = 0x0100'0193u;
static constexpr uint32_t FNV1A_OFFSET_32 = 0x811c'9dc5u;

/**
 * FNV-1a 32-bit.
 * @param data  указатель на данные
 * @param len   длина в байтах
 * @param seed  XOR-уется с начальным offset (нестандартное расширение)
 * @return 32-битный хеш
 */
inline uint32_t fnv1a_32(const void* data, size_t len, uint32_t seed = 0) {
    const uint8_t* bytes = static_cast<const uint8_t*>(data);
    uint32_t h = FNV1A_OFFSET_32 ^ seed;
    for (size_t i = 0; i < len; ++i) {
        h ^= bytes[i];
        h *= FNV1A_PRIME_32;
    }
    return h;
}

// ============================================================
// Double hashing
// ============================================================

/**
 * Вычислить k позиций через double hashing:
 *   h_i(x) = (h1(x) + i * h2(x)) mod m
 *
 * h1 = MurmurHash3(data, seed=0)
 * h2 = FNV-1a(data, seed=1) | 1   (нечётный, чтобы избежать вырождения)
 *
 * @param data  ключ в байтах
 * @param len   длина ключа
 * @param m     размер битового массива
 * @param k     число хеш-функций
 * @param out   выходной массив длины k (заполняется индексами [0, m))
 */
inline void double_hashing(const void* data, size_t len,
                            size_t m, size_t k,
                            size_t* out)
{
    const uint32_t h1 = murmur3_32(data, len, /*seed=*/0);
    const uint32_t h2 = fnv1a_32  (data, len, /*seed=*/1) | 1u; // нечётный

    for (size_t i = 0; i < k; ++i)
        out[i] = (static_cast<uint64_t>(h1) + static_cast<uint64_t>(i) * h2) % m;
}

// ============================================================
// Удобная обёртка для std::string / string_view
// ============================================================

inline void double_hashing(std::string_view key,
                            size_t m, size_t k,
                            size_t* out)
{
    double_hashing(key.data(), key.size(), m, k, out);
}