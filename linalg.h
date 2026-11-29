/*
 * RinOS C++ <linalg>
 * C++26 basic linear algebra subprograms over std::mdspan (non-execution-policy
 * overloads).
 *
 * Implemented:
 *   - tags: upper_triangle, lower_triangle, implicit_unit_diagonal,
 *     explicit_diagonal, column_major, row_major
 *   - BLAS level 1: scale, copy, add, swap_elements, dot, dotc,
 *     vector_two_norm, vector_abs_sum, vector_idx_abs_max
 *   - matrix norms: matrix_frob_norm, matrix_one_norm, matrix_inf_norm
 *   - level 2: matrix_vector_product, symmetric_matrix_vector_product,
 *     hermitian_matrix_vector_product, triangular_matrix_vector_product,
 *     triangular_matrix_vector_solve (vector right-hand side)
 *   - level 3: matrix_product, symmetric_matrix_product,
 *     hermitian_matrix_product, triangular_matrix_product
 *   - layout_blas_packed
 *
 *   - accessors and views: scaled, conjugated, transposed, conjugate_transposed,
 *     layout_transpose (transposed layout_stride is wrapped, not swapped; see
 *     the note on transposed())
 *
 * Execution-policy overloads forward to the sequential algorithms.
 *
 * Not yet implemented: the rank-k and rank-2k updates (the spec text for that
 * section was not retrievable).
 *
 * Preconditions are enforced by trapping on extent mismatch.
 */

#ifndef RINCXX_LINALG_H
#define RINCXX_LINALG_H

#include "rincxx.h"
#include "version.h"

#if defined(RIN_LIBCXX_CXX23_DIALECT)

#include "array.h"
#include "cmath.h"
#include "execution.h"
#include "mdspan.h"
#include "type_traits.h"
#include "utility.h"

namespace std {
namespace linalg {

struct upper_triangle_t { explicit upper_triangle_t() = default; };
struct lower_triangle_t { explicit lower_triangle_t() = default; };
struct implicit_unit_diagonal_t { explicit implicit_unit_diagonal_t() = default; };
struct explicit_diagonal_t { explicit explicit_diagonal_t() = default; };
struct column_major_t { explicit column_major_t() = default; };
struct row_major_t { explicit row_major_t() = default; };

inline constexpr upper_triangle_t upper_triangle{};
inline constexpr lower_triangle_t lower_triangle{};
inline constexpr implicit_unit_diagonal_t implicit_unit_diagonal{};
inline constexpr explicit_diagonal_t explicit_diagonal{};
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
concept linalg_triangle = is_same_v<T, upper_triangle_t> || is_same_v<T, lower_triangle_t>;

template<class T>
concept linalg_diagonal = is_same_v<T, implicit_unit_diagonal_t> || is_same_v<T, explicit_diagonal_t>;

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

/* Default division functor for the solves when no BinaryDivideOp is given. */
struct linalg_divide_default {
    template<class A, class B>
    constexpr auto operator()(const A& a, const B& b) const {
        return a / b;
    }
};

/* True when (i, j) lies in the stored triangle. */
template<class Triangle>
constexpr bool linalg_stored(size_t i, size_t j) noexcept {
    if constexpr (is_same_v<Triangle, upper_triangle_t>) {
        return i <= j;
    } else {
        return i >= j;
    }
}

/* Symmetric / hermitian element: read the stored triangle and mirror the other. */
template<class Matrix, class Triangle, bool Hermitian>
constexpr auto linalg_selfadjoint_at(const Matrix& A, size_t i, size_t j) {
    using value_type = typename Matrix::value_type;
    if (linalg_stored<Triangle>(i, j)) {
        return static_cast<value_type>(A(i, j));
    }
    if constexpr (Hermitian) {
        return static_cast<value_type>(linalg_conj(A(j, i)));
    } else {
        return static_cast<value_type>(A(j, i));
    }
}

/* Triangular element: zero outside the stored triangle, unit diagonal when implicit. */
template<class Matrix, class Triangle, class Diagonal>
constexpr auto linalg_triangular_at(const Matrix& A, size_t i, size_t j) {
    using value_type = typename Matrix::value_type;
    if (!linalg_stored<Triangle>(i, j)) {
        return value_type{};
    }
    if constexpr (is_same_v<Diagonal, implicit_unit_diagonal_t>) {
        if (i == j) return static_cast<value_type>(1);
    }
    return static_cast<value_type>(A(i, j));
}

/* z(i) = init(i) + sum_j get(i, j) * x(j) for i in [0, rows), cols terms each.
 * z may alias the storage of init's source only element-wise (read before write). */
template<class Get, class InVec, class OutVec, class Init>
constexpr void linalg_mv_core(size_t rows, size_t cols, Get get, InVec x, OutVec z, Init init) {
    for (size_t i = 0; i < rows; ++i) {
        typename OutVec::value_type sum = init(i);
        for (size_t j = 0; j < cols; ++j) {
            sum = static_cast<typename OutVec::value_type>(sum + get(i, j) * x(j));
        }
        z(i) = sum;
    }
}

/* C(i, j) = init(i, j) + sum_k getA(i, k) * getB(k, j). */
template<class GetA, class GetB, class OutMat, class Init>
constexpr void linalg_mm_core(size_t rows, size_t inner, size_t cols,
                              GetA getA, GetB getB, OutMat C, Init init) {
    for (size_t i = 0; i < rows; ++i) {
        for (size_t j = 0; j < cols; ++j) {
            typename OutMat::value_type sum = init(i, j);
            for (size_t k = 0; k < inner; ++k) {
                sum = static_cast<typename OutMat::value_type>(sum + getA(i, k) * getB(k, j));
            }
            C(i, j) = sum;
        }
    }
}

} /* namespace detail */

/* ------------------------------------------------------------------ */
/* layout_blas_packed                                                  */
/* ------------------------------------------------------------------ */

template<class Triangle, class StorageOrder>
class layout_blas_packed {
    static_assert(detail::linalg_triangle<Triangle>,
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
        constexpr index_type operator()(Index0 ind0, Index1 ind1) const noexcept {
            index_type i = static_cast<index_type>(ind0);
            index_type j = static_cast<index_type>(ind1);
            if (i > j) {
                /* (*this)(j, i) per [linalg.layout.blas.packed]: the stored element is the
                 * one with the smaller index first. */
                index_type t = i;
                i = j;
                j = t;
            }
            const index_type n = extents_.extent(0);
            if ((is_same_v<StorageOrder, column_major_t> &&
                 is_same_v<Triangle, upper_triangle_t>) ||
                (is_same_v<StorageOrder, row_major_t> &&
                 is_same_v<Triangle, lower_triangle_t>)) {
                return static_cast<index_type>(i + j * (j + 1) / 2);
            }
            return static_cast<index_type>(j + n * i - i * (i + 1) / 2);
        }

        static constexpr bool is_always_unique() noexcept {
            return Extents::static_extent(0) < 2 || Extents::static_extent(1) < 2;
        }
        static constexpr bool is_always_exhaustive() noexcept { return true; }
        static constexpr bool is_always_strided() noexcept { return is_always_unique(); }
        constexpr bool is_unique() const noexcept { return extents_.extent(0) < 2; }
        constexpr bool is_exhaustive() const noexcept { return true; }
        constexpr bool is_strided() const noexcept { return extents_.extent(0) < 2; }
        constexpr index_type stride(rank_type r) const noexcept {
            (void)r;
            return 1;
        }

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

/* sqrt(|init|^2 + sum |v_i|^2): init is an additive squared term. */
template<detail::linalg_vector_view InVec, detail::linalg_scalar Scalar>
constexpr Scalar vector_two_norm(InVec v, Scalar init) {
    const Scalar a0 = static_cast<Scalar>(detail::linalg_abs(init));
    Scalar sum = static_cast<Scalar>(a0 * a0);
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

/* Frobenius norm, same squared-init convention as vector_two_norm. */
template<detail::linalg_matrix_view InMat, detail::linalg_scalar Scalar>
constexpr Scalar matrix_frob_norm(InMat A, Scalar init) {
    const Scalar a0 = static_cast<Scalar>(detail::linalg_abs(init));
    Scalar sum = static_cast<Scalar>(a0 * a0);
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

/* One norm: init + max over columns of the column sum of |A(i, j)|.
 * Returns init when there are no columns. */
template<detail::linalg_matrix_view InMat, detail::linalg_scalar Scalar>
constexpr Scalar matrix_one_norm(InMat A, Scalar init) {
    if (A.extent(1) == 0) return init;
    Scalar best{};
    for (size_t j = 0; j < static_cast<size_t>(A.extent(1)); ++j) {
        Scalar column = Scalar{};
        for (size_t i = 0; i < static_cast<size_t>(A.extent(0)); ++i) {
            column = static_cast<Scalar>(column + detail::linalg_abs(A(i, j)));
        }
        if (j == 0 || column > best) best = column;
    }
    return static_cast<Scalar>(init + best);
}

template<detail::linalg_matrix_view InMat>
constexpr auto matrix_one_norm(InMat A) {
    using R = decltype(detail::linalg_abs(declval<typename InMat::value_type>()));
    return matrix_one_norm(A, R{});
}

/* Infinity norm: init + max over rows of the row sum of |A(i, j)|. */
template<detail::linalg_matrix_view InMat, detail::linalg_scalar Scalar>
constexpr Scalar matrix_inf_norm(InMat A, Scalar init) {
    if (A.extent(0) == 0) return init;
    Scalar best{};
    for (size_t i = 0; i < static_cast<size_t>(A.extent(0)); ++i) {
        Scalar row = Scalar{};
        for (size_t j = 0; j < static_cast<size_t>(A.extent(1)); ++j) {
            row = static_cast<Scalar>(row + detail::linalg_abs(A(i, j)));
        }
        if (i == 0 || row > best) best = row;
    }
    return static_cast<Scalar>(init + best);
}

template<detail::linalg_matrix_view InMat>
constexpr auto matrix_inf_norm(InMat A) {
    using R = decltype(detail::linalg_abs(declval<typename InMat::value_type>()));
    return matrix_inf_norm(A, R{});
}

/* ------------------------------------------------------------------ */
/* BLAS level 2                                                        */
/* ------------------------------------------------------------------ */

/* y = A x; y must not alias x. */
template<detail::linalg_matrix_view InMat, detail::linalg_vector_view InVec,
         detail::linalg_vector_view OutVec>
constexpr void matrix_vector_product(InMat A, InVec x, OutVec y) {
    if (!detail::linalg_same_extent(A.extent(1), x.extent(0)) ||
        !detail::linalg_same_extent(A.extent(0), y.extent(0))) {
        detail::linalg_contract_fail();
    }
    detail::linalg_mv_core(static_cast<size_t>(A.extent(0)), static_cast<size_t>(A.extent(1)),
        [&](size_t i, size_t j) { return A(i, j); }, x, y,
        [](size_t) { return typename OutVec::value_type{}; });
}

/* z = y + A x; z must not alias x. z may alias y. */
template<detail::linalg_matrix_view InMat, detail::linalg_vector_view InVec1,
         detail::linalg_vector_view InVec2, detail::linalg_vector_view OutVec>
constexpr void matrix_vector_product(InMat A, InVec1 x, InVec2 y, OutVec z) {
    if (!detail::linalg_same_extent(A.extent(1), x.extent(0)) ||
        !detail::linalg_same_extent(A.extent(0), y.extent(0)) ||
        !detail::linalg_same_extent(A.extent(0), z.extent(0))) {
        detail::linalg_contract_fail();
    }
    detail::linalg_mv_core(static_cast<size_t>(A.extent(0)), static_cast<size_t>(A.extent(1)),
        [&](size_t i, size_t j) { return A(i, j); }, x, z,
        [&](size_t i) { return static_cast<typename OutVec::value_type>(y(i)); });
}

/* y = A x with A symmetric (only the Triangle part of A is read). */
template<detail::linalg_matrix_view InMat, detail::linalg_triangle Triangle,
         detail::linalg_vector_view InVec, detail::linalg_vector_view OutVec>
constexpr void symmetric_matrix_vector_product(InMat A, Triangle, InVec x, OutVec y) {
    if (A.extent(0) != A.extent(1) || !detail::linalg_same_extent(A.extent(1), x.extent(0)) ||
        !detail::linalg_same_extent(A.extent(0), y.extent(0))) {
        detail::linalg_contract_fail();
    }
    detail::linalg_mv_core(static_cast<size_t>(A.extent(0)), static_cast<size_t>(A.extent(1)),
        [&](size_t i, size_t j) { return detail::linalg_selfadjoint_at<InMat, Triangle, false>(A, i, j); },
        x, y, [](size_t) { return typename OutVec::value_type{}; });
}

/* z = y + A x with A symmetric; z may alias y. */
template<detail::linalg_matrix_view InMat, detail::linalg_triangle Triangle,
         detail::linalg_vector_view InVec1, detail::linalg_vector_view InVec2,
         detail::linalg_vector_view OutVec>
constexpr void symmetric_matrix_vector_product(InMat A, Triangle, InVec1 x, InVec2 y, OutVec z) {
    if (A.extent(0) != A.extent(1) || !detail::linalg_same_extent(A.extent(1), x.extent(0)) ||
        !detail::linalg_same_extent(A.extent(0), y.extent(0)) ||
        !detail::linalg_same_extent(A.extent(0), z.extent(0))) {
        detail::linalg_contract_fail();
    }
    detail::linalg_mv_core(static_cast<size_t>(A.extent(0)), static_cast<size_t>(A.extent(1)),
        [&](size_t i, size_t j) { return detail::linalg_selfadjoint_at<InMat, Triangle, false>(A, i, j); },
        x, z, [&](size_t i) { return static_cast<typename OutVec::value_type>(y(i)); });
}

/* y = A x with A Hermitian (diagonal taken from the stored triangle). */
template<detail::linalg_matrix_view InMat, detail::linalg_triangle Triangle,
         detail::linalg_vector_view InVec, detail::linalg_vector_view OutVec>
constexpr void hermitian_matrix_vector_product(InMat A, Triangle, InVec x, OutVec y) {
    if (A.extent(0) != A.extent(1) || !detail::linalg_same_extent(A.extent(1), x.extent(0)) ||
        !detail::linalg_same_extent(A.extent(0), y.extent(0))) {
        detail::linalg_contract_fail();
    }
    detail::linalg_mv_core(static_cast<size_t>(A.extent(0)), static_cast<size_t>(A.extent(1)),
        [&](size_t i, size_t j) { return detail::linalg_selfadjoint_at<InMat, Triangle, true>(A, i, j); },
        x, y, [](size_t) { return typename OutVec::value_type{}; });
}

/* z = y + A x with A Hermitian; z may alias y. */
template<detail::linalg_matrix_view InMat, detail::linalg_triangle Triangle,
         detail::linalg_vector_view InVec1, detail::linalg_vector_view InVec2,
         detail::linalg_vector_view OutVec>
constexpr void hermitian_matrix_vector_product(InMat A, Triangle, InVec1 x, InVec2 y, OutVec z) {
    if (A.extent(0) != A.extent(1) || !detail::linalg_same_extent(A.extent(1), x.extent(0)) ||
        !detail::linalg_same_extent(A.extent(0), y.extent(0)) ||
        !detail::linalg_same_extent(A.extent(0), z.extent(0))) {
        detail::linalg_contract_fail();
    }
    detail::linalg_mv_core(static_cast<size_t>(A.extent(0)), static_cast<size_t>(A.extent(1)),
        [&](size_t i, size_t j) { return detail::linalg_selfadjoint_at<InMat, Triangle, true>(A, i, j); },
        x, z, [&](size_t i) { return static_cast<typename OutVec::value_type>(y(i)); });
}

/* y = A x with A triangular. */
template<detail::linalg_matrix_view InMat, detail::linalg_triangle Triangle,
         detail::linalg_diagonal Diagonal, detail::linalg_vector_view InVec,
         detail::linalg_vector_view OutVec>
constexpr void triangular_matrix_vector_product(InMat A, Triangle, Diagonal, InVec x, OutVec y) {
    if (A.extent(0) != A.extent(1) || !detail::linalg_same_extent(A.extent(1), x.extent(0)) ||
        !detail::linalg_same_extent(A.extent(0), y.extent(0))) {
        detail::linalg_contract_fail();
    }
    detail::linalg_mv_core(static_cast<size_t>(A.extent(0)), static_cast<size_t>(A.extent(1)),
        [&](size_t i, size_t j) { return detail::linalg_triangular_at<InMat, Triangle, Diagonal>(A, i, j); },
        x, y, [](size_t) { return typename OutVec::value_type{}; });
}

/* y = A y in place.  Upper: rows read later entries, so go forward.
 * Lower: rows read earlier entries, so go backward. */
template<detail::linalg_matrix_view InMat, detail::linalg_triangle Triangle,
         detail::linalg_diagonal Diagonal, detail::linalg_vector_view InOutVec>
constexpr void triangular_matrix_vector_product(InMat A, Triangle, Diagonal, InOutVec y) {
    if (A.extent(0) != A.extent(1) || !detail::linalg_same_extent(A.extent(1), y.extent(0))) {
        detail::linalg_contract_fail();
    }
    using value_type = typename InOutVec::value_type;
    const size_t n = static_cast<size_t>(A.extent(0));
    for (size_t step = 0; step < n; ++step) {
        const size_t i = is_same_v<Triangle, upper_triangle_t> ? step : n - 1 - step;
        value_type sum{};
        for (size_t j = 0; j < n; ++j) {
            if (!detail::linalg_stored<Triangle>(i, j)) continue;
            sum = static_cast<value_type>(sum +
                detail::linalg_triangular_at<InMat, Triangle, Diagonal>(A, i, j) * y(j));
        }
        y(i) = sum;
    }
}

/* z = y + A x with A triangular; z may alias y. */
template<detail::linalg_matrix_view InMat, detail::linalg_triangle Triangle,
         detail::linalg_diagonal Diagonal, detail::linalg_vector_view InVec1,
         detail::linalg_vector_view InVec2, detail::linalg_vector_view OutVec>
constexpr void triangular_matrix_vector_product(InMat A, Triangle, Diagonal, InVec1 x, InVec2 y, OutVec z) {
    if (A.extent(0) != A.extent(1) || !detail::linalg_same_extent(A.extent(1), x.extent(0)) ||
        !detail::linalg_same_extent(A.extent(0), y.extent(0)) ||
        !detail::linalg_same_extent(A.extent(0), z.extent(0))) {
        detail::linalg_contract_fail();
    }
    detail::linalg_mv_core(static_cast<size_t>(A.extent(0)), static_cast<size_t>(A.extent(1)),
        [&](size_t i, size_t j) { return detail::linalg_triangular_at<InMat, Triangle, Diagonal>(A, i, j); },
        x, z, [&](size_t i) { return static_cast<typename OutVec::value_type>(y(i)); });
}

/* Solves A x = b for x with A triangular.  Back substitution for upper,
 * forward substitution for lower.  Passing the same object as b and x
 * solves in place: each x(i) is written only after b(i) is read, and
 * later reads touch only already-solved entries. */
template<detail::linalg_matrix_view InMat, detail::linalg_triangle Triangle,
         detail::linalg_diagonal Diagonal, detail::linalg_vector_view InVec,
         detail::linalg_vector_view OutVec, class BinaryDivideOp>
constexpr void linalg_triangular_solve_core(InMat A, Triangle, Diagonal, InVec b, OutVec x,
                                            BinaryDivideOp divide) {
    if (A.extent(0) != A.extent(1) || !detail::linalg_same_extent(A.extent(1), b.extent(0)) ||
        !detail::linalg_same_extent(A.extent(0), x.extent(0))) {
        detail::linalg_contract_fail();
    }
    using value_type = typename OutVec::value_type;
    const size_t n = static_cast<size_t>(A.extent(0));
    for (size_t step = 0; step < n; ++step) {
        const size_t i = is_same_v<Triangle, upper_triangle_t> ? n - 1 - step : step;
        value_type sum = static_cast<value_type>(b(i));
        for (size_t j = 0; j < n; ++j) {
            if (j == i) continue;
            if (!detail::linalg_stored<Triangle>(i, j)) continue;
            sum = static_cast<value_type>(sum - A(i, j) * x(j));
        }
        if constexpr (is_same_v<Diagonal, implicit_unit_diagonal_t>) {
            x(i) = sum;
        } else {
            x(i) = static_cast<value_type>(divide(sum, A(i, i)));
        }
    }
}

template<detail::linalg_matrix_view InMat, detail::linalg_triangle Triangle,
         detail::linalg_diagonal Diagonal, detail::linalg_vector_view InVec,
         detail::linalg_vector_view OutVec, class BinaryDivideOp>
    requires(!detail::linalg_mdspan<BinaryDivideOp>)
constexpr void triangular_matrix_vector_solve(InMat A, Triangle t, Diagonal d, InVec b, OutVec x,
                                              BinaryDivideOp divide) {
    linalg_triangular_solve_core(A, t, d, b, x, divide);
}

template<detail::linalg_matrix_view InMat, detail::linalg_triangle Triangle,
         detail::linalg_diagonal Diagonal, detail::linalg_vector_view InVec,
         detail::linalg_vector_view OutVec>
constexpr void triangular_matrix_vector_solve(InMat A, Triangle t, Diagonal d, InVec b, OutVec x) {
    linalg_triangular_solve_core(A, t, d, b, x, detail::linalg_divide_default{});
}

template<detail::linalg_matrix_view InMat, detail::linalg_triangle Triangle,
         detail::linalg_diagonal Diagonal, detail::linalg_vector_view InOutVec,
         class BinaryDivideOp>
    requires(!detail::linalg_mdspan<BinaryDivideOp>)
constexpr void triangular_matrix_vector_solve(InMat A, Triangle t, Diagonal d, InOutVec b,
                                              BinaryDivideOp divide) {
    linalg_triangular_solve_core(A, t, d, b, b, divide);
}

template<detail::linalg_matrix_view InMat, detail::linalg_triangle Triangle,
         detail::linalg_diagonal Diagonal, detail::linalg_vector_view InOutVec>
constexpr void triangular_matrix_vector_solve(InMat A, Triangle t, Diagonal d, InOutVec b) {
    linalg_triangular_solve_core(A, t, d, b, b, detail::linalg_divide_default{});
}

/* ------------------------------------------------------------------ */
/* BLAS level 3                                                        */
/* ------------------------------------------------------------------ */

/* C = A B; C must not alias A or B. */
template<detail::linalg_matrix_view InMat1, detail::linalg_matrix_view InMat2,
         detail::linalg_matrix_view OutMat>
constexpr void matrix_product(InMat1 A, InMat2 B, OutMat C) {
    if (!detail::linalg_same_extent(A.extent(1), B.extent(0)) ||
        !detail::linalg_same_extent(A.extent(0), C.extent(0)) ||
        !detail::linalg_same_extent(B.extent(1), C.extent(1))) {
        detail::linalg_contract_fail();
    }
    detail::linalg_mm_core(static_cast<size_t>(A.extent(0)), static_cast<size_t>(A.extent(1)),
        static_cast<size_t>(B.extent(1)),
        [&](size_t i, size_t k) { return A(i, k); },
        [&](size_t k, size_t j) { return B(k, j); }, C,
        [](size_t, size_t) { return typename OutMat::value_type{}; });
}

/* C = E + A B; C may alias E. */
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
    detail::linalg_mm_core(static_cast<size_t>(A.extent(0)), static_cast<size_t>(A.extent(1)),
        static_cast<size_t>(B.extent(1)),
        [&](size_t i, size_t k) { return A(i, k); },
        [&](size_t k, size_t j) { return B(k, j); }, C,
        [&](size_t i, size_t j) { return static_cast<typename OutMat::value_type>(E(i, j)); });
}

/* C = A B with A symmetric (only the Triangle part of A is read). */
template<detail::linalg_matrix_view InMat1, detail::linalg_triangle Triangle,
         detail::linalg_matrix_view InMat2, detail::linalg_matrix_view OutMat>
constexpr void symmetric_matrix_product(InMat1 A, Triangle, InMat2 B, OutMat C) {
    if (A.extent(0) != A.extent(1) || !detail::linalg_same_extent(A.extent(1), B.extent(0)) ||
        !detail::linalg_same_extent(A.extent(0), C.extent(0)) ||
        !detail::linalg_same_extent(B.extent(1), C.extent(1))) {
        detail::linalg_contract_fail();
    }
    detail::linalg_mm_core(static_cast<size_t>(A.extent(0)), static_cast<size_t>(A.extent(1)),
        static_cast<size_t>(B.extent(1)),
        [&](size_t i, size_t k) { return detail::linalg_selfadjoint_at<InMat1, Triangle, false>(A, i, k); },
        [&](size_t k, size_t j) { return B(k, j); }, C,
        [](size_t, size_t) { return typename OutMat::value_type{}; });
}

/* C = A B with the triangle tag after B; same product as above. */
template<detail::linalg_matrix_view InMat1, detail::linalg_matrix_view InMat2,
         detail::linalg_triangle Triangle, detail::linalg_matrix_view OutMat>
constexpr void symmetric_matrix_product(InMat1 A, InMat2 B, Triangle t, OutMat C) {
    symmetric_matrix_product(A, t, B, C);
}

/* C = E + A B with A symmetric; C may alias E. */
template<detail::linalg_matrix_view InMat1, detail::linalg_triangle Triangle,
         detail::linalg_matrix_view InMat2, detail::linalg_matrix_view InMat3,
         detail::linalg_matrix_view OutMat>
constexpr void symmetric_matrix_product(InMat1 A, Triangle, InMat2 B, InMat3 E, OutMat C) {
    if (A.extent(0) != A.extent(1) || !detail::linalg_same_extent(A.extent(1), B.extent(0)) ||
        !detail::linalg_same_extent(A.extent(0), C.extent(0)) ||
        !detail::linalg_same_extent(B.extent(1), C.extent(1)) ||
        !detail::linalg_same_extent(E.extent(0), C.extent(0)) ||
        !detail::linalg_same_extent(E.extent(1), C.extent(1))) {
        detail::linalg_contract_fail();
    }
    detail::linalg_mm_core(static_cast<size_t>(A.extent(0)), static_cast<size_t>(A.extent(1)),
        static_cast<size_t>(B.extent(1)),
        [&](size_t i, size_t k) { return detail::linalg_selfadjoint_at<InMat1, Triangle, false>(A, i, k); },
        [&](size_t k, size_t j) { return B(k, j); }, C,
        [&](size_t i, size_t j) { return static_cast<typename OutMat::value_type>(E(i, j)); });
}

/* C = A B with A Hermitian. */
template<detail::linalg_matrix_view InMat1, detail::linalg_triangle Triangle,
         detail::linalg_matrix_view InMat2, detail::linalg_matrix_view OutMat>
constexpr void hermitian_matrix_product(InMat1 A, Triangle, InMat2 B, OutMat C) {
    if (A.extent(0) != A.extent(1) || !detail::linalg_same_extent(A.extent(1), B.extent(0)) ||
        !detail::linalg_same_extent(A.extent(0), C.extent(0)) ||
        !detail::linalg_same_extent(B.extent(1), C.extent(1))) {
        detail::linalg_contract_fail();
    }
    detail::linalg_mm_core(static_cast<size_t>(A.extent(0)), static_cast<size_t>(A.extent(1)),
        static_cast<size_t>(B.extent(1)),
        [&](size_t i, size_t k) { return detail::linalg_selfadjoint_at<InMat1, Triangle, true>(A, i, k); },
        [&](size_t k, size_t j) { return B(k, j); }, C,
        [](size_t, size_t) { return typename OutMat::value_type{}; });
}

/* C = E + A B with A Hermitian; C may alias E. */
template<detail::linalg_matrix_view InMat1, detail::linalg_triangle Triangle,
         detail::linalg_matrix_view InMat2, detail::linalg_matrix_view InMat3,
         detail::linalg_matrix_view OutMat>
constexpr void hermitian_matrix_product(InMat1 A, Triangle, InMat2 B, InMat3 E, OutMat C) {
    if (A.extent(0) != A.extent(1) || !detail::linalg_same_extent(A.extent(1), B.extent(0)) ||
        !detail::linalg_same_extent(A.extent(0), C.extent(0)) ||
        !detail::linalg_same_extent(B.extent(1), C.extent(1)) ||
        !detail::linalg_same_extent(E.extent(0), C.extent(0)) ||
        !detail::linalg_same_extent(E.extent(1), C.extent(1))) {
        detail::linalg_contract_fail();
    }
    detail::linalg_mm_core(static_cast<size_t>(A.extent(0)), static_cast<size_t>(A.extent(1)),
        static_cast<size_t>(B.extent(1)),
        [&](size_t i, size_t k) { return detail::linalg_selfadjoint_at<InMat1, Triangle, true>(A, i, k); },
        [&](size_t k, size_t j) { return B(k, j); }, C,
        [&](size_t i, size_t j) { return static_cast<typename OutMat::value_type>(E(i, j)); });
}

/* C = A B with A triangular. */
template<detail::linalg_matrix_view InMat1, detail::linalg_triangle Triangle,
         detail::linalg_diagonal Diagonal, detail::linalg_matrix_view InMat2,
         detail::linalg_matrix_view OutMat>
constexpr void triangular_matrix_product(InMat1 A, Triangle, Diagonal, InMat2 B, OutMat C) {
    if (A.extent(0) != A.extent(1) || !detail::linalg_same_extent(A.extent(1), B.extent(0)) ||
        !detail::linalg_same_extent(A.extent(0), C.extent(0)) ||
        !detail::linalg_same_extent(B.extent(1), C.extent(1))) {
        detail::linalg_contract_fail();
    }
    detail::linalg_mm_core(static_cast<size_t>(A.extent(0)), static_cast<size_t>(A.extent(1)),
        static_cast<size_t>(B.extent(1)),
        [&](size_t i, size_t k) { return detail::linalg_triangular_at<InMat1, Triangle, Diagonal>(A, i, k); },
        [&](size_t k, size_t j) { return B(k, j); }, C,
        [](size_t, size_t) { return typename OutMat::value_type{}; });
}

/* C = A B with the triangle and diagonal tags after B. */
template<detail::linalg_matrix_view InMat1, detail::linalg_matrix_view InMat2,
         detail::linalg_triangle Triangle, detail::linalg_diagonal Diagonal,
         detail::linalg_matrix_view OutMat>
constexpr void triangular_matrix_product(InMat1 A, InMat2 B, Triangle t, Diagonal d, OutMat C) {
    triangular_matrix_product(A, t, d, B, C);
}

/* C = E + A B with A triangular; C may alias E. */
template<detail::linalg_matrix_view InMat1, detail::linalg_triangle Triangle,
         detail::linalg_diagonal Diagonal, detail::linalg_matrix_view InMat2,
         detail::linalg_matrix_view InMat3, detail::linalg_matrix_view OutMat>
constexpr void triangular_matrix_product(InMat1 A, Triangle, Diagonal, InMat2 B, InMat3 E, OutMat C) {
    if (A.extent(0) != A.extent(1) || !detail::linalg_same_extent(A.extent(1), B.extent(0)) ||
        !detail::linalg_same_extent(A.extent(0), C.extent(0)) ||
        !detail::linalg_same_extent(B.extent(1), C.extent(1)) ||
        !detail::linalg_same_extent(E.extent(0), C.extent(0)) ||
        !detail::linalg_same_extent(E.extent(1), C.extent(1))) {
        detail::linalg_contract_fail();
    }
    detail::linalg_mm_core(static_cast<size_t>(A.extent(0)), static_cast<size_t>(A.extent(1)),
        static_cast<size_t>(B.extent(1)),
        [&](size_t i, size_t k) { return detail::linalg_triangular_at<InMat1, Triangle, Diagonal>(A, i, k); },
        [&](size_t k, size_t j) { return B(k, j); }, C,
        [&](size_t i, size_t j) { return static_cast<typename OutMat::value_type>(E(i, j)); });
}

/* C = E + A B with the triangle tag after B (symmetric, hermitian, triangular). */
template<detail::linalg_matrix_view InMat1, detail::linalg_matrix_view InMat2,
         detail::linalg_triangle Triangle, detail::linalg_matrix_view InMat3,
         detail::linalg_matrix_view OutMat>
constexpr void symmetric_matrix_product(InMat1 A, InMat2 B, Triangle t, InMat3 E, OutMat C) {
    symmetric_matrix_product(A, t, B, E, C);
}

template<detail::linalg_matrix_view InMat1, detail::linalg_matrix_view InMat2,
         detail::linalg_triangle Triangle, detail::linalg_matrix_view InMat3,
         detail::linalg_matrix_view OutMat>
constexpr void hermitian_matrix_product(InMat1 A, InMat2 B, Triangle t, InMat3 E, OutMat C) {
    hermitian_matrix_product(A, t, B, E, C);
}

template<detail::linalg_matrix_view InMat1, detail::linalg_matrix_view InMat2,
         detail::linalg_triangle Triangle, detail::linalg_diagonal Diagonal,
         detail::linalg_matrix_view InMat3, detail::linalg_matrix_view OutMat>
constexpr void triangular_matrix_product(InMat1 A, InMat2 B, Triangle t, Diagonal d, InMat3 E, OutMat C) {
    triangular_matrix_product(A, t, d, B, E, C);
}

/* C = A B with A Hermitian and the triangle tag after B. */
template<detail::linalg_matrix_view InMat1, detail::linalg_matrix_view InMat2,
         detail::linalg_triangle Triangle, detail::linalg_matrix_view OutMat>
constexpr void hermitian_matrix_product(InMat1 A, InMat2 B, Triangle t, OutMat C) {
    hermitian_matrix_product(A, t, B, C);
}

/* ------------------------------------------------------------------ */
/* Accessors, layouts and transposed views                             */
/* ------------------------------------------------------------------ */

template<class Layout>
class layout_transpose;

template<class NestedAccessor>
class conjugated_accessor;

namespace detail {

/* Rank-2 extents with the two extents exchanged.  Dynamic values are passed in
 * order of appearance in the new extents. */
template<class E>
struct linalg_transposed_extents;

template<class I, size_t A, size_t B>
struct linalg_transposed_extents<extents<I, A, B>> {
    using type = extents<I, B, A>;
    static constexpr type make(const extents<I, A, B>& e) noexcept {
        constexpr size_t dynamic_count = (A == dynamic_extent ? 1u : 0u) + (B == dynamic_extent ? 1u : 0u);
        if constexpr (dynamic_count == 0) {
            return type();
        } else if constexpr (dynamic_count == 1) {
            if constexpr (B == dynamic_extent) return type(static_cast<I>(e.extent(1)));
            else return type(static_cast<I>(e.extent(0)));
        } else {
            return type(static_cast<I>(e.extent(1)), static_cast<I>(e.extent(0)));
        }
    }
};

template<class T>
struct linalg_is_blas_packed : false_type {};

template<class Triangle, class StorageOrder>
struct linalg_is_blas_packed<layout_blas_packed<Triangle, StorageOrder>> : true_type {};

template<class T>
struct linalg_is_layout_transpose : false_type {};

template<class L>
struct linalg_is_layout_transpose<layout_transpose<L>> : true_type {};

template<class T>
struct linalg_layout_transpose_inner;

template<class L>
struct linalg_layout_transpose_inner<layout_transpose<L>> {
    using type = L;
};

template<class T>
struct linalg_is_conjugated_accessor : false_type {};

template<class N>
struct linalg_is_conjugated_accessor<conjugated_accessor<N>> : true_type {};

} /* namespace detail */

/* Layout whose elements are read with the two indices exchanged. */
template<class Layout>
class layout_transpose {
public:
    template<class Extents>
    class mapping {
    public:
        using extents_type = Extents;
        using index_type = typename Extents::index_type;
        using size_type = typename Extents::size_type;
        using rank_type = size_t;
        using layout_type = layout_transpose;
        using nested_mapping_type =
            typename Layout::template mapping<typename detail::linalg_transposed_extents<Extents>::type>;

        constexpr mapping() noexcept = default;

        constexpr mapping(const nested_mapping_type& nested) noexcept : nested_(nested) {}

        constexpr const nested_mapping_type& nested_mapping() const noexcept { return nested_; }

        constexpr extents_type extents() const noexcept {
            return detail::linalg_transposed_extents<typename nested_mapping_type::extents_type>::make(
                nested_.extents());
        }

        constexpr index_type required_span_size() const noexcept {
            return static_cast<index_type>(nested_.required_span_size());
        }

        template<class Index0, class Index1>
        constexpr index_type operator()(Index0 i0, Index1 i1) const noexcept {
            return static_cast<index_type>(nested_(i1, i0));
        }

        static constexpr bool is_always_unique() noexcept { return nested_mapping_type::is_always_unique(); }
        static constexpr bool is_always_exhaustive() noexcept { return nested_mapping_type::is_always_exhaustive(); }
        static constexpr bool is_always_strided() noexcept { return nested_mapping_type::is_always_strided(); }
        constexpr bool is_unique() const noexcept { return nested_.is_unique(); }
        constexpr bool is_exhaustive() const noexcept { return nested_.is_exhaustive(); }
        constexpr bool is_strided() const noexcept { return nested_.is_strided(); }
        constexpr index_type stride(rank_type r) const noexcept {
            return static_cast<index_type>(nested_.stride(r == 0 ? 1 : 0));
        }

        template<class OtherExtents>
        friend constexpr bool operator==(const mapping& lhs,
                                         const typename layout_transpose::template mapping<OtherExtents>& rhs) noexcept {
            return lhs.nested_mapping() == rhs.nested_mapping();
        }

    private:
        nested_mapping_type nested_{};
    };
};

/* Scales each element read from the nested accessor (read-only view). */
template<class ScalingFactor, class NestedAccessor>
class scaled_accessor {
public:
    using offset_policy = scaled_accessor<ScalingFactor, typename NestedAccessor::offset_policy>;
    using element_type = const decltype(declval<ScalingFactor>() *
                                        declval<typename NestedAccessor::element_type>());
    using reference = element_type;
    using data_handle_type = typename NestedAccessor::data_handle_type;

    constexpr scaled_accessor() noexcept = default;

    constexpr scaled_accessor(ScalingFactor scale, NestedAccessor nested) noexcept
        : scale_(scale), nested_(nested) {}

    constexpr reference access(data_handle_type p, size_t i) const noexcept {
        return static_cast<reference>(scale_ * nested_.access(p, i));
    }

    constexpr typename offset_policy::data_handle_type offset(data_handle_type p, size_t i) const noexcept {
        return nested_.offset(p, i);
    }

    constexpr const NestedAccessor& nested_accessor() const noexcept { return nested_; }
    constexpr ScalingFactor scaling_factor() const noexcept { return scale_; }

private:
    ScalingFactor scale_{};
    NestedAccessor nested_{};
};

/* Conjugates each element read from the nested accessor (read-only view). */
template<class NestedAccessor>
class conjugated_accessor {
public:
    using nested_accessor_type = NestedAccessor;
    using offset_policy = conjugated_accessor<typename NestedAccessor::offset_policy>;
    using element_type = typename NestedAccessor::element_type;
    using reference = element_type;
    using data_handle_type = typename NestedAccessor::data_handle_type;

    constexpr conjugated_accessor() noexcept = default;

    constexpr explicit conjugated_accessor(NestedAccessor nested) noexcept : nested_(nested) {}

    constexpr reference access(data_handle_type p, size_t i) const noexcept {
        return detail::linalg_conj(static_cast<element_type>(nested_.access(p, i)));
    }

    constexpr typename offset_policy::data_handle_type offset(data_handle_type p, size_t i) const noexcept {
        return nested_.offset(p, i);
    }

    constexpr const NestedAccessor& nested_accessor() const noexcept { return nested_; }

private:
    NestedAccessor nested_{};
};

template<class ScalingFactor, class ElementType, class Extents, class Layout, class Accessor>
constexpr auto scaled(ScalingFactor alpha, mdspan<ElementType, Extents, Layout, Accessor> x) {
    using SA = scaled_accessor<ScalingFactor, Accessor>;
    return mdspan<typename SA::element_type, Extents, Layout, SA>(x.data_handle(), x.mapping(),
                                                                 SA(alpha, x.accessor()));
}

/* Conjugation is the identity for real element types, so the view is returned
 * unchanged; a conjugated view is unwrapped rather than wrapped twice. */
template<class ElementType, class Extents, class Layout, class Accessor>
constexpr auto conjugated(mdspan<ElementType, Extents, Layout, Accessor> a) {
    if constexpr (detail::linalg_is_conjugated_accessor<Accessor>::value) {
        using N = typename Accessor::nested_accessor_type;
        return mdspan<ElementType, Extents, Layout, N>(a.data_handle(), a.mapping(), a.accessor().nested_accessor());
    } else if constexpr (is_arithmetic_v<ElementType>) {
        return a;
    } else {
        using CA = conjugated_accessor<Accessor>;
        return mdspan<ElementType, Extents, Layout, CA>(a.data_handle(), a.mapping(), CA(a.accessor()));
    }
}

/* Rank-2 transposed view.  layout_left and layout_right swap; layout_blas_packed
 * takes the opposite triangle and storage order; layout_transpose<L> unwraps to L.
 * Other layouts are wrapped in layout_transpose.  */
template<class ElementType, class Extents, class Layout, class Accessor>
constexpr auto transposed(mdspan<ElementType, Extents, Layout, Accessor> a) {
    static_assert(Extents::rank() == 2, "transposed requires a rank-2 mdspan");
    using TE = typename detail::linalg_transposed_extents<Extents>::type;
    const TE te = detail::linalg_transposed_extents<Extents>::make(a.extents());
    if constexpr (is_same_v<Layout, layout_left>) {
        return mdspan<ElementType, TE, layout_right, Accessor>(
            a.data_handle(), layout_right::mapping<TE>(te), a.accessor());
    } else if constexpr (is_same_v<Layout, layout_right>) {
        return mdspan<ElementType, TE, layout_left, Accessor>(
            a.data_handle(), layout_left::mapping<TE>(te), a.accessor());
    } else if constexpr (detail::linalg_is_blas_packed<Layout>::value) {
        using OppTri = conditional_t<is_same_v<typename Layout::triangle_type, upper_triangle_t>,
                                     lower_triangle_t, upper_triangle_t>;
        using OppOrder = conditional_t<is_same_v<typename Layout::storage_order_type, column_major_t>,
                                       row_major_t, column_major_t>;
        using OL = layout_blas_packed<OppTri, OppOrder>;
        return mdspan<ElementType, TE, OL, Accessor>(a.data_handle(), typename OL::template mapping<TE>(te),
                                                     a.accessor());
    } else if constexpr (is_same_v<Layout, layout_stride>) {
        /* [linalg.transposed]: swap the strides of a layout_stride view. The
         * strides array is the RinOS array type, which layout_stride's mapping
         * constructor accepts. */
        using M = layout_stride::mapping<TE>;
        array<size_t, 2> strides{static_cast<size_t>(a.mapping().stride(1)),
                                 static_cast<size_t>(a.mapping().stride(0))};
        return mdspan<ElementType, TE, layout_stride, Accessor>(
            a.data_handle(), M(te, strides), a.accessor());
    } else if constexpr (detail::linalg_is_layout_transpose<Layout>::value) {
        using Inner = typename detail::linalg_layout_transpose_inner<Layout>::type;
        return mdspan<ElementType, TE, Inner, Accessor>(a.data_handle(), a.mapping().nested_mapping(),
                                                        a.accessor());
    } else {
        using LT = layout_transpose<Layout>;
        return mdspan<ElementType, TE, LT, Accessor>(a.data_handle(), typename LT::template mapping<TE>(a.mapping()),
                                                     a.accessor());
    }
}

template<class ElementType, class Extents, class Layout, class Accessor>
constexpr auto conjugate_transposed(mdspan<ElementType, Extents, Layout, Accessor> a) {
    return conjugated(transposed(a));
}

/* ------------------------------------------------------------------ */
/* Triangular matrix-matrix solves and in-place products               */
/* ------------------------------------------------------------------ */

/* Solves A X = B column by column.  X may be B (in place): each X(i, c) is
 * written only after B(i, c) is read, and later reads touch solved entries. */
template<detail::linalg_matrix_view InMat, detail::linalg_triangle Triangle,
         detail::linalg_diagonal Diagonal, detail::linalg_matrix_view InMat2,
         detail::linalg_matrix_view OutMat, class BinaryDivideOp>
constexpr void linalg_left_solve_core(InMat A, Triangle, Diagonal, InMat2 B, OutMat X, BinaryDivideOp divide) {
    if (A.extent(0) != A.extent(1) || !detail::linalg_same_extent(A.extent(1), B.extent(0)) ||
        !detail::linalg_same_extent(A.extent(0), X.extent(0)) ||
        !detail::linalg_same_extent(B.extent(1), X.extent(1))) {
        detail::linalg_contract_fail();
    }
    using value_type = typename OutMat::value_type;
    const size_t n = static_cast<size_t>(A.extent(0));
    const size_t cols = static_cast<size_t>(B.extent(1));
    for (size_t c = 0; c < cols; ++c) {
        for (size_t step = 0; step < n; ++step) {
            const size_t i = is_same_v<Triangle, upper_triangle_t> ? n - 1 - step : step;
            value_type sum = static_cast<value_type>(B(i, c));
            for (size_t j = 0; j < n; ++j) {
                if (j == i || !detail::linalg_stored<Triangle>(i, j)) continue;
                sum = static_cast<value_type>(sum - A(i, j) * X(j, c));
            }
            if constexpr (is_same_v<Diagonal, implicit_unit_diagonal_t>) {
                X(i, c) = sum;
            } else {
                X(i, c) = static_cast<value_type>(divide(sum, A(i, i)));
            }
        }
    }
}

/* Solves X A = B row by row.  Column j of X A depends on columns k of X with
 * A(k, j) stored and k != j: upper needs k < j (go forward), lower needs k > j. */
template<detail::linalg_matrix_view InMat, detail::linalg_triangle Triangle,
         detail::linalg_diagonal Diagonal, detail::linalg_matrix_view InMat2,
         detail::linalg_matrix_view OutMat, class BinaryDivideOp>
constexpr void linalg_right_solve_core(InMat A, Triangle, Diagonal, InMat2 B, OutMat X, BinaryDivideOp divide) {
    if (A.extent(0) != A.extent(1) || !detail::linalg_same_extent(A.extent(1), B.extent(1)) ||
        !detail::linalg_same_extent(B.extent(0), X.extent(0)) ||
        !detail::linalg_same_extent(B.extent(1), X.extent(1))) {
        detail::linalg_contract_fail();
    }
    using value_type = typename OutMat::value_type;
    const size_t n = static_cast<size_t>(A.extent(0));
    const size_t rows = static_cast<size_t>(B.extent(0));
    for (size_t r = 0; r < rows; ++r) {
        for (size_t step = 0; step < n; ++step) {
            const size_t j = is_same_v<Triangle, upper_triangle_t> ? step : n - 1 - step;
            value_type sum = static_cast<value_type>(B(r, j));
            for (size_t k = 0; k < n; ++k) {
                if (k == j || !detail::linalg_stored<Triangle>(k, j)) continue;
                sum = static_cast<value_type>(sum - X(r, k) * A(k, j));
            }
            if constexpr (is_same_v<Diagonal, implicit_unit_diagonal_t>) {
                X(r, j) = sum;
            } else {
                X(r, j) = static_cast<value_type>(divide(sum, A(j, j)));
            }
        }
    }
}

template<detail::linalg_matrix_view InMat, detail::linalg_triangle Triangle,
         detail::linalg_diagonal Diagonal, detail::linalg_matrix_view InMat2,
         detail::linalg_matrix_view OutMat, class BinaryDivideOp>
    requires(!detail::linalg_mdspan<BinaryDivideOp>)
constexpr void triangular_matrix_matrix_left_solve(InMat A, Triangle t, Diagonal d, InMat2 B, OutMat X,
                                                   BinaryDivideOp divide) {
    linalg_left_solve_core(A, t, d, B, X, divide);
}

template<detail::linalg_matrix_view InMat, detail::linalg_triangle Triangle,
         detail::linalg_diagonal Diagonal, detail::linalg_matrix_view InMat2,
         detail::linalg_matrix_view OutMat>
constexpr void triangular_matrix_matrix_left_solve(InMat A, Triangle t, Diagonal d, InMat2 B, OutMat X) {
    linalg_left_solve_core(A, t, d, B, X, detail::linalg_divide_default{});
}

template<detail::linalg_matrix_view InMat, detail::linalg_triangle Triangle,
         detail::linalg_diagonal Diagonal, detail::linalg_matrix_view InOutMat,
         class BinaryDivideOp>
    requires(!detail::linalg_mdspan<BinaryDivideOp>)
constexpr void triangular_matrix_matrix_left_solve(InMat A, Triangle t, Diagonal d, InOutMat B,
                                                   BinaryDivideOp divide) {
    linalg_left_solve_core(A, t, d, B, B, divide);
}

template<detail::linalg_matrix_view InMat, detail::linalg_triangle Triangle,
         detail::linalg_diagonal Diagonal, detail::linalg_matrix_view InOutMat>
constexpr void triangular_matrix_matrix_left_solve(InMat A, Triangle t, Diagonal d, InOutMat B) {
    linalg_left_solve_core(A, t, d, B, B, detail::linalg_divide_default{});
}

template<detail::linalg_matrix_view InMat, detail::linalg_triangle Triangle,
         detail::linalg_diagonal Diagonal, detail::linalg_matrix_view InMat2,
         detail::linalg_matrix_view OutMat, class BinaryDivideOp>
    requires(!detail::linalg_mdspan<BinaryDivideOp>)
constexpr void triangular_matrix_matrix_right_solve(InMat A, Triangle t, Diagonal d, InMat2 B, OutMat X,
                                                    BinaryDivideOp divide) {
    linalg_right_solve_core(A, t, d, B, X, divide);
}

template<detail::linalg_matrix_view InMat, detail::linalg_triangle Triangle,
         detail::linalg_diagonal Diagonal, detail::linalg_matrix_view InMat2,
         detail::linalg_matrix_view OutMat>
constexpr void triangular_matrix_matrix_right_solve(InMat A, Triangle t, Diagonal d, InMat2 B, OutMat X) {
    linalg_right_solve_core(A, t, d, B, X, detail::linalg_divide_default{});
}

template<detail::linalg_matrix_view InMat, detail::linalg_triangle Triangle,
         detail::linalg_diagonal Diagonal, detail::linalg_matrix_view InOutMat,
         class BinaryDivideOp>
    requires(!detail::linalg_mdspan<BinaryDivideOp>)
constexpr void triangular_matrix_matrix_right_solve(InMat A, Triangle t, Diagonal d, InOutMat B,
                                                    BinaryDivideOp divide) {
    linalg_right_solve_core(A, t, d, B, B, divide);
}

template<detail::linalg_matrix_view InMat, detail::linalg_triangle Triangle,
         detail::linalg_diagonal Diagonal, detail::linalg_matrix_view InOutMat>
constexpr void triangular_matrix_matrix_right_solve(InMat A, Triangle t, Diagonal d, InOutMat B) {
    linalg_right_solve_core(A, t, d, B, B, detail::linalg_divide_default{});
}

/* C = A C in place. */
template<detail::linalg_matrix_view InMat, detail::linalg_triangle Triangle,
         detail::linalg_diagonal Diagonal, detail::linalg_matrix_view InOutMat>
constexpr void triangular_matrix_left_product(InMat A, Triangle, Diagonal, InOutMat C) {
    if (A.extent(0) != A.extent(1) || !detail::linalg_same_extent(A.extent(1), C.extent(0))) {
        detail::linalg_contract_fail();
    }
    using value_type = typename InOutMat::value_type;
    const size_t n = static_cast<size_t>(A.extent(0));
    const size_t cols = static_cast<size_t>(C.extent(1));
    for (size_t c = 0; c < cols; ++c) {
        /* Same row order as the in-place vector product. */
        for (size_t step = 0; step < n; ++step) {
            const size_t i = is_same_v<Triangle, upper_triangle_t> ? step : n - 1 - step;
            value_type sum{};
            for (size_t j = 0; j < n; ++j) {
                if (!detail::linalg_stored<Triangle>(i, j)) continue;
                sum = static_cast<value_type>(sum + detail::linalg_triangular_at<InMat, Triangle, Diagonal>(A, i, j) * C(j, c));
            }
            C(i, c) = sum;
        }
    }
}

/* C = C A in place.  Column j of the product reads columns k with A(k, j)
 * stored and k != j, so upper goes backward over j and lower goes forward. */
template<detail::linalg_matrix_view InMat, detail::linalg_triangle Triangle,
         detail::linalg_diagonal Diagonal, detail::linalg_matrix_view InOutMat>
constexpr void triangular_matrix_right_product(InMat A, Triangle, Diagonal, InOutMat C) {
    if (A.extent(0) != A.extent(1) || !detail::linalg_same_extent(A.extent(1), C.extent(1))) {
        detail::linalg_contract_fail();
    }
    using value_type = typename InOutMat::value_type;
    const size_t n = static_cast<size_t>(A.extent(0));
    const size_t rows = static_cast<size_t>(C.extent(0));
    for (size_t r = 0; r < rows; ++r) {
        for (size_t step = 0; step < n; ++step) {
            const size_t j = is_same_v<Triangle, upper_triangle_t> ? n - 1 - step : step;
            value_type sum{};
            for (size_t k = 0; k < n; ++k) {
                if (!detail::linalg_stored<Triangle>(k, j)) continue;
                sum = static_cast<value_type>(sum + C(r, k) * detail::linalg_triangular_at<InMat, Triangle, Diagonal>(A, k, j));
            }
            C(r, j) = sum;
        }
    }
}

/* ------------------------------------------------------------------ */
/* Execution-policy overloads                                          */
/* ------------------------------------------------------------------ */

/* Each overload takes a leading execution policy and runs the sequential
 * algorithm, which is a conforming implementation.  They participate only when
 * the policy is one of the standard execution policies. */
template<class ExecutionPolicy, class... Args>
    requires(is_execution_policy<remove_cvref_t<ExecutionPolicy>>::value)
constexpr decltype(auto) scale(ExecutionPolicy&&, Args&&... args) {
    return scale(std::forward<Args>(args)...);
}

template<class ExecutionPolicy, class... Args>
    requires(is_execution_policy<remove_cvref_t<ExecutionPolicy>>::value)
constexpr decltype(auto) copy(ExecutionPolicy&&, Args&&... args) {
    return copy(std::forward<Args>(args)...);
}

template<class ExecutionPolicy, class... Args>
    requires(is_execution_policy<remove_cvref_t<ExecutionPolicy>>::value)
constexpr decltype(auto) add(ExecutionPolicy&&, Args&&... args) {
    return add(std::forward<Args>(args)...);
}

template<class ExecutionPolicy, class... Args>
    requires(is_execution_policy<remove_cvref_t<ExecutionPolicy>>::value)
constexpr decltype(auto) swap_elements(ExecutionPolicy&&, Args&&... args) {
    return swap_elements(std::forward<Args>(args)...);
}

template<class ExecutionPolicy, class... Args>
    requires(is_execution_policy<remove_cvref_t<ExecutionPolicy>>::value)
constexpr decltype(auto) dot(ExecutionPolicy&&, Args&&... args) {
    return dot(std::forward<Args>(args)...);
}

template<class ExecutionPolicy, class... Args>
    requires(is_execution_policy<remove_cvref_t<ExecutionPolicy>>::value)
constexpr decltype(auto) dotc(ExecutionPolicy&&, Args&&... args) {
    return dotc(std::forward<Args>(args)...);
}

template<class ExecutionPolicy, class... Args>
    requires(is_execution_policy<remove_cvref_t<ExecutionPolicy>>::value)
constexpr decltype(auto) vector_two_norm(ExecutionPolicy&&, Args&&... args) {
    return vector_two_norm(std::forward<Args>(args)...);
}

template<class ExecutionPolicy, class... Args>
    requires(is_execution_policy<remove_cvref_t<ExecutionPolicy>>::value)
constexpr decltype(auto) vector_abs_sum(ExecutionPolicy&&, Args&&... args) {
    return vector_abs_sum(std::forward<Args>(args)...);
}

template<class ExecutionPolicy, class... Args>
    requires(is_execution_policy<remove_cvref_t<ExecutionPolicy>>::value)
constexpr decltype(auto) vector_idx_abs_max(ExecutionPolicy&&, Args&&... args) {
    return vector_idx_abs_max(std::forward<Args>(args)...);
}

template<class ExecutionPolicy, class... Args>
    requires(is_execution_policy<remove_cvref_t<ExecutionPolicy>>::value)
constexpr decltype(auto) matrix_frob_norm(ExecutionPolicy&&, Args&&... args) {
    return matrix_frob_norm(std::forward<Args>(args)...);
}

template<class ExecutionPolicy, class... Args>
    requires(is_execution_policy<remove_cvref_t<ExecutionPolicy>>::value)
constexpr decltype(auto) matrix_one_norm(ExecutionPolicy&&, Args&&... args) {
    return matrix_one_norm(std::forward<Args>(args)...);
}

template<class ExecutionPolicy, class... Args>
    requires(is_execution_policy<remove_cvref_t<ExecutionPolicy>>::value)
constexpr decltype(auto) matrix_inf_norm(ExecutionPolicy&&, Args&&... args) {
    return matrix_inf_norm(std::forward<Args>(args)...);
}

template<class ExecutionPolicy, class... Args>
    requires(is_execution_policy<remove_cvref_t<ExecutionPolicy>>::value)
constexpr decltype(auto) matrix_vector_product(ExecutionPolicy&&, Args&&... args) {
    return matrix_vector_product(std::forward<Args>(args)...);
}

template<class ExecutionPolicy, class... Args>
    requires(is_execution_policy<remove_cvref_t<ExecutionPolicy>>::value)
constexpr decltype(auto) symmetric_matrix_vector_product(ExecutionPolicy&&, Args&&... args) {
    return symmetric_matrix_vector_product(std::forward<Args>(args)...);
}

template<class ExecutionPolicy, class... Args>
    requires(is_execution_policy<remove_cvref_t<ExecutionPolicy>>::value)
constexpr decltype(auto) hermitian_matrix_vector_product(ExecutionPolicy&&, Args&&... args) {
    return hermitian_matrix_vector_product(std::forward<Args>(args)...);
}

template<class ExecutionPolicy, class... Args>
    requires(is_execution_policy<remove_cvref_t<ExecutionPolicy>>::value)
constexpr decltype(auto) triangular_matrix_vector_product(ExecutionPolicy&&, Args&&... args) {
    return triangular_matrix_vector_product(std::forward<Args>(args)...);
}

template<class ExecutionPolicy, class... Args>
    requires(is_execution_policy<remove_cvref_t<ExecutionPolicy>>::value)
constexpr decltype(auto) triangular_matrix_vector_solve(ExecutionPolicy&&, Args&&... args) {
    return triangular_matrix_vector_solve(std::forward<Args>(args)...);
}

template<class ExecutionPolicy, class... Args>
    requires(is_execution_policy<remove_cvref_t<ExecutionPolicy>>::value)
constexpr decltype(auto) matrix_product(ExecutionPolicy&&, Args&&... args) {
    return matrix_product(std::forward<Args>(args)...);
}

template<class ExecutionPolicy, class... Args>
    requires(is_execution_policy<remove_cvref_t<ExecutionPolicy>>::value)
constexpr decltype(auto) symmetric_matrix_product(ExecutionPolicy&&, Args&&... args) {
    return symmetric_matrix_product(std::forward<Args>(args)...);
}

template<class ExecutionPolicy, class... Args>
    requires(is_execution_policy<remove_cvref_t<ExecutionPolicy>>::value)
constexpr decltype(auto) hermitian_matrix_product(ExecutionPolicy&&, Args&&... args) {
    return hermitian_matrix_product(std::forward<Args>(args)...);
}

template<class ExecutionPolicy, class... Args>
    requires(is_execution_policy<remove_cvref_t<ExecutionPolicy>>::value)
constexpr decltype(auto) triangular_matrix_product(ExecutionPolicy&&, Args&&... args) {
    return triangular_matrix_product(std::forward<Args>(args)...);
}

template<class ExecutionPolicy, class... Args>
    requires(is_execution_policy<remove_cvref_t<ExecutionPolicy>>::value)
constexpr decltype(auto) triangular_matrix_matrix_left_solve(ExecutionPolicy&&, Args&&... args) {
    return triangular_matrix_matrix_left_solve(std::forward<Args>(args)...);
}

template<class ExecutionPolicy, class... Args>
    requires(is_execution_policy<remove_cvref_t<ExecutionPolicy>>::value)
constexpr decltype(auto) triangular_matrix_matrix_right_solve(ExecutionPolicy&&, Args&&... args) {
    return triangular_matrix_matrix_right_solve(std::forward<Args>(args)...);
}

template<class ExecutionPolicy, class... Args>
    requires(is_execution_policy<remove_cvref_t<ExecutionPolicy>>::value)
constexpr decltype(auto) triangular_matrix_left_product(ExecutionPolicy&&, Args&&... args) {
    return triangular_matrix_left_product(std::forward<Args>(args)...);
}

template<class ExecutionPolicy, class... Args>
    requires(is_execution_policy<remove_cvref_t<ExecutionPolicy>>::value)
constexpr decltype(auto) triangular_matrix_right_product(ExecutionPolicy&&, Args&&... args) {
    return triangular_matrix_right_product(std::forward<Args>(args)...);
}

/* ------------------------------------------------------------------ */
/* Rank-k and rank-2k updates                                          */
/* ------------------------------------------------------------------ */

namespace detail {

/* Real part of alpha for the hermitian updates (real-if-needed). */
template<class T>
constexpr auto linalg_real_if_needed(const T& x) {
    if constexpr (is_arithmetic_v<T>) {
        return x;
    } else {
        return x.real();
    }
}

/* Writes C(i, j) = init(i, j) + alpha * prod(i, j) for the stored triangle of C
 * only.  The standard fixes the Effects over C but not which triangle is
 * written; this implementation writes the triangle named by Triangle, which is
 * the only triangle a layout_blas_packed C can hold. */
template<class Triangle, class Alpha, class Prod, class Init, class OutMat>
constexpr void linalg_rank_core(size_t n, Alpha alpha, Prod prod, Init init, OutMat C) {
    for (size_t i = 0; i < n; ++i) {
        for (size_t j = 0; j < n; ++j) {
            if (!linalg_stored<Triangle>(i, j)) continue;
            C(i, j) = static_cast<typename OutMat::value_type>(
                init(i, j) + static_cast<typename OutMat::value_type>(alpha) * prod(i, j));
        }
    }
}

} /* namespace detail */

/* C = alpha A A^T (symmetric) and C = alpha A A^H (hermitian). */
template<detail::linalg_scalar Scalar, detail::linalg_matrix_view InMat,
         detail::linalg_matrix_view OutMat, detail::linalg_triangle Triangle>
constexpr void symmetric_matrix_rank_k_update(Scalar alpha, InMat A, OutMat C, Triangle) {
    if (A.extent(0) != C.extent(0) || A.extent(0) != C.extent(1)) detail::linalg_contract_fail();
    detail::linalg_rank_core<Triangle>(static_cast<size_t>(A.extent(0)), alpha,
        [&](size_t i, size_t j) {
            typename OutMat::value_type s{};
            for (size_t k = 0; k < static_cast<size_t>(A.extent(1)); ++k)
                s = static_cast<typename OutMat::value_type>(s + A(i, k) * A(j, k));
            return s;
        },
        [](size_t, size_t) { return typename OutMat::value_type{}; }, C);
}

/* C = E + alpha A A^T; E is read only from the stored triangle, mirrored. */
template<detail::linalg_scalar Scalar, detail::linalg_matrix_view InMat1,
         detail::linalg_matrix_view InMat2, detail::linalg_matrix_view OutMat,
         detail::linalg_triangle Triangle>
constexpr void symmetric_matrix_rank_k_update(Scalar alpha, InMat1 A, InMat2 E, OutMat C, Triangle) {
    if (A.extent(0) != C.extent(0) || A.extent(0) != C.extent(1) ||
        E.extent(0) != C.extent(0) || E.extent(1) != C.extent(1)) {
        detail::linalg_contract_fail();
    }
    detail::linalg_rank_core<Triangle>(static_cast<size_t>(A.extent(0)), alpha,
        [&](size_t i, size_t j) {
            typename OutMat::value_type s{};
            for (size_t k = 0; k < static_cast<size_t>(A.extent(1)); ++k)
                s = static_cast<typename OutMat::value_type>(s + A(i, k) * A(j, k));
            return s;
        },
        [&](size_t i, size_t j) {
            return static_cast<typename OutMat::value_type>(
                detail::linalg_selfadjoint_at<InMat2, Triangle, false>(E, i, j));
        }, C);
}

template<detail::linalg_scalar Scalar, detail::linalg_matrix_view InMat,
         detail::linalg_matrix_view OutMat, detail::linalg_triangle Triangle>
constexpr void hermitian_matrix_rank_k_update(Scalar alpha, InMat A, OutMat C, Triangle) {
    if (A.extent(0) != C.extent(0) || A.extent(0) != C.extent(1)) detail::linalg_contract_fail();
    detail::linalg_rank_core<Triangle>(static_cast<size_t>(A.extent(0)),
        detail::linalg_real_if_needed(alpha),
        [&](size_t i, size_t j) {
            typename OutMat::value_type s{};
            for (size_t k = 0; k < static_cast<size_t>(A.extent(1)); ++k)
                s = static_cast<typename OutMat::value_type>(s + A(i, k) * detail::linalg_conj(A(j, k)));
            return s;
        },
        [](size_t, size_t) { return typename OutMat::value_type{}; }, C);
}

template<detail::linalg_scalar Scalar, detail::linalg_matrix_view InMat1,
         detail::linalg_matrix_view InMat2, detail::linalg_matrix_view OutMat,
         detail::linalg_triangle Triangle>
constexpr void hermitian_matrix_rank_k_update(Scalar alpha, InMat1 A, InMat2 E, OutMat C, Triangle) {
    if (A.extent(0) != C.extent(0) || A.extent(0) != C.extent(1) ||
        E.extent(0) != C.extent(0) || E.extent(1) != C.extent(1)) {
        detail::linalg_contract_fail();
    }
    detail::linalg_rank_core<Triangle>(static_cast<size_t>(A.extent(0)),
        detail::linalg_real_if_needed(alpha),
        [&](size_t i, size_t j) {
            typename OutMat::value_type s{};
            for (size_t k = 0; k < static_cast<size_t>(A.extent(1)); ++k)
                s = static_cast<typename OutMat::value_type>(s + A(i, k) * detail::linalg_conj(A(j, k)));
            return s;
        },
        [&](size_t i, size_t j) {
            return static_cast<typename OutMat::value_type>(
                detail::linalg_selfadjoint_at<InMat2, Triangle, true>(E, i, j));
        }, C);
}

/* C = A B^T + B A^T (symmetric) and C = A B^H + B A^H (hermitian). */
template<detail::linalg_matrix_view InMat1, detail::linalg_matrix_view InMat2,
         detail::linalg_matrix_view OutMat, detail::linalg_triangle Triangle>
constexpr void symmetric_matrix_rank_2k_update(InMat1 A, InMat2 B, OutMat C, Triangle) {
    if (A.extent(0) != C.extent(0) || A.extent(0) != C.extent(1) ||
        A.extent(0) != B.extent(0) || A.extent(1) != B.extent(1)) {
        detail::linalg_contract_fail();
    }
    detail::linalg_rank_core<Triangle>(static_cast<size_t>(A.extent(0)), 1,
        [&](size_t i, size_t j) {
            typename OutMat::value_type s{};
            for (size_t k = 0; k < static_cast<size_t>(A.extent(1)); ++k)
                s = static_cast<typename OutMat::value_type>(s + A(i, k) * B(j, k) + B(i, k) * A(j, k));
            return s;
        },
        [](size_t, size_t) { return typename OutMat::value_type{}; }, C);
}

template<detail::linalg_matrix_view InMat1, detail::linalg_matrix_view InMat2,
         detail::linalg_matrix_view InMat3, detail::linalg_matrix_view OutMat,
         detail::linalg_triangle Triangle>
constexpr void symmetric_matrix_rank_2k_update(InMat1 A, InMat2 B, InMat3 E, OutMat C, Triangle) {
    if (A.extent(0) != C.extent(0) || A.extent(0) != C.extent(1) ||
        A.extent(0) != B.extent(0) || A.extent(1) != B.extent(1) ||
        E.extent(0) != C.extent(0) || E.extent(1) != C.extent(1)) {
        detail::linalg_contract_fail();
    }
    detail::linalg_rank_core<Triangle>(static_cast<size_t>(A.extent(0)), 1,
        [&](size_t i, size_t j) {
            typename OutMat::value_type s{};
            for (size_t k = 0; k < static_cast<size_t>(A.extent(1)); ++k)
                s = static_cast<typename OutMat::value_type>(s + A(i, k) * B(j, k) + B(i, k) * A(j, k));
            return s;
        },
        [&](size_t i, size_t j) {
            return static_cast<typename OutMat::value_type>(
                detail::linalg_selfadjoint_at<InMat3, Triangle, false>(E, i, j));
        }, C);
}

template<detail::linalg_matrix_view InMat1, detail::linalg_matrix_view InMat2,
         detail::linalg_matrix_view OutMat, detail::linalg_triangle Triangle>
constexpr void hermitian_matrix_rank_2k_update(InMat1 A, InMat2 B, OutMat C, Triangle) {
    if (A.extent(0) != C.extent(0) || A.extent(0) != C.extent(1) ||
        A.extent(0) != B.extent(0) || A.extent(1) != B.extent(1)) {
        detail::linalg_contract_fail();
    }
    detail::linalg_rank_core<Triangle>(static_cast<size_t>(A.extent(0)), 1,
        [&](size_t i, size_t j) {
            typename OutMat::value_type s{};
            for (size_t k = 0; k < static_cast<size_t>(A.extent(1)); ++k)
                s = static_cast<typename OutMat::value_type>(
                    s + A(i, k) * detail::linalg_conj(B(j, k)) + B(i, k) * detail::linalg_conj(A(j, k)));
            return s;
        },
        [](size_t, size_t) { return typename OutMat::value_type{}; }, C);
}

template<detail::linalg_matrix_view InMat1, detail::linalg_matrix_view InMat2,
         detail::linalg_matrix_view InMat3, detail::linalg_matrix_view OutMat,
         detail::linalg_triangle Triangle>
constexpr void hermitian_matrix_rank_2k_update(InMat1 A, InMat2 B, InMat3 E, OutMat C, Triangle) {
    if (A.extent(0) != C.extent(0) || A.extent(0) != C.extent(1) ||
        A.extent(0) != B.extent(0) || A.extent(1) != B.extent(1) ||
        E.extent(0) != C.extent(0) || E.extent(1) != C.extent(1)) {
        detail::linalg_contract_fail();
    }
    detail::linalg_rank_core<Triangle>(static_cast<size_t>(A.extent(0)), 1,
        [&](size_t i, size_t j) {
            typename OutMat::value_type s{};
            for (size_t k = 0; k < static_cast<size_t>(A.extent(1)); ++k)
                s = static_cast<typename OutMat::value_type>(
                    s + A(i, k) * detail::linalg_conj(B(j, k)) + B(i, k) * detail::linalg_conj(A(j, k)));
            return s;
        },
        [&](size_t i, size_t j) {
            return static_cast<typename OutMat::value_type>(
                detail::linalg_selfadjoint_at<InMat3, Triangle, true>(E, i, j));
        }, C);
}

} /* namespace linalg */
} /* namespace std */

#endif /* RIN_LIBCXX_CXX23_DIALECT */
#endif /* RINCXX_LINALG_H */
