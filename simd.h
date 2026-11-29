/*
 * RinOS C++ <simd>
 * C++26 data-parallel types with a portable fixed-width ABI.
 *
 * Implemented (per the [simd] synopsis):
 *   - basic_vec<T, Abi>, basic_mask<Bytes, Abi>, vec<T, N>, mask<T, N>
 *   - construction: broadcast, converting, generator, contiguous-range load
 *     (with and without a mask)
 *   - element-wise unary/binary/compound/comparison operators
 *   - reductions: reduce, reduce_min, reduce_max, all_of, any_of, none_of,
 *     reduce_count, reduce_min_index, reduce_max_index
 *   - min, max, clamp, abs, sqrt, fma
 *   - flags, unchecked_load/store, partial_load/store (masked and unmasked),
 *     unchecked and partial gather/scatter on contiguous ranges
 *
 * The ABI is a fixed lane count scalar fallback.  The native width is 16 bytes
 * of lanes, so vec<T> has 16 / sizeof(T) lanes.  The synopsis has no `where`
 * or simd_abi namespace, so neither is provided. The feature-test macro remains
 * hidden until the full required API surface is implemented.
 */

#ifndef RINCXX_SIMD_H
#define RINCXX_SIMD_H

#include "rincxx.h"
#include "version.h"

#if defined(RIN_LIBCXX_CXX23_DIALECT)

#include "array.h"
#include "complex.h"
#include "bitset.h"
#include "cmath.h"
#include "cstddef.h"
#include "cstdint.h"
#include "functional.h"
#include "limits.h"
#include "ranges.h"
#include "type_traits.h"
#include "utility.h"

namespace std {
namespace simd {

using simd_size_type = int;

/* Fixed lane-count ABI tag.  Its width alone determines the layout. */
template<simd_size_type N>
struct fixed_size_abi {
    static constexpr simd_size_type size = N;
};

namespace detail {

template<class T>
concept simd_vectorizable =
    (is_integral_v<T> && !is_same_v<T, bool>) || is_floating_point_v<T>;

/* 16 bytes of lanes; at least one lane. */
template<class T>
inline constexpr simd_size_type simd_native_width =
    (sizeof(T) >= 16) ? 1 : static_cast<simd_size_type>(16 / sizeof(T));

template<class T>
using simd_native_abi = fixed_size_abi<simd_native_width<T>>;

} /* namespace detail */

template<class... Flags>
struct flags {};

inline constexpr flags<> flag_default{};

struct convert_flag_t {};
struct aligned_flag_t {};
template<size_t N>
struct overaligned_flag_t {};

inline constexpr flags<convert_flag_t> flag_convert{};
inline constexpr flags<aligned_flag_t> flag_aligned{};

template<size_t N>
    requires(N != 0 && (N & (N - 1)) == 0)
inline constexpr flags<overaligned_flag_t<N>> flag_overaligned{};

template<class... A, class... B>
constexpr flags<A..., B...> operator|(flags<A...>, flags<B...>) noexcept {
    return {};
}

template<size_t Bytes, class Abi>
class basic_mask;

/* Complex element types: the real part of basic_vec<complex<F>, Abi> is a
 * basic_vec<F, Abi>.  Other element types name an unused placeholder that the
 * complex-only members never instantiate. */
template<class T>
struct simd_real_of {
    using type = void;
};

template<class F>
struct simd_real_of<complex<F>> {
    using type = F;
};

template<class T>
struct simd_is_complex : false_type {};

template<class F>
struct simd_is_complex<complex<F>> : bool_constant<is_floating_point_v<F>> {};

namespace detail {

/* Required alignment contributed by one flag: aligned flags require the natural
 * alignment (alignment_v is implementation-defined; here it is alignof the vector),
 * overaligned<N> requires N, and other flags require nothing. */
template<class Flag, size_t Natural>
struct simd_flag_alignment : integral_constant<size_t, 1> {};

template<size_t Natural>
struct simd_flag_alignment<aligned_flag_t, Natural> : integral_constant<size_t, Natural> {};

template<size_t N, size_t Natural>
struct simd_flag_alignment<overaligned_flag_t<N>, Natural> : integral_constant<size_t, N> {};

template<size_t Natural, class... Flags>
constexpr size_t simd_required_alignment(flags<Flags...>) noexcept {
    size_t required = 1;
    ((required = required > simd_flag_alignment<Flags, Natural>::value
                     ? required
                     : simd_flag_alignment<Flags, Natural>::value), ...);
    return required;
}

/* Preconditions of partial_load/partial_store: a pointer passed with the aligned
 * or overaligned flags must be aligned as the flags require.  A violation traps
 * (fail-closed) rather than reading or writing through a misaligned pointer. */
template<size_t Natural, class Ptr, class... Flags>
inline void simd_check_flag_alignment(Ptr p, flags<Flags...> f) {
    const size_t required = simd_required_alignment<Natural>(f);
    if (required > 1 && (reinterpret_cast<uintptr_t>(p) % required) != 0) {
        __builtin_trap();
    }
}

} /* namespace detail */

template<class T, class Abi = detail::simd_native_abi<T>>
class basic_vec {
    static_assert(detail::simd_vectorizable<T> || simd_is_complex<T>::value, "basic_vec requires a vectorizable element type");
    static_assert(Abi::size >= 1 && Abi::size <= 64, "basic_vec lane count must be in [1, 64]");

    template<class, class> friend class basic_vec;
    template<size_t, class> friend class basic_mask;

public:
    using value_type = T;
    using abi_type = Abi;
    using mask_type = basic_mask<sizeof(T), Abi>;
    using size_type = simd_size_type;

    static constexpr integral_constant<simd_size_type, Abi::size> size() noexcept { return {}; }

    constexpr basic_vec() noexcept = default;

    /* Broadcast. */
    template<class U>
        requires(is_convertible_v<U, T> && !is_same_v<remove_cvref_t<U>, basic_vec>)
    constexpr basic_vec(U&& value) noexcept {
        for (simd_size_type i = 0; i < Abi::size; ++i) {
            data_[i] = static_cast<T>(value);
        }
    }

    /* Converting, same lane count. */
    template<class U, class UAbi>
        requires(UAbi::size == Abi::size && is_convertible_v<U, T>)
    constexpr basic_vec(const basic_vec<U, UAbi>& other) noexcept {
        for (simd_size_type i = 0; i < Abi::size; ++i) {
            data_[i] = static_cast<T>(other.data_[i]);
        }
    }

    /* Generator: element i = gen(integral_constant<simd_size_type, i>()). */
    template<class G>
        requires(requires(G& g) { g(integral_constant<simd_size_type, 0>()); })
    constexpr explicit basic_vec(G&& gen) {
        fill_from_generator(gen, make_index_sequence<Abi::size>());
    }

    /* Contiguous-range load of exactly size() elements. */
    template<class R, class... Flags>
        requires(requires(R& r) { ranges::data(r); ranges::size(r); })
    constexpr basic_vec(R&& r, flags<Flags...> = {}) {
        if (static_cast<size_t>(ranges::size(r)) != static_cast<size_t>(Abi::size)) {
            __builtin_trap();
        }
        const auto* p = ranges::data(r);
        for (simd_size_type i = 0; i < Abi::size; ++i) {
            data_[i] = static_cast<T>(p[i]);
        }
    }

    /* Masked load: unselected lanes are value-initialized. */
    template<class R, class... Flags>
        requires(requires(R& r) { ranges::data(r); ranges::size(r); })
    constexpr basic_vec(R&& r, const mask_type& mask, flags<Flags...> = {}) {
        if (static_cast<size_t>(ranges::size(r)) != static_cast<size_t>(Abi::size)) {
            __builtin_trap();
        }
        const auto* p = ranges::data(r);
        for (simd_size_type i = 0; i < Abi::size; ++i) {
            data_[i] = mask[i] ? static_cast<T>(p[i]) : T();
        }
    }

    constexpr value_type operator[](simd_size_type i) const noexcept {
        return data_[static_cast<size_t>(i)];
    }

    /* Complex element types: real and imaginary parts, the [simd.overview]
     * accessors and the (reals, imags) constructor. */
    using real_type = basic_vec<typename simd_real_of<T>::type, Abi>;

    constexpr basic_vec(const real_type& reals, const real_type& imags = {}) noexcept
        requires(simd_is_complex<T>::value) {
        for (simd_size_type i = 0; i < Abi::size; ++i) {
            data_[i] = T(reals[i], imags[i]);
        }
    }

    constexpr real_type real() const noexcept requires(simd_is_complex<T>::value) {
        real_type out([&](auto ic) {
            constexpr simd_size_type k = decltype(ic)::value;
            return data_[k].real();
        });
        return out;
    }

    constexpr real_type imag() const noexcept requires(simd_is_complex<T>::value) {
        real_type out([&](auto ic) {
            constexpr simd_size_type k = decltype(ic)::value;
            return data_[k].imag();
        });
        return out;
    }

    constexpr void real(const real_type& v) noexcept requires(simd_is_complex<T>::value) {
        for (simd_size_type i = 0; i < Abi::size; ++i) {
            data_[i] = T(v[i], data_[i].imag());
        }
    }

    constexpr void imag(const real_type& v) noexcept requires(simd_is_complex<T>::value) {
        for (simd_size_type i = 0; i < Abi::size; ++i) {
            data_[i] = T(data_[i].real(), v[i]);
        }
    }

    /* Unary. */
    constexpr basic_vec& operator++() noexcept { return apply_unary([](T& x) { ++x; }); }
    constexpr basic_vec operator++(int) noexcept { basic_vec old = *this; ++*this; return old; }
    constexpr basic_vec& operator--() noexcept { return apply_unary([](T& x) { --x; }); }
    constexpr basic_vec operator--(int) noexcept { basic_vec old = *this; --*this; return old; }

    constexpr mask_type operator!() const noexcept {
        mask_type m;
        for (simd_size_type i = 0; i < Abi::size; ++i) m.data_[i] = !data_[i];
        return m;
    }

    constexpr basic_vec operator~() const noexcept requires(is_integral_v<T>) {
        basic_vec r;
        for (simd_size_type i = 0; i < Abi::size; ++i) r.data_[i] = static_cast<T>(~data_[i]);
        return r;
    }

    constexpr basic_vec operator+() const noexcept { return *this; }

    constexpr basic_vec operator-() const noexcept {
        basic_vec r;
        for (simd_size_type i = 0; i < Abi::size; ++i) r.data_[i] = static_cast<T>(-data_[i]);
        return r;
    }

    /* Binary element-wise operators. */
    friend constexpr basic_vec operator+(const basic_vec& a, const basic_vec& b) noexcept { return zip(a, b, [](T x, T y) { return static_cast<T>(x + y); }); }
    friend constexpr basic_vec operator-(const basic_vec& a, const basic_vec& b) noexcept { return zip(a, b, [](T x, T y) { return static_cast<T>(x - y); }); }
    friend constexpr basic_vec operator*(const basic_vec& a, const basic_vec& b) noexcept { return zip(a, b, [](T x, T y) { return static_cast<T>(x * y); }); }
    friend constexpr basic_vec operator/(const basic_vec& a, const basic_vec& b) noexcept { return zip(a, b, [](T x, T y) { return static_cast<T>(x / y); }); }
    friend constexpr basic_vec operator%(const basic_vec& a, const basic_vec& b) noexcept requires(is_integral_v<T>) { return zip(a, b, [](T x, T y) { return static_cast<T>(x % y); }); }
    friend constexpr basic_vec operator&(const basic_vec& a, const basic_vec& b) noexcept requires(is_integral_v<T>) { return zip(a, b, [](T x, T y) { return static_cast<T>(x & y); }); }
    friend constexpr basic_vec operator|(const basic_vec& a, const basic_vec& b) noexcept requires(is_integral_v<T>) { return zip(a, b, [](T x, T y) { return static_cast<T>(x | y); }); }
    friend constexpr basic_vec operator^(const basic_vec& a, const basic_vec& b) noexcept requires(is_integral_v<T>) { return zip(a, b, [](T x, T y) { return static_cast<T>(x ^ y); }); }
    friend constexpr basic_vec operator<<(const basic_vec& a, const basic_vec& b) noexcept requires(is_integral_v<T>) { return zip(a, b, [](T x, T y) { return static_cast<T>(x << y); }); }
    friend constexpr basic_vec operator>>(const basic_vec& a, const basic_vec& b) noexcept requires(is_integral_v<T>) { return zip(a, b, [](T x, T y) { return static_cast<T>(x >> y); }); }
    friend constexpr basic_vec operator<<(const basic_vec& a, simd_size_type s) noexcept requires(is_integral_v<T>) { return shift(a, s, [](T x, int y) { return static_cast<T>(x << y); }); }
    friend constexpr basic_vec operator>>(const basic_vec& a, simd_size_type s) noexcept requires(is_integral_v<T>) { return shift(a, s, [](T x, int y) { return static_cast<T>(x >> y); }); }

    /* Compound assignment. */
    friend constexpr basic_vec& operator+=(basic_vec& a, const basic_vec& b) noexcept { return a = a + b; }
    friend constexpr basic_vec& operator-=(basic_vec& a, const basic_vec& b) noexcept { return a = a - b; }
    friend constexpr basic_vec& operator*=(basic_vec& a, const basic_vec& b) noexcept { return a = a * b; }
    friend constexpr basic_vec& operator/=(basic_vec& a, const basic_vec& b) noexcept { return a = a / b; }
    friend constexpr basic_vec& operator%=(basic_vec& a, const basic_vec& b) noexcept requires(is_integral_v<T>) { return a = a % b; }
    friend constexpr basic_vec& operator&=(basic_vec& a, const basic_vec& b) noexcept requires(is_integral_v<T>) { return a = a & b; }
    friend constexpr basic_vec& operator|=(basic_vec& a, const basic_vec& b) noexcept requires(is_integral_v<T>) { return a = a | b; }
    friend constexpr basic_vec& operator^=(basic_vec& a, const basic_vec& b) noexcept requires(is_integral_v<T>) { return a = a ^ b; }
    friend constexpr basic_vec& operator<<=(basic_vec& a, const basic_vec& b) noexcept requires(is_integral_v<T>) { return a = a << b; }
    friend constexpr basic_vec& operator>>=(basic_vec& a, const basic_vec& b) noexcept requires(is_integral_v<T>) { return a = a >> b; }
    friend constexpr basic_vec& operator<<=(basic_vec& a, simd_size_type s) noexcept requires(is_integral_v<T>) { return a = a << s; }
    friend constexpr basic_vec& operator>>=(basic_vec& a, simd_size_type s) noexcept requires(is_integral_v<T>) { return a = a >> s; }

    /* Comparisons produce a mask. */
    friend constexpr mask_type operator==(const basic_vec& a, const basic_vec& b) noexcept { return compare(a, b, [](T x, T y) { return x == y; }); }
    friend constexpr mask_type operator!=(const basic_vec& a, const basic_vec& b) noexcept { return compare(a, b, [](T x, T y) { return x != y; }); }
    friend constexpr mask_type operator<(const basic_vec& a, const basic_vec& b) noexcept { return compare(a, b, [](T x, T y) { return x < y; }); }
    friend constexpr mask_type operator<=(const basic_vec& a, const basic_vec& b) noexcept { return compare(a, b, [](T x, T y) { return x <= y; }); }
    friend constexpr mask_type operator>(const basic_vec& a, const basic_vec& b) noexcept { return compare(a, b, [](T x, T y) { return x > y; }); }
    friend constexpr mask_type operator>=(const basic_vec& a, const basic_vec& b) noexcept { return compare(a, b, [](T x, T y) { return x >= y; }); }

private:
    array<T, Abi::size> data_{};

    template<class G, size_t... I>
    constexpr void fill_from_generator(G& gen, index_sequence<I...>) {
        ((data_[I] = static_cast<T>(gen(integral_constant<simd_size_type, static_cast<simd_size_type>(I)>()))), ...);
    }

    template<class F>
    constexpr basic_vec& apply_unary(F f) noexcept {
        for (simd_size_type i = 0; i < Abi::size; ++i) f(data_[i]);
        return *this;
    }

    template<class F>
    static constexpr basic_vec zip(const basic_vec& a, const basic_vec& b, F f) noexcept {
        basic_vec r;
        for (simd_size_type i = 0; i < Abi::size; ++i) r.data_[i] = f(a.data_[i], b.data_[i]);
        return r;
    }

    template<class F>
    static constexpr basic_vec shift(const basic_vec& a, simd_size_type s, F f) noexcept {
        basic_vec r;
        for (simd_size_type i = 0; i < Abi::size; ++i) r.data_[i] = f(a.data_[i], s);
        return r;
    }

    template<class F>
    static constexpr mask_type compare(const basic_vec& a, const basic_vec& b, F f) noexcept {
        mask_type m;
        for (simd_size_type i = 0; i < Abi::size; ++i) m.data_[i] = f(a.data_[i], b.data_[i]);
        return m;
    }
};

template<size_t Bytes, class Abi>
class basic_mask {
    template<class, class> friend class basic_vec;
    template<size_t, class> friend class basic_mask;

public:
    using value_type = bool;
    using abi_type = Abi;
    using size_type = simd_size_type;

    static constexpr integral_constant<simd_size_type, Abi::size> size() noexcept { return {}; }

    constexpr basic_mask() noexcept = default;

    constexpr explicit basic_mask(bool value) noexcept {
        for (simd_size_type i = 0; i < Abi::size; ++i) data_[i] = value;
    }

    /* [simd.mask.ctor]: conversion from a mask of the same lane count. */
    template<size_t UBytes, class UAbi>
        requires(UAbi::size == Abi::size)
    constexpr explicit basic_mask(const basic_mask<UBytes, UAbi>& other) noexcept {
        for (simd_size_type i = 0; i < Abi::size; ++i) {
            data_[i] = other.data_[i];
        }
    }

    /* [simd.mask.ctor]: generator; each lane is gen(integral_constant<i>). */
    template<class G>
        requires(is_same_v<decltype(declval<G&>()(integral_constant<simd_size_type, 0>())), bool>)
    constexpr explicit basic_mask(G&& gen) {
        fill_from_generator(gen, make_index_sequence<Abi::size>());
    }

    /* [simd.mask.ctor]: from a bitset with one bit per lane. */
    template<class T>
        requires(is_same_v<T, bitset<Abi::size>>)
    constexpr basic_mask(const T& b) noexcept {
        for (simd_size_type i = 0; i < Abi::size; ++i) {
            data_[i] = b[static_cast<size_t>(i)];
        }
    }

    /* [simd.mask.ctor]: from an unsigned bit pattern; lanes past the value's
     * bit width are false. */
    template<class T>
        requires(is_integral_v<T> && is_unsigned_v<T> && !is_same_v<T, bool>)
    constexpr explicit basic_mask(T val) noexcept {
        for (simd_size_type i = 0; i < Abi::size; ++i) {
            const bool in_range = static_cast<size_t>(i) < static_cast<size_t>(numeric_limits<T>::digits);
            data_[i] = in_range && ((static_cast<T>(val >> i) & static_cast<T>(1)) != 0);
        }
    }

private:
    template<class G, size_t... I>
    constexpr void fill_from_generator(G& gen, index_sequence<I...>) {
        ((data_[I] = static_cast<bool>(gen(integral_constant<simd_size_type, static_cast<simd_size_type>(I)>()))), ...);
    }

public:
    constexpr bool operator[](simd_size_type i) const noexcept {
        return data_[static_cast<size_t>(i)];
    }

    constexpr basic_mask operator!() const noexcept {
        basic_mask r;
        for (simd_size_type i = 0; i < Abi::size; ++i) r.data_[i] = !data_[i];
        return r;
    }

    friend constexpr basic_mask operator&&(const basic_mask& a, const basic_mask& b) noexcept { return zip(a, b, [](bool x, bool y) { return x && y; }); }
    friend constexpr basic_mask operator||(const basic_mask& a, const basic_mask& b) noexcept { return zip(a, b, [](bool x, bool y) { return x || y; }); }
    friend constexpr basic_mask operator&(const basic_mask& a, const basic_mask& b) noexcept { return zip(a, b, [](bool x, bool y) { return x && y; }); }
    friend constexpr basic_mask operator|(const basic_mask& a, const basic_mask& b) noexcept { return zip(a, b, [](bool x, bool y) { return x || y; }); }
    friend constexpr basic_mask operator^(const basic_mask& a, const basic_mask& b) noexcept { return zip(a, b, [](bool x, bool y) { return x != y; }); }

private:
    array<bool, Abi::size> data_{};

    template<class F>
    static constexpr basic_mask zip(const basic_mask& a, const basic_mask& b, F f) noexcept {
        basic_mask r;
        for (simd_size_type i = 0; i < Abi::size; ++i) r.data_[i] = f(a.data_[i], b.data_[i]);
        return r;
    }
};

template<class T, simd_size_type N = detail::simd_native_width<T>>
using vec = basic_vec<T, fixed_size_abi<N>>;

template<class T, simd_size_type N = detail::simd_native_width<T>>
using mask = typename vec<T, N>::mask_type;

/* ------------------------------------------------------------------ */
/* Reductions                                                          */
/* ------------------------------------------------------------------ */

template<class BinaryOperation> struct simd_is_mask_type : false_type {};
template<size_t Bytes, class Abi> struct simd_is_mask_type<basic_mask<Bytes, Abi>> : true_type {};

template<class T, class Abi, class BinaryOperation = plus<>>
    requires(!simd_is_mask_type<BinaryOperation>::value)
constexpr T reduce(const basic_vec<T, Abi>& x, BinaryOperation binary_op = {}) {
    T acc = x[0];
    for (simd_size_type i = 1; i < Abi::size; ++i) acc = static_cast<T>(binary_op(acc, x[i]));
    return acc;
}

/* Combines the selected lanes; returns identity_element when none is selected. */
template<class T, class Abi, class BinaryOperation = plus<>>
constexpr T reduce(const basic_vec<T, Abi>& x, const typename basic_vec<T, Abi>::mask_type& mask,
                   BinaryOperation binary_op = {}, type_identity_t<T> identity_element = T()) {
    T acc = identity_element;
    bool any = false;
    for (simd_size_type i = 0; i < Abi::size; ++i) {
        if (!mask[i]) continue;
        acc = any ? static_cast<T>(binary_op(acc, x[i])) : static_cast<T>(binary_op(identity_element, x[i]));
        any = true;
    }
    return acc;
}

template<class T, class Abi>
constexpr T reduce_min(const basic_vec<T, Abi>& x) noexcept {
    T best = x[0];
    for (simd_size_type i = 1; i < Abi::size; ++i) if (x[i] < best) best = x[i];
    return best;
}

template<class T, class Abi>
constexpr T reduce_min(const basic_vec<T, Abi>& x, const typename basic_vec<T, Abi>::mask_type& mask) noexcept {
    T best = numeric_limits<T>::max();
    for (simd_size_type i = 0; i < Abi::size; ++i) if (mask[i] && x[i] < best) best = x[i];
    return best;
}

template<class T, class Abi>
constexpr T reduce_max(const basic_vec<T, Abi>& x) noexcept {
    T best = x[0];
    for (simd_size_type i = 1; i < Abi::size; ++i) if (x[i] > best) best = x[i];
    return best;
}

template<class T, class Abi>
constexpr T reduce_max(const basic_vec<T, Abi>& x, const typename basic_vec<T, Abi>::mask_type& mask) noexcept {
    T best = numeric_limits<T>::lowest();
    for (simd_size_type i = 0; i < Abi::size; ++i) if (mask[i] && x[i] > best) best = x[i];
    return best;
}

template<size_t Bytes, class Abi>
constexpr bool all_of(const basic_mask<Bytes, Abi>& m) noexcept {
    for (simd_size_type i = 0; i < Abi::size; ++i) if (!m[i]) return false;
    return true;
}

template<size_t Bytes, class Abi>
constexpr bool any_of(const basic_mask<Bytes, Abi>& m) noexcept {
    for (simd_size_type i = 0; i < Abi::size; ++i) if (m[i]) return true;
    return false;
}

template<size_t Bytes, class Abi>
constexpr bool none_of(const basic_mask<Bytes, Abi>& m) noexcept {
    return !any_of(m);
}

template<size_t Bytes, class Abi>
constexpr simd_size_type reduce_count(const basic_mask<Bytes, Abi>& m) noexcept {
    simd_size_type count = 0;
    for (simd_size_type i = 0; i < Abi::size; ++i) if (m[i]) ++count;
    return count;
}

/* Lowest index whose lane is true.  Undefined when no lane is true. */
template<size_t Bytes, class Abi>
constexpr simd_size_type reduce_min_index(const basic_mask<Bytes, Abi>& m) noexcept {
    for (simd_size_type i = 0; i < Abi::size; ++i) if (m[i]) return i;
    __builtin_trap();
}

template<size_t Bytes, class Abi>
constexpr simd_size_type reduce_max_index(const basic_mask<Bytes, Abi>& m) noexcept {
    for (simd_size_type i = Abi::size; i > 0; --i) if (m[i - 1]) return i - 1;
    __builtin_trap();
}

/* ------------------------------------------------------------------ */
/* Element-wise algorithms and math                                    */
/* ------------------------------------------------------------------ */

template<class T, class Abi>
constexpr basic_vec<T, Abi> min(const basic_vec<T, Abi>& a, const basic_vec<T, Abi>& b) noexcept {
    basic_vec<T, Abi> out([&](auto ic) {
        const simd_size_type k = decltype(ic)::value;
        return a[k] < b[k] ? a[k] : b[k];
    });
    return out;
}

template<class T, class Abi>
constexpr basic_vec<T, Abi> max(const basic_vec<T, Abi>& a, const basic_vec<T, Abi>& b) noexcept {
    basic_vec<T, Abi> out([&](auto ic) {
        const simd_size_type k = decltype(ic)::value;
        return a[k] > b[k] ? a[k] : b[k];
    });
    return out;
}

template<class T, class Abi>
constexpr basic_vec<T, Abi> clamp(const basic_vec<T, Abi>& v, const basic_vec<T, Abi>& lo,
                                  const basic_vec<T, Abi>& hi) {
    return min(max(v, lo), hi);
}

template<signed_integral T, class Abi>
constexpr basic_vec<T, Abi> abs(const basic_vec<T, Abi>& j) {
    basic_vec<T, Abi> out([&](auto ic) {
        const simd_size_type k = decltype(ic)::value;
        return j[k] < 0 ? static_cast<T>(-j[k]) : j[k];
    });
    return out;
}

template<floating_point T, class Abi>
constexpr basic_vec<T, Abi> abs(const basic_vec<T, Abi>& j) {
    basic_vec<T, Abi> out([&](auto ic) {
        const simd_size_type k = decltype(ic)::value;
        return j[k] < T(0) ? -j[k] : j[k];
    });
    return out;
}

template<floating_point T, class Abi>
constexpr basic_vec<T, Abi> sqrt(const basic_vec<T, Abi>& x) {
    basic_vec<T, Abi> out([&](auto ic) {
        const simd_size_type k = decltype(ic)::value;
        return static_cast<T>(std::sqrt(x[k]));
    });
    return out;
}

template<floating_point T, class Abi>
constexpr basic_vec<T, Abi> fma(const basic_vec<T, Abi>& x, const basic_vec<T, Abi>& y,
                                const basic_vec<T, Abi>& z) {
    basic_vec<T, Abi> out([&](auto ic) {
        const simd_size_type k = decltype(ic)::value;
        return static_cast<T>(std::fma(x[k], y[k], z[k]));
    });
    return out;
}

/* ------------------------------------------------------------------ */
/* Contiguous-range loads and stores                                   */
/* ------------------------------------------------------------------ */

template<class V = void, class R, class... Flags>
constexpr auto unchecked_load(R&& r, flags<Flags...> = {}) {
    using E = remove_cvref_t<decltype(*ranges::data(r))>;
    using Out = conditional_t<is_void_v<V>, vec<E>, V>;
    return Out(r);
}

template<class T, class Abi, class R, class... Flags>
constexpr void unchecked_store(const basic_vec<T, Abi>& v, R&& r, flags<Flags...> = {}) {
    auto* p = ranges::data(r);
    for (simd_size_type i = 0; i < Abi::size; ++i) {
        p[i] = static_cast<remove_cvref_t<decltype(p[0])>>(v[i]);
    }
}

/* Masked load: lanes whose mask bit is false are value-initialized. */
template<class V = void, class R, class M, class... Flags>
    requires(simd_is_mask_type<M>::value)
constexpr auto unchecked_load(R&& r, const M& mask, flags<Flags...> = {}) {
    using E = remove_cvref_t<decltype(*ranges::data(r))>;
    using Out = conditional_t<is_void_v<V>, vec<E>, V>;
    const auto* p = ranges::data(r);
    return Out([&](auto ic) {
        constexpr simd_size_type k = decltype(ic)::value;
        return mask[k] ? static_cast<typename Out::value_type>(p[k]) : typename Out::value_type();
    });
}

/* Partial load: lanes at or past the end of the range are value-initialized. */
template<class V = void, class R, class... Flags>
constexpr auto partial_load(R&& r, flags<Flags...> f = {}) {
    using E = remove_cvref_t<decltype(*ranges::data(r))>;
    using Out = conditional_t<is_void_v<V>, vec<E>, V>;
    const auto* p = ranges::data(r);
    detail::simd_check_flag_alignment<alignof(Out)>(p, f);
    const size_t n = static_cast<size_t>(ranges::size(r));
    return Out([&](auto ic) {
        constexpr simd_size_type k = decltype(ic)::value;
        return static_cast<size_t>(k) < n ? static_cast<typename Out::value_type>(p[k])
                                          : typename Out::value_type();
    });
}

/* Masked partial load: selected lanes past the end of the range are value-initialized. */
template<class V = void, class R, class M, class... Flags>
    requires(simd_is_mask_type<M>::value)
constexpr auto partial_load(R&& r, const M& mask, flags<Flags...> f = {}) {
    using E = remove_cvref_t<decltype(*ranges::data(r))>;
    using Out = conditional_t<is_void_v<V>, vec<E>, V>;
    const auto* p = ranges::data(r);
    detail::simd_check_flag_alignment<alignof(Out)>(p, f);
    const size_t n = static_cast<size_t>(ranges::size(r));
    return Out([&](auto ic) {
        constexpr simd_size_type k = decltype(ic)::value;
        return (mask[k] && static_cast<size_t>(k) < n)
                   ? static_cast<typename Out::value_type>(p[k])
                   : typename Out::value_type();
    });
}

template<class T, class Abi, class R, class... Flags>
constexpr void unchecked_store(const basic_vec<T, Abi>& v, const typename basic_vec<T, Abi>::mask_type& mask,
                               R&& r, flags<Flags...> = {}) {
    auto* p = ranges::data(r);
    for (simd_size_type i = 0; i < Abi::size; ++i) {
        if (mask[i]) p[i] = static_cast<remove_cvref_t<decltype(p[0])>>(v[i]);
    }
}

/* Partial store: writes only the lanes that fall inside the range. */
template<class T, class Abi, class R, class... Flags>
constexpr void partial_store(const basic_vec<T, Abi>& v, R&& r, flags<Flags...> f = {}) {
    auto* p = ranges::data(r);
    detail::simd_check_flag_alignment<alignof(basic_vec<T, Abi>)>(p, f);
    const size_t n = static_cast<size_t>(ranges::size(r));
    for (simd_size_type i = 0; i < Abi::size; ++i) {
        if (static_cast<size_t>(i) < n) p[i] = static_cast<remove_cvref_t<decltype(p[0])>>(v[i]);
    }
}

template<class T, class Abi, class M, class R, class... Flags>
    requires(simd_is_mask_type<M>::value)
constexpr void partial_store(const basic_vec<T, Abi>& v, const M& mask, R&& r, flags<Flags...> f = {}) {
    auto* p = ranges::data(r);
    detail::simd_check_flag_alignment<alignof(basic_vec<T, Abi>)>(p, f);
    const size_t n = static_cast<size_t>(ranges::size(r));
    for (simd_size_type i = 0; i < Abi::size; ++i) {
        if (mask[i] && static_cast<size_t>(i) < n) p[i] = static_cast<remove_cvref_t<decltype(p[0])>>(v[i]);
    }
}

/* Gather: lane i reads r[indices[i]]. The unchecked form assumes every index
 * is in range. */
template<class V = void, class R, class I, class IAbi, class... Flags>
    requires(is_integral_v<typename basic_vec<I, IAbi>::value_type>)
constexpr auto unchecked_gather_from(R&& r, const basic_vec<I, IAbi>& indices, flags<Flags...> = {}) {
    using E = remove_cvref_t<decltype(*ranges::data(r))>;
    using Out = conditional_t<is_void_v<V>, vec<E, static_cast<simd_size_type>(IAbi::size)>, V>;
    const auto* p = ranges::data(r);
    return Out([&](auto ic) {
        constexpr simd_size_type k = decltype(ic)::value;
        return static_cast<typename Out::value_type>(p[indices[k]]);
    });
}

/* Partial gather: lanes whose index falls outside the range are value-initialized. */
template<class V = void, class R, class I, class IAbi, class... Flags>
    requires(is_integral_v<typename basic_vec<I, IAbi>::value_type>)
constexpr auto partial_gather_from(R&& r, const basic_vec<I, IAbi>& indices, flags<Flags...> = {}) {
    using E = remove_cvref_t<decltype(*ranges::data(r))>;
    using Out = conditional_t<is_void_v<V>, vec<E, static_cast<simd_size_type>(IAbi::size)>, V>;
    const auto* p = ranges::data(r);
    const size_t n = static_cast<size_t>(ranges::size(r));
    return Out([&](auto ic) {
        constexpr simd_size_type k = decltype(ic)::value;
        const size_t idx = static_cast<size_t>(indices[k]);
        return idx < n ? static_cast<typename Out::value_type>(p[idx]) : typename Out::value_type();
    });
}

/* Scatter: lane i writes r[indices[i]]. The unchecked form assumes every index
 * is in range. */
template<class T, class Abi, class I, class IAbi, class R, class... Flags>
    requires(is_integral_v<typename basic_vec<I, IAbi>::value_type> && IAbi::size == Abi::size)
constexpr void unchecked_scatter_to(const basic_vec<T, Abi>& v, const basic_vec<I, IAbi>& indices,
                                    R&& r, flags<Flags...> = {}) {
    auto* p = ranges::data(r);
    for (simd_size_type i = 0; i < Abi::size; ++i) {
        p[indices[i]] = static_cast<remove_cvref_t<decltype(p[0])>>(v[i]);
    }
}

/* Partial scatter: lanes whose index falls outside the range are not written. */
template<class T, class Abi, class I, class IAbi, class R, class... Flags>
    requires(is_integral_v<typename basic_vec<I, IAbi>::value_type> && IAbi::size == Abi::size)
constexpr void partial_scatter_to(const basic_vec<T, Abi>& v, const basic_vec<I, IAbi>& indices,
                                  R&& r, flags<Flags...> = {}) {
    auto* p = ranges::data(r);
    const size_t n = static_cast<size_t>(ranges::size(r));
    for (simd_size_type i = 0; i < Abi::size; ++i) {
        const size_t idx = static_cast<size_t>(indices[i]);
        if (idx < n) p[idx] = static_cast<remove_cvref_t<decltype(p[0])>>(v[i]);
    }
}

/* (first, n) and (first, last) pointer-range forms of the contiguous load/store. */
template<class V = void, class It, class... Flags>
    requires(is_pointer_v<It>)
constexpr auto unchecked_load(It first, size_t n, flags<Flags...> = {}) {
    using E = remove_cvref_t<decltype(*first)>;
    using Out = conditional_t<is_void_v<V>, vec<E>, V>;
    if (n != static_cast<size_t>(Out::size())) __builtin_trap();
    return Out([&](auto ic) {
        constexpr simd_size_type k = decltype(ic)::value;
        return static_cast<typename Out::value_type>(first[k]);
    });
}

template<class V = void, class It, class... Flags>
    requires(is_pointer_v<It>)
constexpr auto partial_load(It first, size_t n, flags<Flags...> f = {}) {
    using E = remove_cvref_t<decltype(*first)>;
    using Out = conditional_t<is_void_v<V>, vec<E>, V>;
    detail::simd_check_flag_alignment<alignof(Out)>(first, f);
    return Out([&](auto ic) {
        constexpr simd_size_type k = decltype(ic)::value;
        return static_cast<size_t>(k) < n ? static_cast<typename Out::value_type>(first[k])
                                          : typename Out::value_type();
    });
}

template<class V = void, class It, class... Flags>
    requires(is_pointer_v<It>)
constexpr auto partial_load(It first, It last, flags<Flags...> f = {}) {
    return partial_load<V>(first, static_cast<size_t>(last - first), f);
}

template<class T, class Abi, class It, class... Flags>
    requires(is_pointer_v<It>)
constexpr void unchecked_store(const basic_vec<T, Abi>& v, It first, size_t n, flags<Flags...> = {}) {
    if (n != static_cast<size_t>(Abi::size)) __builtin_trap();
    for (simd_size_type i = 0; i < Abi::size; ++i) {
        first[i] = static_cast<remove_cvref_t<decltype(*first)>>(v[i]);
    }
}

template<class T, class Abi, class It, class... Flags>
    requires(is_pointer_v<It>)
constexpr void partial_store(const basic_vec<T, Abi>& v, It first, size_t n, flags<Flags...> f = {}) {
    detail::simd_check_flag_alignment<alignof(basic_vec<T, Abi>)>(first, f);
    for (simd_size_type i = 0; i < Abi::size; ++i) {
        if (static_cast<size_t>(i) < n) first[i] = static_cast<remove_cvref_t<decltype(*first)>>(v[i]);
    }
}

} /* namespace simd */
} /* namespace std */

#endif /* RIN_LIBCXX_CXX23_DIALECT */
#endif /* RINCXX_SIMD_H */
