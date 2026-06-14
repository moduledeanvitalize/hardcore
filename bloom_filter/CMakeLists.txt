cmake_minimum_required(VERSION 3.16)
project(BloomFilter CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Флаги компиляции
if (MSVC)
    add_compile_options(/W4 /O2)
else()
    add_compile_options(-Wall -Wextra -O2)
endif()

# ----------------------------------------------------------------
# Исполняемые файлы
# ----------------------------------------------------------------

# Главная демонстрация
add_executable(demo
    demo.cpp
)
target_include_directories(demo PRIVATE ${CMAKE_SOURCE_DIR})

# Эмпирическая проверка
add_executable(empirical_check
    experiments/empirical_check.cpp
)
target_include_directories(empirical_check PRIVATE ${CMAKE_SOURCE_DIR})

# Тест BitArray
add_executable(test_bit_array
    tests/test_bit_array.cpp
)
target_include_directories(test_bit_array PRIVATE ${CMAKE_SOURCE_DIR})

# Тест BloomFilter
add_executable(test_bloom_filter
    tests/test_bloom_filter.cpp
)
target_include_directories(test_bloom_filter PRIVATE ${CMAKE_SOURCE_DIR})

# Тест CountingBloomFilter
add_executable(test_counting_bloom
    tests/test_counting_bloom.cpp
)
target_include_directories(test_counting_bloom PRIVATE ${CMAKE_SOURCE_DIR})

# ----------------------------------------------------------------
# CTest: запуск всех тестов через `ctest`
# ----------------------------------------------------------------

enable_testing()
add_test(NAME BitArrayTest      COMMAND test_bit_array)
add_test(NAME BloomFilterTest   COMMAND test_bloom_filter)
add_test(NAME CountingBloomTest COMMAND test_counting_bloom)