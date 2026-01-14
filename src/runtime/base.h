#ifndef __BASE_H__
#define __BASE_H__

#include <cstdint>
#include <cstring>
#include <iostream>

#define GENMASK(h, l) (((~0U) - (1U << (l)) + 1) & (~0U >> (31 - (h))))
#define GENMASK64(h, l) (((~0ULL) - (1ULL << (l)) + 1) & (~0ULL >> (63 - (h))))

template <class>
inline constexpr bool always_false_v = false;

static inline uint32_t extract32(uint32_t value, int start, int length) {
    return (value >> start) & ((1U << length) - 1);
}

static inline uint64_t extract64(uint64_t value, int start, int length) {
    return (value >> start) & ((1ULL << length) - 1);
}

namespace Base {
struct Number {};
struct Integer {};
struct Double {};
struct Boolean {};
struct Pointer {};
struct QNaN {};

template <class To, class From>
constexpr To bit_cast(const From& src) noexcept {
    static_assert(sizeof(To) == sizeof(From), "Base::bit_cast requires source and destination to be same size");
    static_assert(std::is_trivially_copyable_v<From>, "Base::bit_cast source must be trivially copyable");
    static_assert(std::is_trivially_copyable_v<To>, "Base::bit_cast destination must be trivially copyable");

    To dst;
    std::memcpy(&dst, &src, sizeof(To));
    return dst;
}

inline bool isnan(double value) {
    uint64_t bits = bit_cast<uint64_t>(value);
    return (extract64(bits, 52, 11) == 0x7FF) && (extract64(bits, 0, 52) != 0);
}

inline bool isqnan(double d) {
    uint64_t bits = bit_cast<uint64_t>(d);
    return isnan(d) && (extract64(bits, 51, 1) == 1);
}

inline bool issnan(double d) {
    uint64_t bits = bit_cast<uint64_t>(d);
    return isnan(d) && (extract64(bits, 51, 1) == 0);
}
}  // namespace Base

#endif