#pragma once

#include <cstdint>

typedef std::size_t usize;
typedef __ssize_t isize;
typedef uint8_t u8;
typedef int8_t i8;
typedef uint16_t u16;
typedef int16_t i16;
typedef uint32_t u32;
typedef int32_t i32;
typedef uint64_t u64;
typedef int64_t i64;
typedef float f32;
typedef double f64;

#define eprintf(...) fprintf(stderr, __VA_ARGS__);

#define panic(...)                                                             \
    do {                                                                       \
        eprintf("\033[31;1mpanic:\033[0m line %d, func \"%s\" in file "        \
                "\"%s\": ",                                                    \
                __LINE__, __func__, __FILE__);                                 \
        eprintf(__VA_ARGS__);                                                  \
        eprintf("\n");                                                         \
        abort();                                                               \
    } while (0)
