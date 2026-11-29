/*
 * RinOS C++ <linalg>
 * C++26 basic linear algebra subprograms over std::mdspan (non-execution-policy
 * overloads).  Implemented: BLAS level 1 (scale, copy, add, swap_elements,
 * dot, dotc, vector_two_norm, vector_abs_sum, vector_idx_abs_max), matrix
 * norms (matrix_frob_norm, matrix_one_norm, matrix_inf_norm), BLAS level 2
 * matrix_vector_product, BLAS level 3 matrix_product, and layout_blas_packed.
 *
 * Not yet implemented: execution-policy overloads, symmetric/hermitian/
 * triangular products and solves, scaled/conjugated/transposed accessors.
 */

#ifndef RINCXX_LINALG_H
#define RINCXX_LINALG_H

#include "rincxx.h"
#include "version.h"

#if defined(RIN_LIBCXX_CXX23_DIALECT)

#include "cmath.h"
#include "mdspan.h"
#include "type_traits.h"
#include "utility.h"

namespace std {
namespace linalg {

struct upper_triangle_t {};
struct lower_triangle_t {};
struct column_major_t {};
struct row_major_t {};
inline constexpr upper_triangle_t upper_triangle{};
inline constexpr lower_triangle_t lower_triangle{};
inline constexpr column_major_t column_major{};
inline constexpr row_major_t row_major{};

namespace detail {

template<class T>
struct is_mdspan_value : false_type {};

template<class T, class E, class L, class A>
struct is_mdspan_value<mdspan<T, E, L, A>> : true_type {};

template<class T>
concept linalg_mdspan = is_mdspan_value<T>::value;

template<class T>
concept linalg_scalar = !linalg_mdspan<T>;

template<class V>
concept linalg_vector_view = linalg_mdspan<V> && V::rank() == 1;

template<class M>
concept linalg_matrix_view = linalg_mdspan<M> && M::rank() == 2;

template<class T>
constexpr T linalg_conj(const T& x) {
    if constexpr (is_arithmetic_v<T>) {
        return x;
    } else {
        return conj(x);
    }
}

template<class T>
constexpr auto linalg_abs(const T& x) {
    using std::abs;
    return abs(x);
}

template<class T>
constexpr auto linalg_sqrt(const T& x) {
    using std::sqrt;
    return sqrt(x);
}

template<class Left, class Right>
constexpr bool linalg_same_extent(Left left, Right right) noexcept {
    return static_cast<size_t>(left) == static_cast<size_t>(right);
}

[[noreturn]] inline void linalg_contract_fail() noexcept {
    __builtin_trap();
}

template<class T>
using linalg_product_t = decltype(declval<T>() * declval<T>());

} /* namespace detail */

/* ------------------------------------------------------------------ */
/* layout_blas_packed                                                  */
/* ------------------------------------------------------------------ */

template<class Triangle, class StorageOrder>
class layout_blas_packed {
    static_assert(is_same_v<Triangle, upper_triangle_t> ||
                  is_same_v<Triangle, lower_triangle_t>,
                  "layout_blas_packed requires an upper or lower triangle tag");
    static_assert(is_same_v<StorageOrder, column_major_t> ||
                  is_same_v<StorageOrder, row_major_t>,
                  "layout_blas_packed requires a column-major or row-major tag");

public:
    using triangle_type = Triangle;
    using storage_order_type = StorageOrder;

    template<class Extents>
    class mapping {
    public:
        using extents_type = Extents;
        using index_type = typename Extents::index_type;
        using size_type = typename Extents::size_type;
        using rank_type = size_t;
        using layout_type = layout_blas_packed;

        constexpr mapping() noexcept = default;

        constexpr mapping(const extents_type& e) noexcept : extents_(e) {
            if (e.extent(0) != e.extent(1)) detail::linalg_contract_fail();
        }

        template<class OtherExtents>
        constexpr explicit mapping(const typename layout_blas_packed::template mapping<OtherExtents>& other) noexcept
            : extents_(other.extents()) {}

        constexpr const extents_type& extents() const noexcept { return extents_; }

        constexpr index_type required_span_size() const noexcept {
            const index_type n = extents_.extent(0);
            return static_cast<index_type>(n * (n + 1) / 2);
        }

        template<class Index0, class Index1>
        constexpr index_type operator()(Index0 i0, Index1 i1) const noexcept {
            index_type i = static_cast<index_type>(i0);
            index_type j = static_cast<index_type>(i1);
            if (i > j) {
                index_type t = i;
                i = j;
                j = t;
            }
            /* Mirrors the packed-index contract of [linalg.algs.blas1] for
             * the stored triangle; the reflected branch addresses the same
             * element as its transpose. */
            const index_type n = extents_.extent(0);
            if ((is_same_v<StorageOrder, column_major_t> &&
                 is_same_v<Triangle, upper_triangle_t>) ||
                (is_same_v<StorageOrder, row_major_t> &&
                 is_same_v<Triangle, lower_triangle_t>)) {
                return static_cast<index_type>(i + j * (j + 1) / 2);
            }
            return static_cast<index_type>(j + n * i - i * (i + 1) / 2);
        }

        static constexpr bool is_always_unique() noexcept { return true; }
        static constexpr bool is_always_exhaustive() noexcept { return true; }
        static constexpr bool is_always_strided() noexcept { return false; }
        constexpr bool is_unique() const noexcept { return true; }
        constexpr bool is_exhaustive() const noexcept { return true; }
        constexpr bool is_strided() const noexcept { return false; }

        template<class OtherExtents>
        friend constexpr bool operator==(const mapping& lhs,
                                         const typename layout_blas_packed::template mapping<OtherExtents>& rhs) noexcept {
            return lhs.extents() == rhs.extents();
        }

    private:
        extents_type extents_{};
    };
};

/* ------------------------------------------------------------------ */
/* BLAS level 1                                                        */
/* ------------------------------------------------------------------ */

template<detail::linalg_scalar Scalar, detail::linalg_vector_view InOutVec>
constexpr void scale(Scalar alpha, InOutVec x) {
    for (size_t i = 0; i < static_cast<size_t>(x.extent(0)); ++i) {
        x(i) = static_cast<typename InOutVec::value_type>(alpha * x(i));
    }
}

template<detail::linalg_vector_view InVec, detail::linalg_vector_view OutVec>
constexpr void copy(InVec x, OutVec y) {
    if (!detail::linalg_same_extent(x.extent(0), y.extent(0))) detail::linalg_contract_fail();
    for (size_t i = 0; i < static_cast<size_t>(x.extent(0)); ++i) {
        y(i) = x(i);
    }
}

template<detail::linalg_vector_view InVec1, detail::linalg_vector_view InVec2,
         detail::linalg_vector_view OutVec>
constexpr void add(InVec1 x, InVec2 y, OutVec z) {
    if (!detail::linalg_same_extent(x.extent(0), y.extent(0)) ||
        !detail::linalg_same_extent(x.extent(0), z.extent(0))) {
        detail::linalg_contract_fail();
    }
    for (size_t i = 0; i < static_cast<size_t>(x.extent(0)); ++i) {
        z(i) = static_cast<typename OutVec::value_type>(x(i) + y(i));
    }
}

template<detail::linalg_vector_view InOutVec1, detail::linalg_vector_view InOutVec2>
constexpr void swap_elements(InOutVec1 x, InOutVec2 y) {
    if (!detail::linalg_same_extent(x.extent(0), y.extent(0))) detail::linalg_contract_fail();
    for (size_t i = 0; i < static_cast<size_t>(x.extent(0)); ++i) {
        auto tmp = x(i);
        x(i) = y(i);
        y(i) = tmp;
    }
}

template<detail::linalg_vector_view InVec1, detail::linalg_vector_view InVec2,
         detail::linalg_scalar Scalar>
constexpr Scalar dot(InVec1 v1, InVec2 v2, Scalar init) {
    if (!detail::linalg_same_extent(v1.extent(0), v2.extent(0))) detail::linalg_contract_fail();
    Scalar sum = init;
    for (size_t i = 0; i < static_cast<size_t>(v1.extent(0)); ++i) {
        sum = static_cast<Scalar>(sum + v1(i) * v2(i));
    }
    return sum;
}

template<detail::linalg_vector_view InVec1, detail::linalg_vector_view InVec2>
constexpr auto dot(InVec1 v1, InVec2 v2) {
    using R = detail::linalg_product_t<typename InVec1::value_type>;
    return dot(v1, v2, R{});
}

template<detail::linalg_vector_view InVec1, detail::linalg_vector_view InVec2,
         detail::linalg_scalar Scalar>
constexpr Scalar dotc(InVec1 v1, InVec2 v2, Scalar init) {
    if (!detail::linalg_same_extent(v1.extent(0), v2.extent(0))) detail::linalg_contract_fail();
    Scalar sum = init;
    for (size_t i = 0; i < static_cast<size_t>(v1.extent(0)); ++i) {
        sum = static_cast<Scalar>(sum + detail::linalg_conj(v1(i)) * v2(i));
    }
    return sum;
}

template<detail::linalg_vector_view InVec1, detail::linalg_vector_view InVec2>
constexpr auto dotc(InVec1 v1, InVec2 v2) {
    using R = detail::linalg_product_t<typename InVec1::value_type>;
    return dotc(v1, v2, R{});
}

/* init is the starting value of the accumulated sum of squares, so the
 * result is sqrt(init + sum |v_i|^2). */
template<detail::linalg_vector_view InVec, detail::linalg_scalar Scalar>
constexpr Scalar vector_two_norm(InVec v, Scalar init) {
    Scalar sum = init;
    for (size_t i = 0; i < static_cast<size_t>(v.extent(0)); ++i) {
        const Scalar a = static_cast<Scalar>(detail::linalg_abs(v(i)));
        sum = static_cast<Scalar>(sum + a * a);
    }
    return static_cast<Scalar>(detail::linalg_sqrt(sum));
}

template<detail::linalg_vector_view InVec>
constexpr auto vector_two_norm(InVec v) {
    using R = detail::linalg_product_t<typename InVec::value_type>;
    return vector_two_norm(v, R{});
}

template<detail::linalg_vector_view InVec, detail::linalg_scalar Scalar>
constexpr Scalar vector_abs_sum(InVec v, Scalar init) {
    Scalar sum = init;
    for (size_t i = 0; i < static_cast<size_t>(v.extent(0)); ++i) {
        sum = static_cast<Scalar>(sum + detail::linalg_abs(v(i)));
    }
    return sum;
}

template<detail::linalg_vector_view InVec>
constexpr auto vector_abs_sum(InVec v) {
    using R = decltype(detail::linalg_abs(declval<typename InVec::value_type>()));
    return vector_abs_sum(v, R{});
}

/* Returns the index of the first element of maximal magnitude. */
template<detail::linalg_vector_view InVec>
constexpr typename InVec::size_type vector_idx_abs_max(InVec v) {
    using index_type = typename InVec::size_type;
    if (v.extent(0) == 0) detail::linalg_contract_fail();
    index_type best = 0;
    auto best_value = detail::linalg_abs(v(0));
    for (size_t i = 1; i < static_cast<size_t>(v.extent(0)); ++i) {
        auto candidate = detail::linalg_abs(v(i));
        if (candidate > best_value) {
            best_value = candidate;
            best = static_cast<index_type>(i);
        }
    }
    return best;
}

/* ------------------------------------------------------------------ */
/* Matrix norms                                                        */
/* ------------------------------------------------------------------ */

template<detail::linalg_matrix_view InMat, detail::linalg_scalar Scalar>
constexpr Scalar matrix_frob_norm(InMat A, Scalar init) {
    Scalar sum = init;
    for (size_t i = 0; i < static_cast<size_t>(A.extent(0)); ++i) {
        for (size_t j = 0; j < static_cast<size_t>(A.extent(1)); ++j) {
            const Scalar a = static_cast<Scalar>(detail::linalg_abs(A(i, j)));
            sum = static_cast<Scalar>(sum + a * a);
        }
    }
    return static_cast<Scalar>(detail::linalg_sqrt(sum));
}

template<detail::linalg_matrix_view InMat>
constexpr auto matrix_frob_norm(InMat A) {
    using R = detail::linalg_product_t<typename InMat::value_type>;
    return matrix_frob_norm(A, R{});
}

/* Maximum absolute column sum, combined with init by max. */
template<detail::linalg_matrix_view InMat, detail::linalg_scalar Scalar>
constexpr Scalar matrix_one_norm(InMat A, Scalar init) {
    Scalar best = init;
    for (size_t j = 0; j < static_cast<size_t>(A.extent(1)); ++j) {
        Scalar column = Scalar{};
        for (size_t i = 0; i < static_cast<size_t>(A.extent(0)); ++i) {
            column = static_cast<Scalar>(column + detail::linalg_abs(A(i, j)));
        }
        if (column > best) best = column;
    }
    return best;
}

template<detail::linalg_matrix_view InMat>
constexpr auto matrix_one_norm(InMat A) {
    using R = decltype(detail::linalg_abs(declval<typename InMat::value_type>()));
    return matrix_one_norm(A, R{});
}

/* Maximum absolute row sum, combined with init by max. */
template<detail::linalg_matrix_view InMat, detail::linalg_scalar Scalar>
constexpr Scalar matrix_inf_norm(InMat A, Scalar init) {
    Scalar best = init;
    for (size_t i = 0; i < static_cast<size_t>(A.extent(0)); ++i) {
        Scalar row = Scalar{};
        for (size_t j = 0; j < static_cast<size_t>(A.extent(1)); ++j) {
            row = static_cast<Scalar>(row + detail::linalg_abs(A(i, j)));
        }
        if (row > best) best = row;
    }
    return best;
}

template<detail::linalg_matrix_view InMat>
constexpr auto matrix_inf_norm(InMat A) {
    using R = decltype(detail::linalg_abs(declval<typename InMat::value_type>()));
    return matrix_inf_norm(A, R{});
}

/* ------------------------------------------------------------------ */
/* BLAS level 2 and 3                                                  */
/* ------------------------------------------------------------------ */

/* y = A x; y must not alias x. */
template<detail::linalg_matrix_view InMat, detail::linalg_vector_view InVec,
         detail::linalg_vector_view OutVec>
constexpr void matrix_vector_product(InMat A, InVec x, OutVec y) {
    if (!detail::linalg_same_extent(A.extent(1), x.extent(0)) ||
        !detail::linalg_same_extent(A.extent(0), y.extent(0))) {
        detail::linalg_contract_fail();
    }
    for (size_t i = 0; i < static_cast<size_t>(A.extent(0)); ++i) {
        typename OutVec::value_type sum{};
        for (size_t j = 0; j < static_cast<size_t>(A.extent(1)); ++j) {
            sum = static_cast<typename OutVec::value_type>(sum + A(i, j) * x(j));
        }
        y(i) = sum;
    }
}

/* z = y + A x; z must not alias x. */
template<detail::linalg_matrix_view InMat, detail::linalg_vector_view InVec1,
         detail::linalg_vector_view InVec2, detail::linalg_vector_view OutVec>
constexpr void matrix_vector_product(InMat A, InVec1 x, InVec2 y, OutVec z) {
    if (!detail::linalg_same_extent(A.extent(1), x.extent(0)) ||
        !detail::linalg_same_extent(A.extent(0), y.extent(0)) ||
        !detail::linalg_same_extent(A.extent(0), z.extent(0))) {
        detail::linalg_contract_fail();
    }
    for (size_t i = 0; i < static_cast<size_t>(A.extent(0)); ++i) {
        typename OutVec::value_type sum = static_cast<typename OutVec::value_type>(y(i));
        for (size_t j = 0; j < static_cast<size_t>(A.extent(1)); ++j) {
            sum = static_cast<typename OutVec::value_type>(sum + A(i, j) * x(j));
        }
        z(i) = sum;
    }
}

/* C = A B; C must not alias A or B. */
template<detail::linalg_matrix_view InMat1, detail::linalg_matrix_view InMat2,
         detail::linalg_matrix_view OutMat>
constexpr void matrix_product(InMat1 A, InMat2 B, OutMat C) {
    if (!detail::linalg_same_extent(A.extent(1), B.extent(0)) ||
        !detail::linalg_same_extent(A.extent(0), C.extent(0)) ||
        !detail::linalg_same_extent(B.extent(1), C.extent(1))) {
        detail::linalg_contract_fail();
    }
    for (size_t i = 0; i < static_cast<size_t>(A.extent(0)); ++i) {
        for (size_t j = 0; j < static_cast<size_t>(B.extent(1)); ++j) {
            typename OutMat::value_type sum{};
            for (size_t k = 0; k < static_cast<size_t>(A.extent(1)); ++k) {
                sum = static_cast<typename OutMat::value_type>(sum + A(i, k) * B(k, j));
            }
            C(i, j) = sum;
        }
    }
}

/* C = E + A B; C must not alias A, B, or E's storage in a way that changes
 * values before they are read. */
template<detail::linalg_matrix_view InMat1, detail::linalg_matrix_view InMat2,
         detail::linalg_matrix_view InMat3, detail::linalg_matrix_view OutMat>
constexpr void matrix_product(InMat1 A, InMat2 B, InMat3 E, OutMat C) {
    if (!detail::linalg_same_extent(A.extent(1), B.extent(0)) ||
        !detail::linalg_same_extent(A.extent(0), C.extent(0)) ||
        !detail::linalg_same_extent(B.extent(1), C.extent(1)) ||
        !detail::linalg_same_extent(E.extent(0), C.extent(0)) ||
        !detail::linalg_same_extent(E.extent(1), C.extent(1))) {
        detail::linalg_contract_fail();
    }
    for (size_t i = 0; i < static_cast<size_t>(A.extent(0)); ++i) {
        for (size_t j = 0; j < static_cast<size_t>(B.extent(1)); ++j) {
            typename OutMat::value_type sum = static_cast<typename OutMat::value_type>(E(i, j));
            for (size_t k = 0; k < static_cast<size_t>(A.extent(1)); ++k) {
                sum = static_cast<typename OutMat::value_type>(sum + A(i, k) * B(k, j));
            }
            C(i, j) = sum;
        }
    }
}

} /* namespace linalg */
} /* namespace std */

#endif /* RIN_LIBCXX_CXX23_DIALECT */
#endif /* RINCXX_LINALG_H */
