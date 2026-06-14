/**
 * test_bit_array.cpp
 * Юнит-тесты для BitArray.
 * Без внешних фреймворков — простой самописный assert-раннер.
 */

#include <iostream>
#include <stdexcept>
#include <cassert>
#include "../src/bit_array.hpp"

// ----------------------------------------------------------------
// Минимальный тестовый фреймворк
// ----------------------------------------------------------------

static int g_passed = 0;
static int g_failed = 0;

#define TEST(name) void name()
#define RUN(name)  do { \
    try { name(); std::cout << "  [PASS] " #name "\n"; ++g_passed; } \
    catch (const std::exception& e) { \
        std::cout << "  [FAIL] " #name " : " << e.what() << "\n"; ++g_failed; } \
} while(0)

#define EXPECT_TRUE(expr) \
    if (!(expr)) throw std::runtime_error("EXPECT_TRUE failed: " #expr)
#define EXPECT_FALSE(expr) \
    if ((expr))  throw std::runtime_error("EXPECT_FALSE failed: " #expr)
#define EXPECT_EQ(a, b) \
    if ((a) != (b)) throw std::runtime_error( \
        std::string("EXPECT_EQ failed: ") + std::to_string(a) + " != " + std::to_string(b))

// ----------------------------------------------------------------
// Тесты
// ----------------------------------------------------------------

TEST(test_size_rounded_up) {
    BitArray ba(1);
    EXPECT_EQ(ba.size(), 64u);  // округляется до 64

    BitArray ba2(64);
    EXPECT_EQ(ba2.size(), 64u);

    BitArray ba3(65);
    EXPECT_EQ(ba3.size(), 128u);

    BitArray ba4(128);
    EXPECT_EQ(ba4.size(), 128u);
}

TEST(test_initially_zero) {
    BitArray ba(256);
    for (size_t i = 0; i < ba.size(); ++i)
        EXPECT_FALSE(ba.test(i));
}

TEST(test_set_and_test) {
    BitArray ba(128);
    ba.set(0);
    ba.set(63);
    ba.set(64);
    ba.set(127);

    EXPECT_TRUE(ba.test(0));
    EXPECT_TRUE(ba.test(63));
    EXPECT_TRUE(ba.test(64));
    EXPECT_TRUE(ba.test(127));

    EXPECT_FALSE(ba.test(1));
    EXPECT_FALSE(ba.test(62));
    EXPECT_FALSE(ba.test(65));
    EXPECT_FALSE(ba.test(126));
}

TEST(test_clear) {
    BitArray ba(64);
    ba.set(5);
    EXPECT_TRUE(ba.test(5));
    ba.clear(5);
    EXPECT_FALSE(ba.test(5));
}

TEST(test_reset_all) {
    BitArray ba(128);
    for (size_t i = 0; i < ba.size(); i += 3)
        ba.set(i);
    ba.reset_all();
    for (size_t i = 0; i < ba.size(); ++i)
        EXPECT_FALSE(ba.test(i));
}

TEST(test_count_set_bits) {
    BitArray ba(128);
    EXPECT_EQ(ba.count_set_bits(), 0u);
    ba.set(0);
    ba.set(63);
    ba.set(64);
    EXPECT_EQ(ba.count_set_bits(), 3u);
    ba.clear(63);
    EXPECT_EQ(ba.count_set_bits(), 2u);
}

TEST(test_out_of_range_throws) {
    BitArray ba(64);
    bool thrown = false;
    try { ba.set(64); }
    catch (const std::out_of_range&) { thrown = true; }
    EXPECT_TRUE(thrown);
}

TEST(test_word_boundary) {
    // Проверяем биты на границах слов uint64_t
    BitArray ba(192);
    for (size_t boundary : {63u, 64u, 127u, 128u}) {
        ba.set(boundary);
        EXPECT_TRUE(ba.test(boundary));
        ba.clear(boundary);
        EXPECT_FALSE(ba.test(boundary));
    }
}

// ----------------------------------------------------------------
// main
// ----------------------------------------------------------------

int main() {
    std::cout << "=== BitArray Tests ===\n";
    RUN(test_size_rounded_up);
    RUN(test_initially_zero);
    RUN(test_set_and_test);
    RUN(test_clear);
    RUN(test_reset_all);
    RUN(test_count_set_bits);
    RUN(test_out_of_range_throws);
    RUN(test_word_boundary);

    std::cout << "\nРезультат: " << g_passed << " passed, "
              << g_failed << " failed.\n";
    return g_failed > 0 ? 1 : 0;
}