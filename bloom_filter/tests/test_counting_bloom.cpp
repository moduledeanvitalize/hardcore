/**
 * test_counting_bloom.cpp
 * Юнит-тесты для CountingBloomFilter.
 *
 * Проверяем:
 *  1. add + contains работают корректно.
 *  2. remove корректно удаляет элемент.
 *  3. Удаление несуществующего элемента безопасно.
 *  4. Многократное добавление / удаление (счётчики).
 *  5. FP rate после удалений.
 */

#include <iostream>
#include <string>
#include <stdexcept>
#include "../src/counting_bloom.hpp"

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

static std::string key(size_t i) { return "key_" + std::to_string(i); }

// ----------------------------------------------------------------

void test_add_contains() {
    CountingBloomFilter cbf(500, 0.01);
    for (size_t i = 0; i < 500; ++i)
        cbf.add(key(i));
    for (size_t i = 0; i < 500; ++i)
        EXPECT_TRUE(cbf.contains(key(i)));
}

void test_remove() {
    CountingBloomFilter cbf(100, 0.01);
    cbf.add("alice");
    cbf.add("bob");
    cbf.add("charlie");

    EXPECT_TRUE(cbf.contains("alice"));
    cbf.remove("alice");
    EXPECT_FALSE(cbf.contains("alice"));

    // bob и charlie не пострадали
    EXPECT_TRUE(cbf.contains("bob"));
    EXPECT_TRUE(cbf.contains("charlie"));
}

void test_remove_nonexistent_safe() {
    CountingBloomFilter cbf(100, 0.01);
    cbf.add("only_key");

    // Удаление того, чего нет — возвращает false, данные не портятся
    bool result = cbf.remove("not_here");
    EXPECT_FALSE(result);

    // "only_key" по-прежнему на месте
    EXPECT_TRUE(cbf.contains("only_key"));
}

void test_add_remove_multiple_times() {
    CountingBloomFilter cbf(100, 0.01);

    // Добавляем 5 раз
    for (int i = 0; i < 5; ++i)
        cbf.add("multi");

    EXPECT_TRUE(cbf.contains("multi"));

    // Удаляем 5 раз — после этого ключа нет
    for (int i = 0; i < 5; ++i)
        cbf.remove("multi");

    EXPECT_FALSE(cbf.contains("multi"));
}

void test_fp_rate_after_removes() {
    // После удаления ряда ключей FP rate не должен ухудшаться
    constexpr size_t N = 1000;
    CountingBloomFilter cbf(N, 0.01);

    for (size_t i = 0; i < N; ++i)
        cbf.add(key(i));

    // Удаляем половину
    for (size_t i = 0; i < N / 2; ++i)
        cbf.remove(key(i));

    // Оставшаяся половина должна быть на месте (no false negative)
    for (size_t i = N / 2; i < N; ++i)
        EXPECT_TRUE(cbf.contains(key(i)));

    // Удалённые — должны отсутствовать (возможен FP, но не обязателен)
    size_t ghost = 0;
    for (size_t i = 0; i < N / 2; ++i)
        if (cbf.contains(key(i))) ++ghost;

    std::cout << "    Фантомов после удаления: " << ghost << " / " << N/2 << "\n";
    // Не более 5% — разумный порог
    EXPECT_TRUE(ghost < N / 2 * 0.05 + 10);
}

// ----------------------------------------------------------------

int main() {
    std::cout << "=== CountingBloomFilter Tests ===\n";
    RUN(test_add_contains);
    RUN(test_remove);
    RUN(test_remove_nonexistent_safe);
    RUN(test_add_remove_multiple_times);
    RUN(test_fp_rate_after_removes);

    std::cout << "\nРезультат: " << g_passed << " passed, "
              << g_failed << " failed.\n";
    return g_failed > 0 ? 1 : 0;
}