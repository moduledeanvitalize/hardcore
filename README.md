# Bloom Filter — C++17

Реализация классического и Counting Bloom Filter с эмпирической проверкой.

---

## Быстрый старт

### Требования
- CMake ≥ 3.16
- GCC ≥ 9 / Clang ≥ 10 / MSVC 2019+

### Сборка и запуск

```bash
# Клонировать / перейти в папку
cd bloom_filter

# Создать папку сборки
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build

# Главная демонстрация
./build/demo

# Эмпирическая проверка (n=100k, probes=1M, eps ∈ {0.01, 0.001, 0.0001})
./build/empirical_check

# Запуск всех тестов
cd build && ctest --output-on-failure
```

На Windows (MSVC):
```bat
cmake -B build
cmake --build build --config Release
build\Release\demo.exe
build\Release\empirical_check.exe
cd build && ctest -C Release --output-on-failure
```

---

## Структура проекта

```
bloom_filter/
├── CMakeLists.txt
├── README.md                     ← вы здесь
├── control_questions.md          ← ответы на контрольные вопросы
├── src/
│   ├── bit_array.hpp             ← битовый массив на uint64_t
│   ├── hash_functions.hpp        ← MurmurHash3-32, FNV-1a, double hashing
│   ├── bloom_filter.hpp          ← классический BloomFilter(n, eps)
│   ├── counting_bloom.hpp        ← Counting Bloom Filter с remove()
│   └── demo_app.hpp              ← сценарий "фильтр перед хранилищем"
├── tests/
│   ├── test_bit_array.cpp
│   ├── test_bloom_filter.cpp
│   └── test_counting_bloom.cpp
├── experiments/
│   └── empirical_check.cpp       ← эмпирическая проверка FP rate
└── demo.cpp                      ← главный файл демонстраций
```

---

## Ключевые формулы

| Параметр | Формула |
|---|---|
| Размер массива | `m = -n·ln(ε) / (ln 2)²` |
| Число хеш-функций | `k = (m/n)·ln 2` |
| Вероятность FP | `p = (1 − e^{−kn/m})^k` |

`m` округляется вверх до кратного 64 (работа с `uint64_t`).  
`k` округляется до ближайшего целого ≥ 1.