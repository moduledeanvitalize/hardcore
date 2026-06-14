/**
 * test_bloom_filter.cpp
 * Юнит-тесты для BloomFilter.
 *
 * Ключевые проверки:
 *  1. После add(x) → contains(x) == true (false negative невозможны).
 *  2. Для случайных ключей, не добавлявшихся в фильтр,
 *     доля contains == true не превышает eps * 3 (запас на флуктуацию).
 *  3. Параметры m и k вычислены корректно.
 */

#include <iostream>
#include <string>
#include <vector>
#include <random>
#include <stdexcept>
#include "../src/bloom_filter.hpp"

static int g_passed = 0;
static int g_failed = 0;

#define RUN(name)  do { \
    try { name(); std::cout << "  [PASS] " #name "\n"; ++g_passed; } \
    catch (const std::exception& e) { \
        std::cout << "  [FAIL] " #name " : " << e.what() << "\n"; ++g_failed; } \
} while(0)

#define EXPECT_TRUE(expr) \
    if (!(expr)) throw std::runtime_error("EXPECT_TRUE failed: " #expr)
#define EXPECT_FALSE(expr) \
    if ((expr))  throw std::runtime_error("EXPECT_FALSE failed: " #expr)
#define EXPECT_LE(a, b) \
    if ((a) > (b)) throw std::runtime_error( \
        "EXPECT_LE failed: " + std::to_string(a) + " > " + std::to_string(b))

// ----------------------------------------------------------------
// Вспомогательная генерация строк
// ----------------------------------------------------------------

static std::string make_key(size_t i, const std::string& prefix = "key_") {
    return prefix + std::to_string(i);
}

// ----------------------------------------------------------------
// Тест 1: no false negatives
// ----------------------------------------------------------------

void test_no_false_negatives() {
    BloomFilter bf(1000, 0.01);
    for (size_t i = 0; i < 1000; ++i)
        bf.add(make_key(i));

    for (size_t i = 0; i < 1000; ++i)
        EXPECT_TRUE(bf.contains(make_key(i)));
}

// ----------------------------------------------------------------
// Тест 2: false positive rate ≤ eps * 3
// ----------------------------------------------------------------

void test_false_positive_rate() {
    constexpr size_t N     = 10'000;
    constexpr double EPS   = 0.01;
    constexpr size_t PROBES = 100'000;
    constexpr double ALLOWED = EPS * 3.0; // с запасом на статистику

    BloomFilter bf(N, EPS);
    for (size_t i = 0; i < N; ++i)
        bf.add(make_key(i, "inserted_"));

    // Проверяем ключи с другим префиксом — заведомо не добавлялись
    size_t fp = 0;
    for (size_t i = 0; i < PROBES; ++i)
        if (bf.contains(make_key(i, "absent_")))
            ++fp;

    double fp_rate = static_cast<double>(fp) / PROBES;
    std::cout << "    FP rate: " << fp_rate << " (allowed: " << ALLOWED << ")\n";

    if (fp_rate > ALLOWED)
        throw std::runtime_error(
            "FP rate " + std::to_string(fp_rate) +
            " exceeds allowed " + std::to_string(ALLOWED));
}

// ----------------------------------------------------------------
// Тест 3: корректность вычисления m и k
// ----------------------------------------------------------------

void test_parameters() {
    // n=1000, eps=0.01 => m = ceil(1000*ln(100)/(ln2)^2) = 9'585 => округл. до 9600
    // k = round(9600/1000 * ln2) = round(6.65) = 7
    BloomFilter bf(1000, 0.01);

    // m должно быть кратно 64
    EXPECT_TRUE(bf.m() % 64 == 0);

    // k >= 1
    EXPECT_TRUE(bf.k() >= 1);

    // m достаточно велико (теоретически ~9585)
    EXPECT_TRUE(bf.m() >= 9585);

    // FP теоретическая при n=n_expected должна быть близка к eps
    double fp_theory = bf.false_positive_probability(1000);
    std::cout << "    FP теор. при n=1000: " << fp_theory << "\n";
    EXPECT_TRUE(fp_theory < 0.01 * 1.5); // не хуже eps * 1.5
}

// ----------------------------------------------------------------
// Тест 4: пустой фильтр — ничего не содержит
// ----------------------------------------------------------------

void test_empty_filter() {
    BloomFilter bf(100, 0.01);
    size_t fp = 0;
    for (size_t i = 0; i < 10000; ++i)
        if (bf.contains(make_key(i))) ++fp;
    EXPECT_TRUE(fp == 0);
}

// ----------------------------------------------------------------
// Тест 5: invalid arguments throw
// ----------------------------------------------------------------

void test_invalid_args() {
    bool caught_n = false, caught_eps1 = false, caught_eps2 = false;

    try { BloomFilter bf(0, 0.01); }
    catch (const std::invalid_argument&) { caught_n = true; }

    try { BloomFilter bf(100, 0.0); }
    catch (const std::invalid_argument&) { caught_eps1 = true; }

    try { BloomFilter bf(100, 1.0); }
    catch (const std::invalid_argument&) { caught_eps2 = true; }

    EXPECT_TRUE(caught_n);
    EXPECT_TRUE(caught_eps1);
    EXPECT_TRUE(caught_eps2);
}

// ----------------------------------------------------------------
// Тест 6: разные eps дают разные m
// ----------------------------------------------------------------

void test_eps_affects_size() {
    BloomFilter bf1(1000, 0.1);
    BloomFilter bf2(1000, 0.01);
    BloomFilter bf3(1000, 0.001);

    // Меньший eps => больший m
    EXPECT_TRUE(bf1.m() < bf2.m());
    EXPECT_TRUE(bf2.m() < bf3.m());
}

// ----------------------------------------------------------------
// main
// ----------------------------------------------------------------

int main() {
    std::cout << "=== BloomFilter Tests ===\n";
    RUN(test_no_false_negatives);
    RUN(test_false_positive_rate);
    RUN(test_parameters);
    RUN(test_empty_filter);
    RUN(test_invalid_args);
    RUN(test_eps_affects_size);

    std::cout << "\nРезультат: " << g_passed << " passed, "
              << g_failed << " failed.\n";
    return g_failed > 0 ? 1 : 0;
}