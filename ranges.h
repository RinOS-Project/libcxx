/*
 * RinOS C++ <ranges> ?
 * ??????? (C++20)
 */

#ifndef RINCXX_RANGES_H
#define RINCXX_RANGES_H

#include "rincxx.h"
#include "version.h"

#if __cplusplus >= 202002L
#include "algorithm.h"
#include "iterator.h"
#include "memory.h"
#include "type_traits.h"
#include "concepts.h"
#include "utility.h"
#include "functional.h"
#include "compare.h"
#include "tuple.h"
#include "optional.h"
#include "variant.h"

namespace std {

template<class T, size_t Extent>
class span;

namespace detail {
template<class T>
struct is_span_specialization : false_type {};

template<class T, size_t Extent>
struct is_span_specialization<span<T, Extent>> : true_type {};
}

namespace detail {
template<typename Container, typename R>
constexpr Container make_container_from_range(R&& range);

template<typename Container, typename R, typename Tuple, size_t... Is>
constexpr Container make_container_from_range_args(
    R&& range, Tuple&& args, index_sequence<Is...>);
}

#if __cplusplus > 202002L && !defined(RINCXX_FROM_RANGE_T_DEFINED)
#define RINCXX_FROM_RANGE_T_DEFINED
struct from_range_t {
    explicit from_range_t() = default;
};

inline constexpr from_range_t from_range{};
#endif

namespace ranges {

/* ???????????????????????????????????????????????????????????????
 * iterator_t / sentinel_t / range_value_t
 * ???????????????????????????????????????????????????????????????*/

namespace detail {
    void begin() = delete;
    void end() = delete;
    void size() = delete;
    void reserve_hint() = delete;
    void rbegin() = delete;
    void rend() = delete;

    template<typename T>
    constexpr auto adl_begin(T&& value)
        noexcept(noexcept(begin(std::forward<T>(value))))
        -> decltype(begin(std::forward<T>(value))) {
        return begin(std::forward<T>(value));
    }

    template<typename T>
    constexpr auto adl_end(T&& value)
        noexcept(noexcept(end(std::forward<T>(value))))
        -> decltype(end(std::forward<T>(value))) {
        return end(std::forward<T>(value));
    }

    template<typename T>
    constexpr auto adl_size(T&& value)
        noexcept(noexcept(size(std::forward<T>(value))))
        -> decltype(size(std::forward<T>(value))) {
        return size(std::forward<T>(value));
    }

    template<typename T>
    constexpr auto adl_reserve_hint(T&& value)
        noexcept(noexcept(reserve_hint(std::forward<T>(value))))
        -> decltype(reserve_hint(std::forward<T>(value))) {
        return reserve_hint(std::forward<T>(value));
    }

    template<typename T>
    constexpr auto adl_rbegin(T&& value)
        noexcept(noexcept(rbegin(std::forward<T>(value))))
        -> decltype(rbegin(std::forward<T>(value))) {
        return rbegin(std::forward<T>(value));
    }

    template<typename T>
    constexpr auto adl_rend(T&& value)
        noexcept(noexcept(rend(std::forward<T>(value))))
        -> decltype(rend(std::forward<T>(value))) {
        return rend(std::forward<T>(value));
    }


    template<typename T, typename = void>
    struct has_begin : false_type {};

    template<typename T>
    struct has_begin<T, void_t<decltype(declval<T&>().begin())>> : true_type {};

    template<typename T, typename = void>
    struct has_end : false_type {};

    template<typename T>
    struct has_end<T, void_t<decltype(declval<T&>().end())>> : true_type {};

    template<typename T, typename = void>
    struct has_adl_begin : false_type {};

    template<typename T>
    struct has_adl_begin<T, void_t<decltype(adl_begin(declval<T&>()))>>
        : true_type {};

    template<typename T, typename = void>
    struct has_adl_end : false_type {};

    template<typename T>
    struct has_adl_end<T, void_t<decltype(adl_end(declval<T&>()))>>
        : true_type {};

    template<typename T, typename = void>
    struct has_empty : false_type {};

    template<typename T>
    struct has_empty<T, void_t<decltype(static_cast<bool>(declval<T&>().empty()))>>
        : true_type {};

    template<typename T>
    inline constexpr bool integer_like =
        is_integral<remove_cv_t<remove_reference_t<T>>>::value &&
        !is_same<remove_cv_t<remove_reference_t<T>>, bool>::value;

    template<typename T, typename = void>
    struct has_size : false_type {};

    template<typename T>
    struct has_size<T, void_t<decltype(declval<T&>().size())>>
        : integral_constant<bool,
              integer_like<decltype(declval<T&>().size())>> {};

    template<typename T, typename = void>
    struct has_adl_size : false_type {};

    template<typename T>
    struct has_adl_size<T, void_t<decltype(adl_size(declval<T&>()))>>
        : integral_constant<bool,
              integer_like<decltype(adl_size(declval<T&>()))>> {};

    template<typename T, typename = void>
    struct has_reserve_hint : false_type {};

    template<typename T>
    struct has_reserve_hint<T,
        void_t<decltype(declval<T&>().reserve_hint())>>
        : integral_constant<bool,
              integer_like<decltype(declval<T&>().reserve_hint())>> {};

    template<typename T, typename = void>
    struct has_adl_reserve_hint : false_type {};

    template<typename T>
    struct has_adl_reserve_hint<T,
        void_t<decltype(adl_reserve_hint(declval<T&>()))>>
        : integral_constant<bool,
              integer_like<decltype(adl_reserve_hint(declval<T&>()))>> {};

    template<typename T, typename = void>
    struct has_data : false_type {};

    template<typename T>
    struct has_data<T, void_t<decltype(declval<T&>().data())>> : true_type {};

    template<typename T, typename = void>
    struct has_rbegin : false_type {};

    template<typename T>
    struct has_rbegin<T, void_t<decltype(declval<T&>().rbegin())>>
        : true_type {};

    template<typename T, typename = void>
    struct has_rend : false_type {};

    template<typename T>
    struct has_rend<T, void_t<decltype(declval<T&>().rend())>> : true_type {};

    template<typename T, typename = void>
    struct has_adl_rbegin : false_type {};

    template<typename T>
    struct has_adl_rbegin<T, void_t<decltype(adl_rbegin(declval<T&>()))>>
        : true_type {};

    template<typename T, typename = void>
    struct has_adl_rend : false_type {};

    template<typename T>
    struct has_adl_rend<T, void_t<decltype(adl_rend(declval<T&>()))>>
        : true_type {};


    template<typename R, bool = has_begin<R>::value, typename = void>
    struct range_begin_access {};

    template<typename R>
    struct range_begin_access<R, true, void> {
        using type = decltype(declval<R&>().begin());
    };

    template<typename R>
    struct range_begin_access<
        R, false,
        void_t<decltype(adl_begin(declval<R&>()))>> {
        using type = decltype(adl_begin(declval<R&>()));
    };

    template<typename R, bool = has_end<R>::value, typename = void>
    struct range_end_access {};

    template<typename R>
    struct range_end_access<R, true, void> {
        using type = decltype(declval<R&>().end());
    };

    template<typename R>
    struct range_end_access<
        R, false,
        void_t<decltype(adl_end(declval<R&>()))>> {
        using type = decltype(adl_end(declval<R&>()));
    };

    template<typename R,
             bool = is_array<remove_reference_t<R>>::value,
             typename = void>
    struct range_access {};

    template<typename R>
    struct range_access<
        R, false,
        void_t<typename range_begin_access<R>::type,
               typename range_end_access<R>::type>> {
        using iterator = typename range_begin_access<R>::type;
        using sentinel = typename range_end_access<R>::type;
    };

    template<typename R>
    struct range_access<R, true, void> {
        using iterator = remove_extent_t<remove_reference_t<R>>*;
        using sentinel = iterator;
    };

    template<typename R, typename = void>
    struct has_sized_sentinel : false_type {};

    template<typename R>
    struct has_sized_sentinel<
        R,
        void_t<typename range_access<R>::iterator,
               typename range_access<R>::sentinel,
               decltype(declval<typename range_access<R>::sentinel>() -
                        declval<typename range_access<R>::iterator>()),
               decltype(declval<typename range_access<R>::iterator>() -
                        declval<typename range_access<R>::sentinel>())>>
        : integral_constant<bool,
            forward_iterator<typename range_access<R>::iterator> &&
            sized_sentinel_for<typename range_access<R>::sentinel,
                               typename range_access<R>::iterator>> {};

}

template<typename R>
using iterator_t = typename detail::range_access<R>::iterator;

template<typename R>
using sentinel_t = typename detail::range_access<R>::sentinel;

template<typename R>
using range_value_t = iter_value_t<iterator_t<R>>;

template<typename R>
using range_reference_t = iter_reference_t<iterator_t<R>>;

template<typename R>
using range_rvalue_reference_t = iter_rvalue_reference_t<iterator_t<R>>;

template<typename R>
using range_difference_t = iter_difference_t<iterator_t<R>>;

/* ???????????????????????????????????????????????????????????????
 * range ????? (C++20 concept)
 * ???????????????????????????????????????????????????????????????*/

template<typename T>
concept range = requires {
    typename detail::range_access<T>::iterator;
    typename detail::range_access<T>::sentinel;
} && input_or_output_iterator<iterator_t<T>>;

#if defined(RIN_LIBCXX_CXX23_DIALECT)
template<range R, typename Allocator = allocator<byte>>
struct elements_of {
    [[no_unique_address]] R range;
    [[no_unique_address]] Allocator allocator = Allocator();
};

template<range R, typename Allocator = allocator<byte>>
elements_of(R&&, Allocator = Allocator()) -> elements_of<R&&, Allocator>;
#endif

template<typename T>
concept input_range = range<T> &&
    input_iterator<iterator_t<T>>;

template<typename T>
concept forward_range = input_range<T> &&
    forward_iterator<iterator_t<T>>;

template<typename T>
concept bidirectional_range = forward_range<T> &&
    bidirectional_iterator<iterator_t<T>>;

template<typename T>
concept random_access_range = bidirectional_range<T> &&
    random_access_iterator<iterator_t<T>>;

template<typename T>
concept common_range = range<T> &&
    same_as<iterator_t<T>, sentinel_t<T>>;

template<typename T>
concept contiguous_range = random_access_range<T> &&
    contiguous_iterator<iterator_t<T>>;

/* A specialization suppresses member and ADL size customizations.  The
 * sized-sentinel end - begin fallback remains independently available. */
template<typename T>
inline constexpr bool disable_sized_range = false;

/* borrowed_range - ????????????????? */
template<typename T>
inline constexpr bool enable_borrowed_range = false;

/* ????? borrowed_range */
template<typename T, size_t N>
inline constexpr bool enable_borrowed_range<T[N]> = true;

template<typename T>
concept maybe_borrowed_range =
    is_lvalue_reference_v<T> || enable_borrowed_range<remove_cvref_t<T>>;

template<typename T>
concept borrowed_range = range<T> && maybe_borrowed_range<T>;

#if __cplusplus > 202002L
template<typename I>
using iter_const_reference_t =
    common_reference_t<const iter_value_t<I>&&, iter_reference_t<I>>;

template<typename I>
concept constant_iterator = input_iterator<I> &&
    same_as<iter_const_reference_t<I>, iter_reference_t<I>>;

template<typename T>
concept constant_range = input_range<T> &&
    constant_iterator<iterator_t<T>>;

template<typename I>
struct is_basic_const_iterator : false_type {};

template<typename I>
    requires input_iterator<I>
class basic_const_iterator;

namespace detail {
template<typename I, bool = forward_iterator<I>>
struct basic_const_iterator_category {};

template<typename I>
struct basic_const_iterator_category<I, true> {
    using iterator_category = typename iterator_traits<I>::iterator_category;
};
} /* namespace detail */

template<typename I>
    requires input_iterator<I>
struct is_basic_const_iterator<basic_const_iterator<I>> : true_type {};

template<typename I>
    requires input_iterator<I>
class basic_const_iterator : public detail::basic_const_iterator_category<I> {
    template<typename>
    friend class basic_const_iterator;

    I current_;

public:
    using iterator_type = I;
    using value_type = iter_value_t<I>;
    using difference_type = iter_difference_t<I>;
    using reference = iter_const_reference_t<I>;
    using pointer = const value_type*;
    using iterator_concept = conditional_t<
        contiguous_iterator<I>, contiguous_iterator_tag,
        conditional_t<random_access_iterator<I>, random_access_iterator_tag,
        conditional_t<bidirectional_iterator<I>, bidirectional_iterator_tag,
        conditional_t<forward_iterator<I>, forward_iterator_tag,
                      input_iterator_tag>>>>;

    constexpr basic_const_iterator() requires default_initializable<I> = default;
    constexpr basic_const_iterator(I current)
        : current_(std::move(current)) {}

    template<typename J>
        requires convertible_to<J, I>
    constexpr basic_const_iterator(basic_const_iterator<J> current)
        : current_(std::move(current.current_)) {}

    template<typename T>
        requires (!is_basic_const_iterator<remove_cvref_t<T>>::value) &&
                 convertible_to<T, I>
    constexpr basic_const_iterator(T&& current)
        : current_(std::forward<T>(current)) {}

    constexpr const I& base() const& noexcept { return current_; }
    constexpr I base() && { return std::move(current_); }

    template<typename CI>
        requires (!is_basic_const_iterator<remove_cvref_t<CI>>::value) &&
                 constant_iterator<CI> && convertible_to<const I&, CI>
    constexpr operator CI() const& {
        return current_;
    }

    template<typename CI>
        requires (!is_basic_const_iterator<remove_cvref_t<CI>>::value) &&
                 constant_iterator<CI> && convertible_to<I, CI>
    constexpr operator CI() && {
        return std::move(current_);
    }

    constexpr reference operator*() const {
        return static_cast<reference>(*current_);
    }

    constexpr const value_type* operator->() const
        requires is_lvalue_reference_v<iter_reference_t<I>> &&
                 same_as<remove_cvref_t<iter_reference_t<I>>, value_type> {
        if constexpr (contiguous_iterator<I>)
            return std::to_address(current_);
        else
            return std::addressof(*current_);
    }

    constexpr basic_const_iterator& operator++() {
        ++current_;
        return *this;
    }

    constexpr void operator++(int) requires (!forward_iterator<I>) {
        ++current_;
    }

    constexpr basic_const_iterator operator++(int)
        requires forward_iterator<I> {
        auto previous = *this;
        ++*this;
        return previous;
    }

    constexpr basic_const_iterator& operator--()
        requires bidirectional_iterator<I> {
        --current_;
        return *this;
    }

    constexpr basic_const_iterator operator--(int)
        requires bidirectional_iterator<I> {
        auto previous = *this;
        --*this;
        return previous;
    }

    constexpr basic_const_iterator& operator+=(difference_type offset)
        requires random_access_iterator<I> {
        current_ += offset;
        return *this;
    }

    constexpr basic_const_iterator& operator-=(difference_type offset)
        requires random_access_iterator<I> {
        current_ -= offset;
        return *this;
    }

    constexpr reference operator[](difference_type offset) const
        requires random_access_iterator<I> {
        return static_cast<reference>(current_[offset]);
    }

    friend constexpr bool operator==(const basic_const_iterator& left,
                                     const basic_const_iterator& right) {
        return left.current_ == right.current_;
    }

    template<typename J>
        requires (!same_as<I, J>) &&
                 (sentinel_for<J, I> || sentinel_for<I, J>)
    friend constexpr bool operator==(const basic_const_iterator& left,
                                     const basic_const_iterator<J>& right) {
        return left.current_ == right.current_;
    }

    template<typename S>
        requires (!is_basic_const_iterator<remove_cvref_t<S>>::value) &&
                 sentinel_for<S, I>
    friend constexpr bool operator==(const basic_const_iterator& iterator,
                                     const S& sentinel) {
        return iterator.current_ == sentinel;
    }

    template<typename S>
        requires (!is_basic_const_iterator<remove_cvref_t<S>>::value) &&
                 sentinel_for<S, I>
    friend constexpr bool operator==(const S& sentinel,
                                     const basic_const_iterator& iterator) {
        return iterator.current_ == sentinel;
    }

    friend constexpr bool operator<(const basic_const_iterator& left,
                                    const basic_const_iterator& right)
        requires random_access_iterator<I> {
        return left.current_ < right.current_;
    }

    friend constexpr bool operator>(const basic_const_iterator& left,
                                    const basic_const_iterator& right)
        requires random_access_iterator<I> {
        return right < left;
    }

    friend constexpr bool operator<=(const basic_const_iterator& left,
                                     const basic_const_iterator& right)
        requires random_access_iterator<I> {
        return !(right < left);
    }

    friend constexpr bool operator>=(const basic_const_iterator& left,
                                     const basic_const_iterator& right)
        requires random_access_iterator<I> {
        return !(left < right);
    }

    friend constexpr auto operator<=>(const basic_const_iterator& left,
                                       const basic_const_iterator& right)
        requires random_access_iterator<I> && three_way_comparable<I> {
        return left.current_ <=> right.current_;
    }

    template<typename J>
        requires (!same_as<remove_cvref_t<J>, basic_const_iterator>) &&
                 random_access_iterator<I> && totally_ordered_with<I, J>
    friend constexpr bool operator<(const basic_const_iterator& left,
                                    const J& right) {
        return left.current_ < right;
    }

    template<typename J>
        requires (!same_as<remove_cvref_t<J>, basic_const_iterator>) &&
                 random_access_iterator<I> && totally_ordered_with<I, J>
    friend constexpr bool operator>(const basic_const_iterator& left,
                                    const J& right) {
        return left.current_ > right;
    }

    template<typename J>
        requires (!same_as<remove_cvref_t<J>, basic_const_iterator>) &&
                 random_access_iterator<I> && totally_ordered_with<I, J>
    friend constexpr bool operator<=(const basic_const_iterator& left,
                                     const J& right) {
        return left.current_ <= right;
    }

    template<typename J>
        requires (!same_as<remove_cvref_t<J>, basic_const_iterator>) &&
                 random_access_iterator<I> && totally_ordered_with<I, J>
    friend constexpr bool operator>=(const basic_const_iterator& left,
                                     const J& right) {
        return left.current_ >= right;
    }

    template<typename J>
        requires (!same_as<remove_cvref_t<J>, basic_const_iterator>) &&
                 random_access_iterator<I> && totally_ordered_with<I, J> &&
                 three_way_comparable_with<I, J>
    friend constexpr auto operator<=>(const basic_const_iterator& left,
                                       const J& right) {
        return left.current_ <=> right;
    }

    template<typename J>
        requires (!is_basic_const_iterator<remove_cvref_t<J>>::value) &&
                 random_access_iterator<I> && totally_ordered_with<I, J>
    friend constexpr bool operator<(const J& left,
                                    const basic_const_iterator& right) {
        return left < right.current_;
    }

    template<typename J>
        requires (!is_basic_const_iterator<remove_cvref_t<J>>::value) &&
                 random_access_iterator<I> && totally_ordered_with<I, J>
    friend constexpr bool operator>(const J& left,
                                    const basic_const_iterator& right) {
        return left > right.current_;
    }

    template<typename J>
        requires (!is_basic_const_iterator<remove_cvref_t<J>>::value) &&
                 random_access_iterator<I> && totally_ordered_with<I, J>
    friend constexpr bool operator<=(const J& left,
                                     const basic_const_iterator& right) {
        return left <= right.current_;
    }

    template<typename J>
        requires (!is_basic_const_iterator<remove_cvref_t<J>>::value) &&
                 random_access_iterator<I> && totally_ordered_with<I, J>
    friend constexpr bool operator>=(const J& left,
                                     const basic_const_iterator& right) {
        return left >= right.current_;
    }

    template<typename J>
        requires (!is_basic_const_iterator<remove_cvref_t<J>>::value) &&
                 random_access_iterator<I> && totally_ordered_with<I, J> &&
                 three_way_comparable_with<I, J>
    friend constexpr auto operator<=>(const J& left,
                                       const basic_const_iterator& right) {
        return left <=> right.current_;
    }

    friend constexpr basic_const_iterator operator+(
        const basic_const_iterator& iterator, difference_type offset)
        requires random_access_iterator<I> {
        return basic_const_iterator(iterator.current_ + offset);
    }

    friend constexpr basic_const_iterator operator+(
        difference_type offset, const basic_const_iterator& iterator)
        requires random_access_iterator<I> {
        return iterator + offset;
    }

    friend constexpr basic_const_iterator operator-(
        const basic_const_iterator& iterator, difference_type offset)
        requires random_access_iterator<I> {
        return basic_const_iterator(iterator.current_ - offset);
    }

    friend constexpr difference_type operator-(
        const basic_const_iterator& left,
        const basic_const_iterator& right)
        requires random_access_iterator<I> {
        return left.current_ - right.current_;
    }

    template<typename J>
        requires (!same_as<I, J>) && sized_sentinel_for<J, I>
    friend constexpr difference_type operator-(
        const basic_const_iterator& left,
        const basic_const_iterator<J>& right) {
        return left.current_ - right.current_;
    }

    template<typename J>
        requires (!same_as<I, J>) && sized_sentinel_for<I, J>
    friend constexpr iter_difference_t<J> operator-(
        const basic_const_iterator<J>& left,
        const basic_const_iterator& right) {
        return left.current_ - right.current_;
    }

    template<typename S>
        requires sized_sentinel_for<S, I>
    friend constexpr difference_type operator-(
        const basic_const_iterator& iterator, const S& sentinel) {
        return iterator.current_ - sentinel;
    }

    template<typename S>
        requires sized_sentinel_for<S, I>
    friend constexpr difference_type operator-(
        const S& sentinel, const basic_const_iterator& iterator) {
        return sentinel - iterator.current_;
    }

    friend constexpr auto iter_move(const basic_const_iterator& iterator)
        noexcept(noexcept(static_cast<common_reference_t<
            const value_type&&, iter_rvalue_reference_t<I>>>(
                ranges::iter_move(iterator.current_))))
        -> common_reference_t<const value_type&&, iter_rvalue_reference_t<I>> {
        using rvalue_reference = common_reference_t<
            const value_type&&, iter_rvalue_reference_t<I>>;
        return static_cast<rvalue_reference>(
            ranges::iter_move(iterator.current_));
    }
};

namespace detail {
template<typename I>
using const_iterator_adaptor_t =
    conditional_t<constant_iterator<I>, I, basic_const_iterator<I>>;

template<typename S>
using const_sentinel_adaptor_t = conditional_t<
    input_iterator<S>, const_iterator_adaptor_t<S>, S>;

template<typename R>
constexpr decltype(auto) possibly_const_range(R& range) {
    if constexpr (constant_range<const R> && !constant_range<R>)
        return static_cast<const R&>(range);
    else
        return (range);
}

template<typename I>
constexpr auto make_const_iterator(I&& iterator)
    noexcept(noexcept(const_iterator_adaptor_t<remove_cvref_t<I>>(
        std::forward<I>(iterator)))) {
    using iterator_type = remove_cvref_t<I>;
    using result_type = const_iterator_adaptor_t<iterator_type>;
    return result_type(std::forward<I>(iterator));
}

template<typename S>
constexpr auto make_const_sentinel(S&& sentinel)
    noexcept(noexcept(const_sentinel_adaptor_t<remove_cvref_t<S>>(
        std::forward<S>(sentinel)))) {
    using sentinel_type = remove_cvref_t<S>;
    using result_type = const_sentinel_adaptor_t<sentinel_type>;
    return result_type(std::forward<S>(sentinel));
}

template<typename T>
constexpr const T* as_const_pointer(T* pointer) noexcept {
    return pointer;
}
} /* namespace detail */
#endif

/* A range algorithm returns this marker instead of an iterator when a
 * temporary non-borrowed range would make the iterator dangle. */
struct dangling {
    constexpr dangling() noexcept = default;

    template<typename T>
    constexpr dangling(T&&) noexcept {}
};

template<typename R>
using borrowed_iterator_t = conditional_t<borrowed_range<R>, iterator_t<R>,
                                         dangling>;

/* ???????????????????????????????????????????????????????????????
 * begin / end ??????????????
 * ???????????????????????????????????????????????????????????????*/

inline namespace __cpo {

struct begin_fn {
    template<typename R,
             enable_if_t<maybe_borrowed_range<R> &&
                             detail::has_begin<remove_reference_t<R>>::value,
                         int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(std::forward<R>(r).begin()))
        -> decltype(std::forward<R>(r).begin()) {
        return std::forward<R>(r).begin();
    }

    template<typename R,
             enable_if_t<maybe_borrowed_range<R> &&
                             !detail::has_begin<remove_reference_t<R>>::value &&
                             detail::has_adl_begin<remove_reference_t<R>>::value,
                         int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(detail::adl_begin(std::forward<R>(r))))
        -> decltype(detail::adl_begin(std::forward<R>(r))) {
        return detail::adl_begin(std::forward<R>(r));
    }

    template<typename T, size_t N>
    constexpr T* operator()(T (&arr)[N]) const noexcept {
        return arr;
    }
};

struct end_fn {
    template<typename R,
             enable_if_t<maybe_borrowed_range<R> &&
                             detail::has_end<remove_reference_t<R>>::value,
                         int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(std::forward<R>(r).end()))
        -> decltype(std::forward<R>(r).end()) {
        return std::forward<R>(r).end();
    }

    template<typename R,
             enable_if_t<maybe_borrowed_range<R> &&
                             !detail::has_end<remove_reference_t<R>>::value &&
                             detail::has_adl_end<remove_reference_t<R>>::value,
                         int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(detail::adl_end(std::forward<R>(r))))
        -> decltype(detail::adl_end(std::forward<R>(r))) {
        return detail::adl_end(std::forward<R>(r));
    }

    template<typename T, size_t N>
    constexpr T* operator()(T (&arr)[N]) const noexcept {
        return arr + N;
    }
};

struct size_fn {
    template<typename R,
             enable_if_t<!disable_sized_range<remove_cvref_t<R>> &&
                             detail::has_size<remove_reference_t<R>>::value,
                         int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(declval<remove_reference_t<R>&>().size())) {
        return r.size();
    }

    template<typename R,
             enable_if_t<!disable_sized_range<remove_cvref_t<R>> &&
                             !detail::has_size<remove_reference_t<R>>::value &&
                             detail::has_adl_size<remove_reference_t<R>>::value,
                         int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(detail::adl_size(declval<remove_reference_t<R>&>()))) {
        return detail::adl_size(r);
    }

    template<typename R,
             enable_if_t<!detail::has_size<remove_reference_t<R>>::value &&
                             !detail::has_adl_size<remove_reference_t<R>>::value &&
                             !is_array<remove_reference_t<R>>::value &&
                             detail::has_sized_sentinel<remove_reference_t<R>>::value,
                         int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(end_fn{}(declval<remove_reference_t<R>&>()) -
                          begin_fn{}(declval<remove_reference_t<R>&>()))) {
        using difference_type = remove_cv_t<decltype(
            end_fn{}(r) - begin_fn{}(r))>;
        using result_type = make_unsigned_t<difference_type>;
        return static_cast<result_type>(end_fn{}(r) - begin_fn{}(r));
    }

    template<typename T, size_t N>
    constexpr size_t operator()(T (&)[N]) const noexcept {
        return N;
    }
};

#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_RESERVE_HINT)
template<typename R, typename = void>
struct has_size_cpo : false_type {};

template<typename R>
struct has_size_cpo<R, void_t<decltype(size_fn{}(
    declval<remove_reference_t<R>&>()))>> : true_type {};

struct reserve_hint_fn {
    template<typename R,
             enable_if_t<has_size_cpo<R>::value, int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(size_fn{}(r))) {
        return size_fn{}(r);
    }

    template<typename R,
             enable_if_t<!has_size_cpo<R>::value &&
                             detail::has_reserve_hint<
                                 remove_reference_t<R>>::value,
                         int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(r.reserve_hint())) {
        return r.reserve_hint();
    }

    template<typename R,
             enable_if_t<!has_size_cpo<R>::value &&
                             !detail::has_reserve_hint<
                                 remove_reference_t<R>>::value &&
                             (is_class<remove_cvref_t<R>>::value ||
                              is_enum<remove_cvref_t<R>>::value) &&
                             detail::has_adl_reserve_hint<
                                 remove_reference_t<R>>::value,
                         int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(detail::adl_reserve_hint(r))) {
        return detail::adl_reserve_hint(r);
    }
};
#endif

struct empty_fn {
private:
    template<typename R>
    static constexpr bool is_noexcept()
    {
        using range_type = remove_reference_t<R>;
        if constexpr (detail::has_empty<range_type>::value) {
            return noexcept(static_cast<bool>(
                declval<R&&>().empty()));
        } else if constexpr ((!disable_sized_range<remove_cvref_t<R>> &&
                              (detail::has_size<range_type>::value ||
                               detail::has_adl_size<range_type>::value)) ||
                             detail::has_sized_sentinel<range_type>::value ||
                             is_array<range_type>::value) {
            return noexcept(size_fn{}(declval<R&&>()) == 0);
        } else {
            return noexcept(begin_fn{}(declval<R&>()) ==
                            end_fn{}(declval<R&>()));
        }
    }

public:
    template<typename R>
    constexpr bool operator()(R&& r) const noexcept(is_noexcept<R>()) {
        using range_type = remove_reference_t<R>;
        if constexpr (detail::has_empty<range_type>::value) {
            return static_cast<bool>(std::forward<R>(r).empty());
        } else if constexpr ((!disable_sized_range<remove_cvref_t<R>> &&
                              (detail::has_size<range_type>::value ||
                               detail::has_adl_size<range_type>::value)) ||
                             detail::has_sized_sentinel<range_type>::value ||
                             is_array<range_type>::value) {
            return size_fn{}(std::forward<R>(r)) == 0;
        } else {
            return begin_fn{}(r) == end_fn{}(r);
        }
    }
};

struct data_fn {
    template<typename R,
             enable_if_t<maybe_borrowed_range<R> &&
                             detail::has_data<remove_reference_t<R>>::value,
                         int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(std::forward<R>(r).data()))
        -> decltype(std::forward<R>(r).data()) {
        return std::forward<R>(r).data();
    }

    template<typename R,
             enable_if_t<maybe_borrowed_range<R> &&
                             !detail::has_data<remove_reference_t<R>>::value &&
                             is_pointer<decltype(begin_fn{}(declval<R&>()))>::value,
                         int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(begin_fn{}(std::forward<R>(r))))
        -> decltype(begin_fn{}(std::forward<R>(r))) {
        return begin_fn{}(std::forward<R>(r));
    }

    template<typename R,
             enable_if_t<maybe_borrowed_range<R> &&
                             !detail::has_data<remove_reference_t<R>>::value &&
                             !is_pointer<decltype(begin_fn{}(declval<R&>()))>::value &&
                             contiguous_iterator<decltype(
                                 begin_fn{}(declval<R&>()))>,
                         int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(std::to_address(
            begin_fn{}(std::forward<R>(r)))))
        -> decltype(std::to_address(
            begin_fn{}(std::forward<R>(r)))) {
        return std::to_address(begin_fn{}(std::forward<R>(r)));
    }

    template<typename T, size_t N>
    constexpr T* operator()(T (&arr)[N]) const noexcept {
        return arr;
    }
};

struct cbegin_fn {
#if __cplusplus > 202002L
    template<typename R,
             enable_if_t<maybe_borrowed_range<R>, int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(detail::make_const_iterator(begin_fn{}(
            detail::possibly_const_range(
                declval<remove_reference_t<R>&>())))))
        -> decltype(detail::make_const_iterator(begin_fn{}(
            detail::possibly_const_range(
                declval<remove_reference_t<R>&>())))) {
        return detail::make_const_iterator(
            begin_fn{}(detail::possibly_const_range(r)));
    }
#else
    template<typename R,
             enable_if_t<maybe_borrowed_range<R>, int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(begin_fn{}(std::as_const(r))))
        -> decltype(begin_fn{}(std::as_const(r))) {
        return begin_fn{}(std::as_const(r));
    }
#endif
};

struct cend_fn {
#if __cplusplus > 202002L
    template<typename R,
             enable_if_t<maybe_borrowed_range<R>, int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(detail::make_const_sentinel(end_fn{}(
            detail::possibly_const_range(
                declval<remove_reference_t<R>&>())))))
        -> decltype(detail::make_const_sentinel(end_fn{}(
            detail::possibly_const_range(
                declval<remove_reference_t<R>&>())))) {
        return detail::make_const_sentinel(
            end_fn{}(detail::possibly_const_range(r)));
    }
#else
    template<typename R,
             enable_if_t<maybe_borrowed_range<R>, int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(end_fn{}(std::as_const(r))))
        -> decltype(end_fn{}(std::as_const(r))) {
        return end_fn{}(std::as_const(r));
    }
#endif
};

struct rbegin_fn {
    template<typename R,
             enable_if_t<maybe_borrowed_range<R> &&
                             detail::has_rbegin<remove_reference_t<R>>::value,
                         int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(std::forward<R>(r).rbegin()))
        -> decltype(std::forward<R>(r).rbegin()) {
        return std::forward<R>(r).rbegin();
    }

    template<typename R,
             enable_if_t<maybe_borrowed_range<R> &&
                             !detail::has_rbegin<remove_reference_t<R>>::value &&
                             detail::has_adl_rbegin<remove_reference_t<R>>::value,
                         int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(detail::adl_rbegin(std::forward<R>(r))))
        -> decltype(detail::adl_rbegin(std::forward<R>(r))) {
        return detail::adl_rbegin(std::forward<R>(r));
    }

    template<typename R,
             enable_if_t<maybe_borrowed_range<R> &&
                             !detail::has_rbegin<remove_reference_t<R>>::value &&
                             !detail::has_adl_rbegin<remove_reference_t<R>>::value &&
                             !is_array<remove_reference_t<R>>::value &&
                             is_same<decltype(begin_fn{}(declval<R&>())),
                                     decltype(end_fn{}(declval<R&>()))>::value,
                         int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(make_reverse_iterator(
            end_fn{}(std::forward<R>(r)))))
        -> decltype(make_reverse_iterator(end_fn{}(std::forward<R>(r)))) {
        return make_reverse_iterator(end_fn{}(std::forward<R>(r)));
    }

    template<typename T, size_t N>
    constexpr auto operator()(T (&array)[N]) const noexcept {
        return make_reverse_iterator(array + N);
    }
};

struct rend_fn {
    template<typename R,
             enable_if_t<maybe_borrowed_range<R> &&
                             detail::has_rend<remove_reference_t<R>>::value,
                         int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(std::forward<R>(r).rend()))
        -> decltype(std::forward<R>(r).rend()) {
        return std::forward<R>(r).rend();
    }

    template<typename R,
             enable_if_t<maybe_borrowed_range<R> &&
                             !detail::has_rend<remove_reference_t<R>>::value &&
                             detail::has_adl_rend<remove_reference_t<R>>::value,
                         int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(detail::adl_rend(std::forward<R>(r))))
        -> decltype(detail::adl_rend(std::forward<R>(r))) {
        return detail::adl_rend(std::forward<R>(r));
    }

    template<typename R,
             enable_if_t<maybe_borrowed_range<R> &&
                             !detail::has_rend<remove_reference_t<R>>::value &&
                             !detail::has_adl_rend<remove_reference_t<R>>::value &&
                             !is_array<remove_reference_t<R>>::value &&
                             is_same<decltype(begin_fn{}(declval<R&>())),
                                     decltype(end_fn{}(declval<R&>()))>::value,
                         int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(make_reverse_iterator(
            begin_fn{}(std::forward<R>(r)))))
        -> decltype(make_reverse_iterator(begin_fn{}(std::forward<R>(r)))) {
        return make_reverse_iterator(begin_fn{}(std::forward<R>(r)));
    }

    template<typename T, size_t N>
    constexpr auto operator()(T (&array)[N]) const noexcept {
        return make_reverse_iterator(array);
    }
};

struct crbegin_fn {
#if __cplusplus > 202002L
    template<typename R,
             enable_if_t<maybe_borrowed_range<R>, int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(detail::make_const_iterator(rbegin_fn{}(
            detail::possibly_const_range(
                declval<remove_reference_t<R>&>())))))
        -> decltype(detail::make_const_iterator(rbegin_fn{}(
            detail::possibly_const_range(
                declval<remove_reference_t<R>&>())))) {
        return detail::make_const_iterator(
            rbegin_fn{}(detail::possibly_const_range(r)));
    }
#else
    template<typename R,
             enable_if_t<maybe_borrowed_range<R>, int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(rbegin_fn{}(std::as_const(r))))
        -> decltype(rbegin_fn{}(std::as_const(r))) {
        return rbegin_fn{}(std::as_const(r));
    }
#endif
};

struct crend_fn {
#if __cplusplus > 202002L
    template<typename R,
             enable_if_t<maybe_borrowed_range<R>, int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(detail::make_const_sentinel(rend_fn{}(
            detail::possibly_const_range(
                declval<remove_reference_t<R>&>())))))
        -> decltype(detail::make_const_sentinel(rend_fn{}(
            detail::possibly_const_range(
                declval<remove_reference_t<R>&>())))) {
        return detail::make_const_sentinel(
            rend_fn{}(detail::possibly_const_range(r)));
    }
#else
    template<typename R,
             enable_if_t<maybe_borrowed_range<R>, int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(rend_fn{}(std::as_const(r))))
        -> decltype(rend_fn{}(std::as_const(r))) {
        return rend_fn{}(std::as_const(r));
    }
#endif
};

struct cdata_fn {
#if __cplusplus > 202002L
    template<typename R,
             enable_if_t<maybe_borrowed_range<R>, int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(detail::as_const_pointer(data_fn{}(
            detail::possibly_const_range(
                declval<remove_reference_t<R>&>())))))
        -> decltype(detail::as_const_pointer(data_fn{}(
            detail::possibly_const_range(
                declval<remove_reference_t<R>&>())))) {
        return detail::as_const_pointer(
            data_fn{}(detail::possibly_const_range(r)));
    }
#else
    template<typename R,
             enable_if_t<maybe_borrowed_range<R>, int> = 0>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(data_fn{}(std::as_const(r))))
        -> decltype(data_fn{}(std::as_const(r))) {
        return data_fn{}(std::as_const(r));
    }
#endif
};

template<typename R>
using ssize_result_t = common_type_t<
    ptrdiff_t,
    make_signed_t<remove_cv_t<decltype(size_fn{}(declval<R&>()))>>>;

struct ssize_fn {
    template<typename R>
    constexpr auto operator()(R&& r) const
        noexcept(noexcept(size_fn{}(std::forward<R>(r))))
        -> ssize_result_t<R> {
        return static_cast<ssize_result_t<R>>(
            size_fn{}(std::forward<R>(r)));
    }
};

} /* inline namespace __cpo */

inline constexpr __cpo::begin_fn begin{};
inline constexpr __cpo::end_fn end{};
inline constexpr __cpo::size_fn size{};
#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_RESERVE_HINT)
inline constexpr __cpo::reserve_hint_fn reserve_hint{};
#endif
inline constexpr __cpo::empty_fn empty{};
inline constexpr __cpo::data_fn data{};
inline constexpr __cpo::cbegin_fn cbegin{};
inline constexpr __cpo::cend_fn cend{};
inline constexpr __cpo::rbegin_fn rbegin{};
inline constexpr __cpo::rend_fn rend{};
inline constexpr __cpo::crbegin_fn crbegin{};
inline constexpr __cpo::crend_fn crend{};
inline constexpr __cpo::cdata_fn cdata{};
inline constexpr __cpo::ssize_fn ssize{};

#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_RESERVE_HINT)
template<typename T>
concept approximately_sized_range = range<T> && requires(T& t) {
    ranges::reserve_hint(t);
};

template<typename T>
concept sized_range = approximately_sized_range<T> && requires(T& t) {
    ranges::size(t);
};
#else
template<typename T>
concept sized_range = range<T> &&
    ((!disable_sized_range<remove_cvref_t<T>> &&
      (detail::has_size<T>::value || detail::has_adl_size<T>::value)) ||
     detail::has_sized_sentinel<T>::value ||
     is_array<remove_reference_t<T>>::value);
#endif

template<input_or_output_iterator I, sentinel_for<I> S>
constexpr iter_difference_t<I> distance(I first, S last) {
    if constexpr (sized_sentinel_for<S, I>) {
        return static_cast<iter_difference_t<I>>(last - first);
    } else {
        iter_difference_t<I> count = 0;
        for (; first != last; ++first) ++count;
        return count;
    }
}

template<input_range R>
constexpr range_difference_t<R> distance(R&& range) {
    if constexpr (sized_range<R>) {
        return static_cast<range_difference_t<R>>(ranges::size(range));
    } else {
        return ranges::distance(ranges::begin(range), ranges::end(range));
    }
}

/* ???????????????????????????????????????????????????????????????
 * view_base - ??????????
 * ???????????????????????????????????????????????????????????????*/

struct view_base {};

template<typename T>
inline constexpr bool enable_view =
    is_base_of_v<view_base, T> || (range<T> && is_empty<T>::value);

template<typename T>
concept view = range<T> && movable<T> && enable_view<T>;

namespace detail {
template<typename T>
struct is_initializer_list : false_type {};

template<typename T>
struct is_initializer_list<initializer_list<T>> : true_type {};
} /* namespace detail */

template<typename T>
concept viewable_range = range<T> &&
#if __cplusplus > 202002L
    ((view<remove_cvref_t<T>> &&
      constructible_from<remove_cvref_t<T>, T>) ||
     (!view<remove_cvref_t<T>> &&
      (is_lvalue_reference_v<T> ||
       (movable<remove_cvref_t<T>> &&
        !detail::is_initializer_list<remove_cvref_t<T>>::value))));
#else
    (borrowed_range<T> ||
     (view<remove_cvref_t<T>> &&
      constructible_from<remove_cvref_t<T>, T>));
#endif

/* ???????????????????????????????????????????????????????????????
 * view_interface - CRTP??????
 * ???????????????????????????????????????????????????????????????*/

template<typename Derived>
    requires is_class_v<Derived> && same_as<Derived, remove_cv_t<Derived>>
class view_interface : public view_base {
    constexpr Derived& derived() noexcept {
        return static_cast<Derived&>(*this);
    }
    constexpr const Derived& derived() const noexcept {
        return static_cast<const Derived&>(*this);
    }

public:
    constexpr bool empty()
        requires sized_range<Derived> || forward_range<Derived> {
        if constexpr (sized_range<Derived>)
            return ranges::size(derived()) == 0;
        else
            return ranges::begin(derived()) == ranges::end(derived());
    }

    constexpr bool empty() const
        requires sized_range<const Derived> || forward_range<const Derived> {
        if constexpr (sized_range<const Derived>)
            return ranges::size(derived()) == 0;
        else
            return ranges::begin(derived()) == ranges::end(derived());
    }

    constexpr explicit operator bool()
        requires requires { ranges::empty(derived()); } {
        return !ranges::empty(derived());
    }

    constexpr explicit operator bool() const
        requires requires { ranges::empty(derived()); } {
        return !ranges::empty(derived());
    }

    constexpr auto size()
        requires forward_range<Derived> &&
                 sized_sentinel_for<sentinel_t<Derived>, iterator_t<Derived>> {
        using size_type = make_unsigned_t<range_difference_t<Derived>>;
        return static_cast<size_type>(
            ranges::end(derived()) - ranges::begin(derived()));
    }

    constexpr auto size() const
        requires forward_range<const Derived> &&
                 sized_sentinel_for<sentinel_t<const Derived>,
                                    iterator_t<const Derived>> {
        using size_type = make_unsigned_t<range_difference_t<const Derived>>;
        return static_cast<size_type>(
            ranges::end(derived()) - ranges::begin(derived()));
    }

#if __cplusplus > 202002L
    constexpr auto cbegin() requires input_range<Derived> {
        return ranges::cbegin(derived());
    }

    constexpr auto cbegin() const requires input_range<const Derived> {
        return ranges::cbegin(derived());
    }

    constexpr auto cend() requires input_range<Derived> {
        return ranges::cend(derived());
    }

    constexpr auto cend() const requires input_range<const Derived> {
        return ranges::cend(derived());
    }
#endif

    constexpr decltype(auto) front() requires forward_range<Derived> {
        return *ranges::begin(derived());
    }

    constexpr decltype(auto) front() const
        requires forward_range<const Derived> {
        return *ranges::begin(derived());
    }

    constexpr decltype(auto) back()
        requires bidirectional_range<Derived> && common_range<Derived> {
        auto it = ranges::end(derived());
        --it;
        return *it;
    }

    constexpr decltype(auto) back() const
        requires bidirectional_range<const Derived> &&
                 common_range<const Derived> {
        auto it = ranges::end(derived());
        --it;
        return *it;
    }

    template<random_access_range R = Derived>
    constexpr decltype(auto) operator[](range_difference_t<R> n) {
        return ranges::begin(derived())[n];
    }

    template<random_access_range R = const Derived>
    constexpr decltype(auto) operator[](range_difference_t<R> n) const {
        return ranges::begin(derived())[n];
    }

    constexpr auto data() requires contiguous_range<Derived> {
        return ranges::data(derived());
    }

    constexpr auto data() const requires contiguous_range<const Derived> {
        return ranges::data(derived());
    }
};

enum class subrange_kind { unsized, sized };

namespace detail {
template<typename T>
using pointer_to_unknown_bound_array_t = remove_pointer_t<T>(*)[];

template<typename From, typename To>
concept uses_nonqualification_pointer_conversion =
    is_pointer_v<From> && is_pointer_v<To> &&
    !convertible_to<pointer_to_unknown_bound_array_t<From>,
                    pointer_to_unknown_bound_array_t<To>>;

template<typename From, typename To>
concept convertible_to_non_slicing = convertible_to<From, To> &&
    !uses_nonqualification_pointer_conversion<From, To>;

template<typename T, typename = void>
struct is_pair_like : false_type {};

template<typename T>
struct is_pair_like<T, void_t<decltype(tuple_size<T>::value)>>
    : bool_constant<tuple_size<T>::value == 2> {};

template<bool StoreSize, typename Size>
struct subrange_size_storage {};

template<typename Size>
struct subrange_size_storage<true, Size> {
    Size size_ = 0;
};

template<typename I, typename S, subrange_kind K>
inline constexpr bool subrange_stores_size =
    K == subrange_kind::sized && !sized_sentinel_for<S, I>;

template<typename I, typename S, subrange_kind K>
using subrange_size_storage_t = subrange_size_storage<
    subrange_stores_size<I, S, K>, make_unsigned_t<iter_difference_t<I>>>;
} // namespace detail

template<input_or_output_iterator I, sentinel_for<I> S = I,
         subrange_kind K = sized_sentinel_for<S, I>
             ? subrange_kind::sized : subrange_kind::unsized>
    requires (K == subrange_kind::sized || !sized_sentinel_for<S, I>)
class subrange : public view_interface<subrange<I, S, K>>,
                 private detail::subrange_size_storage_t<I, S, K> {
    using size_type = make_unsigned_t<iter_difference_t<I>>;
    using size_storage = detail::subrange_size_storage_t<I, S, K>;
    static constexpr bool StoreSize =
        detail::subrange_stores_size<I, S, K>;

    I begin_ = I();
    S end_ = S();

public:
    subrange() requires default_initializable<I> = default;

    template<typename I2>
        requires detail::convertible_to_non_slicing<I2, I>
    constexpr subrange(I2 begin, S end) requires (!StoreSize)
        : begin_(std::move(begin)), end_(std::move(end)) {}

    template<typename I2>
        requires detail::convertible_to_non_slicing<I2, I>
    constexpr subrange(I2 begin, S end, size_type size)
        requires (K == subrange_kind::sized)
        : begin_(std::move(begin)), end_(std::move(end)) {
        if constexpr (StoreSize)
            static_cast<size_storage&>(*this).size_ = size;
    }

    template<typename R>
        requires (!same_as<remove_cv_t<remove_reference_t<R>>,
                           subrange> && borrowed_range<R> &&
                  detail::convertible_to_non_slicing<iterator_t<R>, I> &&
                  convertible_to<sentinel_t<R>, S> &&
                  (!StoreSize || sized_range<R>))
    constexpr subrange(R&& range)
        : begin_(ranges::begin(range)), end_(ranges::end(range)) {
        if constexpr (StoreSize)
            static_cast<size_storage&>(*this).size_ =
                static_cast<size_type>(ranges::size(range));
    }

    template<typename R>
        requires borrowed_range<R> &&
                 detail::convertible_to_non_slicing<iterator_t<R>, I> &&
                 convertible_to<sentinel_t<R>, S>
    constexpr subrange(R&& range, size_type size)
        requires (K == subrange_kind::sized)
        : subrange(ranges::begin(range), ranges::end(range), size) {}

    template<typename PairLike>
        requires (!same_as<remove_cv_t<remove_reference_t<PairLike>>,
                           subrange> &&
                  !range<PairLike> && !is_reference_v<PairLike> &&
                  detail::is_pair_like<PairLike>::value &&
                  constructible_from<PairLike, const I&, const S&> &&
                  detail::convertible_to_non_slicing<
                      const I&, tuple_element_t<0, PairLike>> &&
                  convertible_to<const S&, tuple_element_t<1, PairLike>>)
    constexpr operator PairLike() const {
        return PairLike(begin_, end_);
    }

    constexpr I begin() const requires copyable<I> { return begin_; }
    constexpr I begin() requires (!copyable<I>) {
        return std::move(begin_);
    }
    constexpr S end() const { return end_; }

    constexpr bool empty() const { return begin_ == end_; }

    constexpr size_type size() const
        requires (K == subrange_kind::sized) {
        if constexpr (StoreSize)
            return static_cast<const size_storage&>(*this).size_;
        else
            return static_cast<size_type>(end_ - begin_);
    }

    constexpr subrange next(iter_difference_t<I> n = 1) const &
        requires forward_iterator<I> {
        auto result = *this;
        result.advance(n);
        return result;
    }

    constexpr subrange next(iter_difference_t<I> n = 1) && {
        advance(n);
        return std::move(*this);
    }

    constexpr subrange prev(iter_difference_t<I> n = 1) const
        requires bidirectional_iterator<I> {
        auto result = *this;
        result.advance(-n);
        return result;
    }

    constexpr subrange& advance(iter_difference_t<I> n) {
        if constexpr (bidirectional_iterator<I>) {
            if (n < 0) {
                const auto magnitude = static_cast<size_type>(-(n + 1)) + 1;
                if constexpr (random_access_iterator<I>) {
                    begin_ += n;
                } else {
                    while (n < 0) {
                        --begin_;
                        ++n;
                    }
                }
                if constexpr (StoreSize)
                    static_cast<size_storage&>(*this).size_ += magnitude;
                return *this;
            }
        }

        if constexpr (random_access_iterator<I> &&
                      (sized_sentinel_for<S, I> || StoreSize)) {
            const auto available = [&] {
                if constexpr (StoreSize)
                    return static_cast<size_storage&>(*this).size_;
                else
                    return static_cast<size_type>(end_ - begin_);
            }();
            const auto bounded_distance =
                static_cast<iter_difference_t<I>>(available);
            const auto advanced = n < bounded_distance ? n : bounded_distance;
            begin_ += advanced;
            if constexpr (StoreSize)
                static_cast<size_storage&>(*this).size_ -=
                    static_cast<size_type>(advanced);
            return *this;
        }

        auto remaining = n;
        while (remaining > 0 && begin_ != end_) {
            ++begin_;
            --remaining;
        }
        if constexpr (StoreSize)
            static_cast<size_storage&>(*this).size_ -=
                static_cast<size_type>(n - remaining);
        return *this;
    }
};

template<input_or_output_iterator I, sentinel_for<I> S>
subrange(I, S) -> subrange<I, S>;

template<input_or_output_iterator I, sentinel_for<I> S>
subrange(I, S, make_unsigned_t<iter_difference_t<I>>)
    -> subrange<I, S, subrange_kind::sized>;

template<borrowed_range R>
subrange(R&&) -> subrange<
    iterator_t<R>, sentinel_t<R>,
    (sized_range<R> || sized_sentinel_for<sentinel_t<R>, iterator_t<R>>)
        ? subrange_kind::sized : subrange_kind::unsized>;

template<borrowed_range R>
subrange(R&&, make_unsigned_t<range_difference_t<R>>)
    -> subrange<iterator_t<R>, sentinel_t<R>, subrange_kind::sized>;

/* A subrange stores its iterator/sentinel pair rather than the source range,
 * so it remains valid when the subrange object itself is a temporary. */
template<typename I, typename S, subrange_kind K>
inline constexpr bool enable_borrowed_range<subrange<I, S, K>> = true;

/* Keep get in the associated ranges namespace so dependent tuple construction
 * finds it by ADL even when <tuple> was included before <ranges>. */
template<size_t Index, typename I, typename S, subrange_kind K>
    requires ((Index == 0 && copyable<I>) || Index == 1)
constexpr auto get(const subrange<I, S, K>& value) noexcept {
    if constexpr (Index == 0) return value.begin();
    else return value.end();
}

template<size_t Index, typename I, typename S, subrange_kind K>
    requires (Index < 2)
constexpr auto get(subrange<I, S, K>&& value) noexcept {
    if constexpr (Index == 0) return std::move(value).begin();
    else return std::move(value).end();
}

/* ???????????????????????????????????????????????????????????????
 * ref_view - ??????
 * ???????????????????????????????????????????????????????????????*/

template<typename R>
    requires range<R> && is_object_v<R>
class ref_view : public view_interface<ref_view<R>> {
    R* range_;

public:
    constexpr ref_view(R& r) noexcept : range_(&r) {}

    constexpr R& base() const { return *range_; }
    constexpr iterator_t<R> begin() const { return ranges::begin(*range_); }
    constexpr sentinel_t<R> end() const { return ranges::end(*range_); }

    constexpr auto size() const requires sized_range<R> {
        return ranges::size(*range_);
    }
#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_RESERVE_HINT)
    constexpr auto reserve_hint() const requires approximately_sized_range<R> {
        return ranges::reserve_hint(*range_);
    }
#endif
    constexpr auto data() const requires contiguous_range<R> {
        return ranges::data(*range_);
    }
};

template<typename R>
ref_view(R&) -> ref_view<R>;
/* A ref_view never owns its range, so iterators remain valid for the
 * lifetime of the referenced object even when the view itself is a temporary. */
template<typename R>
inline constexpr bool enable_borrowed_range<ref_view<R>> = true;

/* ???????????????????????????????????????????????????????????????
 * owning_view - ?????
 * ???????????????????????????????????????????????????????????????*/

template<typename R>
    requires range<R> && movable<R> &&
             (!detail::is_initializer_list<remove_cv_t<R>>::value)
class owning_view : public view_interface<owning_view<R>> {
    R range_;

public:
    owning_view() requires default_initializable<R> = default;
    constexpr owning_view(R&& r) : range_(std::move(r)) {}

    owning_view(const owning_view&) = delete;
    owning_view(owning_view&&) = default;
    owning_view& operator=(const owning_view&) = delete;
    owning_view& operator=(owning_view&&) = default;

    constexpr R& base() & noexcept { return range_; }
    constexpr const R& base() const& noexcept { return range_; }
    constexpr R&& base() && noexcept { return std::move(range_); }
    constexpr const R&& base() const&& noexcept { return std::move(range_); }

    constexpr iterator_t<R> begin() { return ranges::begin(range_); }
    constexpr sentinel_t<R> end() { return ranges::end(range_); }
      constexpr auto begin() const requires range<const R> {
          return ranges::begin(std::as_const(range_));
      }
      constexpr auto end() const requires range<const R> {
          return ranges::end(std::as_const(range_));
      }
      constexpr auto size() requires sized_range<R> {
          return ranges::size(range_);
      }
      constexpr auto size() const requires sized_range<const R> {
          return ranges::size(std::as_const(range_));
      }
#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_RESERVE_HINT)
      constexpr auto reserve_hint() requires approximately_sized_range<R> {
          return ranges::reserve_hint(range_);
      }
      constexpr auto reserve_hint() const
          requires approximately_sized_range<const R> {
          return ranges::reserve_hint(std::as_const(range_));
      }
#endif
};

template<typename R>
owning_view(R&&) -> owning_view<R>;

template<typename R>
inline constexpr bool enable_borrowed_range<owning_view<R>> =
    enable_borrowed_range<R>;

namespace views {

template<typename R>
concept all_viewable = viewable_range<R>;

struct all_fn {
    template<typename R>
        requires all_viewable<R>
    constexpr auto operator()(R&& r) const {
        if constexpr (view<decay_t<R>>) {
            return std::forward<R>(r);
        } else if constexpr (is_lvalue_reference_v<R>) {
            return ref_view(r);
        } else {
            return owning_view(std::forward<R>(r));
        }
    }
};
inline constexpr all_fn all{};

template<typename R>
using all_t = decltype(all(std::declval<R>()));

} /* namespace views */

/* ???????????????????????????????????????????????????????????????
 * iota_view - ????
 * ???????????????????????????????????????????????????????????????*/

namespace detail {

template<typename W>
concept iota_value = weakly_incrementable<W> && copyable<W>;

template<typename W, typename Bound>
concept iota_weakly_equality_comparable_with = requires(
    const W& value, const Bound& bound) {
    { value == bound } -> std::detail::boolean_testable;
    { value != bound } -> std::detail::boolean_testable;
    { bound == value } -> std::detail::boolean_testable;
    { bound != value } -> std::detail::boolean_testable;
};

template<typename W>
inline constexpr bool iota_integer_like =
    integral<W> && !same_as<remove_cv_t<W>, bool>;

template<typename W, bool Integral = integral<W>,
         bool WiderIteratorDifference =
             (sizeof(iter_difference_t<W>) > sizeof(W))>
struct iota_difference_type {
    using type = iter_difference_t<W>;
};

template<typename W>
struct iota_difference_type<W, true, false> {
#if defined(__SIZEOF_INT128__)
    using type = conditional_t<(sizeof(long long) > sizeof(W)), long long,
        conditional_t<(sizeof(__int128) > sizeof(W)), __int128,
                      make_signed_t<W>>>;
#else
    using type = conditional_t<(sizeof(long long) > sizeof(W)), long long,
                               make_signed_t<W>>;
#endif
};

template<typename W>
using iota_difference_t = typename iota_difference_type<W>::type;

template<bool Present>
struct iota_iterator_category_base {};

template<>
struct iota_iterator_category_base<true> {
    using iterator_category = input_iterator_tag;
};

template<typename W>
concept iota_decrementable = incrementable<W> && requires(W value) {
    { --value } -> same_as<W&>;
    { value-- } -> same_as<W>;
};

template<typename W>
concept iota_advanceable = iota_decrementable<W> && totally_ordered<W> &&
    requires(W value, const W other, iota_difference_t<W> offset) {
        { value += offset } -> same_as<W&>;
        { value -= offset } -> same_as<W&>;
        W(other + offset);
        W(offset + other);
        W(other - offset);
        { other - other } -> convertible_to<iota_difference_t<W>>;
    };

template<typename W, typename Bound>
concept iota_bounded = semiregular<Bound> &&
    iota_weakly_equality_comparable_with<W, Bound>;

template<typename W, typename Bound>
constexpr auto iota_distance(W first, Bound last) {
    if constexpr (iota_integer_like<W> && iota_integer_like<Bound>) {
        using common = common_type_t<W, Bound>;
        using unsigned_common = make_unsigned_t<common>;
        return static_cast<unsigned_common>(
            static_cast<unsigned_common>(last) -
            static_cast<unsigned_common>(first));
    } else {
        using difference = iter_difference_t<W>;
        using unsigned_difference = make_unsigned_t<difference>;
        return static_cast<unsigned_difference>(last - first);
    }
}

} /* namespace detail */

template<typename W, typename Bound = unreachable_sentinel_t>
    requires detail::iota_value<W> &&
             (same_as<Bound, unreachable_sentinel_t> ||
              detail::iota_bounded<W, Bound>)
class iota_view : public view_interface<iota_view<W, Bound>> {
    W value_ = W();
    Bound bound_ = Bound();

    struct iterator : detail::iota_iterator_category_base<
        incrementable<W> && integral<detail::iota_difference_t<W>>> {
        using difference_type = detail::iota_difference_t<W>;
        using iterator_concept = conditional_t<
            detail::iota_advanceable<W>, random_access_iterator_tag,
            conditional_t<detail::iota_decrementable<W>,
                          bidirectional_iterator_tag,
                          conditional_t<incrementable<W>,
                                        forward_iterator_tag,
                                        input_iterator_tag>>>;
        using value_type = W;
        using pointer = void;
        using reference = W;

        W value_ = W();

        constexpr iterator() = default;
        constexpr explicit iterator(W value) : value_(std::move(value)) {}

        constexpr W operator*() const
            noexcept(is_nothrow_copy_constructible_v<W>) { return value_; }
        constexpr iterator& operator++() { ++value_; return *this; }
        constexpr void operator++(int)
            requires (!incrementable<W>) { ++*this; }
        constexpr iterator operator++(int)
            requires incrementable<W> {
            auto copy = *this;
            ++*this;
            return copy;
        }

        constexpr iterator& operator--()
            requires detail::iota_decrementable<W> {
            --value_; return *this;
        }
        constexpr iterator operator--(int)
            requires detail::iota_decrementable<W> {
            auto copy = *this; --*this; return copy;
        }

        constexpr iterator& operator+=(difference_type offset)
            requires detail::iota_advanceable<W> {
            if constexpr (detail::iota_integer_like<W> &&
                          unsigned_integral<W>) {
                if (offset >= difference_type(0)) {
                    value_ += static_cast<W>(offset);
                } else {
                    using unsigned_difference =
                        make_unsigned_t<difference_type>;
                    const unsigned_difference magnitude =
                        static_cast<unsigned_difference>(-(offset + 1)) + 1u;
                    value_ -= static_cast<W>(magnitude);
                }
            } else {
                value_ += offset;
            }
            return *this;
        }
        constexpr iterator& operator-=(difference_type offset)
            requires detail::iota_advanceable<W> {
            if constexpr (detail::iota_integer_like<W> &&
                          unsigned_integral<W>) {
                if (offset >= difference_type(0)) {
                    value_ -= static_cast<W>(offset);
                } else {
                    using unsigned_difference =
                        make_unsigned_t<difference_type>;
                    const unsigned_difference magnitude =
                        static_cast<unsigned_difference>(-(offset + 1)) + 1u;
                    value_ += static_cast<W>(magnitude);
                }
            } else {
                value_ -= offset;
            }
            return *this;
        }
        constexpr W operator[](difference_type offset) const
            requires detail::iota_advanceable<W> {
            return W(value_ + offset);
        }

        friend constexpr bool operator==(const iterator& left,
                                         const iterator& right)
            requires equality_comparable<W> {
            return left.value_ == right.value_;
        }

        friend constexpr bool operator<(const iterator& left,
                                        const iterator& right)
            requires totally_ordered<W> {
            return left.value_ < right.value_;
        }
        friend constexpr bool operator>(const iterator& left,
                                        const iterator& right)
            requires totally_ordered<W> { return right < left; }
        friend constexpr bool operator<=(const iterator& left,
                                         const iterator& right)
            requires totally_ordered<W> { return !(right < left); }
        friend constexpr bool operator>=(const iterator& left,
                                         const iterator& right)
            requires totally_ordered<W> { return !(left < right); }
        friend constexpr auto operator<=>(const iterator& left,
                                          const iterator& right)
            requires totally_ordered<W> && three_way_comparable<W> {
            return left.value_ <=> right.value_;
        }
        friend constexpr iterator operator+(iterator value,
                                            difference_type offset)
            requires detail::iota_advanceable<W> {
            value += offset;
            return value;
        }
        friend constexpr iterator operator+(difference_type offset,
                                            iterator value)
            requires detail::iota_advanceable<W> {
            value += offset;
            return value;
        }
        friend constexpr iterator operator-(iterator value,
                                            difference_type offset)
            requires detail::iota_advanceable<W> {
            value -= offset;
            return value;
        }
        friend constexpr difference_type operator-(const iterator& left,
                                                   const iterator& right)
            requires detail::iota_advanceable<W> {
            if constexpr (detail::iota_integer_like<W>) {
                if constexpr (signed_integral<W>) {
                    return static_cast<difference_type>(left.value_) -
                           static_cast<difference_type>(right.value_);
                } else {
                    return right.value_ > left.value_
                        ? static_cast<difference_type>(-static_cast<difference_type>(
                              right.value_ - left.value_))
                        : static_cast<difference_type>(
                              left.value_ - right.value_);
                }
            } else {
                return static_cast<difference_type>(left.value_ - right.value_);
            }
        }
    };

    struct bound_sentinel {
        Bound bound_{};

        constexpr bound_sentinel() = default;
        constexpr explicit bound_sentinel(Bound bound)
            : bound_(std::move(bound)) {}

        friend constexpr bool operator==(const iterator& value,
                                         const bound_sentinel& bound) {
            return value.value_ == bound.bound_;
        }

        friend constexpr bool operator==(const bound_sentinel& bound,
                                         const iterator& value) {
            return value == bound;
        }

        friend constexpr iter_difference_t<W> operator-(
            const iterator& value, const bound_sentinel& bound)
            requires sized_sentinel_for<Bound, W> {
            return static_cast<iter_difference_t<W>>(
                value.value_ - bound.bound_);
        }

        friend constexpr iter_difference_t<W> operator-(
            const bound_sentinel& bound, const iterator& value)
            requires sized_sentinel_for<Bound, W> {
            return static_cast<iter_difference_t<W>>(
                bound.bound_ - value.value_);
        }
    };

    using end_type = conditional_t<same_as<W, Bound>, iterator,
        conditional_t<same_as<Bound, unreachable_sentinel_t>, Bound,
                      bound_sentinel>>;

    static constexpr Bound bound_from_end(end_type last) {
        if constexpr (same_as<W, Bound>)
            return std::move(last.value_);
        else if constexpr (same_as<Bound, unreachable_sentinel_t>)
            return std::move(last);
        else
            return std::move(last.bound_);
    }

public:
    iota_view() requires default_initializable<W> = default;
    constexpr explicit iota_view(W value)
        : value_(std::move(value)), bound_() {}
    constexpr explicit iota_view(type_identity_t<W> value,
                                 type_identity_t<Bound> bound)
        : value_(std::move(value)), bound_(std::move(bound)) {}

    constexpr explicit iota_view(iterator first, end_type last)
        : value_(std::move(first.value_)),
          bound_(bound_from_end(std::move(last))) {}

    constexpr iterator begin() const { return iterator(value_); }

    constexpr bool empty() const { return value_ == bound_; }

    constexpr auto end() const {
        if constexpr (same_as<Bound, unreachable_sentinel_t>) {
            return unreachable_sentinel;
        } else {
            return bound_sentinel(bound_);
        }
    }

    constexpr iterator end() const requires same_as<W, Bound> {
        return iterator(bound_);
    }

    constexpr auto size() const
        requires ((same_as<W, Bound> && detail::iota_advanceable<W>) ||
                  (detail::iota_integer_like<W> &&
                   detail::iota_integer_like<Bound>) ||
                  sized_sentinel_for<Bound, W>) {
        return detail::iota_distance(value_, bound_);
    }
};

template<typename W, typename Bound>
inline constexpr bool enable_borrowed_range<iota_view<W, Bound>> = true;

template<typename W, typename Bound>
    requires (!detail::iota_integer_like<W> ||
              !detail::iota_integer_like<Bound> ||
              (signed_integral<W> == signed_integral<Bound>))
iota_view(W, Bound) -> iota_view<W, Bound>;

template<typename W>
iota_view(W) -> iota_view<W, unreachable_sentinel_t>;
/* ???????????????????????????????????????????????????????????????
 * empty_view - ????
 * ???????????????????????????????????????????????????????????????*/

template<typename T>
    requires is_object_v<T>
class empty_view : public view_interface<empty_view<T>> {
public:
    static constexpr T* begin() noexcept { return nullptr; }
    static constexpr T* end() noexcept { return nullptr; }
    static constexpr T* data() noexcept { return nullptr; }
    static constexpr size_t size() noexcept { return 0; }
    static constexpr bool empty() noexcept { return true; }
};

template<typename T>
inline constexpr bool enable_borrowed_range<empty_view<T>> = true;

template<typename T>
struct is_empty_view : false_type {};

template<typename T>
struct is_empty_view<empty_view<T>> : true_type {
    using element_type = T;
};

/* ???????????????????????????????????????????????????????????????
 * single_view - ???????
 * ???????????????????????????????????????????????????????????????*/

namespace detail {
template<typename T>
class reinitializable_box {
    union slot {
        unsigned char empty;
        T value;

        constexpr slot() noexcept : empty(0u) {}
        constexpr ~slot() {}
    } slots_[2];
    size_t active_ = 0u;

    template<typename... Args>
    constexpr void construct(size_t index, Args&&... args)
        noexcept(is_nothrow_constructible_v<T, Args&&...>) {
        std::construct_at(std::addressof(slots_[index].value),
                          std::forward<Args>(args)...);
    }

    constexpr T* active_value() noexcept {
        return std::addressof(slots_[active_].value);
    }

    constexpr const T* active_value() const noexcept {
        return std::addressof(slots_[active_].value);
    }

public:
    constexpr reinitializable_box() requires default_initializable<T> {
        construct(0u);
    }

    constexpr explicit reinitializable_box(const T& value)
        requires copy_constructible<T> {
        construct(0u, value);
    }

    constexpr explicit reinitializable_box(T&& value) {
        construct(0u, std::move(value));
    }

    template<typename... Args>
        requires constructible_from<T, Args...>
    constexpr explicit reinitializable_box(in_place_t, Args&&... args) {
        construct(0u, std::forward<Args>(args)...);
    }

    constexpr reinitializable_box(const reinitializable_box& other)
        requires copy_constructible<T> {
        construct(0u, other.get());
    }

    reinitializable_box(const reinitializable_box&)
        requires (!copy_constructible<T>) = delete;

    constexpr reinitializable_box(reinitializable_box&& other)
        noexcept(is_nothrow_move_constructible_v<T>) {
        construct(0u, std::move(other.get()));
    }

    constexpr ~reinitializable_box() {
        std::destroy_at(active_value());
    }

    constexpr reinitializable_box& operator=(
        const reinitializable_box& other)
        noexcept(is_nothrow_copy_constructible_v<T>)
        requires copy_constructible<T> {
        if (this == std::addressof(other)) return *this;
        const size_t replacement = 1u - active_;
        construct(replacement, other.get());
        std::destroy_at(active_value());
        active_ = replacement;
        return *this;
    }

    constexpr reinitializable_box& operator=(const reinitializable_box&)
        requires (!copy_constructible<T>) = delete;

    constexpr reinitializable_box& operator=(reinitializable_box&& other)
        noexcept(is_nothrow_move_constructible_v<T>) {
        if (this == std::addressof(other)) return *this;
        const size_t replacement = 1u - active_;
        construct(replacement, std::move(other.get()));
        std::destroy_at(active_value());
        active_ = replacement;
        return *this;
    }

    constexpr T& get() noexcept { return *active_value(); }
    constexpr const T& get() const noexcept { return *active_value(); }
};
} /* namespace detail */

template<typename T>
    requires move_constructible<T> && is_object_v<T>
class single_view : public view_interface<single_view<T>> {
    detail::reinitializable_box<T> value_;

public:
    single_view() requires default_initializable<T> = default;
    constexpr explicit single_view(const T& value)
        requires copy_constructible<T>
        : value_(value) {}
    constexpr explicit single_view(T&& value)
        : value_(std::move(value)) {}

    template<typename... Args>
        requires constructible_from<T, Args...>
    constexpr explicit single_view(in_place_t, Args&&... args)
        : value_(in_place, std::forward<Args>(args)...) {}

    constexpr T* begin() noexcept { return std::addressof(value_.get()); }
    constexpr const T* begin() const noexcept {
        return std::addressof(value_.get());
    }
    constexpr T* end() noexcept { return begin() + 1; }
    constexpr const T* end() const noexcept { return begin() + 1; }
    static constexpr bool empty() noexcept { return false; }
    static constexpr size_t size() noexcept { return 1; }
    constexpr T* data() noexcept { return begin(); }
    constexpr const T* data() const noexcept { return begin(); }
};

template<typename T>
single_view(T) -> single_view<T>;

/* ???????????????????????????????????????????????????????????????
 * join_view - ????????????
 * ???????????????????????????????????????????????????????????????*/

template<typename T>
class non_propagating_cache {
    optional<T> value_;

public:
    constexpr non_propagating_cache() = default;
    constexpr non_propagating_cache(
        const non_propagating_cache&) noexcept {}
    constexpr non_propagating_cache& operator=(
        const non_propagating_cache&) noexcept {
        value_.reset();
        return *this;
    }
    constexpr non_propagating_cache(
        non_propagating_cache&& other) noexcept {
        other.value_.reset();
    }
    constexpr non_propagating_cache& operator=(
        non_propagating_cache&& other) noexcept {
        value_.reset();
        other.value_.reset();
        return *this;
    }

    constexpr bool has_value() const noexcept { return value_.has_value(); }
    constexpr T& value() noexcept { return *value_; }
    constexpr const T& value() const noexcept { return *value_; }

    constexpr void reset() noexcept { value_.reset(); }

    template<typename... Args>
    constexpr T& emplace(Args&&... args) {
        return value_.emplace(std::forward<Args>(args)...);
    }
};

#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_CACHE_LATEST)
template<input_range V>
    requires view<V>
class cache_latest_view : public view_interface<cache_latest_view<V>> {
    using cache_type = conditional_t<
        is_reference_v<range_reference_t<V>>,
        add_pointer_t<range_reference_t<V>>,
        range_reference_t<V>>;

    V base_{};
    non_propagating_cache<cache_type> cache_;

public:
    class sentinel;

    class iterator {
        cache_latest_view* parent_ = nullptr;
        iterator_t<V> current_;

        friend class cache_latest_view;
        friend class sentinel;

        constexpr explicit iterator(cache_latest_view& parent)
            : parent_(std::addressof(parent)),
              current_(ranges::begin(parent.base_)) {}

    public:
        using difference_type = range_difference_t<V>;
        using value_type = range_value_t<V>;
        using iterator_concept = input_iterator_tag;

        iterator(iterator&&) = default;
        iterator& operator=(iterator&&) = default;

        constexpr iterator_t<V> base() && {
            return std::move(current_);
        }
        constexpr const iterator_t<V>& base() const& noexcept {
            return current_;
        }

        constexpr range_reference_t<V>& operator*() const {
            if constexpr (is_reference_v<range_reference_t<V>>) {
                if (!parent_->cache_.has_value()) {
                    auto& element = static_cast<
                        remove_reference_t<range_reference_t<V>>&>(*current_);
                    parent_->cache_.emplace(std::addressof(element));
                }
                return *parent_->cache_.value();
            } else {
                if (!parent_->cache_.has_value()) {
                    parent_->cache_.emplace(*current_);
                }
                return parent_->cache_.value();
            }
        }

        constexpr iterator& operator++() {
            parent_->cache_.reset();
            ++current_;
            return *this;
        }

        constexpr void operator++(int) { ++*this; }

        friend constexpr range_rvalue_reference_t<V> iter_move(
            const iterator& value)
            noexcept(noexcept(ranges::iter_move(value.current_))) {
            return ranges::iter_move(value.current_);
        }

        friend constexpr void iter_swap(const iterator& left,
                                        const iterator& right)
            noexcept(noexcept(ranges::iter_swap(left.current_,
                                                right.current_)))
            requires indirectly_swappable<iterator_t<V>> {
            ranges::iter_swap(left.current_, right.current_);
        }
    };

    class sentinel {
        sentinel_t<V> end_{};

        friend class cache_latest_view;
        constexpr explicit sentinel(cache_latest_view& parent)
            : end_(ranges::end(parent.base_)) {}

    public:
        sentinel() = default;

        constexpr sentinel_t<V> base() const { return end_; }

        friend constexpr bool operator==(const iterator& current,
                                         const sentinel& end) {
            return current.base() == end.end_;
        }

        friend constexpr range_difference_t<V> operator-(
            const iterator& current, const sentinel& end)
            requires sized_sentinel_for<sentinel_t<V>, iterator_t<V>> {
            return current.base() - end.end_;
        }

        friend constexpr range_difference_t<V> operator-(
            const sentinel& end, const iterator& current)
            requires sized_sentinel_for<sentinel_t<V>, iterator_t<V>> {
            return end.end_ - current.base();
        }
    };

    constexpr cache_latest_view()
        requires default_initializable<V> = default;

    constexpr explicit cache_latest_view(V base)
        : base_(std::move(base)) {}

    constexpr V base() const& requires copy_constructible<V> {
        return base_;
    }
    constexpr V base() && { return std::move(base_); }

    constexpr auto begin() { return iterator(*this); }
    constexpr auto end() { return sentinel(*this); }

    constexpr auto size() requires sized_range<V> {
        return ranges::size(base_);
    }
    constexpr auto size() const requires sized_range<const V> {
        return ranges::size(std::as_const(base_));
    }

#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_RESERVE_HINT)
    constexpr auto reserve_hint() requires approximately_sized_range<V> {
        return ranges::reserve_hint(base_);
    }
    constexpr auto reserve_hint() const
        requires approximately_sized_range<const V> {
        return ranges::reserve_hint(std::as_const(base_));
    }
#endif
};
#endif

namespace detail {
template<typename Base, bool Enabled>
struct join_iterator_category_base {};

template<typename Base>
struct join_iterator_category_base<Base, true> {
    using Outer = iterator_t<Base>;
    using InnerRange = remove_reference_t<range_reference_t<Base>>;
    using Inner = iterator_t<InnerRange>;
    using outer_category = typename iterator_traits<Outer>::iterator_category;
    using inner_category = typename iterator_traits<Inner>::iterator_category;
    static constexpr bool bidirectional =
        derived_from<outer_category, bidirectional_iterator_tag> &&
        derived_from<inner_category, bidirectional_iterator_tag> &&
        common_range<InnerRange>;
    static constexpr bool forward =
        derived_from<outer_category, forward_iterator_tag> &&
        derived_from<inner_category, forward_iterator_tag>;
    using iterator_category = conditional_t<bidirectional,
        bidirectional_iterator_tag,
        conditional_t<forward, forward_iterator_tag, input_iterator_tag>>;
};

template<typename I>
concept join_has_arrow = is_pointer_v<I> || requires(const I& iterator) {
    iterator.operator->();
};

template<typename T, bool Enabled>
struct join_inner_cache {};

template<typename T>
struct join_inner_cache<T, true> : non_propagating_cache<T> {};
} /* namespace detail */

template<typename R>
concept join_simple_view =
    view<R> && range<const R> &&
    same_as<iterator_t<R>, iterator_t<const R>> &&
    same_as<sentinel_t<R>, sentinel_t<const R>>;

template<typename V>
concept join_range_base = input_range<V> &&
    input_range<range_reference_t<V>>;

template<typename V>
concept join_view_base = view<V> && join_range_base<V>;


#if __cplusplus > 202002L
namespace detail {
template<typename Reference, typename RvalueReference, typename I>
concept join_with_indirectly_readable_impl = requires(const I iterator) {
    { *iterator } -> convertible_to<Reference>;
    { ranges::iter_move(iterator) } -> convertible_to<RvalueReference>;
};

template<typename Inner, typename Pattern>
concept join_with_concatable = requires {
    typename common_reference_t<range_reference_t<Inner>,
                                range_reference_t<Pattern>>;
    typename common_type_t<range_value_t<Inner>, range_value_t<Pattern>>;
    typename common_reference_t<range_rvalue_reference_t<Inner>,
                                range_rvalue_reference_t<Pattern>>;
} && common_reference_with<
         common_reference_t<range_reference_t<Inner>,
                            range_reference_t<Pattern>>&&,
         common_type_t<range_value_t<Inner>, range_value_t<Pattern>>&> &&
     common_reference_with<
         common_reference_t<range_reference_t<Inner>,
                            range_reference_t<Pattern>>&&,
         common_reference_t<range_rvalue_reference_t<Inner>,
                            range_rvalue_reference_t<Pattern>>&&> &&
     common_reference_with<
         common_reference_t<range_rvalue_reference_t<Inner>,
                            range_rvalue_reference_t<Pattern>>&&,
         const common_type_t<range_value_t<Inner>,
                             range_value_t<Pattern>>&> &&
     join_with_indirectly_readable_impl<
         common_reference_t<range_reference_t<Inner>,
                            range_reference_t<Pattern>>,
         common_reference_t<range_rvalue_reference_t<Inner>,
                            range_rvalue_reference_t<Pattern>>,
         iterator_t<Inner>> &&
     join_with_indirectly_readable_impl<
         common_reference_t<range_reference_t<Inner>,
                            range_reference_t<Pattern>>,
         common_reference_t<range_rvalue_reference_t<Inner>,
                            range_rvalue_reference_t<Pattern>>,
         iterator_t<Pattern>>;

template<bool Enabled, typename Outer, typename Inner, typename Pattern,
         typename InnerRange, typename PatternRange>
struct join_with_iterator_category_base {};

template<typename Outer, typename Inner, typename Pattern,
         typename InnerRange, typename PatternRange>
struct join_with_iterator_category_base<
    true, Outer, Inner, Pattern, InnerRange, PatternRange> {
    using reference = common_reference_t<range_reference_t<InnerRange>,
                                         range_reference_t<PatternRange>>;
    using outer_category = typename iterator_traits<Outer>::iterator_category;
    using inner_category = typename iterator_traits<Inner>::iterator_category;
    using pattern_category =
        typename iterator_traits<Pattern>::iterator_category;
    static constexpr bool bidirectional =
        is_reference_v<reference> &&
        derived_from<outer_category, bidirectional_iterator_tag> &&
        derived_from<inner_category, bidirectional_iterator_tag> &&
        derived_from<pattern_category, bidirectional_iterator_tag> &&
        common_range<InnerRange> && common_range<PatternRange>;
    static constexpr bool forward =
        is_reference_v<reference> &&
        derived_from<outer_category, forward_iterator_tag> &&
        derived_from<inner_category, forward_iterator_tag> &&
        derived_from<pattern_category, forward_iterator_tag>;
    using iterator_category = conditional_t<
        bidirectional, bidirectional_iterator_tag,
        conditional_t<forward, forward_iterator_tag, input_iterator_tag>>;
};
} // namespace detail

template<typename V, typename Pattern>
concept join_with_view_base = join_view_base<V> && view<Pattern> &&
    forward_range<Pattern> && detail::join_with_concatable<
        remove_reference_t<range_reference_t<V>>, Pattern>;
#endif


template<typename V>
    requires join_view_base<V>
class join_view : public view_interface<join_view<V>> {
    using inner_range_type = remove_cvref_t<range_reference_t<V>>;

    V base_ = V();
    non_propagating_cache<iterator_t<V>> outer_cache_;
    detail::join_inner_cache<inner_range_type,
        !is_reference_v<range_reference_t<V>>> inner_cache_;

    template<bool Const>
    struct sentinel_impl {
        using Base = conditional_t<Const, const V, V>;
        using OS = sentinel_t<Base>;
        OS outer_end_{};
        constexpr sentinel_impl() = default;
        constexpr explicit sentinel_impl(OS outer_end)
            : outer_end_(std::move(outer_end)) {}

        template<bool OtherConst>
        constexpr sentinel_impl(sentinel_impl<OtherConst> other)
            requires Const && (!OtherConst) &&
                     convertible_to<sentinel_t<V>, OS>
            : outer_end_(std::move(other.outer_end_)) {}

        template<bool>
        friend struct sentinel_impl;
    };

    template<bool Const>
    struct iterator_impl : detail::join_iterator_category_base<
        conditional_t<Const, const V, V>,
        is_reference_v<range_reference_t<conditional_t<Const, const V, V>>> &&
            forward_range<conditional_t<Const, const V, V>> &&
            forward_range<remove_reference_t<range_reference_t<
                conditional_t<Const, const V, V>>>>> {
        using Parent = conditional_t<Const, const join_view, join_view>;
        using Base = conditional_t<Const, const V, V>;
        using O = iterator_t<Base>;
        using OuterReference = range_reference_t<Base>;
        using InnerRange = remove_reference_t<OuterReference>;
        using I = iterator_t<InnerRange>;
        static constexpr bool reference_inner =
            is_reference_v<OuterReference>;
        static constexpr bool forward_inner = forward_range<InnerRange>;
        static constexpr bool bidirectional =
            reference_inner && bidirectional_range<Base> &&
            bidirectional_range<InnerRange> && common_range<InnerRange>;
        static constexpr bool forward =
            reference_inner && forward_range<Base> && forward_inner;
        using difference_type = common_type_t<range_difference_t<Base>,
                                              range_difference_t<InnerRange>>;
        using iterator_concept = conditional_t<
            bidirectional, bidirectional_iterator_tag,
            conditional_t<forward, forward_iterator_tag, input_iterator_tag>>;
        using value_type = range_value_t<InnerRange>;
        using pointer = void;
        using reference = range_reference_t<InnerRange>;

    private:
        Parent* parent_ = nullptr;
        optional<O> outer_;
        optional<I> inner_;

        constexpr O& outer() {
            if constexpr (forward_range<Base>)
                return *outer_;
            else
                return parent_->outer_cache_.value();
        }

        constexpr const O& outer() const {
            if constexpr (forward_range<Base>)
                return *outer_;
            else
                return parent_->outer_cache_.value();
        }

        constexpr decltype(auto) current_inner_range() {
            if constexpr (reference_inner)
                return *outer();
            else if constexpr (is_const_v<InnerRange>)
                return std::as_const(parent_->inner_cache_.value());
            else
                return parent_->inner_cache_.value();
        }

        constexpr void satisfy() {
            auto outer_end = ranges::end(parent_->base_);
            while (outer() != outer_end) {
                if constexpr (reference_inner) {
                    auto&& inner_range = *outer();
                    inner_.emplace(ranges::begin(inner_range));
                    if (*inner_ != ranges::end(inner_range)) return;
                } else {
                    auto&& inner_range =
                        parent_->inner_cache_.emplace(*outer());
                    if constexpr (is_const_v<InnerRange>) {
                        inner_.emplace(
                            ranges::begin(std::as_const(inner_range)));
                        if (*inner_ != ranges::end(std::as_const(inner_range)))
                            return;
                    } else {
                        inner_.emplace(ranges::begin(inner_range));
                        if (*inner_ != ranges::end(inner_range)) return;
                    }
                }
                ++outer();
            }
            if constexpr (reference_inner) inner_.reset();
        }

        constexpr void load_inner_end() requires bidirectional {
            auto&& inner_range = *outer();
            inner_.emplace(ranges::end(inner_range));
        }

    public:
        constexpr iterator_impl() = default;

        constexpr iterator_impl(Parent& parent, O outer)
            requires forward_range<Base>
            : parent_(&parent) {
            outer_.emplace(std::move(outer));
            satisfy();
        }

        constexpr iterator_impl(Parent& parent)
            requires (!forward_range<Base>)
            : parent_(&parent) {
            satisfy();
        }

        constexpr iterator_impl(Parent& parent, O outer, bool at_end)
            requires forward_range<Base>
            : parent_(&parent) {
            outer_.emplace(std::move(outer));
            if (!at_end) satisfy();
        }

        template<bool OtherConst>
        constexpr iterator_impl(iterator_impl<OtherConst> other)
            requires Const && (!OtherConst) &&
                     convertible_to<iterator_t<V>, O> &&
                     convertible_to<iterator_t<range_reference_t<V>>, I>
            : parent_(other.parent_) {
            if (other.outer_) outer_.emplace(std::move(*other.outer_));
            if (other.inner_) inner_.emplace(std::move(*other.inner_));
        }

        constexpr decltype(auto) operator*() const { return **inner_; }

        constexpr I operator->() const
            requires detail::join_has_arrow<I> && copyable<I> {
            return *inner_;
        }

        constexpr iterator_impl& operator++() {
            ++*inner_;
            auto&& inner_range = current_inner_range();
            if (*inner_ == ranges::end(inner_range)) {
                ++outer();
                satisfy();
            }
            return *this;
        }

        constexpr void operator++(int) { ++*this; }

        constexpr iterator_impl operator++(int)
            requires (reference_inner && forward_range<Base> && forward_inner) {
            auto copy = *this;
            ++*this;
            return copy;
        }

        constexpr iterator_impl& operator--()
            requires (reference_inner && bidirectional_range<Base> &&
                      bidirectional_range<InnerRange> &&
                      common_range<InnerRange>) {
            auto outer_end = ranges::end(parent_->base_);
            if (outer() == outer_end) {
                --outer();
                load_inner_end();
            }
            while (*inner_ == ranges::begin(*outer())) {
                --outer();
                load_inner_end();
            }
            --*inner_;
            return *this;
        }

        constexpr iterator_impl operator--(int)
            requires (reference_inner && bidirectional_range<Base> &&
                      bidirectional_range<InnerRange> &&
                      common_range<InnerRange>) {
            auto copy = *this;
            --*this;
            return copy;
        }

        friend constexpr decltype(auto) iter_move(const iterator_impl& value)
            noexcept(noexcept(ranges::iter_move(*value.inner_))) {
            return ranges::iter_move(*value.inner_);
        }

        friend constexpr void iter_swap(const iterator_impl& left,
                                        const iterator_impl& right)
            noexcept(noexcept(ranges::iter_swap(*left.inner_, *right.inner_)))
            requires indirectly_swappable<I> {
            ranges::iter_swap(*left.inner_, *right.inner_);
        }

        friend constexpr bool operator==(const iterator_impl& left,
                                         const iterator_impl& right)
            requires (reference_inner && forward_range<Base> &&
                      equality_comparable<I>) {
            if (!left.parent_ || !right.parent_)
                return left.parent_ == right.parent_;
            if (left.outer() != right.outer()) return false;
            if (!left.inner_ || !right.inner_)
                return !left.inner_ && !right.inner_;
            return *left.inner_ == *right.inner_;
        }

        template<bool OtherConst>
        friend constexpr bool operator==(
            const iterator_impl& value,
            const sentinel_impl<OtherConst>& bound)
            requires sentinel_for<
                sentinel_t<conditional_t<OtherConst, const V, V>>, O> {
            if (!value.parent_) return false;
            return value.outer() == bound.outer_end_;
        }

        template<bool OtherConst>
        friend constexpr bool operator==(
            const sentinel_impl<OtherConst>& bound,
            const iterator_impl& value)
            requires sentinel_for<
                sentinel_t<conditional_t<OtherConst, const V, V>>, O> {
            return value == bound;
        }

        template<bool>
        friend struct iterator_impl;
        template<bool>
        friend struct sentinel_impl;
    };

public:
    join_view() requires default_initializable<V> = default;
    constexpr explicit join_view(V base) : base_(std::move(base)) {}

    constexpr V base() const& requires copy_constructible<V> { return base_; }
    constexpr V base() && { return std::move(base_); }

    constexpr auto begin() {
        if constexpr (forward_range<V>) {
            constexpr bool use_const =
                join_simple_view<V> &&
                is_reference_v<range_reference_t<V>>;
            return iterator_impl<use_const>(*this, ranges::begin(base_));
        } else {
            outer_cache_.emplace(ranges::begin(base_));
            return iterator_impl<false>(*this);
        }
    }

    constexpr auto end() {
        using InnerRange = remove_reference_t<range_reference_t<V>>;
        if constexpr (forward_range<V> &&
                      is_reference_v<range_reference_t<V>> &&
                      forward_range<InnerRange> && common_range<V> &&
                      common_range<InnerRange>) {
            constexpr bool use_const = join_simple_view<V>;
            return iterator_impl<use_const>(
                *this, ranges::end(base_), true);
        } else {
            constexpr bool use_const = join_simple_view<V>;
            return sentinel_impl<use_const>(ranges::end(base_));
        }
    }

    constexpr auto begin() const
        requires forward_range<const V> &&
                 is_reference_v<range_reference_t<const V>> &&
                 input_range<range_reference_t<const V>> {
        return iterator_impl<true>(*this, ranges::begin(base_));
    }

    constexpr auto end() const
        requires forward_range<const V> &&
                 is_reference_v<range_reference_t<const V>> &&
                 input_range<range_reference_t<const V>> {
        using InnerRange = remove_reference_t<range_reference_t<const V>>;
        if constexpr (forward_range<InnerRange> && common_range<const V> &&
                      common_range<InnerRange>) {
            return iterator_impl<true>(*this, ranges::end(base_), true);
        } else {
            return sentinel_impl<true>(ranges::end(base_));
        }
    }
};

template<typename R>
explicit join_view(R&&) -> join_view<views::all_t<R>>;

template<typename V>
inline constexpr bool enable_borrowed_range<join_view<V>> = borrowed_range<V>;

#if __cplusplus > 202002L
/* ???????????????????????????????????????????????????????????????
 * join_with_view - inner range ??? delimiter ?????
 * ???????????????????????????????????????????????????????????????*/

template<typename V, typename Pattern>
    requires join_with_view_base<V, Pattern>
class join_with_view : public view_interface<join_with_view<V, Pattern>> {
    using inner_range_type = remove_cvref_t<range_reference_t<V>>;

    V base_ = V();
    non_propagating_cache<iterator_t<V>> outer_cache_;
    detail::join_inner_cache<inner_range_type,
        !is_reference_v<range_reference_t<V>>> inner_cache_;
    Pattern pattern_ = Pattern();

    template<bool Const>
    class iterator_impl : public detail::join_with_iterator_category_base<
        is_reference_v<range_reference_t<conditional_t<Const, const V, V>>> &&
            forward_range<conditional_t<Const, const V, V>> &&
            forward_range<remove_reference_t<range_reference_t<
                conditional_t<Const, const V, V>>>>,
        iterator_t<conditional_t<Const, const V, V>>,
        iterator_t<remove_reference_t<range_reference_t<
            conditional_t<Const, const V, V>>>>,
        iterator_t<conditional_t<Const, const Pattern, Pattern>>,
        remove_reference_t<range_reference_t<conditional_t<Const, const V, V>>>,
        conditional_t<Const, const Pattern, Pattern>> {
        using Parent = conditional_t<Const, const join_with_view, join_with_view>;
        using Base = conditional_t<Const, const V, V>;
        using PatternBase = conditional_t<Const, const Pattern, Pattern>;
        using OuterReference = range_reference_t<Base>;
        using InnerRange = remove_reference_t<OuterReference>;
        using OuterIter = iterator_t<Base>;
        using InnerIter = iterator_t<InnerRange>;
        using PatternIter = iterator_t<PatternBase>;
        static constexpr bool reference_inner = is_reference_v<OuterReference>;
        static constexpr bool bidirectional_common_inner =
            bidirectional_range<InnerRange> && common_range<InnerRange>;
        static constexpr bool bidirectional_common_pattern =
            bidirectional_range<PatternBase> && common_range<PatternBase>;

        Parent* parent_ = nullptr;
        optional<OuterIter> outer_;
        optional<InnerIter> inner_;
        optional<PatternIter> pattern_iterator_;
        bool in_pattern_ = false;
        bool done_ = true;

        template<bool>
        friend class iterator_impl;
        template<bool>
        friend struct sentinel_impl;

        constexpr OuterIter& outer() {
            if constexpr (forward_range<Base>)
                return *outer_;
            else
                return parent_->outer_cache_.value();
        }

        constexpr const OuterIter& outer() const {
            if constexpr (forward_range<Base>)
                return *outer_;
            else
                return parent_->outer_cache_.value();
        }

        constexpr decltype(auto) current_inner_range() const {
            if constexpr (reference_inner) {
                return *outer();
            } else if constexpr (is_const_v<InnerRange>) {
                return std::as_const(parent_->inner_cache_.value());
            } else {
                return parent_->inner_cache_.value();
            }
        }

        constexpr void load_inner() {
            if constexpr (reference_inner) {
                auto&& range = *outer();
                inner_.emplace(ranges::begin(range));
            } else {
                auto&& range = parent_->inner_cache_.emplace(*outer());
                inner_.emplace(ranges::begin(range));
            }
        }

        constexpr void satisfy() {
            while (!done_) {
                if (in_pattern_) {
                    if (*pattern_iterator_ != ranges::end(parent_->pattern_))
                        return;
                    pattern_iterator_.reset();
                    in_pattern_ = false;
                    load_inner();
                } else {
                    auto&& range = current_inner_range();
                    if (*inner_ != ranges::end(range))
                        return;
                    inner_.reset();
                    ++outer();
                    if (outer() == ranges::end(parent_->base_)) {
                        done_ = true;
                        if constexpr (!reference_inner)
                            parent_->inner_cache_.reset();
                        return;
                    }
                    pattern_iterator_.emplace(
                        ranges::begin(parent_->pattern_));
                    in_pattern_ = true;
                }
            }
        }

        constexpr void initialize() {
            done_ = outer() == ranges::end(parent_->base_);
            if (!done_) {
                load_inner();
                satisfy();
            }
        }

    public:
        using iterator_concept = conditional_t<
            reference_inner && bidirectional_range<Base> &&
                bidirectional_common_inner && bidirectional_common_pattern,
            bidirectional_iterator_tag,
            conditional_t<reference_inner && forward_range<Base> &&
                             forward_range<InnerRange>,
                         forward_iterator_tag, input_iterator_tag>>;
        using value_type = common_type_t<range_value_t<InnerRange>,
                                         range_value_t<PatternBase>>;
        using difference_type = common_type_t<range_difference_t<Base>,
                                              range_difference_t<InnerRange>,
                                              range_difference_t<PatternBase>>;
        using pointer = void;
        using reference = common_reference_t<range_reference_t<InnerRange>,
                                             range_reference_t<PatternBase>>;

        constexpr iterator_impl() = default;

        constexpr iterator_impl(Parent& parent, OuterIter outer)
            requires forward_range<Base>
            : parent_(&parent) {
            outer_.emplace(std::move(outer));
            initialize();
        }

        constexpr explicit iterator_impl(Parent& parent)
            requires (!forward_range<Base>)
            : parent_(&parent) {
            initialize();
        }

        template<bool OtherConst>
        constexpr iterator_impl(iterator_impl<OtherConst> other)
            requires Const && (!OtherConst) &&
                     convertible_to<iterator_t<V>, OuterIter> &&
                     convertible_to<iterator_t<range_reference_t<V>>,
                                    InnerIter> &&
                     convertible_to<iterator_t<Pattern>, PatternIter>
            : parent_(other.parent_), in_pattern_(other.in_pattern_),
              done_(other.done_) {
            if (other.outer_)
                outer_.emplace(std::move(*other.outer_));
            else if (other.parent_)
                outer_.emplace(std::move(other.outer()));
            if (other.inner_)
                inner_.emplace(std::move(*other.inner_));
            if (other.pattern_iterator_)
                pattern_iterator_.emplace(
                    std::move(*other.pattern_iterator_));
        }

        constexpr decltype(auto) operator*() const {
            if (in_pattern_)
                return static_cast<reference>(**pattern_iterator_);
            return static_cast<reference>(**inner_);
        }

        constexpr iterator_impl& operator++() {
            if (!done_) {
                if (in_pattern_)
                    ++*pattern_iterator_;
                else
                    ++*inner_;
                satisfy();
            }
            return *this;
        }

        constexpr void operator++(int)
            requires (!(reference_inner && forward_range<Base> &&
                        forward_range<InnerRange>)) {
            ++*this;
        }

        constexpr iterator_impl operator++(int)
            requires (reference_inner && forward_range<Base> &&
                      forward_range<InnerRange>) {
            auto copy = *this;
            ++*this;
            return copy;
        }

        constexpr iterator_impl& operator--()
            requires (reference_inner && bidirectional_range<Base> &&
                      bidirectional_common_inner &&
                      bidirectional_common_pattern) {
            if (done_) {
                --outer();
                auto&& range = *outer();
                inner_.emplace(ranges::end(range));
                done_ = false;
                in_pattern_ = false;
            }
            while (true) {
                if (in_pattern_) {
                    if (*pattern_iterator_ !=
                        ranges::begin(parent_->pattern_)) {
                        --*pattern_iterator_;
                        return *this;
                    }
                    --outer();
                    auto&& range = *outer();
                    inner_.emplace(ranges::end(range));
                    pattern_iterator_.reset();
                    in_pattern_ = false;
                } else {
                    auto&& range = *outer();
                    if (*inner_ != ranges::begin(range)) {
                        --*inner_;
                        return *this;
                    }
                    pattern_iterator_.emplace(
                        ranges::end(parent_->pattern_));
                    inner_.reset();
                    in_pattern_ = true;
                }
            }
        }

        constexpr iterator_impl operator--(int)
            requires (reference_inner && bidirectional_range<Base> &&
                      bidirectional_common_inner &&
                      bidirectional_common_pattern) {
            auto copy = *this;
            --*this;
            return copy;
        }

        friend constexpr bool operator==(const iterator_impl& left,
                                         const iterator_impl& right)
            requires (reference_inner && forward_range<Base> &&
                      equality_comparable<InnerIter>) {
            if (left.parent_ != right.parent_)
                return false;
            if (!left.parent_)
                return true;
            if (left.done_ || right.done_)
                return left.done_ == right.done_ &&
                       left.outer() == right.outer();
            if (left.outer() != right.outer() ||
                left.in_pattern_ != right.in_pattern_)
                return false;
            return left.in_pattern_
                ? *left.pattern_iterator_ == *right.pattern_iterator_
                : *left.inner_ == *right.inner_;
        }

        friend constexpr decltype(auto) iter_move(
            const iterator_impl& value) {
            using rvalue_reference = common_reference_t<
                range_rvalue_reference_t<InnerRange>,
                range_rvalue_reference_t<PatternBase>>;
            if (value.in_pattern_)
                return static_cast<rvalue_reference>(
                    ranges::iter_move(*value.pattern_iterator_));
            return static_cast<rvalue_reference>(
                ranges::iter_move(*value.inner_));
        }

        friend constexpr void iter_swap(const iterator_impl& left,
                                        const iterator_impl& right)
            requires indirectly_swappable<InnerIter, PatternIter> {
            if (left.in_pattern_) {
                if (right.in_pattern_)
                    ranges::iter_swap(*left.pattern_iterator_,
                                      *right.pattern_iterator_);
                else
                    ranges::iter_swap(*left.pattern_iterator_, *right.inner_);
            } else if (right.in_pattern_) {
                ranges::iter_swap(*left.inner_, *right.pattern_iterator_);
            } else {
                ranges::iter_swap(*left.inner_, *right.inner_);
            }
        }
    };

    template<bool Const>
    struct sentinel_impl {
        using Base = conditional_t<Const, const V, V>;
        using OuterSentinel = sentinel_t<Base>;
        OuterSentinel outer_end_{};

        template<bool>
        friend struct sentinel_impl;

    public:
        constexpr sentinel_impl() = default;
        constexpr explicit sentinel_impl(OuterSentinel outer_end)
            : outer_end_(std::move(outer_end)) {}

        template<bool OtherConst>
        constexpr sentinel_impl(sentinel_impl<OtherConst> other)
            requires Const && (!OtherConst) &&
                     convertible_to<sentinel_t<V>, OuterSentinel>
            : outer_end_(std::move(other.outer_end_)) {}

        template<bool OtherConst>
            requires sentinel_for<OuterSentinel, iterator_t<conditional_t<
                OtherConst, const V, V>>>
        friend constexpr bool operator==(
            const iterator_impl<OtherConst>& value,
            const sentinel_impl& bound) {
            return value.outer() == bound.outer_end_;
        }

        template<bool OtherConst>
            requires sentinel_for<OuterSentinel, iterator_t<conditional_t<
                OtherConst, const V, V>>>
        friend constexpr bool operator==(
            const sentinel_impl& bound,
            const iterator_impl<OtherConst>& value) {
            return value == bound;
        }
    };

    using InnerValue = range_value_t<range_reference_t<V>>;

public:
    join_with_view()
        requires default_initializable<V> && default_initializable<Pattern> =
        default;
    constexpr join_with_view(V base, Pattern pattern)
        : base_(std::move(base)), pattern_(std::move(pattern)) {}

    template<input_range R>
        requires constructible_from<V, views::all_t<R>> &&
                 constructible_from<Pattern, single_view<InnerValue>>
    constexpr explicit join_with_view(R&& base, InnerValue delimiter)
        : base_(views::all(std::forward<R>(base))),
          pattern_(single_view<InnerValue>(std::move(delimiter))) {}

    constexpr V base() const& requires copy_constructible<V> { return base_; }
    constexpr V base() && { return std::move(base_); }

    constexpr auto begin() {
        if constexpr (forward_range<V>) {
            constexpr bool use_const = join_simple_view<V> &&
                is_reference_v<range_reference_t<V>> &&
                join_simple_view<Pattern>;
            return iterator_impl<use_const>(*this, ranges::begin(base_));
        } else {
            outer_cache_.emplace(ranges::begin(base_));
            return iterator_impl<false>(*this);
        }
    }

    constexpr auto begin() const
        requires forward_range<const V> && forward_range<const Pattern> &&
                 is_reference_v<range_reference_t<const V>> &&
                 input_range<range_reference_t<const V>> &&
                 detail::join_with_concatable<
                     remove_reference_t<range_reference_t<const V>>,
                     const Pattern> {
        return iterator_impl<true>(*this, ranges::begin(base_));
    }

    constexpr auto end() {
        using InnerRange = remove_reference_t<range_reference_t<V>>;
        constexpr bool use_const = join_simple_view<V> &&
                                   join_simple_view<Pattern>;
        if constexpr (forward_range<V> &&
                      is_reference_v<range_reference_t<V>> &&
                      forward_range<InnerRange> && common_range<V> &&
                      common_range<InnerRange>)
            return iterator_impl<use_const>(*this, ranges::end(base_));
        else
            return sentinel_impl<use_const>(ranges::end(base_));
    }

    constexpr auto end() const
        requires forward_range<const V> && forward_range<const Pattern> &&
                 is_reference_v<range_reference_t<const V>> &&
                 input_range<range_reference_t<const V>> &&
                 detail::join_with_concatable<
                     remove_reference_t<range_reference_t<const V>>,
                     const Pattern> {
        using InnerRange = remove_reference_t<range_reference_t<const V>>;
        if constexpr (forward_range<InnerRange> && common_range<const V> &&
                      common_range<InnerRange>)
            return iterator_impl<true>(*this, ranges::end(base_));
        else
            return sentinel_impl<true>(ranges::end(base_));
    }
};

template<typename R, typename Pattern>
    requires viewable_range<R> && viewable_range<Pattern>
join_with_view(R&&, Pattern&&)
    -> join_with_view<views::all_t<R>, views::all_t<Pattern>>;

template<input_range R>
join_with_view(R&&, range_value_t<range_reference_t<R>>)
    -> join_with_view<views::all_t<R>,
                      single_view<range_value_t<range_reference_t<R>>>>;
#endif



#if __cplusplus > 202002L
/* ═══════════════════════════════════════════════════════════════
 * concat_view - 複数範囲を順に遅延連結
 * ═══════════════════════════════════════════════════════════════*/

namespace detail {

template<typename... Rs>
using concat_reference_t = common_reference_t<range_reference_t<Rs>...>;

template<typename... Rs>
using concat_value_t = common_type_t<range_value_t<Rs>...>;

template<typename... Rs>
using concat_rvalue_reference_t =
    common_reference_t<range_rvalue_reference_t<Rs>...>;

template<typename Ref, typename RRef, typename It>
concept concat_indirectly_readable_impl = requires(const It it) {
    { *it } -> convertible_to<Ref>;
    { ranges::iter_move(it) } -> convertible_to<RRef>;
};

template<typename... Rs>
concept concat_indirectly_readable = requires {
    typename concat_reference_t<Rs...>;
    typename concat_value_t<Rs...>;
    typename concat_rvalue_reference_t<Rs...>;
} && common_reference_with<concat_reference_t<Rs...>&&,
                           concat_value_t<Rs...>&> &&
     common_reference_with<concat_reference_t<Rs...>&&,
                           concat_rvalue_reference_t<Rs...>&&> &&
     common_reference_with<concat_rvalue_reference_t<Rs...>&&,
                           const concat_value_t<Rs...>&> &&
     (concat_indirectly_readable_impl<concat_reference_t<Rs...>,
          concat_rvalue_reference_t<Rs...>, iterator_t<Rs>> && ...);

template<typename... Rs>
concept concatable = concat_indirectly_readable<Rs...>;

template<bool Const, typename R>
using concat_maybe_const_t = conditional_t<Const, const R, R>;

using std::swap;

template<typename T, typename U>
constexpr void concat_swap(T&& left, U&& right)
    noexcept(noexcept(swap(std::forward<T>(left), std::forward<U>(right)))) {
    swap(std::forward<T>(left), std::forward<U>(right));
}

template<bool Const, typename... Views>
concept concat_all_forward =
    (forward_range<concat_maybe_const_t<Const, Views>> && ...);

template<bool Const, typename... Views>
concept concat_all_bidirectional =
    (bidirectional_range<concat_maybe_const_t<Const, Views>> && ...);

template<bool Const, typename... Views>
concept concat_all_random_access =
    (random_access_range<concat_maybe_const_t<Const, Views>> && ...);

template<bool Const, typename... Views>
struct concat_prefix_common;

template<bool Const, typename Only>
struct concat_prefix_common<Const, Only> : true_type {};

template<bool Const, typename First, typename Second, typename... Rest>
struct concat_prefix_common<Const, First, Second, Rest...>
    : bool_constant<
          common_range<concat_maybe_const_t<Const, First>> &&
          concat_prefix_common<Const, Second, Rest...>::value> {};

template<bool Const, typename... Views>
concept concat_is_bidirectional =
    concat_all_bidirectional<Const, Views...> &&
    concat_prefix_common<Const, Views...>::value;

template<bool Const, typename... Views>
concept concat_is_random_access =
    concat_all_random_access<Const, Views...> &&
    concat_prefix_common<Const, Views...>::value;

template<typename R>
concept concat_simple_view = view<R> && range<const R> &&
    same_as<iterator_t<R>, iterator_t<const R>> &&
    same_as<sentinel_t<R>, sentinel_t<const R>>;

template<bool Const, typename... Views>
concept concat_sized_sentinel =
    (sized_sentinel_for<
        sentinel_t<concat_maybe_const_t<Const, Views>>,
        iterator_t<concat_maybe_const_t<Const, Views>>> && ...);

template<bool Const, typename... Views>
struct concat_legacy_category {};

template<bool Const, typename... Views>
    requires concat_all_forward<Const, Views...>
struct concat_legacy_category<Const, Views...> {
private:
    using reference = concat_reference_t<
        concat_maybe_const_t<Const, Views>...>;
    static constexpr bool all_random_categories =
        (derived_from<typename iterator_traits<iterator_t<
             concat_maybe_const_t<Const, Views>>>::iterator_category,
             random_access_iterator_tag> && ...);
    static constexpr bool all_bidirectional_categories =
        (derived_from<typename iterator_traits<iterator_t<
             concat_maybe_const_t<Const, Views>>>::iterator_category,
             bidirectional_iterator_tag> && ...);
    static constexpr bool all_forward_categories =
        (derived_from<typename iterator_traits<iterator_t<
             concat_maybe_const_t<Const, Views>>>::iterator_category,
             forward_iterator_tag> && ...);

public:
    using type = conditional_t<!is_reference<reference>::value,
        input_iterator_tag,
        conditional_t<all_random_categories &&
                          concat_is_random_access<Const, Views...>,
            random_access_iterator_tag,
            conditional_t<all_bidirectional_categories &&
                              concat_is_bidirectional<Const, Views...>,
                bidirectional_iterator_tag,
                conditional_t<all_forward_categories,
                    forward_iterator_tag, input_iterator_tag>>>>;
};

template<bool Forward, bool Const, typename... Views>
struct concat_iterator_category_base {};

template<bool Const, typename... Views>
struct concat_iterator_category_base<true, Const, Views...> {
    using iterator_category = typename concat_legacy_category<
        Const, Views...>::type;
};

} // namespace detail

template<input_range... Views>
    requires (view<Views> && ...) && (sizeof...(Views) > 0) &&
             detail::concatable<Views...>
class concat_view : public view_interface<concat_view<Views...>> {
    tuple<Views...> views_;

    template<bool Const>
    class iterator
        : public detail::concat_iterator_category_base<
              detail::concat_all_forward<Const, Views...>, Const, Views...> {
    public:
        using difference_type = common_type_t<range_difference_t<
            detail::concat_maybe_const_t<Const, Views>>...>;

    private:
        friend class concat_view;
        template<bool>
        friend class iterator;

        using parent_type = detail::concat_maybe_const_t<Const, concat_view>;
        using base_iterator = variant<iterator_t<
            detail::concat_maybe_const_t<Const, Views>>...>;
        parent_type* parent_ = nullptr;
        base_iterator current_{};

        template<size_t Index>
        constexpr void satisfy() {
            if constexpr (Index + 1 < sizeof...(Views)) {
                if (get<Index>(current_) ==
                    ranges::end(get<Index>(parent_->views_))) {
                    current_.template emplace<Index + 1>(
                        ranges::begin(get<Index + 1>(parent_->views_)));
                    satisfy<Index + 1>();
                }
            }
        }

        template<size_t Index>
        constexpr void prev() {
            if constexpr (Index == 0) {
                --get<0>(current_);
            } else {
                if (get<Index>(current_) ==
                    ranges::begin(get<Index>(parent_->views_))) {
                    current_.template emplace<Index - 1>(
                        ranges::end(get<Index - 1>(parent_->views_)));
                    prev<Index - 1>();
                } else {
                    --get<Index>(current_);
                }
            }
        }

        template<size_t Index>
        constexpr void advance_fwd(difference_type offset,
                                   difference_type steps) {
            using underlying_difference = iter_difference_t<
                variant_alternative_t<Index, base_iterator>>;
            if constexpr (Index + 1 == sizeof...(Views)) {
                get<Index>(current_) +=
                    static_cast<underlying_difference>(steps);
            } else {
                const difference_type extent = static_cast<difference_type>(
                    ranges::distance(get<Index>(parent_->views_)));
                if (offset + steps < extent) {
                    get<Index>(current_) +=
                        static_cast<underlying_difference>(steps);
                } else {
                    current_.template emplace<Index + 1>(
                        ranges::begin(get<Index + 1>(parent_->views_)));
                    advance_fwd<Index + 1>(0, offset + steps - extent);
                }
            }
        }

        template<size_t Index>
        constexpr void advance_bwd(difference_type offset,
                                   difference_type steps) {
            using underlying_difference = iter_difference_t<
                variant_alternative_t<Index, base_iterator>>;
            if constexpr (Index == 0) {
                get<Index>(current_) -=
                    static_cast<underlying_difference>(steps);
            } else {
                if (offset >= steps) {
                    get<Index>(current_) -=
                        static_cast<underlying_difference>(steps);
                } else {
                    const difference_type previous_extent =
                        static_cast<difference_type>(ranges::distance(
                            get<Index - 1>(parent_->views_)));
                    current_.template emplace<Index - 1>(
                        ranges::end(get<Index - 1>(parent_->views_)));
                    advance_bwd<Index - 1>(previous_extent,
                                           steps - offset);
                }
            }
        }

        template<size_t Index = 0>
        static constexpr base_iterator convert_current(iterator<false>& other) {
            if (other.current_.index() == Index) {
                return base_iterator(in_place_index<Index>,
                    std::move(get<Index>(other.current_)));
            }
            if constexpr (Index + 1 < sizeof...(Views)) {
                return convert_current<Index + 1>(other);
            } else {
                return base_iterator(in_place_index<0>,
                    std::move(get<0>(other.current_)));
            }
        }

        template<size_t Index = 0>
        constexpr void increment_active() {
            if (current_.index() == Index) {
                ++get<Index>(current_);
                satisfy<Index>();
            } else if constexpr (Index + 1 < sizeof...(Views)) {
                increment_active<Index + 1>();
            }
        }

        template<size_t Index = 0>
        constexpr void decrement_active() {
            if (current_.index() == Index) {
                prev<Index>();
            } else if constexpr (Index + 1 < sizeof...(Views)) {
                decrement_active<Index + 1>();
            }
        }

        template<size_t Index = 0>
        constexpr difference_type offset_from_begin() const {
            if (current_.index() == Index) {
                return static_cast<difference_type>(
                    get<Index>(current_) -
                    ranges::begin(get<Index>(parent_->views_)));
            }
            if constexpr (Index + 1 < sizeof...(Views)) {
                return offset_from_begin<Index + 1>();
            } else {
                return difference_type(0);
            }
        }

        template<size_t Index = 0>
        constexpr difference_type range_size_at(size_t requested) const {
            if (requested == Index) {
                return static_cast<difference_type>(
                    ranges::distance(get<Index>(parent_->views_)));
            }
            if constexpr (Index + 1 < sizeof...(Views)) {
                return range_size_at<Index + 1>(requested);
            } else {
                return difference_type(0);
            }
        }

        template<size_t Index = 0>
        constexpr difference_type remaining_at_current() const {
            if (current_.index() == Index) {
                return static_cast<difference_type>(
                    ranges::end(get<Index>(parent_->views_)) -
                    get<Index>(current_));
            }
            if constexpr (Index + 1 < sizeof...(Views)) {
                return remaining_at_current<Index + 1>();
            } else {
                return difference_type(0);
            }
        }

        constexpr difference_type position() const {
            difference_type result = offset_from_begin();
            for (size_t index = 0; index < current_.index(); ++index)
                result += range_size_at(index);
            return result;
        }

        constexpr difference_type distance_to_end() const {
            difference_type result = remaining_at_current();
            for (size_t index = current_.index() + 1;
                 index < sizeof...(Views); ++index)
                result += range_size_at(index);
            return result;
        }

    public:
        using value_type = detail::concat_value_t<
            detail::concat_maybe_const_t<Const, Views>...>;
        using reference = detail::concat_reference_t<
            detail::concat_maybe_const_t<Const, Views>...>;
        using pointer = void;
        using iterator_concept = conditional_t<
            detail::concat_is_random_access<Const, Views...>,
            random_access_iterator_tag,
            conditional_t<detail::concat_is_bidirectional<Const, Views...>,
                bidirectional_iterator_tag,
                conditional_t<detail::concat_all_forward<Const, Views...>,
                    forward_iterator_tag, input_iterator_tag>>>;

        constexpr iterator() = default;

        template<size_t Index, typename It>
        constexpr explicit iterator(parent_type* parent,
                                    in_place_index_t<Index>, It&& current)
            : parent_(parent),
              current_(in_place_index<Index>, std::forward<It>(current)) {}

        template<bool OtherConst>
        constexpr iterator(iterator<OtherConst> other)
            requires Const && (!OtherConst) &&
                     (convertible_to<iterator_t<Views>,
                                     iterator_t<const Views>> && ...)
            : parent_(other.parent_), current_(convert_current(other)) {}

        constexpr decltype(auto) operator*() const {
            return visit([](auto&& current) -> reference {
                return *current;
            }, current_);
        }

        constexpr iterator& operator++() {
            increment_active();
            return *this;
        }

        constexpr void operator++(int)
            requires (!detail::concat_all_forward<Const, Views...>) {
            ++*this;
        }

        constexpr iterator operator++(int)
            requires detail::concat_all_forward<Const, Views...> {
            auto previous = *this;
            ++*this;
            return previous;
        }

        constexpr iterator& operator--()
            requires detail::concat_is_bidirectional<Const, Views...> {
            decrement_active();
            return *this;
        }

        constexpr iterator operator--(int)
            requires detail::concat_is_bidirectional<Const, Views...> {
            auto previous = *this;
            --*this;
            return previous;
        }

        constexpr iterator& operator+=(difference_type offset)
            requires detail::concat_is_random_access<Const, Views...> {
            if (offset > 0) {
                visit_indexed([&](auto index, auto& current) {
                    constexpr size_t value = decltype(index)::value;
                    advance_fwd<value>(static_cast<difference_type>(
                        current - ranges::begin(
                            get<value>(parent_->views_))), offset);
                });
            } else if (offset < 0) {
                visit_indexed([&](auto index, auto& current) {
                    constexpr size_t value = decltype(index)::value;
                    advance_bwd<value>(static_cast<difference_type>(
                        current - ranges::begin(
                            get<value>(parent_->views_))), -offset);
                });
            }
            return *this;
        }

        constexpr iterator& operator-=(difference_type offset)
            requires detail::concat_is_random_access<Const, Views...> {
            return *this += -offset;
        }

        constexpr decltype(auto) operator[](difference_type offset) const
            requires detail::concat_is_random_access<Const, Views...> {
            return *(*this + offset);
        }

        friend constexpr bool operator==(const iterator& left,
                                         const iterator& right)
            requires (equality_comparable<iterator_t<
                          detail::concat_maybe_const_t<Const, Views>>> && ...) {
            return left.current_ == right.current_;
        }

        friend constexpr bool operator==(const iterator& current,
                                         default_sentinel_t) {
            constexpr size_t last = sizeof...(Views) - 1;
            return current.current_.index() == last &&
                   get<last>(current.current_) ==
                       ranges::end(get<last>(current.parent_->views_));
        }

        friend constexpr bool operator==(default_sentinel_t sentinel,
                                         const iterator& current) {
            return current == sentinel;
        }

        friend constexpr bool operator<(const iterator& left,
                                        const iterator& right)
            requires detail::concat_all_random_access<Const, Views...> {
            return left.current_ < right.current_;
        }

        friend constexpr bool operator>(const iterator& left,
                                        const iterator& right)
            requires detail::concat_all_random_access<Const, Views...> {
            return right < left;
        }

        friend constexpr bool operator<=(const iterator& left,
                                         const iterator& right)
            requires detail::concat_all_random_access<Const, Views...> {
            return !(right < left);
        }

        friend constexpr bool operator>=(const iterator& left,
                                         const iterator& right)
            requires detail::concat_all_random_access<Const, Views...> {
            return !(left < right);
        }

        friend constexpr auto operator<=>(const iterator& left,
                                          const iterator& right)
            requires detail::concat_all_random_access<Const, Views...> &&
                     (three_way_comparable<iterator_t<
                          detail::concat_maybe_const_t<Const, Views>>> && ...) {
            return left.current_ <=> right.current_;
        }

        friend constexpr iterator operator+(const iterator& current,
                                            difference_type offset)
            requires detail::concat_is_random_access<Const, Views...> {
            auto result = current;
            result += offset;
            return result;
        }

        friend constexpr iterator operator+(difference_type offset,
                                            const iterator& current)
            requires detail::concat_is_random_access<Const, Views...> {
            return current + offset;
        }

        friend constexpr iterator operator-(const iterator& current,
                                            difference_type offset)
            requires detail::concat_is_random_access<Const, Views...> {
            auto result = current;
            result -= offset;
            return result;
        }

        friend constexpr difference_type operator-(const iterator& left,
                                                   const iterator& right)
            requires detail::concat_is_random_access<Const, Views...> {
            return left.position() - right.position();
        }

        friend constexpr difference_type operator-(const iterator& current,
                                                   default_sentinel_t)
            requires detail::concat_sized_sentinel<Const, Views...> {
            return -current.distance_to_end();
        }

        friend constexpr difference_type operator-(default_sentinel_t,
                                                   const iterator& current)
            requires detail::concat_sized_sentinel<Const, Views...> {
            return -(current - default_sentinel);
        }

        friend constexpr decltype(auto) iter_move(const iterator& current)
            noexcept((noexcept(static_cast<detail::concat_rvalue_reference_t<
                detail::concat_maybe_const_t<Const, Views>...>>(
                    ranges::iter_move(declval<const iterator_t<
                        detail::concat_maybe_const_t<Const, Views>>&>()))) && ...)) {
            using rvalue_reference = detail::concat_rvalue_reference_t<
                detail::concat_maybe_const_t<Const, Views>...>;
            return visit([](const auto& base_iterator) -> rvalue_reference {
                return static_cast<rvalue_reference>(
                    ranges::iter_move(base_iterator));
            }, current.current_);
        }

        friend constexpr void iter_swap(const iterator& left,
                                        const iterator& right)
            noexcept(noexcept(detail::concat_swap(*left, *right)) &&
                     (noexcept(ranges::iter_swap(declval<const iterator_t<
                         detail::concat_maybe_const_t<Const, Views>>&>(),
                         declval<const iterator_t<
                         detail::concat_maybe_const_t<Const, Views>>&>())) && ...))
            requires swappable_with<reference, reference> &&
                     (indirectly_swappable<iterator_t<
                          detail::concat_maybe_const_t<Const, Views>>> && ...) {
            visit([&](const auto& left_base, const auto& right_base) {
                if constexpr (is_same<decltype(left_base),
                                      decltype(right_base)>::value) {
                    ranges::iter_swap(left_base, right_base);
                } else {
                    detail::concat_swap(*left, *right);
                }
            }, left.current_, right.current_);
        }

    private:
        template<typename Visitor, size_t... Indices>
        constexpr void visit_indexed_impl(Visitor&& visitor,
                                          index_sequence<Indices...>) {
            ((current_.index() == Indices
                  ? (static_cast<void>(visitor(integral_constant<size_t,
                                      Indices>{}, get<Indices>(current_))), 0)
                  : 0), ...);
        }

        template<typename Visitor>
        constexpr void visit_indexed(Visitor&& visitor) {
            visit_indexed_impl(std::forward<Visitor>(visitor),
                make_index_sequence<sizeof...(Views)>{});
        }
    };

    template<typename Tuple, size_t... Indices>
    static constexpr auto sum_sizes(Tuple& views,
                                    index_sequence<Indices...>) {
        using result_type = make_unsigned_t<common_type_t<decltype(
            ranges::size(get<Indices>(views)))...>>;
        return (static_cast<result_type>(
                    ranges::size(get<Indices>(views))) + ...);
    }

#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_RESERVE_HINT)
    template<typename Tuple, size_t... Indices>
    static constexpr auto sum_reserve_hints(Tuple& views,
                                             index_sequence<Indices...>) {
        using result_type = make_unsigned_t<common_type_t<decltype(
            ranges::reserve_hint(get<Indices>(views)))...>>;
        return (static_cast<result_type>(
                    ranges::reserve_hint(get<Indices>(views))) + ...);
    }
#endif

public:
    constexpr concat_view() = default;

    constexpr explicit concat_view(Views... views)
        : views_(std::move(views)...) {}

    constexpr iterator<false> begin()
        requires (!(detail::concat_simple_view<Views> && ...)) {
        iterator<false> current(this, in_place_index<0>,
                                ranges::begin(get<0>(views_)));
        current.template satisfy<0>();
        return current;
    }

    constexpr iterator<true> begin() const
        requires (range<const Views> && ...) &&
                 detail::concatable<const Views...> {
        iterator<true> current(this, in_place_index<0>,
                               ranges::begin(get<0>(views_)));
        current.template satisfy<0>();
        return current;
    }

    constexpr auto end()
        requires (!(detail::concat_simple_view<Views> && ...)) {
        constexpr size_t last = sizeof...(Views) - 1;
        if constexpr (detail::concat_all_forward<false, Views...> &&
                      common_range<tuple_element_t<last, tuple<Views...>>>) {
            return iterator<false>(this, in_place_index<last>,
                                   ranges::end(get<last>(views_)));
        } else {
            return default_sentinel;
        }
    }

    constexpr auto end() const
        requires (range<const Views> && ...) &&
                 detail::concatable<const Views...> {
        constexpr size_t last = sizeof...(Views) - 1;
        if constexpr (detail::concat_all_forward<true, Views...> &&
                      common_range<const tuple_element_t<last,
                                                        tuple<Views...>>>) {
            return iterator<true>(this, in_place_index<last>,
                                  ranges::end(get<last>(views_)));
        } else {
            return default_sentinel;
        }
    }

    constexpr auto size()
        requires (sized_range<Views> && ...) {
        return sum_sizes(views_, make_index_sequence<sizeof...(Views)>{});
    }

    constexpr auto size() const
        requires (sized_range<const Views> && ...) {
        return sum_sizes(views_, make_index_sequence<sizeof...(Views)>{});
    }

#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_RESERVE_HINT)
    constexpr auto reserve_hint()
        requires (approximately_sized_range<Views> && ...) {
        return sum_reserve_hints(
            views_, make_index_sequence<sizeof...(Views)>{});
    }

    constexpr auto reserve_hint() const
        requires (approximately_sized_range<const Views> && ...) {
        return sum_reserve_hints(
            views_, make_index_sequence<sizeof...(Views)>{});
    }
#endif
};

template<typename... R>
concat_view(R&&...) -> concat_view<views::all_t<R>...>;

template<typename... Views>
inline constexpr bool enable_borrowed_range<concat_view<Views...>> =
    (borrowed_range<Views> && ...);
#endif

template<typename V, typename T>
    requires forward_range<V>
class split_view : public view_interface<split_view<V, T>> {
    V base_;
    T delimiter_;
    template<typename Base>
    struct sentinel_impl {
        using base_sentinel = sentinel_t<Base>;
        base_sentinel end_{};
        constexpr sentinel_impl() = default;
        constexpr explicit sentinel_impl(base_sentinel end) : end_(end) {}
    };

    template<typename Base, typename Delimiter>
    struct iterator_impl {
        using base_iterator = iterator_t<Base>;
        using base_sentinel = sentinel_t<Base>;
        using iterator_category = forward_iterator_tag;
        using iterator_concept = forward_iterator_tag;
        using value_type = subrange<base_iterator, base_sentinel>;
        using difference_type = range_difference_t<Base>;
        using pointer = void;
        using reference = value_type;
        base_iterator current_{};
        base_sentinel end_{};
        Delimiter* delimiter_ = nullptr;
        bool trailing_empty_ = false;
        bool done_ = false;

        constexpr iterator_impl() = default;
        constexpr iterator_impl(base_iterator current, base_sentinel end,
                                Delimiter* delimiter)
            : current_(current), end_(end), delimiter_(delimiter),
              trailing_empty_(false), done_(false) {}

        constexpr base_iterator boundary() const {
            auto last = current_;
            while (last != end_ && !(*last == *delimiter_)) ++last;
            return last;
        }

        constexpr value_type operator*() const {
            return value_type(current_, boundary());
        }

        constexpr iterator_impl& operator++() {
            if (done_) return *this;
            if (trailing_empty_) {
                trailing_empty_ = false;
                done_ = true;
                return *this;
            }
            auto last = boundary();
            if (last == end_) {
                current_ = last;
                done_ = true;
                return *this;
            }
            ++last;
            current_ = last;
            if (current_ == end_) trailing_empty_ = true;
            return *this;
        }

        constexpr iterator_impl operator++(int) {
            auto copy = *this;
            ++*this;
            return copy;
        }

        friend constexpr bool operator==(const iterator_impl& a,
                                         const iterator_impl& b) {
            return a.done_ == b.done_ &&
                   (a.done_ || (a.current_ == b.current_ &&
                                a.trailing_empty_ == b.trailing_empty_));
        }
        friend constexpr bool operator!=(const iterator_impl& a,
                                         const iterator_impl& b) { return !(a == b); }
        friend constexpr bool operator==(const iterator_impl& i,
                                         const sentinel_impl<Base>&) { return i.done_; }
        friend constexpr bool operator!=(const iterator_impl& i,
                                         const sentinel_impl<Base>& s) { return !(i == s); }
        friend constexpr bool operator==(const sentinel_impl<Base>& s,
                                         const iterator_impl& i) { return i == s; }
        friend constexpr bool operator!=(const sentinel_impl<Base>& s,
                                         const iterator_impl& i) { return !(i == s); }
    };

    using iterator = iterator_impl<V, T>;
    using sentinel = sentinel_impl<V>;

public:
    split_view() = default;
    constexpr split_view(V base, T delimiter)
        : base_(std::move(base)), delimiter_(std::move(delimiter)) {}
    constexpr V base() const& { return base_; }
    constexpr V base() && { return std::move(base_); }
    constexpr auto begin() {
        return iterator(ranges::begin(base_), ranges::end(base_), &delimiter_);
    }
    constexpr auto end() { return sentinel(ranges::end(base_)); }

    constexpr auto begin() const
        requires forward_range<const V> {
        return iterator_impl<const V, const T>(
            ranges::begin(std::as_const(base_)),
            ranges::end(std::as_const(base_)), &delimiter_);
    }
    constexpr auto end() const
        requires forward_range<const V> {
        return sentinel_impl<const V>(ranges::end(std::as_const(base_)));
    }
};

template<typename V, typename P>
    requires forward_range<V> && forward_range<P>
class split_pattern_view : public view_interface<split_pattern_view<V, P>> {
    V base_;
    P pattern_;

    template<typename Base>
    struct sentinel_impl {};
    template<typename Base, typename Pattern>
    struct iterator_impl {
        using base_iterator = iterator_t<Base>;
        using base_sentinel = sentinel_t<Base>;
        using iterator_category = forward_iterator_tag;
        using iterator_concept = forward_iterator_tag;
        using value_type = subrange<base_iterator, base_sentinel>;
        using difference_type = range_difference_t<Base>;
        using pointer = void;
        using reference = value_type;
        base_iterator current_{};
        base_sentinel end_{};
        Pattern* pattern_ = nullptr;
        bool trailing_empty_ = false;
        bool done_ = false;

        constexpr bool matches(base_iterator candidate) const {
            auto pattern = ranges::begin(*pattern_);
            auto pattern_end = ranges::end(*pattern_);
            if (pattern == pattern_end) return false;
            while (pattern != pattern_end) {
                if (candidate == end_ || !(*candidate == *pattern))
                    return false;
                ++candidate;
                ++pattern;
            }
            return true;
        }

        constexpr base_iterator boundary() const {
            auto candidate = current_;
            while (candidate != end_ && !matches(candidate)) ++candidate;
            return candidate;
        }

        constexpr iterator_impl(base_iterator current, base_sentinel end,
                                Pattern* pattern)
            : current_(current), end_(end), pattern_(pattern) {}

        constexpr value_type operator*() const {
            return value_type(current_, boundary());
        }

        constexpr iterator_impl& operator++() {
            if (done_) return *this;
            if (trailing_empty_) {
                trailing_empty_ = false;
                done_ = true;
                return *this;
            }
            auto last = boundary();
            if (last == end_) {
                current_ = last;
                done_ = true;
                return *this;
            }
            auto pattern = ranges::begin(*pattern_);
            auto pattern_end = ranges::end(*pattern_);
            while (pattern != pattern_end) {
                ++last;
                ++pattern;
            }
            current_ = last;
            if (current_ == end_) trailing_empty_ = true;
            return *this;
        }

        constexpr iterator_impl operator++(int) {
            auto copy = *this;
            ++*this;
            return copy;
        }

        friend constexpr bool operator==(const iterator_impl& left,
                                         const iterator_impl& right) {
            return left.done_ == right.done_ &&
                   (left.done_ || (left.current_ == right.current_ &&
                                   left.trailing_empty_ == right.trailing_empty_));
        }
        friend constexpr bool operator!=(const iterator_impl& left,
                                         const iterator_impl& right) { return !(left == right); }
        friend constexpr bool operator==(const iterator_impl& value,
                                         const sentinel_impl<Base>&) { return value.done_; }
        friend constexpr bool operator!=(const iterator_impl& value,
                                         const sentinel_impl<Base>& bound) { return !(value == bound); }
        friend constexpr bool operator==(const sentinel_impl<Base>& bound,
                                         const iterator_impl& value) { return value == bound; }
        friend constexpr bool operator!=(const sentinel_impl<Base>& bound,
                                         const iterator_impl& value) { return !(value == bound); }
    };

    using iterator = iterator_impl<V, P>;
    using sentinel = sentinel_impl<V>;

public:
    constexpr const V& base() const& noexcept { return base_; }
    constexpr V base() && { return std::move(base_); }

    constexpr split_pattern_view(V base, P pattern)
        : base_(std::move(base)), pattern_(std::move(pattern)) {}
    constexpr auto begin() { return iterator(ranges::begin(base_), ranges::end(base_), &pattern_); }
    constexpr auto end() { return sentinel{}; }

    constexpr auto begin() const
        requires forward_range<const V> && forward_range<const P> {
        return iterator_impl<const V, const P>(
            ranges::begin(std::as_const(base_)),
            ranges::end(std::as_const(base_)), &pattern_);
    }
    constexpr auto end() const
        requires forward_range<const V> && forward_range<const P> {
        return sentinel_impl<const V>{};
    }
};

/* Input-only lazy_split value delimiter.  The regular split_view requires a
 * forward base so its outer cursor can be revisited; lazy_split is also
 * permitted to consume a single-pass input range. */
template<typename V, typename T>
    requires input_range<V>
class lazy_split_input_view
    : public view_interface<lazy_split_input_view<V, T>> {
    V base_;
    T delimiter_;
    using base_iterator = iterator_t<V>;
    using base_sentinel = sentinel_t<V>;

    struct sentinel {
        base_sentinel end_{};
        constexpr explicit sentinel(base_sentinel end) : end_(end) {}
    };

    struct iterator {
        using iterator_category = input_iterator_tag;
        using iterator_concept = input_iterator_tag;
        using value_type = subrange<base_iterator, base_iterator>;
        using difference_type = range_difference_t<V>;
        using pointer = void;
        using reference = value_type;
        base_iterator current_{};
        base_sentinel end_{};
        T* delimiter_ = nullptr;
        bool trailing_empty_ = false;
        bool done_ = false;

        constexpr iterator() = default;
        constexpr iterator(base_iterator current, base_sentinel end, T* delimiter)
            : current_(current), end_(end), delimiter_(delimiter) {}
        constexpr base_iterator boundary() const {
            auto last = current_;
            while (last != end_ && !(*last == *delimiter_)) ++last;
            return last;
        }
        constexpr value_type operator*() const {
            return value_type(current_, boundary());
        }
        constexpr iterator& operator++() {
            if (done_) return *this;
            if (trailing_empty_) {
                trailing_empty_ = false;
                done_ = true;
                return *this;
            }
            auto last = boundary();
            if (last == end_) {
                current_ = last;
                done_ = true;
                return *this;
            }
            ++last;
            current_ = last;
            if (current_ == end_) trailing_empty_ = true;
            return *this;
        }
        constexpr iterator operator++(int) {
            auto copy = *this;
            ++*this;
            return copy;
        }
        friend constexpr bool operator==(const iterator& left,
                                         const iterator& right) {
            return left.done_ == right.done_ &&
                   (left.done_ || (left.current_ == right.current_ &&
                                   left.trailing_empty_ == right.trailing_empty_));
        }
        friend constexpr bool operator!=(const iterator& left,
                                         const iterator& right) {
            return !(left == right);
        }
        friend constexpr bool operator==(const iterator& value,
                                         const sentinel& bound) {
            return value.done_ || value.current_ == bound.end_;
        }
        friend constexpr bool operator==(const sentinel& bound,
                                         const iterator& value) {
            return value == bound;
        }
        friend constexpr bool operator!=(const iterator& value,
                                         const sentinel& bound) {
            return !(value == bound);
        }
        friend constexpr bool operator!=(const sentinel& bound,
                                         const iterator& value) {
            return !(value == bound);
        }
    };

public:
    constexpr lazy_split_input_view(V base, T delimiter)
        : base_(std::move(base)), delimiter_(std::move(delimiter)) {}
    constexpr V base() const& { return base_; }
    constexpr V base() && { return std::move(base_); }
    constexpr auto begin() {
        return iterator(ranges::begin(base_), ranges::end(base_), &delimiter_);
    }
    constexpr auto end() { return sentinel(ranges::end(base_)); }
};

template<typename V, typename T>
inline constexpr bool enable_borrowed_range<lazy_split_input_view<V, T>> =
    borrowed_range<V>;

template<typename V, typename P>
    requires input_range<V> && forward_range<P>
class lazy_split_input_pattern_view
    : public view_interface<lazy_split_input_pattern_view<V, P>> {
    V base_;
    P pattern_;
    using base_iterator = iterator_t<V>;
    using base_sentinel = sentinel_t<V>;

    struct sentinel {
        base_sentinel end_{};
        constexpr explicit sentinel(base_sentinel end) : end_(end) {}
    };

    struct iterator {
        using iterator_category = input_iterator_tag;
        using iterator_concept = input_iterator_tag;
        using value_type = subrange<base_iterator, base_iterator>;
        using difference_type = range_difference_t<V>;
        using pointer = void;
        using reference = value_type;
        base_iterator current_{};
        base_sentinel end_{};
        P* pattern_ = nullptr;
        bool trailing_empty_ = false;
        bool done_ = false;

        constexpr iterator() = default;
        constexpr iterator(base_iterator current, base_sentinel end, P* pattern)
            : current_(current), end_(end), pattern_(pattern) {}

        constexpr bool matches(base_iterator candidate) const {
            auto pattern = ranges::begin(*pattern_);
            auto pattern_end = ranges::end(*pattern_);
            while (pattern != pattern_end) {
                if (candidate == end_ || !(*candidate == *pattern))
                    return false;
                ++candidate;
                ++pattern;
            }
            return true;
        }

        constexpr base_iterator boundary() const {
            auto last = current_;
            while (last != end_ && !matches(last)) ++last;
            return last;
        }

        constexpr value_type operator*() const {
            return value_type(current_, boundary());
        }

        constexpr iterator& operator++() {
            if (done_) return *this;
            if (trailing_empty_) {
                trailing_empty_ = false;
                done_ = true;
                return *this;
            }
            auto last = boundary();
            if (last == end_) {
                current_ = last;
                done_ = true;
                return *this;
            }
            auto pattern = ranges::begin(*pattern_);
            auto pattern_end = ranges::end(*pattern_);
            while (pattern != pattern_end) {
                ++last;
                ++pattern;
            }
            current_ = last;
            if (current_ == end_) trailing_empty_ = true;
            return *this;
        }

        constexpr iterator operator++(int) {
            auto copy = *this;
            ++*this;
            return copy;
        }

        friend constexpr bool operator==(const iterator& left,
                                         const iterator& right) {
            return left.done_ == right.done_ &&
                   (left.done_ || (left.current_ == right.current_ &&
                                   left.trailing_empty_ == right.trailing_empty_));
        }
        friend constexpr bool operator!=(const iterator& left,
                                         const iterator& right) {
            return !(left == right);
        }
        friend constexpr bool operator==(const iterator& value,
                                         const sentinel& bound) {
            return value.done_ || value.current_ == bound.end_;
        }
        friend constexpr bool operator==(const sentinel& bound,
                                         const iterator& value) {
            return value == bound;
        }
        friend constexpr bool operator!=(const iterator& value,
                                         const sentinel& bound) {
            return !(value == bound);
        }
        friend constexpr bool operator!=(const sentinel& bound,
                                         const iterator& value) {
            return !(value == bound);
        }
    };

public:
    constexpr lazy_split_input_pattern_view(V base, P pattern)
        : base_(std::move(base)), pattern_(std::move(pattern)) {}
    constexpr V base() const& { return base_; }
    constexpr V base() && { return std::move(base_); }
    constexpr auto begin() {
        return iterator(ranges::begin(base_), ranges::end(base_), &pattern_);
    }
    constexpr auto end() { return sentinel(ranges::end(base_)); }
};

template<typename V, typename P>
inline constexpr bool enable_borrowed_range<lazy_split_input_pattern_view<V, P>> =
    borrowed_range<V>;

template<typename R, typename T>
split_view(R&&, T) -> split_view<owning_view<R>, decay_t<T>>;

template<typename V, typename T>
inline constexpr bool enable_borrowed_range<split_view<V, T>> =
    borrowed_range<V>;

template<typename V, typename P>
inline constexpr bool enable_borrowed_range<split_pattern_view<V, P>> =
    borrowed_range<V>;

/* ???????????????????????????????????????????????????????????????
 * transform_view - ?????
 * ???????????????????????????????????????????????????????????????*/

template<typename V, typename F>
    requires input_range<V> && copy_constructible<F> &&
             regular_invocable<F&, range_reference_t<V>>
class transform_view : public view_interface<transform_view<V, F>> {
    V base_;
    F func_;

    template<typename Base>
    struct iterator {
        using base_iterator = iterator_t<Base>;
        using function_type = conditional_t<is_const_v<Base>, const F, F>;
        using iterator_category = typename iterator_traits<base_iterator>::iterator_category;
        using iterator_concept = iterator_category;
        using value_type = remove_cvref_t<decltype(std::invoke(
            declval<function_type&>(), *declval<base_iterator&>()))>;
        using difference_type = range_difference_t<Base>;
        using pointer = void;
        using reference = decltype(std::invoke(
            declval<function_type&>(), *declval<base_iterator&>()));

        base_iterator current_{};
        function_type* function_ = nullptr;

        constexpr iterator() = default;
        constexpr iterator(base_iterator current, function_type* function)
            : current_(std::move(current)), function_(function) {}

        constexpr decltype(auto) operator*() const {
            return std::invoke(*function_, *current_);
        }
        constexpr iterator& operator++() { ++current_; return *this; }
        constexpr iterator operator++(int) { auto copy = *this; ++*this; return copy; }

        constexpr iterator& operator--()
            requires bidirectional_iterator<base_iterator> {
            --current_;
            return *this;
        }
        constexpr iterator operator--(int)
            requires bidirectional_iterator<base_iterator> {
            auto copy = *this;
            --*this;
            return copy;
        }

        constexpr iterator& operator+=(difference_type offset)
            requires random_access_iterator<base_iterator> {
            current_ += offset;
            return *this;
        }
        constexpr iterator& operator-=(difference_type offset)
            requires random_access_iterator<base_iterator> {
            current_ -= offset;
            return *this;
        }
        constexpr decltype(auto) operator[](difference_type offset) const
            requires random_access_iterator<base_iterator> {
            return std::invoke(*function_, current_[offset]);
        }

        template<typename Other>
        friend constexpr bool operator==(const iterator& left,
                                         const iterator<Other>& right) {
            return left.current_ == right.current_;
        }
        template<typename Other>
        friend constexpr bool operator!=(const iterator& left,
                                         const iterator<Other>& right) {
            return !(left == right);
        }
        friend constexpr iterator operator+(iterator value, difference_type offset)
            requires random_access_iterator<base_iterator> {
            value += offset;
            return value;
        }
        friend constexpr iterator operator+(difference_type offset, iterator value)
            requires random_access_iterator<base_iterator> {
            value += offset;
            return value;
        }
        friend constexpr iterator operator-(iterator value, difference_type offset)
            requires random_access_iterator<base_iterator> {
            value -= offset;
            return value;
        }
        friend constexpr difference_type operator-(const iterator& left,
                                                   const iterator& right)
            requires random_access_iterator<base_iterator> {
            return left.current_ - right.current_;
        }
    };

    template<typename Base>
    struct sentinel {
        using base_sentinel = sentinel_t<Base>;
        base_sentinel end_{};

        constexpr sentinel() = default;
        constexpr explicit sentinel(base_sentinel end) : end_(std::move(end)) {}

        friend constexpr bool operator==(const iterator<Base>& value,
                                         const sentinel& bound) {
            return value.current_ == bound.end_;
        }
        friend constexpr bool operator==(const sentinel& bound,
                                         const iterator<Base>& value) {
            return value == bound;
        }
        friend constexpr bool operator!=(const iterator<Base>& value,
                                         const sentinel& bound) {
            return !(value == bound);
        }
        friend constexpr bool operator!=(const sentinel& bound,
                                         const iterator<Base>& value) {
            return !(value == bound);
        }
    };

public:
    transform_view() = default;
    constexpr transform_view(V base, F function)
        : base_(std::move(base)), func_(std::move(function)) {}

    constexpr const V& base() const& { return base_; }
    constexpr V&& base() && { return std::move(base_); }

    constexpr auto begin() {
        return iterator<V>(ranges::begin(base_), &func_);
    }
    constexpr auto end() {
        if constexpr (same_as<iterator_t<V>, sentinel_t<V>>) {
            return iterator<V>(ranges::end(base_), &func_);
        } else {
            return sentinel<V>(ranges::end(base_));
        }
    }

    constexpr auto begin() const
        requires range<const V> &&
                 regular_invocable<const F&, range_reference_t<const V>> {
        return iterator<const V>(ranges::begin(std::as_const(base_)), &func_);
    }
    constexpr auto end() const
        requires range<const V> &&
                 regular_invocable<const F&, range_reference_t<const V>> {
        if constexpr (same_as<iterator_t<const V>, sentinel_t<const V>>) {
            return iterator<const V>(
                ranges::end(std::as_const(base_)), &func_);
        } else {
            return sentinel<const V>(ranges::end(std::as_const(base_)));
        }
    }

    constexpr auto size() requires sized_range<V> {
        return ranges::size(base_);
    }
    constexpr auto size() const requires sized_range<const V> {
        return ranges::size(std::as_const(base_));
    }
#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_RESERVE_HINT)
    constexpr auto reserve_hint() requires approximately_sized_range<V> {
        return ranges::reserve_hint(base_);
    }
    constexpr auto reserve_hint() const
        requires approximately_sized_range<const V> {
        return ranges::reserve_hint(std::as_const(base_));
    }
#endif
};

template<typename V, typename F>
transform_view(V, F) -> transform_view<V, F>;

template<typename V, typename F>
inline constexpr bool enable_borrowed_range<transform_view<V, F>> =
    borrowed_range<V>;

/* ═══════════════════════════════════════════════════════════════
 * filter_view - フィルタービュー
 * ═══════════════════════════════════════════════════════════════*/
template<typename V, typename Pred>
    requires input_range<V> && copy_constructible<Pred> &&
             predicate<Pred&, range_reference_t<V>>
class filter_view : public view_interface<filter_view<V, Pred>> {
    V base_;
    Pred pred_;

    template<typename Base>
    struct iterator {
        using base_iterator = iterator_t<Base>;
        using base_sentinel = sentinel_t<Base>;
        using predicate_type = conditional_t<is_const_v<Base>, const Pred, Pred>;
        using iterator_category = typename iterator_traits<base_iterator>::iterator_category;
        using iterator_concept = iterator_category;
        using value_type = range_value_t<Base>;
        using difference_type = range_difference_t<Base>;
        using pointer = typename iterator_traits<base_iterator>::pointer;
        using reference = range_reference_t<Base>;

        base_iterator current_{};
        base_sentinel end_{};
        predicate_type* predicate_ = nullptr;

        constexpr iterator() = default;
        constexpr iterator(base_iterator current, base_sentinel end,
                           predicate_type* predicate)
            : current_(std::move(current)), end_(std::move(end)),
              predicate_(predicate) {
            satisfy();
        }

        constexpr void satisfy() {
            while (current_ != end_ &&
                   !static_cast<bool>((*predicate_)(*current_))) {
                ++current_;
            }
        }

        constexpr reference operator*() const { return *current_; }
        constexpr pointer operator->() const
            requires requires(base_iterator value) { value.operator->(); } {
            return current_.operator->();
        }
        constexpr iterator& operator++() {
            ++current_;
            satisfy();
            return *this;
        }
        constexpr iterator operator++(int) {
            auto copy = *this;
            ++*this;
            return copy;
        }

        friend constexpr bool operator==(const iterator& left,
                                         const iterator& right) {
            return left.current_ == right.current_;
        }
        friend constexpr bool operator!=(const iterator& left,
                                         const iterator& right) {
            return !(left == right);
        }
    };

    template<typename Base>
    struct sentinel {
        using base_sentinel = sentinel_t<Base>;
        base_sentinel end_{};

        constexpr sentinel() = default;
        constexpr explicit sentinel(base_sentinel end) : end_(std::move(end)) {}

        friend constexpr bool operator==(const iterator<Base>& value,
                                         const sentinel& bound) {
            return value.current_ == bound.end_;
        }
        friend constexpr bool operator==(const sentinel& bound,
                                         const iterator<Base>& value) {
            return value == bound;
        }
        friend constexpr bool operator!=(const iterator<Base>& value,
                                         const sentinel& bound) {
            return !(value == bound);
        }
        friend constexpr bool operator!=(const sentinel& bound,
                                         const iterator<Base>& value) {
            return !(value == bound);
        }
    };

public:
    filter_view() = default;
    constexpr filter_view(V base, Pred predicate)
        : base_(std::move(base)), pred_(std::move(predicate)) {}

    constexpr const V& base() const& { return base_; }
    constexpr V&& base() && { return std::move(base_); }

    constexpr auto begin() {
        return iterator<V>(ranges::begin(base_), ranges::end(base_), &pred_);
    }
    constexpr auto end() {
        if constexpr (same_as<iterator_t<V>, sentinel_t<V>>) {
            return iterator<V>(ranges::end(base_), ranges::end(base_), &pred_);
        } else {
            return sentinel<V>(ranges::end(base_));
        }
    }

    constexpr auto begin() const
        requires range<const V> &&
                 predicate<const Pred&, range_reference_t<const V>> {
        return iterator<const V>(
            ranges::begin(std::as_const(base_)),
            ranges::end(std::as_const(base_)), &pred_);
    }
    constexpr auto end() const
        requires range<const V> &&
                 predicate<const Pred&, range_reference_t<const V>> {
        if constexpr (same_as<iterator_t<const V>, sentinel_t<const V>>) {
            return iterator<const V>(
                ranges::end(std::as_const(base_)),
                ranges::end(std::as_const(base_)), &pred_);
        } else {
            return sentinel<const V>(ranges::end(std::as_const(base_)));
        }
    }
};

template<typename V, typename Pred>
filter_view(V, Pred) -> filter_view<V, Pred>;

template<typename V, typename Pred>
inline constexpr bool enable_borrowed_range<filter_view<V, Pred>> =
    borrowed_range<V>;

template<typename V, typename Pred>
    requires input_range<V> && copy_constructible<Pred> &&
             predicate<Pred&, range_reference_t<V>>
class take_while_view : public view_interface<take_while_view<V, Pred>> {
    V base_;
    Pred pred_;

    template<typename Base>
    struct iterator {
        using base_iterator = iterator_t<Base>;
        using base_sentinel = sentinel_t<Base>;
        using predicate_type = conditional_t<is_const_v<Base>, const Pred, Pred>;
        using iterator_category = input_iterator_tag;
        using iterator_concept = iterator_category;
        using value_type = iter_value_t<base_iterator>;
        using difference_type = range_difference_t<Base>;
        using pointer = typename iterator_traits<base_iterator>::pointer;
        using reference = range_reference_t<Base>;

        base_iterator current_{};
        base_sentinel end_{};
        predicate_type* predicate_ = nullptr;
        bool done_ = false;

        constexpr iterator() = default;
        constexpr iterator(base_iterator current, base_sentinel end,
                           predicate_type* predicate)
            : current_(std::move(current)), end_(std::move(end)),
              predicate_(predicate) {
            satisfy();
        }

        constexpr void satisfy() {
            done_ = current_ == end_;
            if (!done_)
                done_ = !static_cast<bool>((*predicate_)(*current_));
        }

        constexpr reference operator*() const { return *current_; }
        constexpr pointer operator->() const
            requires requires(const base_iterator& value) {
                value.operator->();
            } {
            return current_.operator->();
        }
        constexpr iterator& operator++() {
            if (!done_) {
                ++current_;
                satisfy();
            }
            return *this;
        }
        constexpr iterator operator++(int) {
            auto copy = *this;
            ++*this;
            return copy;
        }

        friend constexpr bool operator==(const iterator& left,
                                         const iterator& right) {
            return (left.done_ && right.done_) ||
                   left.current_ == right.current_;
        }
        friend constexpr bool operator!=(const iterator& left,
                                         const iterator& right) {
            return !(left == right);
        }
    };

    template<typename Base>
    struct sentinel {
        using base_sentinel = sentinel_t<Base>;
        base_sentinel end_{};

        constexpr sentinel() = default;
        constexpr explicit sentinel(base_sentinel end) : end_(std::move(end)) {}

        friend constexpr bool operator==(const iterator<Base>& value,
                                         const sentinel& bound) {
            return value.done_ || value.current_ == bound.end_;
        }
        friend constexpr bool operator==(const sentinel& bound,
                                         const iterator<Base>& value) {
            return value == bound;
        }
        friend constexpr bool operator!=(const iterator<Base>& value,
                                         const sentinel& bound) {
            return !(value == bound);
        }
        friend constexpr bool operator!=(const sentinel& bound,
                                         const iterator<Base>& value) {
            return !(value == bound);
        }
    };

public:
    take_while_view() = default;
    constexpr take_while_view(V base, Pred predicate)
        : base_(std::move(base)), pred_(std::move(predicate)) {}

    constexpr const V& base() const& { return base_; }
    constexpr V&& base() && { return std::move(base_); }

    constexpr auto begin() {
        return iterator<V>(ranges::begin(base_), ranges::end(base_), &pred_);
    }
    constexpr auto end() {
        if constexpr (same_as<iterator_t<V>, sentinel_t<V>>) {
            return iterator<V>(ranges::end(base_), ranges::end(base_), &pred_);
        } else {
            return sentinel<V>(ranges::end(base_));
        }
    }

    constexpr auto begin() const
        requires range<const V> &&
                 predicate<const Pred&, range_reference_t<const V>> {
        return iterator<const V>(ranges::begin(std::as_const(base_)),
                                 ranges::end(std::as_const(base_)), &pred_);
    }
    constexpr auto end() const
        requires range<const V> &&
                 predicate<const Pred&, range_reference_t<const V>> {
        if constexpr (same_as<iterator_t<const V>, sentinel_t<const V>>) {
            return iterator<const V>(
                ranges::end(std::as_const(base_)),
                ranges::end(std::as_const(base_)), &pred_);
        } else {
            return sentinel<const V>(ranges::end(std::as_const(base_)));
        }
    }
};

template<typename V, typename Pred>
take_while_view(V, Pred) -> take_while_view<V, Pred>;

template<typename V, typename Pred>
inline constexpr bool enable_borrowed_range<take_while_view<V, Pred>> =
    borrowed_range<V>;

template<typename V, typename Pred>
    requires input_range<V> && copy_constructible<Pred> &&
             predicate<Pred&, range_reference_t<V>>
class drop_while_view : public view_interface<drop_while_view<V, Pred>> {
    V base_;
    Pred pred_;

public:
    drop_while_view() = default;
    constexpr drop_while_view(V base, Pred predicate)
        : base_(std::move(base)), pred_(std::move(predicate)) {}

    constexpr const V& base() const& { return base_; }
    constexpr V&& base() && { return std::move(base_); }

    constexpr auto begin() {
        auto it = ranges::begin(base_);
        auto e = ranges::end(base_);
        while (it != e && static_cast<bool>(pred_(*it))) ++it;
        return it;
    }

    constexpr auto end() { return ranges::end(base_); }

    constexpr auto begin() const
        requires range<const V> &&
                 predicate<const Pred&, range_reference_t<const V>> {
        auto it = ranges::begin(std::as_const(base_));
        auto e = ranges::end(std::as_const(base_));
        while (it != e && static_cast<bool>(pred_(*it))) ++it;
        return it;
    }

    constexpr auto end() const
        requires range<const V> &&
                 predicate<const Pred&, range_reference_t<const V>> {
        return ranges::end(std::as_const(base_));
    }
};

template<typename V, typename Pred>
drop_while_view(V, Pred) -> drop_while_view<V, Pred>;

template<typename V, typename Pred>
inline constexpr bool enable_borrowed_range<drop_while_view<V, Pred>> =
    borrowed_range<V>;

template<typename V>
    requires input_range<V>
class common_view : public view_interface<common_view<V>> {
    template<typename Base>
    struct iterator {
        using base_iterator = iterator_t<Base>;
        using base_sentinel = sentinel_t<Base>;
        using iterator_category = input_iterator_tag;
        using iterator_concept = iterator_category;
        using value_type = iter_value_t<base_iterator>;
        using difference_type = iter_difference_t<base_iterator>;
        using pointer = typename iterator_traits<base_iterator>::pointer;
        using reference = iter_reference_t<base_iterator>;
        base_iterator current_{};
        base_sentinel end_{};
        bool done_ = true;
        constexpr iterator() = default;
        constexpr iterator(base_iterator current, base_sentinel end, bool done)
            : current_(std::move(current)), end_(std::move(end)), done_(done) {
            if (!done_) done_ = current_ == end_;
        }
        constexpr reference operator*() const { return *current_; }
        constexpr pointer operator->() const
            requires requires(const base_iterator& value) { value.operator->(); } {
            return current_.operator->();
        }
        constexpr iterator& operator++() {
            if (!done_) { ++current_; done_ = current_ == end_; }
            return *this;
        }
        constexpr iterator operator++(int) { auto copy = *this; ++*this; return copy; }
        friend constexpr bool operator==(const iterator& left, const iterator& right) {
            return (left.done_ && right.done_) ||
                   (!left.done_ && !right.done_ && left.current_ == right.current_);
        }
        friend constexpr bool operator!=(const iterator& left, const iterator& right) {
            return !(left == right);
        }
    };
    V base_;
public:
    common_view() = default;
    constexpr explicit common_view(V base) : base_(std::move(base)) {}
    constexpr const V& base() const& noexcept { return base_; }
    constexpr V&& base() && noexcept { return std::move(base_); }
    constexpr auto begin() {
        return iterator<V>(ranges::begin(base_), ranges::end(base_), false);
    }
    constexpr auto end() {
        return iterator<V>(ranges::begin(base_), ranges::end(base_), true);
    }
    constexpr auto begin() const requires input_range<const V> {
        return iterator<const V>(ranges::begin(std::as_const(base_)),
                                 ranges::end(std::as_const(base_)), false);
    }
    constexpr auto end() const requires input_range<const V> {
        return iterator<const V>(ranges::begin(std::as_const(base_)),
                                 ranges::end(std::as_const(base_)), true);
    }
    constexpr auto size() requires sized_range<V> { return ranges::size(base_); }
    constexpr auto size() const requires sized_range<const V> {
        return ranges::size(std::as_const(base_));
    }
#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_RESERVE_HINT)
    constexpr auto reserve_hint() requires approximately_sized_range<V> {
        return ranges::reserve_hint(base_);
    }
    constexpr auto reserve_hint() const
        requires approximately_sized_range<const V> {
        return ranges::reserve_hint(std::as_const(base_));
    }
#endif
};

template<typename R>
common_view(R&&) -> common_view<owning_view<R>>;

template<typename V>
inline constexpr bool enable_borrowed_range<common_view<V>> = borrowed_range<V>;

/* ???????????????????????????????????????????????????????????????
 * take_view - ??N????
 * ???????????????????????????????????????????????????????????????*/

template<typename V>
    requires input_range<V>
class take_view : public view_interface<take_view<V>> {
    V base_;
    range_difference_t<V> count_;

    template<typename Base>
    struct iterator {
        using base_iterator = iterator_t<Base>;
        using base_sentinel = sentinel_t<Base>;
        /* The count-aware cursor currently exposes only the input operations
         * it implements.  Do not inherit a stronger base category until the
         * random-access arithmetic also clamps the take boundary. */
        using iterator_category = input_iterator_tag;
        using iterator_concept = iterator_category;
        using value_type = iter_value_t<base_iterator>;
        using difference_type = range_difference_t<Base>;
        using pointer = typename iterator_traits<base_iterator>::pointer;
        using reference = range_reference_t<Base>;

        base_iterator current_{};
        base_sentinel end_{};
        difference_type remaining_{};

        constexpr iterator() = default;
        constexpr iterator(base_iterator current, base_sentinel end,
                           difference_type remaining)
            : current_(std::move(current)), end_(std::move(end)),
              remaining_(remaining) {}

        constexpr reference operator*() const { return *current_; }
        constexpr pointer operator->() const
            requires requires(const base_iterator& value) { value.operator->(); } {
            return current_.operator->();
        }
        constexpr iterator& operator++() {
            if (remaining_ > 0 && current_ != end_) {
                ++current_;
                --remaining_;
            }
            return *this;
        }
        constexpr iterator operator++(int) {
            auto copy = *this;
            ++*this;
            return copy;
        }

        friend constexpr bool operator==(const iterator& left,
                                         const iterator& right) {
            return (left.remaining_ <= 0 && right.remaining_ <= 0) ||
                   left.current_ == right.current_;
        }
        friend constexpr bool operator!=(const iterator& left,
                                         const iterator& right) {
            return !(left == right);
        }
    };

    template<typename Base>
    struct sentinel {
        using base_sentinel = sentinel_t<Base>;
        base_sentinel end_{};

        constexpr sentinel() = default;
        constexpr explicit sentinel(base_sentinel end) : end_(std::move(end)) {}

        friend constexpr bool operator==(const iterator<Base>& value,
                                         const sentinel& bound) {
            return value.remaining_ <= 0 || value.current_ == bound.end_;
        }
        friend constexpr bool operator==(const sentinel& bound,
                                         const iterator<Base>& value) {
            return value == bound;
        }
        friend constexpr bool operator!=(const iterator<Base>& value,
                                         const sentinel& bound) {
            return !(value == bound);
        }
        friend constexpr bool operator!=(const sentinel& bound,
                                         const iterator<Base>& value) {
            return !(value == bound);
        }
    };

public:
    take_view() = default;
    constexpr take_view(V base, range_difference_t<V> count)
        : base_(std::move(base)), count_(count) {}

    constexpr const V& base() const& { return base_; }
    constexpr V&& base() && { return std::move(base_); }

    constexpr auto begin() {
        return iterator<V>(ranges::begin(base_), ranges::end(base_), count_);
    }

    constexpr auto end() {
        if constexpr (same_as<iterator_t<V>, sentinel_t<V>>) {
            return iterator<V>(ranges::end(base_), ranges::end(base_), 0);
        } else {
            return sentinel<V>(ranges::end(base_));
        }
    }

    constexpr auto begin() const
        requires input_range<const V> {
        return iterator<const V>(ranges::begin(std::as_const(base_)),
                                 ranges::end(std::as_const(base_)), count_);
    }

    constexpr auto end() const
        requires input_range<const V> {
        if constexpr (same_as<iterator_t<const V>, sentinel_t<const V>>) {
            return iterator<const V>(
                ranges::end(std::as_const(base_)),
                ranges::end(std::as_const(base_)), 0);
        } else {
            return sentinel<const V>(ranges::end(std::as_const(base_)));
        }
    }

    constexpr auto size() requires sized_range<V> {
        using size_type = decltype(ranges::size(base_));
        auto s = ranges::size(base_);
        /* views::take treats a non-positive count as an empty prefix.  Do
         * not cast a negative signed count to the unsigned range size type;
         * that would publish a near-maximum size for an empty view. */
        if (count_ <= 0) return static_cast<size_type>(0);
        const size_type requested = static_cast<size_type>(count_);
        return s < requested ? s : requested;
    }

    constexpr auto size() const requires sized_range<const V> {
        using size_type = decltype(ranges::size(std::as_const(base_)));
        auto s = ranges::size(std::as_const(base_));
        if (count_ <= 0) return static_cast<size_type>(0);
        const size_type requested = static_cast<size_type>(count_);
        return s < requested ? s : requested;
    }
#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_RESERVE_HINT)
    constexpr auto reserve_hint() {
        using difference_type = range_difference_t<V>;
        if constexpr (approximately_sized_range<V>) {
            const difference_type hint = static_cast<difference_type>(
                ranges::reserve_hint(base_));
            return static_cast<make_unsigned_t<difference_type>>(
                hint < count_ ? hint : count_);
        }
        return static_cast<make_unsigned_t<difference_type>>(count_);
    }
    constexpr auto reserve_hint() const {
        if constexpr (approximately_sized_range<const V>) {
            using difference_type = range_difference_t<const V>;
            const difference_type hint = static_cast<difference_type>(
                ranges::reserve_hint(std::as_const(base_)));
            const difference_type count =
                static_cast<difference_type>(count_);
            return static_cast<make_unsigned_t<difference_type>>(
                hint < count ? hint : count);
        } else {
            using difference_type = range_difference_t<V>;
            return static_cast<make_unsigned_t<difference_type>>(count_);
        }
    }
#endif
};

template<typename R>
take_view(R&&, range_difference_t<R>) -> take_view<owning_view<R>>;

template<typename V>
inline constexpr bool enable_borrowed_range<take_view<V>> = borrowed_range<V>;

/* ???????????????????????????????????????????????????????????????
 * drop_view - ??N??????
 * ???????????????????????????????????????????????????????????????*/

template<typename V>
    requires input_range<V>
class drop_view : public view_interface<drop_view<V>> {
    V base_;
    range_difference_t<V> count_;

public:
    drop_view() = default;
    constexpr drop_view(V base, range_difference_t<V> count)
        : base_(std::move(base)), count_(count) {}

    constexpr const V& base() const& { return base_; }
    constexpr V&& base() && { return std::move(base_); }

    constexpr auto begin() {
        auto it = ranges::begin(base_);
        auto e = ranges::end(base_);
        for (range_difference_t<V> i = 0; i < count_ && it != e; ++i, ++it) {}
        return it;
    }

    constexpr auto end() { return ranges::end(base_); }

    constexpr auto begin() const
        requires input_range<const V> {
        auto it = ranges::begin(std::as_const(base_));
        auto e = ranges::end(std::as_const(base_));
        for (range_difference_t<const V> i = 0;
             i < count_ && it != e; ++i, ++it) {}
        return it;
    }

    constexpr auto end() const
        requires input_range<const V> {
        return ranges::end(std::as_const(base_));
    }

    constexpr auto size() requires sized_range<V> {
        using size_type = decltype(ranges::size(base_));
        auto s = ranges::size(base_);
        if (count_ <= 0) return s;
        const size_type requested = static_cast<size_type>(count_);
        return s < requested ? static_cast<size_type>(0) : s - requested;
    }

    constexpr auto size() const requires sized_range<const V> {
        using size_type = decltype(ranges::size(std::as_const(base_)));
        auto s = ranges::size(std::as_const(base_));
        if (count_ <= 0) return s;
        const size_type requested = static_cast<size_type>(count_);
        return s < requested ? static_cast<size_type>(0) : s - requested;
    }
#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_RESERVE_HINT)
    constexpr auto reserve_hint() requires approximately_sized_range<V> {
        const auto hint = static_cast<range_difference_t<V>>(
            ranges::reserve_hint(base_));
        using size_type = make_unsigned_t<range_difference_t<V>>;
        return static_cast<size_type>(
            hint < count_ ? 0 : hint - count_);
    }
    constexpr auto reserve_hint() const
        requires approximately_sized_range<const V> {
        const auto hint = static_cast<range_difference_t<const V>>(
            ranges::reserve_hint(std::as_const(base_)));
        const auto count = static_cast<range_difference_t<const V>>(count_);
        using size_type = make_unsigned_t<range_difference_t<const V>>;
        return static_cast<size_type>(hint < count ? 0 : hint - count);
    }
#endif
};

template<typename R>
drop_view(R&&, range_difference_t<R>) -> drop_view<owning_view<R>>;

template<typename V>
inline constexpr bool enable_borrowed_range<drop_view<V>> = borrowed_range<V>;

/* ???????????????????????????????????????????????????????????????
 * reverse_view - ?????
 * ???????????????????????????????????????????????????????????????*/

template<typename V>
    requires bidirectional_range<V> && common_range<V>
class reverse_view : public view_interface<reverse_view<V>> {
    V base_;

public:
    reverse_view() = default;
    constexpr explicit reverse_view(V base) : base_(std::move(base)) {}

    constexpr const V& base() const& { return base_; }
    constexpr V&& base() && { return std::move(base_); }

    constexpr auto begin() {
        return make_reverse_iterator(ranges::end(base_));
    }

    constexpr auto end() {
        return make_reverse_iterator(ranges::begin(base_));
    }

    constexpr auto begin() const
        requires bidirectional_range<const V> && common_range<const V> {
        return make_reverse_iterator(ranges::end(std::as_const(base_)));
    }

    constexpr auto end() const
        requires bidirectional_range<const V> && common_range<const V> {
        return make_reverse_iterator(ranges::begin(std::as_const(base_)));
    }
#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_RESERVE_HINT)
    constexpr auto reserve_hint() requires approximately_sized_range<V> {
        return ranges::reserve_hint(base_);
    }
    constexpr auto reserve_hint() const
        requires approximately_sized_range<const V> {
        return ranges::reserve_hint(std::as_const(base_));
    }
#endif
};

template<typename R>
reverse_view(R&&) -> reverse_view<owning_view<R>>;

template<typename V>
inline constexpr bool enable_borrowed_range<reverse_view<V>> = borrowed_range<V>;

#if __cplusplus > 202002L
/* ???????????????????????????????????????????????????????????????
 * as_const_view - const??????????????
 * ???????????????????????????????????????????????????????????????*/

template<typename R>
concept as_const_simple_view =
    view<R> && range<const R> &&
    same_as<iterator_t<R>, iterator_t<const R>> &&
    same_as<sentinel_t<R>, sentinel_t<const R>>;

template<typename V>
    requires view<V> && input_range<V>
class as_const_view : public view_interface<as_const_view<V>> {
    V base_;

public:
    as_const_view() requires default_initializable<V> = default;
    constexpr explicit as_const_view(V base) : base_(std::move(base)) {}

    constexpr V base() const& requires copy_constructible<V> { return base_; }
    constexpr V base() && { return std::move(base_); }

    constexpr auto begin() requires (!as_const_simple_view<V>) {
        return ranges::cbegin(base_);
    }

    constexpr auto end() requires (!as_const_simple_view<V>) {
        return ranges::cend(base_);
    }

    constexpr auto begin() const requires range<const V> {
        return ranges::cbegin(base_);
    }

    constexpr auto end() const requires range<const V> {
        return ranges::cend(base_);
    }

    constexpr auto size() requires sized_range<V> {
        return ranges::size(base_);
    }

    constexpr auto size() const requires sized_range<const V> {
        return ranges::size(base_);
    }
#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_RESERVE_HINT)
    constexpr auto reserve_hint() requires approximately_sized_range<V> {
        return ranges::reserve_hint(base_);
    }
    constexpr auto reserve_hint() const
        requires approximately_sized_range<const V> {
        return ranges::reserve_hint(base_);
    }
#endif
};

template<typename R>
as_const_view(R&&) -> as_const_view<views::all_t<R>>;

template<typename V>
inline constexpr bool enable_borrowed_range<as_const_view<V>> =
    borrowed_range<V>;
#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_AS_INPUT)
template<typename R>
concept as_input_simple_view =
    view<R> && range<const R> &&
    same_as<iterator_t<R>, iterator_t<const R>> &&
    same_as<sentinel_t<R>, sentinel_t<const R>>;

template<bool Const, typename R>
using as_input_maybe_const_t = conditional_t<Const, const R, R>;

template<typename V>
    requires view<V> && input_range<V>
class as_input_view : public view_interface<as_input_view<V>> {
    V base_{};

public:
    template<bool Const>
    class iterator {
        using Base = as_input_maybe_const_t<Const, V>;
        iterator_t<Base> current_;

        friend class as_input_view;
        template<bool>
        friend class iterator;

        constexpr explicit iterator(iterator_t<Base> current)
            : current_(std::move(current)) {}

    public:
        using difference_type = range_difference_t<Base>;
        using value_type = range_value_t<Base>;
        using iterator_concept = input_iterator_tag;

        constexpr iterator()
            requires default_initializable<iterator_t<Base>> = default;
        iterator(iterator&&) = default;
        iterator& operator=(iterator&&) = default;

        constexpr iterator(iterator<!Const> other)
            requires Const &&
                     convertible_to<iterator_t<V>, iterator_t<Base>>
            : current_(std::move(other.current_)) {}

        constexpr iterator_t<Base> base() && {
            return std::move(current_);
        }
        constexpr const iterator_t<Base>& base() const& noexcept {
            return current_;
        }

        constexpr decltype(auto) operator*() const { return *current_; }

        constexpr iterator& operator++() {
            ++current_;
            return *this;
        }
        constexpr void operator++(int) { ++*this; }

        friend constexpr bool operator==(const iterator& current,
                                         const sentinel_t<Base>& end) {
            return current.current_ == end;
        }

        friend constexpr difference_type operator-(
            const sentinel_t<Base>& end, const iterator& current)
            requires sized_sentinel_for<sentinel_t<Base>, iterator_t<Base>> {
            return end - current.current_;
        }

        friend constexpr difference_type operator-(
            const iterator& current, const sentinel_t<Base>& end)
            requires sized_sentinel_for<sentinel_t<Base>, iterator_t<Base>> {
            return current.current_ - end;
        }

        friend constexpr range_rvalue_reference_t<Base> iter_move(
            const iterator& current)
            noexcept(noexcept(ranges::iter_move(current.current_))) {
            return ranges::iter_move(current.current_);
        }

        friend constexpr void iter_swap(const iterator& left,
                                        const iterator& right)
            noexcept(noexcept(ranges::iter_swap(left.current_,
                                                right.current_)))
            requires indirectly_swappable<iterator_t<Base>> {
            ranges::iter_swap(left.current_, right.current_);
        }
    };

    constexpr as_input_view()
        requires default_initializable<V> = default;
    constexpr explicit as_input_view(V base) : base_(std::move(base)) {}

    constexpr V base() const& requires copy_constructible<V> {
        return base_;
    }
    constexpr V base() && { return std::move(base_); }

    constexpr auto begin()
        requires (!as_input_simple_view<V>) {
        return iterator<false>(ranges::begin(base_));
    }
    constexpr auto begin() const requires range<const V> {
        return iterator<true>(ranges::begin(base_));
    }

    constexpr auto end()
        requires (!as_input_simple_view<V>) {
        return ranges::end(base_);
    }
    constexpr auto end() const requires range<const V> {
        return ranges::end(base_);
    }

    constexpr auto size() requires sized_range<V> {
        return ranges::size(base_);
    }
    constexpr auto size() const requires sized_range<const V> {
        return ranges::size(std::as_const(base_));
    }

#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_RESERVE_HINT)
    constexpr auto reserve_hint() requires approximately_sized_range<V> {
        return ranges::reserve_hint(base_);
    }
    constexpr auto reserve_hint() const
        requires approximately_sized_range<const V> {
        return ranges::reserve_hint(std::as_const(base_));
    }
#endif
};
#endif

/* ???????????????????????????????????????????????????????????????
 * zip_view - ???????????????
 * ???????????????????????????????????????????????????????????????*/

template<typename R>
concept zip_simple_view = view<R> && range<const R> &&
    same_as<iterator_t<R>, iterator_t<const R>> &&
    same_as<sentinel_t<R>, sentinel_t<const R>>;

template<bool Const, typename R>
using zip_maybe_const_t = conditional_t<Const, const R, R>;

template<bool Const, typename... Views>
concept zip_all_forward =
    (forward_range<zip_maybe_const_t<Const, Views>> && ...);

template<bool Const, typename... Views>
concept zip_all_bidirectional =
    (bidirectional_range<zip_maybe_const_t<Const, Views>> && ...);

template<bool Const, typename... Views>
concept zip_all_random_access =
    (random_access_range<zip_maybe_const_t<Const, Views>> && ...);

template<typename... Views>
concept zip_is_common =
    (sizeof...(Views) == 1u && (common_range<Views> && ...)) ||
    (!(bidirectional_range<Views> && ...) && (common_range<Views> && ...)) ||
    ((random_access_range<Views> && ...) && (sized_range<Views> && ...));

template<bool Enabled>
struct zip_iterator_category_base {};

template<>
struct zip_iterator_category_base<true> {
    using iterator_category = input_iterator_tag;
};

template<typename... Views>
    requires (sizeof...(Views) > 0u) && (view<Views> && ...) &&
             (input_range<Views> && ...)
class zip_view : public view_interface<zip_view<Views...>> {
    tuple<Views...> views_;

    template<bool Const>
    class iterator;

    template<bool Const>
    class sentinel;

    template<size_t Index, bool Const>
    using base_type = tuple_element_t<Index, tuple<
        zip_maybe_const_t<Const, Views>...>>;

    template<bool Const>
    class iterator : public zip_iterator_category_base<
                         zip_all_forward<Const, Views...>> {
    public:
        using difference_type = common_type_t<
            range_difference_t<zip_maybe_const_t<Const, Views>>...>;

    private:
        using iterator_tuple = tuple<
            iterator_t<zip_maybe_const_t<Const, Views>>...>;

        iterator_tuple current_;

        template<size_t... Indices>
        constexpr auto dereference(index_sequence<Indices...>) const {
            return tuple<range_reference_t<base_type<Indices, Const>>...>(
                *get<Indices>(current_)...);
        }

        template<size_t... Indices>
        constexpr void increment(index_sequence<Indices...>) {
            (++get<Indices>(current_), ...);
        }

        template<size_t... Indices>
        constexpr void decrement(index_sequence<Indices...>) {
            (--get<Indices>(current_), ...);
        }

        template<size_t... Indices>
        constexpr void advance(difference_type offset,
                               index_sequence<Indices...>) {
            ((get<Indices>(current_) += static_cast<iter_difference_t<
                  iterator_t<base_type<Indices, Const>>>>(offset)), ...);
        }

        template<size_t... Indices>
        constexpr void retreat(difference_type offset,
                               index_sequence<Indices...>) {
            ((get<Indices>(current_) -= static_cast<iter_difference_t<
                  iterator_t<base_type<Indices, Const>>>>(offset)), ...);
        }

        template<size_t... Indices>
        constexpr auto subscript(difference_type offset,
                                 index_sequence<Indices...>) const {
            return tuple<range_reference_t<base_type<Indices, Const>>...>(
                get<Indices>(current_)[static_cast<iter_difference_t<
                    iterator_t<base_type<Indices, Const>>>>(offset)]...);
        }

        template<size_t... Indices>
        static constexpr bool equal_any(const iterator& left,
                                        const iterator& right,
                                        index_sequence<Indices...>) {
            return ((get<Indices>(left.current_) ==
                     get<Indices>(right.current_)) || ...);
        }

        template<size_t... Indices>
        static constexpr auto iter_move_tuple(
            const iterator& value, index_sequence<Indices...>)
            noexcept((noexcept(ranges::iter_move(
                          get<Indices>(value.current_))) && ...) &&
                     (is_nothrow_move_constructible_v<
                          iter_rvalue_reference_t<iterator_t<
                              base_type<Indices, Const>>>> && ...)) {
            return tuple<iter_rvalue_reference_t<iterator_t<
                base_type<Indices, Const>>>...>(
                    ranges::iter_move(get<Indices>(value.current_))...);
        }

        template<size_t... Indices>
        static constexpr void iter_swap_tuple(
            const iterator& left, const iterator& right,
            index_sequence<Indices...>)
            noexcept((noexcept(ranges::iter_swap(
                get<Indices>(left.current_),
                get<Indices>(right.current_))) && ...)) {
            (ranges::iter_swap(get<Indices>(left.current_),
                               get<Indices>(right.current_)), ...);
        }

        using unsigned_difference_type = make_unsigned_t<difference_type>;

        static constexpr unsigned_difference_type magnitude(
            difference_type value) {
            return value < 0
                       ? unsigned_difference_type(0) -
                             static_cast<unsigned_difference_type>(value)
                       : static_cast<unsigned_difference_type>(value);
        }

        static constexpr difference_type closer_distance(
            difference_type left, difference_type right) {
            return magnitude(right) < magnitude(left) ? right : left;
        }

        template<size_t... Indices>
        static constexpr difference_type iterator_distance(
            const iterator& left, const iterator& right,
            index_sequence<Indices...>) {
            difference_type result = static_cast<difference_type>(
                get<0>(left.current_) - get<0>(right.current_));
            ((result = closer_distance(
                  result, static_cast<difference_type>(
                              get<Indices + 1u>(left.current_) -
                              get<Indices + 1u>(right.current_)))), ...);
            return result;
        }

        template<bool>
        friend class iterator;
        template<bool>
        friend class sentinel;

    public:
        using iterator_concept = conditional_t<
            zip_all_random_access<Const, Views...>, random_access_iterator_tag,
            conditional_t<
                zip_all_bidirectional<Const, Views...>,
                bidirectional_iterator_tag,
                conditional_t<zip_all_forward<Const, Views...>,
                              forward_iterator_tag, input_iterator_tag>>>;
        using value_type = tuple<
            range_value_t<zip_maybe_const_t<Const, Views>>...>;
        using reference = tuple<
            range_reference_t<zip_maybe_const_t<Const, Views>>...>;
        using pointer = void;

        constexpr iterator() = default;
        constexpr explicit iterator(iterator_tuple current)
            : current_(std::move(current)) {}

        template<bool OtherConst>
        constexpr iterator(iterator<OtherConst> other)
            requires Const && (!OtherConst) &&
                     (convertible_to<iterator_t<Views>,
                                     iterator_t<const Views>> && ...)
            : current_(std::move(other.current_)) {}

        constexpr auto operator*() const {
            return dereference(make_index_sequence<sizeof...(Views)>{});
        }

        constexpr iterator& operator++() {
            increment(make_index_sequence<sizeof...(Views)>{});
            return *this;
        }

        constexpr void operator++(int) { ++*this; }

        constexpr iterator operator++(int)
            requires zip_all_forward<Const, Views...> {
            auto copy = *this;
            ++*this;
            return copy;
        }

        constexpr iterator& operator--()
            requires zip_all_bidirectional<Const, Views...> {
            decrement(make_index_sequence<sizeof...(Views)>{});
            return *this;
        }

        constexpr iterator operator--(int)
            requires zip_all_bidirectional<Const, Views...> {
            auto copy = *this;
            --*this;
            return copy;
        }

        constexpr iterator& operator+=(difference_type offset)
            requires zip_all_random_access<Const, Views...> {
            advance(offset, make_index_sequence<sizeof...(Views)>{});
            return *this;
        }

        constexpr iterator& operator-=(difference_type offset)
            requires zip_all_random_access<Const, Views...> {
            retreat(offset, make_index_sequence<sizeof...(Views)>{});
            return *this;
        }

        constexpr auto operator[](difference_type offset) const
            requires zip_all_random_access<Const, Views...> {
            return subscript(offset, make_index_sequence<sizeof...(Views)>{});
        }

        friend constexpr bool operator==(const iterator& left,
                                         const iterator& right)
            requires (equality_comparable<iterator_t<
                          zip_maybe_const_t<Const, Views>>> && ...) {
            if constexpr (zip_all_bidirectional<Const, Views...>)
                return left.current_ == right.current_;
            else
                return equal_any(left, right,
                                 make_index_sequence<sizeof...(Views)>{});
        }

        friend constexpr auto operator<=>(const iterator& left,
                                          const iterator& right)
            requires zip_all_random_access<Const, Views...> {
            return left.current_ <=> right.current_;
        }

        friend constexpr iterator operator+(
            const iterator& value, difference_type offset)
            requires zip_all_random_access<Const, Views...> {
            auto result = value;
            result += offset;
            return result;
        }

        friend constexpr iterator operator+(
            difference_type offset, const iterator& value)
            requires zip_all_random_access<Const, Views...> {
            return value + offset;
        }

        friend constexpr iterator operator-(
            const iterator& value, difference_type offset)
            requires zip_all_random_access<Const, Views...> {
            auto result = value;
            result -= offset;
            return result;
        }

        friend constexpr difference_type operator-(
            const iterator& left, const iterator& right)
            requires (sized_sentinel_for<
                          iterator_t<zip_maybe_const_t<Const, Views>>,
                          iterator_t<zip_maybe_const_t<Const, Views>>> && ...) {
            return iterator_distance(
                left, right,
                make_index_sequence<sizeof...(Views) - 1u>{});
        }

        friend constexpr auto iter_move(const iterator& value)
            noexcept(noexcept(iter_move_tuple(
                value, make_index_sequence<sizeof...(Views)>{}))) {
            return iter_move_tuple(
                value, make_index_sequence<sizeof...(Views)>{});
        }

        friend constexpr void iter_swap(const iterator& left,
                                        const iterator& right)
            noexcept(noexcept(iter_swap_tuple(
                left, right, make_index_sequence<sizeof...(Views)>{})))
            requires (indirectly_swappable<iterator_t<
                          zip_maybe_const_t<Const, Views>>> && ...) {
            iter_swap_tuple(left, right,
                            make_index_sequence<sizeof...(Views)>{});
        }
    };

    template<bool Const>
    class sentinel {
        using sentinel_tuple = tuple<
            sentinel_t<zip_maybe_const_t<Const, Views>>...>;
        sentinel_tuple ends_;

        template<bool OtherConst, size_t... Indices>
        static constexpr bool at_end(
            const iterator<OtherConst>& value, const sentinel& bound,
            index_sequence<Indices...>) {
            return ((get<Indices>(value.current_) ==
                     get<Indices>(bound.ends_)) || ...);
        }

        template<bool OtherConst, size_t... Indices>
        static constexpr auto distance_min(
            const iterator<OtherConst>& value, const sentinel& bound,
            index_sequence<Indices...>) {
            using difference_type = common_type_t<
                range_difference_t<zip_maybe_const_t<OtherConst, Views>>...>;
            using unsigned_difference_type = make_unsigned_t<difference_type>;
            const auto magnitude = [](difference_type distance) {
                return distance < 0
                           ? unsigned_difference_type(0) -
                                 static_cast<unsigned_difference_type>(distance)
                           : static_cast<unsigned_difference_type>(distance);
            };
            difference_type result = static_cast<difference_type>(
                get<0>(value.current_) - get<0>(bound.ends_));
            (([&] {
                const difference_type distance = static_cast<difference_type>(
                    get<Indices + 1u>(value.current_) -
                    get<Indices + 1u>(bound.ends_));
                if (magnitude(distance) < magnitude(result)) result = distance;
            }()), ...);
            return result;
        }

        template<bool>
        friend class sentinel;

    public:
        constexpr sentinel() = default;
        constexpr explicit sentinel(sentinel_tuple ends)
            : ends_(std::move(ends)) {}

        template<bool OtherConst>
        constexpr sentinel(sentinel<OtherConst> other)
            requires Const && (!OtherConst) &&
                     (convertible_to<sentinel_t<Views>,
                                     sentinel_t<const Views>> && ...)
            : ends_(std::move(other.ends_)) {}

        template<bool OtherConst>
            requires (sentinel_for<
                          sentinel_t<zip_maybe_const_t<Const, Views>>,
                          iterator_t<zip_maybe_const_t<OtherConst, Views>>> && ...)
        friend constexpr bool operator==(const iterator<OtherConst>& value,
                                         const sentinel& bound) {
            return at_end(value, bound,
                          make_index_sequence<sizeof...(Views)>{});
        }

        template<bool OtherConst>
            requires (sized_sentinel_for<
                          sentinel_t<zip_maybe_const_t<Const, Views>>,
                          iterator_t<zip_maybe_const_t<OtherConst, Views>>> && ...)
        friend constexpr common_type_t<
            range_difference_t<zip_maybe_const_t<OtherConst, Views>>...>
        operator-(const iterator<OtherConst>& value, const sentinel& bound) {
            return distance_min(
                value, bound,
                make_index_sequence<sizeof...(Views) - 1u>{});
        }

        template<bool OtherConst>
            requires (sized_sentinel_for<
                          sentinel_t<zip_maybe_const_t<Const, Views>>,
                          iterator_t<zip_maybe_const_t<OtherConst, Views>>> && ...)
        friend constexpr common_type_t<
            range_difference_t<zip_maybe_const_t<OtherConst, Views>>...>
        operator-(const sentinel& bound, const iterator<OtherConst>& value) {
            return -distance_min(
                value, bound,
                make_index_sequence<sizeof...(Views) - 1u>{});
        }
    };

    template<size_t... Indices>
    constexpr auto begin_impl(index_sequence<Indices...>) {
        return iterator<false>(
            tuple<iterator_t<Views>...>(
                ranges::begin(get<Indices>(views_))...));
    }

    template<size_t... Indices>
    constexpr auto end_tuple_impl(index_sequence<Indices...>) {
        return tuple<iterator_t<Views>...>(
            ranges::end(get<Indices>(views_))...);
    }

    template<size_t... Indices>
    constexpr auto sentinel_impl(index_sequence<Indices...>) {
        return sentinel<false>(
            tuple<sentinel_t<Views>...>(
                ranges::end(get<Indices>(views_))...));
    }

    template<size_t... Indices>
    constexpr auto begin_const_impl(index_sequence<Indices...>) const {
        return iterator<true>(
            tuple<iterator_t<const Views>...>(
                ranges::begin(get<Indices>(views_))...));
    }

    template<size_t... Indices>
    constexpr auto end_const_tuple_impl(index_sequence<Indices...>) const {
        return tuple<iterator_t<const Views>...>(
            ranges::end(get<Indices>(views_))...);
    }

    template<size_t... Indices>
    constexpr auto sentinel_const_impl(index_sequence<Indices...>) const {
        return sentinel<true>(
            tuple<sentinel_t<const Views>...>(
                ranges::end(get<Indices>(views_))...));
    }

    template<size_t... Indices>
    constexpr auto size_impl(index_sequence<Indices...>) {
        using size_type = common_type_t<
            decltype(ranges::size(get<Indices>(views_)))...>;
        size_type result = static_cast<size_type>(ranges::size(get<0>(views_)));
        ((result = static_cast<size_type>(ranges::size(get<Indices>(views_))) <
                       result
                       ? static_cast<size_type>(
                             ranges::size(get<Indices>(views_)))
                       : result), ...);
        return result;
    }

    template<size_t... Indices>
    constexpr auto size_impl(index_sequence<Indices...>) const {
        using size_type = common_type_t<
            decltype(ranges::size(get<Indices>(views_)))...>;
        size_type result = static_cast<size_type>(ranges::size(get<0>(views_)));
        ((result = static_cast<size_type>(ranges::size(get<Indices>(views_))) <
                       result
                       ? static_cast<size_type>(
                             ranges::size(get<Indices>(views_)))
                       : result), ...);
        return result;
    }

public:
    constexpr zip_view()
        requires (default_initializable<Views> && ...) = default;

    constexpr explicit zip_view(Views... views)
        : views_(std::move(views)...) {}

    constexpr auto begin()
        requires (!(zip_simple_view<Views> && ...)) {
        return begin_impl(make_index_sequence<sizeof...(Views)>{});
    }

    constexpr auto begin() const
        requires (range<const Views> && ...) {
        return begin_const_impl(make_index_sequence<sizeof...(Views)>{});
    }

    constexpr auto end()
        requires (!(zip_simple_view<Views> && ...)) {
        if constexpr (!zip_is_common<Views...>) {
            return sentinel_impl(make_index_sequence<sizeof...(Views)>{});
        } else if constexpr ((random_access_range<Views> && ...)) {
            using difference_type = iter_difference_t<iterator<false>>;
            return begin() + static_cast<difference_type>(size());
        } else {
            return iterator<false>(
                end_tuple_impl(make_index_sequence<sizeof...(Views)>{}));
        }
    }

    constexpr auto end() const
        requires (range<const Views> && ...) {
        if constexpr (!zip_is_common<const Views...>) {
            return sentinel_const_impl(make_index_sequence<sizeof...(Views)>{});
        } else if constexpr ((random_access_range<const Views> && ...)) {
            using difference_type = iter_difference_t<iterator<true>>;
            return begin() + static_cast<difference_type>(size());
        } else {
            return iterator<true>(
                end_const_tuple_impl(make_index_sequence<sizeof...(Views)>{}));
        }
    }

    constexpr auto size()
        requires (sized_range<Views> && ...) {
        return size_impl(make_index_sequence<sizeof...(Views)>{});
    }

    constexpr auto size() const
        requires (sized_range<const Views> && ...) {
        return size_impl(make_index_sequence<sizeof...(Views)>{});
    }
};

template<typename... Views>
inline constexpr bool enable_borrowed_range<zip_view<Views...>> =
    (borrowed_range<Views> && ...);

/* ???????????????????????????????????????????????????????????????
 * zip_transform_view - ?????? callable ?????
 * ???????????????????????????????????????????????????????????????*/

template<typename V1, typename V2, typename F>
    requires input_range<V1> && input_range<V2> && copy_constructible<F> &&
             regular_invocable<F&, range_reference_t<V1>, range_reference_t<V2>>
class zip_transform_view
    : public view_interface<zip_transform_view<V1, V2, F>> {
    using I1 = iterator_t<V1>;
    using I2 = iterator_t<V2>;
    using S1 = sentinel_t<V1>;
    using S2 = sentinel_t<V2>;

    template<typename B1, typename B2>
    struct sentinel;

    template<typename B1, typename B2, typename Function>
    struct iterator {
        using I1 = iterator_t<B1>;
        using I2 = iterator_t<B2>;
        I1 first_;
        I2 second_;
        Function* function_;

        using reference = decltype(std::invoke(
            declval<Function&>(), *declval<I1&>(), *declval<I2&>()));
        using value_type = remove_cvref_t<reference>;
        using difference_type = common_type_t<
            iter_difference_t<I1>, iter_difference_t<I2>>;
        using pointer = void;
        using iterator_category = input_iterator_tag;

        constexpr iterator() : first_(), second_(), function_(nullptr) {}
        constexpr iterator(I1 first, I2 second, Function* function)
            : first_(first), second_(second), function_(function) {}

        constexpr decltype(auto) operator*() const {
            return std::invoke(*function_, *first_, *second_);
        }

        constexpr iterator& operator++() {
            ++first_;
            ++second_;
            return *this;
        }

        constexpr iterator operator++(int) {
            auto copy = *this;
            ++*this;
            return copy;
        }

        friend constexpr bool operator==(const iterator& left,
                                         const iterator& right) {
            return left.first_ == right.first_ &&
                   left.second_ == right.second_;
        }

        friend constexpr bool operator!=(const iterator& left,
                                         const iterator& right) {
            return !(left == right);
        }

        template<typename Bound,
                 enable_if_t<is_same_v<Bound, sentinel<B1, B2>>, int> = 0>
        friend constexpr bool operator==(const iterator& value,
                                         const Bound& bound) {
            return value.first_ == bound.first_ ||
                   value.second_ == bound.second_;
        }

        template<typename Bound,
                 enable_if_t<is_same_v<Bound, sentinel<B1, B2>>, int> = 0>
        friend constexpr bool operator==(const Bound& bound,
                                         const iterator& value) {
            return value == bound;
        }

        template<typename Bound,
                 enable_if_t<is_same_v<Bound, sentinel<B1, B2>>, int> = 0>
        friend constexpr bool operator!=(const iterator& value,
                                         const Bound& bound) {
            return !(value == bound);
        }

        template<typename Bound,
                 enable_if_t<is_same_v<Bound, sentinel<B1, B2>>, int> = 0>
        friend constexpr bool operator!=(const Bound& bound,
                                         const iterator& value) {
            return !(value == bound);
        }
    };

    template<typename B1, typename B2>
    struct sentinel {
        using S1 = sentinel_t<B1>;
        using S2 = sentinel_t<B2>;
        S1 first_;
        S2 second_;

        constexpr sentinel() = default;
        constexpr sentinel(S1 first, S2 second)
            : first_(first), second_(second) {}
    };

    V1 first_;
    V2 second_;
    F function_;

public:
    zip_transform_view() = default;
    constexpr zip_transform_view(V1 first, V2 second, F function)
        : first_(std::move(first)), second_(std::move(second)),
          function_(std::move(function)) {}

    constexpr V1 base1() const& { return first_; }
    constexpr V1 base1() && { return std::move(first_); }
    constexpr V2 base2() const& { return second_; }
    constexpr V2 base2() && { return std::move(second_); }
    constexpr F fun() const& { return function_; }
    constexpr F fun() && { return std::move(function_); }

    constexpr auto begin() {
        return iterator<V1, V2, F>(ranges::begin(first_), ranges::begin(second_),
                                   &function_);
    }

    constexpr auto end() {
        return sentinel<V1, V2>(ranges::end(first_), ranges::end(second_));
    }

    constexpr auto begin() const
        requires input_range<const V1> && input_range<const V2> &&
                 regular_invocable<const F&, range_reference_t<const V1>,
                                    range_reference_t<const V2>> {
        return iterator<const V1, const V2, const F>(
            ranges::begin(std::as_const(first_)),
            ranges::begin(std::as_const(second_)), &function_);
    }

    constexpr auto end() const
        requires input_range<const V1> && input_range<const V2> &&
                 regular_invocable<const F&, range_reference_t<const V1>,
                                    range_reference_t<const V2>> {
        return sentinel<const V1, const V2>(
            ranges::end(std::as_const(first_)),
            ranges::end(std::as_const(second_)));
    }

    constexpr auto size() requires sized_range<V1> && sized_range<V2> {
        using size_type = common_type_t<
            decltype(ranges::size(first_)),
            decltype(ranges::size(second_))>;
        const size_type first_size =
            static_cast<size_type>(ranges::size(first_));
        const size_type second_size =
            static_cast<size_type>(ranges::size(second_));
        return first_size < second_size ? first_size : second_size;
    }

    constexpr auto size() const
        requires sized_range<const V1> && sized_range<const V2> {
        using size_type = common_type_t<
            decltype(ranges::size(std::as_const(first_))),
            decltype(ranges::size(std::as_const(second_)))>;
        const size_type first_size = static_cast<size_type>(
            ranges::size(std::as_const(first_)));
        const size_type second_size = static_cast<size_type>(
            ranges::size(std::as_const(second_)));
        return first_size < second_size ? first_size : second_size;
    }
};

template<typename R1, typename R2, typename F>
zip_transform_view(R1&&, R2&&, F&&)
    -> zip_transform_view<owning_view<R1>, owning_view<R2>, decay_t<F>>;

template<typename V1, typename V2, typename F>
inline constexpr bool enable_borrowed_range<zip_transform_view<V1, V2, F>> =
    borrowed_range<V1> && borrowed_range<V2>;

#if __cplusplus > 202002L
/* The C++23 zip-transform adaptor accepts any number of ranges.  Keep the
 * original two-range view above for ABI/source compatibility and use this
 * tuple-backed cursor for the variadic form.  Iteration stops at the first
 * exhausted range, matching zip's shortest-range semantics. */
template<typename F, typename... Vs>
    requires (input_range<Vs> && ...) && copy_constructible<F> &&
             regular_invocable<F&, range_reference_t<Vs>...>
class zip_transform_view_variadic
    : public view_interface<zip_transform_view_variadic<F, Vs...>> {
    static_assert(sizeof...(Vs) >= 3u,
                  "variadic zip_transform requires at least three ranges");
    using iterator_tuple = tuple<iterator_t<Vs>...>;
    using sentinel_tuple = tuple<sentinel_t<Vs>...>;

    struct sentinel;

    struct iterator {
        iterator_tuple current_{};
        F* function_ = nullptr;

        constexpr iterator() = default;
        constexpr iterator(iterator_tuple current, F* function)
            : current_(std::move(current)), function_(function) {}

        template<size_t... Indices>
        constexpr decltype(auto) dereference(index_sequence<Indices...>) const {
            return std::invoke(*function_, *get<Indices>(current_)...);
        }

        template<size_t... Indices>
        constexpr void increment(index_sequence<Indices...>) {
            (++get<Indices>(current_), ...);
        }

        constexpr decltype(auto) operator*() const {
            return dereference(make_index_sequence<sizeof...(Vs)>{});
        }

        constexpr iterator& operator++() {
            increment(make_index_sequence<sizeof...(Vs)>{});
            return *this;
        }

        constexpr iterator operator++(int) {
            auto copy = *this;
            ++*this;
            return copy;
        }

        friend constexpr bool operator==(const iterator& left,
                                         const iterator& right) {
            return left.current_ == right.current_;
        }

        friend constexpr bool operator!=(const iterator& left,
                                         const iterator& right) {
            return !(left == right);
        }

        template<size_t... Indices>
        static constexpr bool at_end(const iterator& value,
                                     const sentinel& bound,
                                     index_sequence<Indices...>) {
            return ((get<Indices>(value.current_) ==
                     get<Indices>(bound.ends_)) || ...);
        }

        friend constexpr bool operator==(const iterator& value,
                                         const sentinel& bound) {
            return at_end(value, bound, make_index_sequence<sizeof...(Vs)>{});
        }

        friend constexpr bool operator==(const sentinel& bound,
                                         const iterator& value) {
            return value == bound;
        }

        friend constexpr bool operator!=(const iterator& value,
                                         const sentinel& bound) {
            return !(value == bound);
        }

        friend constexpr bool operator!=(const sentinel& bound,
                                         const iterator& value) {
            return !(value == bound);
        }
    };

    struct sentinel {
        sentinel_tuple ends_{};
        constexpr sentinel() = default;
        constexpr explicit sentinel(sentinel_tuple ends)
            : ends_(std::move(ends)) {}
    };

    template<typename... Bases>
    struct const_sentinel {
        tuple<sentinel_t<const Bases>...> ends_{};
        constexpr const_sentinel() = default;
        constexpr explicit const_sentinel(
            tuple<sentinel_t<const Bases>...> ends)
            : ends_(std::move(ends)) {}
    };

    template<typename... Bases>
    struct const_iterator {
        using reference = decltype(std::invoke(
            std::declval<const F&>(),
            *std::declval<iterator_t<const Bases>&>()...));
        using value_type = remove_cvref_t<reference>;
        using difference_type = common_type_t<
            iter_difference_t<iterator_t<const Bases>>...>;
        using pointer = void;
        using iterator_category = input_iterator_tag;
        tuple<iterator_t<const Bases>...> current_{};
        const F* function_ = nullptr;

        constexpr const_iterator() = default;
        constexpr const_iterator(
            tuple<iterator_t<const Bases>...> current,
            const F* function)
            : current_(std::move(current)), function_(function) {}

        template<size_t... Indices>
        constexpr decltype(auto) dereference(index_sequence<Indices...>) const {
            return std::invoke(*function_, *get<Indices>(current_)...);
        }

        template<size_t... Indices>
        constexpr void increment(index_sequence<Indices...>) {
            (++get<Indices>(current_), ...);
        }

        constexpr decltype(auto) operator*() const {
            return dereference(make_index_sequence<sizeof...(Bases)>{});
        }

        constexpr const_iterator& operator++() {
            increment(make_index_sequence<sizeof...(Bases)>{});
            return *this;
        }

        constexpr const_iterator operator++(int) {
            auto copy = *this;
            ++*this;
            return copy;
        }

        friend constexpr bool operator==(const const_iterator& left,
                                         const const_iterator& right) {
            return left.current_ == right.current_;
        }

        friend constexpr bool operator!=(const const_iterator& left,
                                         const const_iterator& right) {
            return !(left == right);
        }

        template<size_t... Indices>
        static constexpr bool at_end(
            const const_iterator& value,
            const const_sentinel<Bases...>& bound,
            index_sequence<Indices...>) {
            return ((get<Indices>(value.current_) ==
                     get<Indices>(bound.ends_)) || ...);
        }

        friend constexpr bool operator==(
            const const_iterator& value,
            const const_sentinel<Bases...>& bound) {
            return at_end(value, bound,
                          make_index_sequence<sizeof...(Bases)>{});
        }

        friend constexpr bool operator==(
            const const_sentinel<Bases...>& bound,
            const const_iterator& value) {
            return value == bound;
        }

        friend constexpr bool operator!=(
            const const_iterator& value,
            const const_sentinel<Bases...>& bound) {
            return !(value == bound);
        }

        friend constexpr bool operator!=(
            const const_sentinel<Bases...>& bound,
            const const_iterator& value) {
            return !(value == bound);
        }
    };

    tuple<Vs...> bases_;
    F function_;

    template<size_t... Indices>
    constexpr iterator begin_impl(index_sequence<Indices...>) {
        return iterator(
            iterator_tuple(ranges::begin(get<Indices>(bases_))...),
            &function_);
    }

    template<size_t... Indices>
    constexpr sentinel end_impl(index_sequence<Indices...>) {
        return sentinel(sentinel_tuple(ranges::end(get<Indices>(bases_))...));
    }

public:
    constexpr zip_transform_view_variadic() = default;
    constexpr zip_transform_view_variadic(tuple<Vs...> bases, F function)
        : bases_(std::move(bases)), function_(std::move(function)) {}

    constexpr auto begin() {
        return begin_impl(make_index_sequence<sizeof...(Vs)>{});
    }

    constexpr auto end() {
        return end_impl(make_index_sequence<sizeof...(Vs)>{});
    }

    template<size_t... Indices>
    constexpr auto begin_const_impl(index_sequence<Indices...>) const {
        return const_iterator<Vs...>(
            tuple<iterator_t<const Vs>...>(
                ranges::begin(std::as_const(get<Indices>(bases_)))...),
            &function_);
    }

    template<size_t... Indices>
    constexpr auto end_const_impl(index_sequence<Indices...>) const {
        return const_sentinel<Vs...>(
            tuple<sentinel_t<const Vs>...>(
                ranges::end(std::as_const(get<Indices>(bases_)))...));
    }

    constexpr auto begin() const
        requires (input_range<const Vs> && ...) &&
                 regular_invocable<const F&, range_reference_t<const Vs>...> {
        return begin_const_impl(make_index_sequence<sizeof...(Vs)>{});
    }

    constexpr auto end() const
        requires (input_range<const Vs> && ...) &&
                 regular_invocable<const F&, range_reference_t<const Vs>...> {
        return end_const_impl(make_index_sequence<sizeof...(Vs)>{});
    }

    template<size_t... Indices>
    constexpr auto size_impl(index_sequence<Indices...>) const {
        using size_type = common_type_t<
            decltype(ranges::size(get<Indices>(bases_)))...>;
        size_type result = static_cast<size_type>(ranges::size(get<0>(bases_)));
        ((static_cast<size_type>(ranges::size(get<Indices>(bases_))) < result
              ? result = static_cast<size_type>(
                    ranges::size(get<Indices>(bases_)))
              : result), ...);
        return result;
    }

    constexpr auto size() requires (sized_range<Vs> && ...) {
        return size_impl(make_index_sequence<sizeof...(Vs)>{});
    }

    template<size_t... Indices>
    constexpr auto size_const_impl(index_sequence<Indices...>) const {
        using size_type = common_type_t<
            decltype(ranges::size(std::as_const(get<Indices>(bases_))))...>;
        size_type result = static_cast<size_type>(
            ranges::size(std::as_const(get<0>(bases_))));
        ((static_cast<size_type>(
              ranges::size(std::as_const(get<Indices>(bases_)))) < result
              ? result = static_cast<size_type>(
                    ranges::size(std::as_const(get<Indices>(bases_)))
                )
              : result), ...);
        return result;
    }

    constexpr auto size() const
        requires (sized_range<const Vs> && ...) {
        return size_const_impl(make_index_sequence<sizeof...(Vs)>{});
    }
};

template<typename F, typename... Vs>
inline constexpr bool enable_borrowed_range<
    zip_transform_view_variadic<F, Vs...>> = (borrowed_range<Vs> && ...);
#endif



/* ???????????????????????????????????????????????????????????????
 * pairwise_view - ????????????
 * ???????????????????????????????????????????????????????????????*/

template<typename V>
    requires forward_range<V>
class pairwise_view : public view_interface<pairwise_view<V>> {
    template<typename Base>
    struct sentinel_impl {
        using S = sentinel_t<Base>;
        S end_;
        constexpr sentinel_impl() = default;
        constexpr explicit sentinel_impl(S end) : end_(end) {}
    };

    template<typename Base>
    struct iterator_impl {
        using I = iterator_t<Base>;
        using S = sentinel_t<Base>;
        using reference = pair<decltype(*declval<I&>()),
                               decltype(*declval<I&>())>;
        using value_type = pair<remove_cvref_t<decltype(*declval<I&>())>,
                                remove_cvref_t<decltype(*declval<I&>())>>;
        using difference_type = range_difference_t<Base>;
        using pointer = void;
        using iterator_category = forward_iterator_tag;
        using iterator_concept = forward_iterator_tag;

        I first_{};
        I second_{};

        constexpr iterator_impl() = default;
        constexpr iterator_impl(I first, I second)
            : first_(first), second_(second) {}

        constexpr reference operator*() const {
            return reference(*first_, *second_);
        }

        constexpr iterator_impl& operator++() {
            first_ = second_;
            ++second_;
            return *this;
        }

        constexpr iterator_impl operator++(int) {
            auto copy = *this;
            ++*this;
            return copy;
        }

        friend constexpr bool operator==(const iterator_impl& left,
                                         const iterator_impl& right) {
            return left.first_ == right.first_ &&
                   left.second_ == right.second_;
        }

        friend constexpr bool operator!=(const iterator_impl& left,
                                         const iterator_impl& right) {
            return !(left == right);
        }

        friend constexpr bool operator==(const iterator_impl& value,
                                         const sentinel_impl<Base>& bound) {
            return value.second_ == bound.end_;
        }

        friend constexpr bool operator==(const sentinel_impl<Base>& bound,
                                         const iterator_impl& value) {
            return value == bound;
        }

        friend constexpr bool operator!=(const iterator_impl& value,
                                         const sentinel_impl<Base>& bound) {
            return !(value == bound);
        }

        friend constexpr bool operator!=(const sentinel_impl<Base>& bound,
                                         const iterator_impl& value) {
            return !(value == bound);
        }
    };

    using iterator = iterator_impl<V>;
    using sentinel = sentinel_impl<V>;

    V base_;

public:
    pairwise_view() = default;
    constexpr explicit pairwise_view(V base) : base_(std::move(base)) {}

    constexpr V base() const& { return base_; }
    constexpr V base() && { return std::move(base_); }

    constexpr auto begin() {
        auto first = ranges::begin(base_);
        auto last = ranges::end(base_);
        auto second = first;
        if (first != last) ++second;
        return iterator(first, second);
    }

    constexpr auto end() {
        return sentinel(ranges::end(base_));
    }

    constexpr auto size() requires sized_range<V> {
        const auto count = static_cast<size_t>(ranges::size(base_));
        return count == 0u ? 0u : count - 1u;
    }

    constexpr auto begin() const
        requires forward_range<const V> {
        using const_iterator = iterator_impl<const V>;
        auto first = ranges::begin(std::as_const(base_));
        auto last = ranges::end(std::as_const(base_));
        auto second = first;
        if (first != last) ++second;
        return const_iterator(first, second);
    }

    constexpr auto end() const
        requires forward_range<const V> {
        return sentinel_impl<const V>(ranges::end(std::as_const(base_)));
    }

    constexpr auto size() const requires sized_range<const V> {
        const auto count = static_cast<size_t>(ranges::size(
            std::as_const(base_)));
        return count == 0u ? 0u : count - 1u;
    }
#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_RESERVE_HINT)
    constexpr auto reserve_hint() requires approximately_sized_range<V> {
        using difference_type = range_difference_t<V>;
        const difference_type hint = static_cast<difference_type>(
            ranges::reserve_hint(base_));
        return static_cast<make_unsigned_t<difference_type>>(
            hint > 0 ? hint - 1 : 0);
    }
    constexpr auto reserve_hint() const
        requires approximately_sized_range<const V> {
        using difference_type = range_difference_t<const V>;
        const difference_type hint = static_cast<difference_type>(
            ranges::reserve_hint(std::as_const(base_)));
        return static_cast<make_unsigned_t<difference_type>>(
            hint > 0 ? hint - 1 : 0);
    }
#endif
};

template<typename R>
pairwise_view(R&&) -> pairwise_view<owning_view<R>>;

template<typename V>
inline constexpr bool enable_borrowed_range<pairwise_view<V>> = borrowed_range<V>;

/* ???????????????????????????????????????????????????????????????
 * adjacent_view - N ????????? tuple ?????
 * ???????????????????????????????????????????????????????????????*/

template<typename V, size_t N, typename Sequence = make_index_sequence<N>>
struct adjacent_iterator_types;

template<typename V, size_t N, size_t... Indices>
struct adjacent_iterator_types<V, N, index_sequence<Indices...>> {
    using value_type = tuple<typename conditional<
        true, range_value_t<V>, integral_constant<size_t, Indices>>::type...>;
    using reference = tuple<typename conditional<
        true, range_reference_t<V>, integral_constant<size_t, Indices>>::type...>;
};

template<typename R>
concept adjacent_simple_view = view<R> && range<const R> &&
    same_as<iterator_t<R>, iterator_t<const R>> &&
    same_as<sentinel_t<R>, sentinel_t<const R>>;

template<typename V, size_t N>
    requires view<V> && forward_range<V> && (N > 0)
class adjacent_view : public view_interface<adjacent_view<V, N>> {
    struct as_sentinel {};

    template<bool Const>
    struct sentinel;

    template<bool Const>
    class iterator {
        using Base = conditional_t<Const, const V, V>;
        using I = iterator_t<Base>;
        using S = sentinel_t<Base>;
        using iterator_types = adjacent_iterator_types<Base, N>;

        I current_[N]{};

        template<bool>
        friend class iterator;
        template<bool>
        friend struct sentinel;
        friend class adjacent_view;

        template<size_t... Indices>
        constexpr auto dereference(index_sequence<Indices...>) const {
            return tuple<decltype(*current_[Indices])...>(
                *current_[Indices]...);
        }

        template<size_t... Indices>
        constexpr auto dereference_at(range_difference_t<Base> offset,
                                      index_sequence<Indices...>) const {
            return tuple<decltype(current_[Indices][offset])...>(
                current_[Indices][offset]...);
        }

        template<size_t... Indices>
        constexpr auto move_elements(index_sequence<Indices...>) const
            noexcept(noexcept(ranges::iter_move(declval<const I&>())) &&
                is_nothrow_move_constructible_v<
                    range_rvalue_reference_t<Base>>) {
            return tuple<decltype(ranges::iter_move(current_[Indices]))...>(
                ranges::iter_move(current_[Indices])...);
        }

        template<size_t... Indices>
        static constexpr void swap_elements(
            const iterator& left, const iterator& right,
            index_sequence<Indices...>)
            noexcept(noexcept(ranges::iter_swap(
                declval<const I&>(), declval<const I&>()))) {
            (ranges::iter_swap(left.current_[Indices],
                               right.current_[Indices]), ...);
        }

    public:
        using value_type = typename iterator_types::value_type;
        using difference_type = range_difference_t<Base>;
        using pointer = void;
        using reference = typename iterator_types::reference;
        using iterator_category = input_iterator_tag;
        using iterator_concept = conditional_t<
            random_access_range<Base>, random_access_iterator_tag,
            conditional_t<bidirectional_range<Base>,
                         bidirectional_iterator_tag, forward_iterator_tag>>;

        constexpr iterator() = default;

        constexpr iterator(I first, S last) : current_{} {
            current_[0] = std::move(first);
            for (size_t index = 1; index < N; ++index) {
                current_[index] = current_[index - 1];
                if (current_[index - 1] != last)
                    ++current_[index];
            }
        }

        constexpr iterator(as_sentinel, I first, I last) : current_{} {
            if constexpr (bidirectional_range<Base>) {
                current_[N - 1] = std::move(last);
                for (size_t index = N - 1; index > 0; --index) {
                    current_[index - 1] = current_[index];
                    if (current_[index - 1] != first)
                        --current_[index - 1];
                }
            } else {
                for (auto& position : current_)
                    position = last;
            }
        }

        template<bool OtherConst>
        constexpr iterator(iterator<OtherConst> other)
            requires Const && (!OtherConst) &&
                     convertible_to<iterator_t<V>, I>
            : current_{} {
            for (size_t index = 0; index < N; ++index)
                current_[index] = std::move(other.current_[index]);
        }

        constexpr auto operator*() const {
            return dereference(make_index_sequence<N>{});
        }

        constexpr iterator& operator++() {
            for (auto& position : current_)
                ++position;
            return *this;
        }

        constexpr iterator operator++(int) {
            auto copy = *this;
            ++*this;
            return copy;
        }

        constexpr iterator& operator--()
            requires bidirectional_range<Base> {
            for (auto& position : current_)
                --position;
            return *this;
        }

        constexpr iterator operator--(int)
            requires bidirectional_range<Base> {
            auto copy = *this;
            --*this;
            return copy;
        }

        constexpr iterator& operator+=(difference_type offset)
            requires random_access_range<Base> {
            for (auto& position : current_)
                position += offset;
            return *this;
        }

        constexpr iterator& operator-=(difference_type offset)
            requires random_access_range<Base> {
            for (auto& position : current_)
                position -= offset;
            return *this;
        }

        constexpr auto operator[](difference_type offset) const
            requires random_access_range<Base> {
            return dereference_at(offset, make_index_sequence<N>{});
        }

        friend constexpr bool operator==(const iterator& left,
                                         const iterator& right) {
            return left.current_[N - 1] == right.current_[N - 1];
        }

        friend constexpr bool operator<(const iterator& left,
                                        const iterator& right)
            requires random_access_range<Base> {
            return left.current_[N - 1] < right.current_[N - 1];
        }

        friend constexpr bool operator>(const iterator& left,
                                        const iterator& right)
            requires random_access_range<Base> {
            return right < left;
        }

        friend constexpr bool operator<=(const iterator& left,
                                         const iterator& right)
            requires random_access_range<Base> {
            return !(right < left);
        }

        friend constexpr bool operator>=(const iterator& left,
                                         const iterator& right)
            requires random_access_range<Base> {
            return !(left < right);
        }

        friend constexpr auto operator<=>(const iterator& left,
                                          const iterator& right)
            requires random_access_range<Base> &&
                     three_way_comparable<I> {
            return left.current_[N - 1] <=> right.current_[N - 1];
        }

        friend constexpr iterator operator+(const iterator& value,
                                            difference_type offset)
            requires random_access_range<Base> {
            auto result = value;
            result += offset;
            return result;
        }

        friend constexpr iterator operator+(difference_type offset,
                                            const iterator& value)
            requires random_access_range<Base> {
            return value + offset;
        }

        friend constexpr iterator operator-(const iterator& value,
                                            difference_type offset)
            requires random_access_range<Base> {
            auto result = value;
            result -= offset;
            return result;
        }

        friend constexpr difference_type operator-(const iterator& left,
                                                   const iterator& right)
            requires sized_sentinel_for<I, I> {
            return left.current_[N - 1] - right.current_[N - 1];
        }

        friend constexpr auto iter_move(const iterator& value)
            noexcept(noexcept(ranges::iter_move(declval<const I&>())) &&
                     is_nothrow_move_constructible_v<
                         range_rvalue_reference_t<Base>>) {
            return value.move_elements(make_index_sequence<N>{});
        }

        friend constexpr void iter_swap(const iterator& left,
                                        const iterator& right)
            noexcept(noexcept(ranges::iter_swap(
                declval<const I&>(), declval<const I&>())))
            requires indirectly_swappable<I> {
            swap_elements(left, right, make_index_sequence<N>{});
        }
    };

    template<bool Const>
    struct sentinel {
        using Base = conditional_t<Const, const V, V>;
        using S = sentinel_t<Base>;
        S end_{};

        template<bool>
        friend struct sentinel;

    public:
        constexpr sentinel() = default;
        constexpr explicit sentinel(S end) : end_(std::move(end)) {}

        template<bool OtherConst>
        constexpr sentinel(sentinel<OtherConst> other)
            requires Const && (!OtherConst) &&
                     convertible_to<sentinel_t<V>, S>
            : end_(std::move(other.end_)) {}

        template<bool OtherConst>
            requires sentinel_for<
                S, iterator_t<conditional_t<OtherConst, const V, V>>>
        friend constexpr bool operator==(const iterator<OtherConst>& value,
                                         const sentinel& bound) {
            return value.current_[N - 1] == bound.end_;
        }

        template<bool OtherConst>
            requires sized_sentinel_for<
                S, iterator_t<conditional_t<OtherConst, const V, V>>>
        friend constexpr range_difference_t<conditional_t<
            OtherConst, const V, V>>
        operator-(const iterator<OtherConst>& value,
                  const sentinel& bound) {
            return value.current_[N - 1] - bound.end_;
        }

        template<bool OtherConst>
            requires sized_sentinel_for<
                S, iterator_t<conditional_t<OtherConst, const V, V>>>
        friend constexpr range_difference_t<conditional_t<
            OtherConst, const V, V>>
        operator-(const sentinel& bound,
                  const iterator<OtherConst>& value) {
            return bound.end_ - value.current_[N - 1];
        }
    };

    V base_;

public:
    adjacent_view() = default;
    constexpr explicit adjacent_view(V base) : base_(std::move(base)) {}

    constexpr V base() const& requires copy_constructible<V> {
        return base_;
    }
    constexpr V base() && { return std::move(base_); }

    constexpr auto begin() requires (!adjacent_simple_view<V>) {
        return iterator<false>(ranges::begin(base_), ranges::end(base_));
    }

    constexpr auto end() requires (!adjacent_simple_view<V>) {
        if constexpr (common_range<V>)
            return iterator<false>(as_sentinel{}, ranges::begin(base_),
                                   ranges::end(base_));
        else
            return sentinel<false>(ranges::end(base_));
    }

    constexpr auto begin() const
        requires forward_range<const V> {
        return iterator<true>(ranges::begin(std::as_const(base_)),
                              ranges::end(std::as_const(base_)));
    }

    constexpr auto end() const
        requires forward_range<const V> {
        if constexpr (common_range<const V>)
            return iterator<true>(as_sentinel{},
                                  ranges::begin(std::as_const(base_)),
                                  ranges::end(std::as_const(base_)));
        else
            return sentinel<true>(ranges::end(std::as_const(base_)));
    }

    constexpr auto size() requires sized_range<V> {
        const auto count = static_cast<size_t>(ranges::size(base_));
        return count < N ? 0u : count - N + 1u;
    }

    constexpr auto size() const requires sized_range<const V> {
        const auto count = static_cast<size_t>(
            ranges::size(std::as_const(base_)));
        return count < N ? 0u : count - N + 1u;
    }
#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_RESERVE_HINT)
    constexpr auto reserve_hint() requires approximately_sized_range<V> {
        using difference_type = range_difference_t<V>;
        using common_type = common_type_t<difference_type, size_t>;
        common_type hint = static_cast<common_type>(
            ranges::reserve_hint(base_));
        const common_type overlap = static_cast<common_type>(N - 1);
        hint -= std::min(hint, overlap);
        return static_cast<make_unsigned_t<common_type>>(hint);
    }
    constexpr auto reserve_hint() const
        requires approximately_sized_range<const V> {
        using difference_type = range_difference_t<const V>;
        using common_type = common_type_t<difference_type, size_t>;
        common_type hint = static_cast<common_type>(
            ranges::reserve_hint(std::as_const(base_)));
        const common_type overlap = static_cast<common_type>(N - 1);
        hint -= std::min(hint, overlap);
        return static_cast<make_unsigned_t<common_type>>(hint);
    }
#endif
};

template<typename V, size_t N>
inline constexpr bool enable_borrowed_range<adjacent_view<V, N>> =
    borrowed_range<V>;

/* ???????????????????????????????????????????????????????????????
 * cartesian_product_view - ?????????????
 * ???????????????????????????????????????????????????????????????*/

template<typename R>
concept cartesian_product_viewable = viewable_range<R> && input_range<R>;

template<typename R>
concept cartesian_product_inner_viewable =
    viewable_range<R> && forward_range<R>;

template<typename R>
concept cartesian_simple_view =
    view<R> && range<const R> &&
    same_as<iterator_t<R>, iterator_t<const R>> &&
    same_as<sentinel_t<R>, sentinel_t<const R>>;

template<bool Const, typename R>
using cartesian_maybe_const_t = conditional_t<Const, const R, R>;

template<typename R>
concept cartesian_product_common_arg = common_range<R> ||
    (sized_range<R> && random_access_range<R>);

template<bool Const, typename First, typename... Vs>
concept cartesian_product_is_random_access =
    random_access_range<cartesian_maybe_const_t<Const, First>> &&
    ((random_access_range<cartesian_maybe_const_t<Const, Vs>> &&
      sized_range<cartesian_maybe_const_t<Const, Vs>>) && ...);

template<bool Const, typename First, typename... Vs>
concept cartesian_product_all_random_access =
    random_access_range<cartesian_maybe_const_t<Const, First>> &&
    (random_access_range<cartesian_maybe_const_t<Const, Vs>> && ...);

template<bool Const, typename First, typename... Vs>
concept cartesian_product_is_bidirectional =
    bidirectional_range<cartesian_maybe_const_t<Const, First>> &&
    ((bidirectional_range<cartesian_maybe_const_t<Const, Vs>> &&
      cartesian_product_common_arg<cartesian_maybe_const_t<Const, Vs>>) && ...);

template<bool Const, typename First, typename... Vs>
concept cartesian_product_is_sized_sentinel =
    sized_sentinel_for<
        sentinel_t<cartesian_maybe_const_t<Const, First>>,
        iterator_t<cartesian_maybe_const_t<Const, First>>> &&
    ((sized_range<cartesian_maybe_const_t<Const, Vs>> &&
      sized_sentinel_for<
          iterator_t<cartesian_maybe_const_t<Const, Vs>>,
          iterator_t<cartesian_maybe_const_t<Const, Vs>>>) && ...);

template<bool Const, typename First, typename... Vs>
concept cartesian_product_is_sized_iterator =
    sized_sentinel_for<
        iterator_t<cartesian_maybe_const_t<Const, First>>,
        iterator_t<cartesian_maybe_const_t<Const, First>>> &&
    ((sized_range<cartesian_maybe_const_t<Const, Vs>> &&
      sized_sentinel_for<
          iterator_t<cartesian_maybe_const_t<Const, Vs>>,
          iterator_t<cartesian_maybe_const_t<Const, Vs>>>) && ...);

template<typename R>
    requires cartesian_product_common_arg<R>
constexpr auto cartesian_product_common_arg_end(R& range) {
    if constexpr (common_range<R>) {
        return ranges::end(range);
    } else {
        return ranges::begin(range) + ranges::distance(range);
    }
}

template<typename First, typename... Vs>
    requires view<First> && input_range<First> && (view<Vs> && ...) &&
             (forward_range<Vs> && ...)
class cartesian_product_view
    : public view_interface<cartesian_product_view<First, Vs...>> {
    tuple<First, Vs...> bases_;

    template<bool Const>
    class iterator {
        using parent_type = cartesian_maybe_const_t<Const, cartesian_product_view>;
        using first_base = cartesian_maybe_const_t<Const, First>;
        using base_types = tuple<first_base,
                                 cartesian_maybe_const_t<Const, Vs>...>;
        using iterator_tuple = tuple<
            iterator_t<first_base>, iterator_t<cartesian_maybe_const_t<Const, Vs>>...>;
        using sentinel_tuple = tuple<
            sentinel_t<first_base>, sentinel_t<cartesian_maybe_const_t<Const, Vs>>...>;
    public:
        using difference_type = common_type_t<
            iter_difference_t<iterator_t<first_base>>,
            iter_difference_t<iterator_t<cartesian_maybe_const_t<Const, Vs>>>...>;

    private:

        template<size_t Index>
        using base_type = tuple_element_t<Index, base_types>;

        parent_type* parent_ = nullptr;
        iterator_tuple current_;

        template<size_t... Indices>
        static constexpr iterator_tuple make_begins(
            parent_type& parent, index_sequence<Indices...>) {
            return iterator_tuple(
                ranges::begin(get<Indices>(parent.bases_))...);
        }

        template<size_t... Indices>
        static constexpr sentinel_tuple make_ends(
            parent_type& parent, index_sequence<Indices...>) {
            return sentinel_tuple(
                ranges::end(get<Indices>(parent.bases_))...);
        }

        template<size_t... Indices>
        static constexpr bool is_at_end(
            const iterator& value, index_sequence<Indices...>) {
            if (!value.parent_) return true;
            const auto ends = make_ends(
                *value.parent_, index_sequence<Indices...>{});
            return ((get<Indices>(value.current_) == get<Indices>(ends)) || ...);
        }

        template<size_t... Indices>
        static constexpr bool has_empty_inner_dimension(
            const iterator_tuple& begins, const sentinel_tuple& ends,
            index_sequence<Indices...>) {
            return ((get<Indices + 1u>(begins) ==
                     get<Indices + 1u>(ends)) || ...);
        }

        template<size_t Index>
        constexpr void advance_index() {
            ++get<Index>(current_);
            if (get<Index>(current_) ==
                ranges::end(get<Index>(parent_->bases_))) {
                if constexpr (Index == 0u) {
                    return;
                } else {
                    get<Index>(current_) =
                        ranges::begin(get<Index>(parent_->bases_));
                    advance_index<Index - 1u>();
                }
            }
        }

        template<size_t Index>
        constexpr void retreat_index() {
            if (get<Index>(current_) ==
                ranges::begin(get<Index>(parent_->bases_))) {
                if constexpr (Index > 0u) {
                    get<Index>(current_) = cartesian_product_common_arg_end(
                        get<Index>(parent_->bases_));
                    retreat_index<Index - 1u>();
                }
            }
            --get<Index>(current_);
        }

        template<size_t Index>
        constexpr void accumulate_linear_index(
            difference_type& result, difference_type& multiplier) const {
            const auto begin = ranges::begin(get<Index>(parent_->bases_));
            result += static_cast<difference_type>(
                          get<Index>(current_) - begin) * multiplier;
            if constexpr (Index > 0u) {
                multiplier *= static_cast<difference_type>(
                    ranges::size(get<Index>(parent_->bases_)));
                accumulate_linear_index<Index - 1u>(result, multiplier);
            }
        }

        constexpr difference_type linear_index() const {
            difference_type result = 0;
            difference_type multiplier = 1;
            accumulate_linear_index<sizeof...(Vs)>(result, multiplier);
            return result;
        }

        template<size_t Index>
        constexpr void multiply_inner_sizes(difference_type& result) const {
            if constexpr (Index > 0u) {
                result *= static_cast<difference_type>(
                    ranges::size(get<Index>(parent_->bases_)));
                if constexpr (Index > 1u)
                    multiply_inner_sizes<Index - 1u>(result);
            }
        }

        constexpr difference_type inner_size_product() const {
            difference_type result = 1;
            multiply_inner_sizes<sizeof...(Vs)>(result);
            return result;
        }

        template<size_t Index>
        constexpr void accumulate_inner_index(
            difference_type& result, difference_type& multiplier) const {
            if constexpr (Index > 0u) {
                const auto begin = ranges::begin(
                    get<Index>(parent_->bases_));
                result += static_cast<difference_type>(
                              get<Index>(current_) - begin) * multiplier;
                if constexpr (Index > 1u) {
                    multiplier *= static_cast<difference_type>(
                        ranges::size(get<Index>(parent_->bases_)));
                    accumulate_inner_index<Index - 1u>(result, multiplier);
                }
            }
        }

        constexpr difference_type inner_linear_index() const {
            difference_type result = 0;
            difference_type multiplier = 1;
            accumulate_inner_index<sizeof...(Vs)>(result, multiplier);
            return result;
        }

        constexpr difference_type remaining_count() const
            requires cartesian_product_is_sized_sentinel<Const, First, Vs...> {
            if (!parent_) return 0;
            const auto first_remaining =
                ranges::end(get<0>(parent_->bases_)) - get<0>(current_);
            if (first_remaining <= 0) return 0;
            const difference_type inner_size = inner_size_product();
            return static_cast<difference_type>(first_remaining - 1) *
                       inner_size + (inner_size - inner_linear_index());
        }

        template<size_t Index>
        constexpr void assign_from_linear_index(difference_type& index) {
            if constexpr (Index > 0u) {
                const difference_type dimension_size =
                    static_cast<difference_type>(
                        ranges::size(get<Index>(parent_->bases_)));
                const difference_type coordinate = index % dimension_size;
                index /= dimension_size;
                get<Index>(current_) =
                    ranges::begin(get<Index>(parent_->bases_)) + coordinate;
                assign_from_linear_index<Index - 1u>(index);
            } else {
                get<0>(current_) =
                    ranges::begin(get<0>(parent_->bases_)) + index;
            }
        }

        template<size_t... Indices>
        static constexpr auto iter_move_tuple(
            const iterator& value, index_sequence<Indices...>)
            noexcept((noexcept(ranges::iter_move(
                          get<Indices>(value.current_))) && ...) &&
                     (is_nothrow_move_constructible_v<
                          iter_rvalue_reference_t<
                              iterator_t<base_type<Indices>>>> && ...)) {
            return tuple<iter_rvalue_reference_t<
                iterator_t<base_type<Indices>>>...>(
                    ranges::iter_move(get<Indices>(value.current_))...);
        }

        template<size_t... Indices>
        static constexpr void iter_swap_tuple(
            const iterator& left, const iterator& right,
            index_sequence<Indices...>)
            noexcept((noexcept(ranges::iter_swap(
                get<Indices>(left.current_),
                get<Indices>(right.current_))) && ...)) {
            (ranges::iter_swap(get<Indices>(left.current_),
                               get<Indices>(right.current_)), ...);
        }

        template<bool>
        friend class iterator;

        template<size_t Index>
        static constexpr strong_ordering compare_current(
            const iterator& left, const iterator& right) {
            if (get<Index>(left.current_) < get<Index>(right.current_))
                return strong_ordering::less;
            if (get<Index>(right.current_) < get<Index>(left.current_))
                return strong_ordering::greater;
            if constexpr (Index < sizeof...(Vs))
                return compare_current<Index + 1u>(left, right);
            else
                return strong_ordering::equal;
        }

    public:
        using iterator_concept = conditional_t<
            cartesian_product_is_random_access<Const, First, Vs...>,
            random_access_iterator_tag,
            conditional_t<
                cartesian_product_is_bidirectional<Const, First, Vs...>,
                bidirectional_iterator_tag,
                conditional_t<forward_range<first_base>,
                              forward_iterator_tag, input_iterator_tag>>>;
        using iterator_category = input_iterator_tag;
        using value_type = tuple<range_value_t<first_base>,
                                 range_value_t<cartesian_maybe_const_t<Const, Vs>>...>;
        using reference = tuple<range_reference_t<first_base>,
                                range_reference_t<cartesian_maybe_const_t<Const, Vs>>...>;
        using pointer = void;

        constexpr iterator() = default;

        constexpr iterator(parent_type& parent, iterator_tuple current)
            : parent_(&parent), current_(std::move(current)) {}

        template<bool OtherConst>
        constexpr iterator(iterator<OtherConst> other)
            requires Const && (!OtherConst) &&
                     convertible_to<iterator_t<First>, iterator_t<const First>> &&
                     (convertible_to<iterator_t<Vs>, iterator_t<const Vs>> && ...)
            : parent_(other.parent_), current_(std::move(other.current_)) {}

        static constexpr iterator from_begin(parent_type& parent) {
            auto current = make_begins(
                parent, make_index_sequence<1u + sizeof...(Vs)>{});
            return iterator(parent, std::move(current));
        }

        static constexpr iterator from_end(parent_type& parent)
            requires cartesian_product_common_arg<first_base> {
            auto current = make_begins(
                parent, make_index_sequence<1u + sizeof...(Vs)>{});
            const auto ends = make_ends(
                parent, make_index_sequence<1u + sizeof...(Vs)>{});
            const bool empty_inner = has_empty_inner_dimension(
                current, ends, make_index_sequence<sizeof...(Vs)>{});
            if (!empty_inner)
                get<0>(current) = cartesian_product_common_arg_end(
                    get<0>(parent.bases_));
            return iterator(parent, std::move(current));
        }

        constexpr auto operator*() const {
            return dereference(make_index_sequence<1u + sizeof...(Vs)>{});
        }

        template<size_t... Indices>
        constexpr reference dereference(index_sequence<Indices...>) const {
            return reference(*get<Indices>(current_)...);
        }

        constexpr iterator& operator++() {
            if (parent_ && !is_at_end(
                    *this, make_index_sequence<1u + sizeof...(Vs)>{}))
                advance_index<sizeof...(Vs)>();
            return *this;
        }

        constexpr void operator++(int)
            requires (!forward_range<first_base>) {
            ++*this;
        }

        constexpr iterator operator++(int)
            requires forward_range<first_base> {
            auto copy = *this;
            ++*this;
            return copy;
        }

        constexpr iterator& operator--()
            requires cartesian_product_is_bidirectional<Const, First, Vs...> {
            if (parent_)
                retreat_index<sizeof...(Vs)>();
            return *this;
        }

        constexpr iterator operator--(int)
            requires cartesian_product_is_bidirectional<Const, First, Vs...> {
            auto copy = *this;
            --*this;
            return copy;
        }

        constexpr iterator& operator+=(difference_type offset)
            requires cartesian_product_is_random_access<Const, First, Vs...> {
            if (!parent_) return *this;
            difference_type target = linear_index() + offset;
            const difference_type first_size = static_cast<difference_type>(
                ranges::distance(get<0>(parent_->bases_)));
            const difference_type total = first_size * inner_size_product();
            if (total == 0) {
                current_ = make_begins(
                    *parent_, make_index_sequence<1u + sizeof...(Vs)>{});
                return *this;
            }
            assign_from_linear_index<sizeof...(Vs)>(target);
            return *this;
        }

        constexpr iterator& operator-=(difference_type offset)
            requires cartesian_product_is_random_access<Const, First, Vs...> {
            return *this += -offset;
        }

        constexpr reference operator[](difference_type offset) const
            requires cartesian_product_is_random_access<Const, First, Vs...> {
            return *(*this + offset);
        }

        friend constexpr iterator operator+(
            const iterator& value, difference_type offset)
            requires cartesian_product_is_random_access<Const, First, Vs...> {
            auto result = value;
            result += offset;
            return result;
        }

        friend constexpr iterator operator+(
            difference_type offset, const iterator& value)
            requires cartesian_product_is_random_access<Const, First, Vs...> {
            return value + offset;
        }

        friend constexpr iterator operator-(
            const iterator& value, difference_type offset)
            requires cartesian_product_is_random_access<Const, First, Vs...> {
            auto result = value;
            result -= offset;
            return result;
        }

        friend constexpr difference_type operator-(
            const iterator& left, const iterator& right)
            requires cartesian_product_is_sized_iterator<Const, First, Vs...> {
            return left.linear_index() - right.linear_index();
        }

        friend constexpr bool operator==(const iterator& left,
                                         const iterator& right)
            requires equality_comparable<iterator_t<first_base>> {
            return left.current_ == right.current_;
        }

        friend constexpr bool operator==(const iterator& value,
                                         default_sentinel_t) {
            return is_at_end(
                value, make_index_sequence<1u + sizeof...(Vs)>{});
        }

        friend constexpr bool operator==(default_sentinel_t sentinel,
                                         const iterator& value) {
            return value == sentinel;
        }

        friend constexpr auto operator<=>(const iterator& left,
                                          const iterator& right)
            requires cartesian_product_all_random_access<Const, First, Vs...> {
            return compare_current<0u>(left, right);
        }

        friend constexpr difference_type operator-(
            const iterator& value, default_sentinel_t sentinel)
            requires cartesian_product_is_sized_sentinel<Const, First, Vs...> {
            (void)sentinel;
            return -value.remaining_count();
        }

        friend constexpr difference_type operator-(
            default_sentinel_t sentinel, const iterator& value)
            requires cartesian_product_is_sized_sentinel<Const, First, Vs...> {
            (void)sentinel;
            return value.remaining_count();
        }

        friend constexpr auto iter_move(const iterator& value)
            noexcept(noexcept(iter_move_tuple(
                value, make_index_sequence<1u + sizeof...(Vs)>{}))) {
            return iter_move_tuple(
                value, make_index_sequence<1u + sizeof...(Vs)>{});
        }

        friend constexpr void iter_swap(const iterator& left,
                                        const iterator& right)
            noexcept(noexcept(iter_swap_tuple(
                left, right, make_index_sequence<1u + sizeof...(Vs)>{})))
            requires indirectly_swappable<iterator_t<first_base>> &&
                     (indirectly_swappable<
                          iterator_t<cartesian_maybe_const_t<Const, Vs>>> && ...) {
            iter_swap_tuple(left, right,
                            make_index_sequence<1u + sizeof...(Vs)>{});
        }
    };

    template<size_t... Indices>
    constexpr auto size_impl(index_sequence<Indices...>)
        requires (sized_range<First> && (sized_range<Vs> && ...)) {
        using size_type = common_type_t<
            decltype(ranges::size(get<Indices>(bases_)))...>;
        size_type result = 1;
        ((result *= static_cast<size_type>(
                         ranges::size(get<Indices>(bases_)))), ...);
        return result;
    }

    template<size_t... Indices>
    constexpr auto size_impl(index_sequence<Indices...>) const
        requires (sized_range<const First> && (sized_range<const Vs> && ...)) {
        using size_type = common_type_t<
            decltype(ranges::size(get<Indices>(bases_)))...>;
        size_type result = 1;
        ((result *= static_cast<size_type>(
                         ranges::size(get<Indices>(bases_)))), ...);
        return result;
    }

public:
    constexpr cartesian_product_view()
        requires default_initializable<First> &&
                 (default_initializable<Vs> && ...) = default;

    constexpr explicit cartesian_product_view(First first, Vs... bases)
        : bases_(std::move(first), std::move(bases)...) {}

    constexpr First base1() const& requires copy_constructible<First> {
        return get<0>(bases_);
    }
    constexpr First base1() && { return std::move(get<0>(bases_)); }

    constexpr auto base2() const&
        requires (sizeof...(Vs) > 0u) &&
                 copy_constructible<tuple_element_t<1u, tuple<First, Vs...>>> {
        return get<1>(bases_);
    }
    constexpr auto base2() && requires (sizeof...(Vs) > 0u) {
        return std::move(get<1>(bases_));
    }

    constexpr auto begin()
        requires (!cartesian_simple_view<First> ||
                  (!cartesian_simple_view<Vs> || ...)) {
        return iterator<false>::from_begin(*this);
    }

    constexpr auto begin() const
        requires range<const First> && (range<const Vs> && ...) {
        return iterator<true>::from_begin(*this);
    }

    constexpr auto end()
        requires ((!cartesian_simple_view<First> ||
                   (!cartesian_simple_view<Vs> || ...)) &&
                  cartesian_product_common_arg<First>) {
        return iterator<false>::from_end(*this);
    }

    constexpr auto end() const
        requires (range<const First> && (range<const Vs> && ...) &&
                  cartesian_product_common_arg<const First>) {
        return iterator<true>::from_end(*this);
    }

    constexpr default_sentinel_t end() const noexcept {
        return default_sentinel;
    }

    constexpr auto size()
        requires (sized_range<First> && (sized_range<Vs> && ...)) {
        return size_impl(make_index_sequence<1u + sizeof...(Vs)>{});
    }

    constexpr auto size() const
        requires (sized_range<const First> &&
                  (sized_range<const Vs> && ...)) {
        return size_impl(make_index_sequence<1u + sizeof...(Vs)>{});
    }
};

/* ???????????????????????????????????????????????????????????????
 * enumerate_view - index ????????
 * ???????????????????????????????????????????????????????????????*/

template<typename R>
concept enumerate_range_with_movable_references = input_range<R> &&
    move_constructible<range_reference_t<R>> &&
    move_constructible<iter_rvalue_reference_t<iterator_t<R>>>;

template<typename R>
concept enumerate_simple_view =
    view<R> && range<const R> &&
    same_as<iterator_t<R>, iterator_t<const R>> &&
    same_as<sentinel_t<R>, sentinel_t<const R>>;

template<bool Const, typename V>
using enumerate_maybe_const_t = conditional_t<Const, const V, V>;

template<typename V>
    requires view<V> && enumerate_range_with_movable_references<V>
class enumerate_view : public view_interface<enumerate_view<V>> {
    template<bool Const>
    class iterator {
        using Base = enumerate_maybe_const_t<Const, V>;
        using base_iterator = iterator_t<Base>;
        using reference_type = tuple<
            range_difference_t<Base>, range_reference_t<Base>>;

        base_iterator current_;
        range_difference_t<Base> pos_{};

    public:
        using iterator_category = input_iterator_tag;
        using iterator_concept = conditional_t<
            random_access_range<Base>, random_access_iterator_tag,
            conditional_t<
                bidirectional_range<Base>, bidirectional_iterator_tag,
                conditional_t<forward_range<Base>, forward_iterator_tag,
                              input_iterator_tag>>>;
        using difference_type = range_difference_t<Base>;
        using value_type = tuple<difference_type, range_value_t<Base>>;
        using reference = reference_type;
        using pointer = void;

        constexpr iterator() requires default_initializable<base_iterator> = default;

        constexpr explicit iterator(base_iterator current, difference_type pos)
            : current_(std::move(current)), pos_(pos) {}

        template<bool OtherConst>
        constexpr iterator(iterator<OtherConst> other)
            requires Const && (!OtherConst) &&
                     convertible_to<iterator_t<V>, base_iterator>
            : current_(std::move(other.current_)), pos_(other.pos_) {}

        constexpr const base_iterator& base() const& noexcept {
            return current_;
        }

        constexpr base_iterator base() && {
            return std::move(current_);
        }

        constexpr difference_type index() const noexcept { return pos_; }

        constexpr reference_type operator*() const {
            return reference_type(pos_, *current_);
        }

        constexpr iterator& operator++() {
            ++current_;
            ++pos_;
            return *this;
        }

        constexpr void operator++(int)
            requires (!forward_range<Base>) {
            ++*this;
        }

        constexpr iterator operator++(int)
            requires forward_range<Base> {
            auto copy = *this;
            ++*this;
            return copy;
        }

        constexpr iterator& operator--()
            requires bidirectional_range<Base> {
            --current_;
            --pos_;
            return *this;
        }

        constexpr iterator operator--(int)
            requires bidirectional_range<Base> {
            auto copy = *this;
            --*this;
            return copy;
        }

        constexpr iterator& operator+=(difference_type offset)
            requires random_access_range<Base> {
            current_ += offset;
            pos_ += offset;
            return *this;
        }

        constexpr iterator& operator-=(difference_type offset)
            requires random_access_range<Base> {
            current_ -= offset;
            pos_ -= offset;
            return *this;
        }

        constexpr reference_type operator[](difference_type offset) const
            requires random_access_range<Base> {
            return reference_type(pos_ + offset, current_[offset]);
        }

        friend constexpr bool operator==(const iterator& left,
                                         const iterator& right) noexcept {
            return left.pos_ == right.pos_;
        }

        friend constexpr strong_ordering operator<=>(
            const iterator& left, const iterator& right) noexcept {
            return left.pos_ <=> right.pos_;
        }

        friend constexpr iterator operator+(
            const iterator& value, difference_type offset)
            requires random_access_range<Base> {
            auto result = value;
            result += offset;
            return result;
        }

        friend constexpr iterator operator+(
            difference_type offset, const iterator& value)
            requires random_access_range<Base> {
            return value + offset;
        }

        friend constexpr iterator operator-(
            const iterator& value, difference_type offset)
            requires random_access_range<Base> {
            auto result = value;
            result -= offset;
            return result;
        }

        friend constexpr difference_type operator-(
            const iterator& left, const iterator& right) noexcept {
            return left.pos_ - right.pos_;
        }

        friend constexpr auto iter_move(const iterator& value)
            noexcept(noexcept(ranges::iter_move(value.current_)) &&
                     is_nothrow_move_constructible_v<
                         iter_rvalue_reference_t<base_iterator>>) {
            return tuple<difference_type,
                         iter_rvalue_reference_t<base_iterator>>(
                value.pos_, ranges::iter_move(value.current_));
        }

        template<bool>
        friend class iterator;
    };

    template<bool Const>
    class sentinel {
        using Base = enumerate_maybe_const_t<Const, V>;
        sentinel_t<Base> end_;

    public:
        constexpr sentinel() = default;
        constexpr explicit sentinel(sentinel_t<Base> end)
            : end_(std::move(end)) {}

        template<bool OtherConst>
        constexpr sentinel(sentinel<OtherConst> other)
            requires Const && (!OtherConst) &&
                     convertible_to<sentinel_t<V>, sentinel_t<Base>>
            : end_(std::move(other.end_)) {}

        constexpr sentinel_t<Base> base() const { return end_; }

        template<bool OtherConst>
            requires sentinel_for<
                sentinel_t<Base>,
                iterator_t<enumerate_maybe_const_t<OtherConst, V>>>
        friend constexpr bool operator==(const iterator<OtherConst>& value,
                                         const sentinel& bound) {
            return value.base() == bound.end_;
        }

        template<bool OtherConst>
            requires sized_sentinel_for<
                sentinel_t<Base>,
                iterator_t<enumerate_maybe_const_t<OtherConst, V>>>
        friend constexpr range_difference_t<
            enumerate_maybe_const_t<OtherConst, V>>
        operator-(const iterator<OtherConst>& value, const sentinel& bound) {
            return value.base() - bound.end_;
        }

        template<bool OtherConst>
            requires sized_sentinel_for<
                sentinel_t<Base>,
                iterator_t<enumerate_maybe_const_t<OtherConst, V>>>
        friend constexpr range_difference_t<
            enumerate_maybe_const_t<OtherConst, V>>
        operator-(const sentinel& bound, const iterator<OtherConst>& value) {
            return bound.end_ - value.base();
        }

        template<bool>
        friend class sentinel;
    };

    V base_;

public:
    constexpr enumerate_view()
        requires default_initializable<V> = default;

    constexpr explicit enumerate_view(V base) : base_(std::move(base)) {}

    constexpr auto begin()
        requires (!enumerate_simple_view<V>) {
        return iterator<false>(ranges::begin(base_), 0);
    }

    constexpr auto begin() const
        requires enumerate_range_with_movable_references<const V> {
        return iterator<true>(ranges::begin(base_), 0);
    }

    constexpr auto end()
        requires (!enumerate_simple_view<V>) {
        if constexpr (forward_range<V> && common_range<V> && sized_range<V>)
            return iterator<false>(ranges::end(base_), ranges::distance(base_));
        else
            return sentinel<false>(ranges::end(base_));
    }

    constexpr auto end() const
        requires enumerate_range_with_movable_references<const V> {
        if constexpr (forward_range<const V> && common_range<const V> &&
                      sized_range<const V>)
            return iterator<true>(ranges::end(base_), ranges::distance(base_));
        else
            return sentinel<true>(ranges::end(base_));
    }

    constexpr auto size() requires sized_range<V> {
        return ranges::size(base_);
    }

    constexpr auto size() const requires sized_range<const V> {
        return ranges::size(base_);
    }
#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_RESERVE_HINT)
    constexpr auto reserve_hint() requires approximately_sized_range<V> {
        return ranges::reserve_hint(base_);
    }
    constexpr auto reserve_hint() const
        requires approximately_sized_range<const V> {
        return ranges::reserve_hint(std::as_const(base_));
    }
#endif

    constexpr V base() const& requires copy_constructible<V> { return base_; }
    constexpr V base() && { return std::move(base_); }
};

template<typename V>
inline constexpr bool enable_borrowed_range<enumerate_view<V>> =
    borrowed_range<V>;

namespace detail {
template<typename T>
concept integer_like_with_usable_difference_type =
    signed_integral<T> ||
    (integral<T> && weakly_incrementable<T> &&
     signed_integral<iter_difference_t<T>>);

template<typename T, bool Signed = signed_integral<T>,
         bool WiderIteratorDifference =
             (sizeof(iter_difference_t<T>) > sizeof(T))>
struct repeat_iterator_difference {
    using type = T;
};

template<typename T>
struct repeat_iterator_difference<T, false, true> {
    using type = iter_difference_t<T>;
};

template<typename T>
struct repeat_iterator_difference<T, false, false> {
#if defined(__SIZEOF_INT128__)
    using type = conditional_t<(sizeof(__int128) > sizeof(T)), __int128,
                               make_signed_t<T>>;
#else
    using type = conditional_t<(sizeof(long long) > sizeof(T)), long long,
                               make_signed_t<T>>;
#endif
};

template<typename T>
using repeat_iterator_difference_t =
    typename repeat_iterator_difference<T>::type;
} /* namespace detail */

/* ???????????????????????????????????????????????????????????????
 * repeat_view - ???? bounded?unbounded ?????
 * ???????????????????????????????????????????????????????????????*/

template<typename T, typename Bound = unreachable_sentinel_t>
    requires move_constructible<T> && is_object_v<T> &&
             same_as<T, remove_cv_t<T>> &&
             semiregular<Bound> &&
             (same_as<Bound, unreachable_sentinel_t> ||
              detail::integer_like_with_usable_difference_type<Bound>)
class repeat_view : public view_interface<repeat_view<T, Bound>> {
    static constexpr bool bounded =
        !same_as<Bound, unreachable_sentinel_t>;
    using index_type = conditional_t<bounded, Bound, ptrdiff_t>;

    struct iterator {
        using iterator_category = random_access_iterator_tag;
        using iterator_concept = random_access_iterator_tag;
        using value_type = T;
        using difference_type =
            detail::repeat_iterator_difference_t<index_type>;
        using pointer = const T*;
        using reference = const T&;

        const T* value_;
        index_type index_;

        constexpr iterator() : value_(nullptr), index_(0) {}
        constexpr iterator(const T* value, index_type index)
            : value_(value), index_(index) {}

        constexpr const T& operator*() const { return *value_; }
        constexpr iterator& operator++() {
            ++index_;
            return *this;
        }
        constexpr iterator operator++(int) {
            auto copy = *this;
            ++*this;
            return copy;
        }

        constexpr iterator& operator--() {
            --index_;
            return *this;
        }
        constexpr iterator operator--(int) {
            auto copy = *this;
            --*this;
            return copy;
        }

        constexpr iterator& operator+=(difference_type offset) {
            if (offset >= 0) {
                index_ += static_cast<index_type>(offset);
            } else {
                index_ -= static_cast<index_type>(-(offset + 1)) + 1;
            }
            return *this;
        }
        constexpr iterator& operator-=(difference_type offset) {
            if (offset >= 0) {
                index_ -= static_cast<index_type>(offset);
            } else {
                index_ += static_cast<index_type>(-(offset + 1)) + 1;
            }
            return *this;
        }

        friend constexpr iterator operator+(iterator value,
                                            difference_type offset) {
            value += offset;
            return value;
        }
        friend constexpr iterator operator+(difference_type offset,
                                            iterator value) {
            value += offset;
            return value;
        }
        friend constexpr iterator operator-(iterator value,
                                            difference_type offset) {
            value -= offset;
            return value;
        }
        friend constexpr difference_type operator-(const iterator& left,
                                                   const iterator& right) {
            return left.index_ >= right.index_
                ? static_cast<difference_type>(left.index_ - right.index_)
                : -static_cast<difference_type>(right.index_ - left.index_);
        }

        constexpr const T& operator[](difference_type offset) const {
            return *(*this + offset);
        }

        friend constexpr bool operator==(const iterator& left,
                                         const iterator& right) {
            return left.index_ == right.index_;
        }
        friend constexpr bool operator!=(const iterator& left,
                                         const iterator& right) {
            return !(left == right);
        }
        friend constexpr auto operator<=>(const iterator& left,
                                          const iterator& right) {
            return left.index_ <=> right.index_;
        }

    };

    detail::reinitializable_box<T> value_;
    Bound bound_;

    static constexpr void validate_bound(Bound bound) {
        if constexpr (signed_integral<Bound>) {
            if (bound < 0) rin_panic("negative repeat bound");
        }
    }

public:
    repeat_view() requires default_initializable<T> = default;

    constexpr explicit repeat_view(const T& value, Bound bound = Bound())
        requires copy_constructible<T>
        : value_(value), bound_(bound) {
        validate_bound(bound_);
    }

    constexpr explicit repeat_view(T&& value, Bound bound = Bound())
        : value_(std::move(value)), bound_(bound) {
        validate_bound(bound_);
    }

    template<class... TArgs, class... BoundArgs>
        requires constructible_from<T, TArgs...> &&
                 constructible_from<Bound, BoundArgs...>
    constexpr explicit repeat_view(
        piecewise_construct_t, tuple<TArgs...> value_args,
        tuple<BoundArgs...> bound_args = tuple<>())
        : value_(make_from_tuple<T>(std::move(value_args))),
          bound_(make_from_tuple<Bound>(std::move(bound_args))) {
        validate_bound(bound_);
    }

    constexpr const T& value() const noexcept { return value_.get(); }

    constexpr auto begin() const {
        return iterator(std::addressof(value_.get()), 0);
    }

    constexpr auto end() const
        requires (!same_as<Bound, unreachable_sentinel_t>) {
        return iterator(std::addressof(value_.get()),
                        static_cast<index_type>(bound_));
    }

    constexpr auto end() const
        requires same_as<Bound, unreachable_sentinel_t> {
        return unreachable_sentinel;
    }

    constexpr auto size() const
        requires (!same_as<Bound, unreachable_sentinel_t>) {
        if constexpr (signed_integral<Bound>) {
            return static_cast<make_unsigned_t<Bound>>(bound_);
        } else {
            return bound_;
        }
    }
};

template<typename T>
repeat_view(T) -> repeat_view<decay_t<T>, unreachable_sentinel_t>;

template<typename T, typename Bound>
repeat_view(T, Bound) -> repeat_view<decay_t<T>, decay_t<Bound>>;
#endif

#if __cplusplus > 202002L
/* ???????????????????????????????????????????????????????????????
 * chunk_view - ????????? subrange ???
 * ???????????????????????????????????????????????????????????????*/

template<typename V>
    requires input_range<V>
class chunk_view : public view_interface<chunk_view<V>> {
    V base_;
    size_t count_;

    using base_iterator = iterator_t<V>;
    using base_sentinel = sentinel_t<V>;

    template<typename BI, typename BS>
    struct sentinel_impl;

    template<typename BI, typename BS>
    struct iterator_impl {
        using iterator_concept = forward_iterator_tag;
        using iterator_category = input_iterator_tag;
        using value_type = subrange<BI, BS>;
        using difference_type = iter_difference_t<BI>;
        using pointer = void;
        using reference = value_type;

        BI current_;
        BS end_;
        size_t count_ = 0u;
        bool empty_ = true;

        iterator_impl() = default;
        constexpr iterator_impl(BI current, BS end, size_t count, bool empty)
            : current_(current), end_(end), count_(count), empty_(empty) {}

        constexpr value_type operator*() const {
            auto last = current_;
            size_t left = count_;
            while (left != 0u && last != end_) {
                ++last;
                --left;
            }
            return value_type(current_, last);
        }

        constexpr iterator_impl& operator++() {
            if (empty_) return *this;
            size_t left = count_;
            while (left != 0u && current_ != end_) {
                ++current_;
                --left;
            }
            return *this;
        }

        constexpr iterator_impl operator++(int) {
            auto copy = *this;
            ++*this;
            return copy;
        }

        friend constexpr bool operator==(const iterator_impl& a,
                                         const iterator_impl& b) {
            return a.empty_ == b.empty_ &&
                   (a.empty_ || a.current_ == b.current_);
        }
        friend constexpr bool operator!=(const iterator_impl& a,
                                         const iterator_impl& b) {
            return !(a == b);
        }
        friend constexpr bool operator==(const iterator_impl& i,
                                         const sentinel_impl<BI, BS>& s) {
            return i.empty_ || i.current_ == s.end_;
        }
        friend constexpr bool operator!=(const iterator_impl& i,
                                         const sentinel_impl<BI, BS>& s) {
            return !(i == s);
        }
        friend constexpr bool operator==(const sentinel_impl<BI, BS>& s,
                                         const iterator_impl& i) {
            return i == s;
        }
        friend constexpr bool operator!=(const sentinel_impl<BI, BS>& s,
                                         const iterator_impl& i) {
            return !(i == s);
        }
    };

    template<typename BI, typename BS>
    struct sentinel_impl {
        BS end_;
        constexpr explicit sentinel_impl(BS end) : end_(end) {}
    };

public:
    chunk_view() = default;
    constexpr chunk_view(V base, size_t count)
        : base_(std::move(base)), count_(count) {}

    constexpr V base() const& { return base_; }
    constexpr V base() && { return std::move(base_); }

    constexpr auto begin() {
        return iterator_impl<base_iterator, base_sentinel>(
            ranges::begin(base_), ranges::end(base_), count_, count_ == 0u);
    }

    constexpr auto end() {
        return sentinel_impl<base_iterator, base_sentinel>(ranges::end(base_));
    }

    constexpr auto begin() const requires input_range<const V> {
        using const_iterator = iterator_t<const V>;
        using const_sentinel = sentinel_t<const V>;
        return iterator_impl<const_iterator, const_sentinel>(
            ranges::begin(std::as_const(base_)),
            ranges::end(std::as_const(base_)), count_, count_ == 0u);
    }

    constexpr auto end() const requires input_range<const V> {
        using const_iterator = iterator_t<const V>;
        using const_sentinel = sentinel_t<const V>;
        return sentinel_impl<const_iterator, const_sentinel>(
            ranges::end(std::as_const(base_)));
    }

    constexpr size_t size() requires sized_range<V> {
        if (count_ == 0u) return 0u;
        const size_t n = static_cast<size_t>(ranges::size(base_));
        return n / count_ + (n % count_ != 0u ? 1u : 0u);
    }

    constexpr size_t size() const requires sized_range<const V> {
        if (count_ == 0u) return 0u;
        const size_t n = static_cast<size_t>(
            ranges::size(std::as_const(base_)));
        return n / count_ + (n % count_ != 0u ? 1u : 0u);
    }
#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_RESERVE_HINT)
    constexpr auto reserve_hint() requires approximately_sized_range<V> {
        using difference_type = range_difference_t<V>;
        if (count_ == 0u) return make_unsigned_t<difference_type>(0);
        const difference_type hint = static_cast<difference_type>(
            ranges::reserve_hint(base_));
        const difference_type count = static_cast<difference_type>(count_);
        return static_cast<make_unsigned_t<difference_type>>(
            hint / count + (hint % count != 0 ? 1 : 0));
    }
    constexpr auto reserve_hint() const
        requires approximately_sized_range<const V> {
        using difference_type = range_difference_t<const V>;
        if (count_ == 0u) return make_unsigned_t<difference_type>(0);
        const difference_type hint = static_cast<difference_type>(
            ranges::reserve_hint(std::as_const(base_)));
        const difference_type count = static_cast<difference_type>(count_);
        return static_cast<make_unsigned_t<difference_type>>(
            hint / count + (hint % count != 0 ? 1 : 0));
    }
#endif
};

/* A single-pass source cannot form a chunk by advancing a copy of its
 * iterator: copies of an input iterator may share and consume the same
 * stream. Keep the cursor and the current chunk budget in the view itself;
 * both the outer chunk iterator and the inner chunk range refer to that
 * single cursor. */
template<typename V>
    requires input_range<V> && (!forward_range<V>)
class chunk_view<V> : public view_interface<chunk_view<V>> {
    using base_iterator = iterator_t<V>;
    using base_sentinel = sentinel_t<V>;

    V base_;
    size_t count_ = 0u;
    optional<base_iterator> current_;
    size_t remainder_ = 0u;

    class inner_iterator {
        chunk_view* parent_ = nullptr;

    public:
        using iterator_concept = input_iterator_tag;
        using iterator_category = input_iterator_tag;
        using pointer = void;
        using reference = range_reference_t<V>;
        using value_type = range_value_t<V>;
        using difference_type = range_difference_t<V>;

        constexpr inner_iterator() noexcept = default;

        constexpr explicit inner_iterator(chunk_view& parent) noexcept
            : parent_(&parent) {}

        constexpr const base_iterator& base() const { return *parent_->current_; }

        constexpr reference operator*() const {
            return **parent_->current_;
        }

        constexpr inner_iterator& operator++() {
            if (!parent_ || !parent_->current_ ||
                parent_->remainder_ == 0u)
                return *this;
            ++*parent_->current_;
            if (*parent_->current_ == ranges::end(parent_->base_))
                parent_->remainder_ = 0u;
            else
                --parent_->remainder_;
            return *this;
        }

        constexpr void operator++(int) { ++*this; }

        friend constexpr bool operator==(const inner_iterator& iterator,
                                         default_sentinel_t) {
            return !iterator.parent_ || !iterator.parent_->current_ ||
                   iterator.parent_->remainder_ == 0u;
        }

        friend constexpr bool operator==(default_sentinel_t sentinel,
                                         const inner_iterator& iterator) {
            return iterator == sentinel;
        }

        friend constexpr difference_type operator-(
            default_sentinel_t,
            const inner_iterator& iterator)
            requires sized_sentinel_for<base_sentinel, base_iterator> {
            if (!iterator.parent_ || !iterator.parent_->current_ ||
                iterator.parent_->remainder_ == 0u)
                return 0;
            const difference_type distance =
                ranges::end(iterator.parent_->base_) -
                *iterator.parent_->current_;
            const size_t available = distance > 0
                ? static_cast<size_t>(distance) : 0u;
            return static_cast<difference_type>(
                available < iterator.parent_->remainder_
                    ? available : iterator.parent_->remainder_);
        }

        friend constexpr difference_type operator-(
            const inner_iterator& iterator, default_sentinel_t sentinel)
            requires sized_sentinel_for<base_sentinel, base_iterator> {
            return -(sentinel - iterator);
        }

        friend constexpr iter_rvalue_reference_t<base_iterator> iter_move(
            const inner_iterator& iterator)
            noexcept(noexcept(ranges::iter_move(
                *iterator.parent_->current_))) {
            return ranges::iter_move(*iterator.parent_->current_);
        }

        friend constexpr void iter_swap(const inner_iterator& left,
                                        const inner_iterator& right)
            noexcept(noexcept(ranges::iter_swap(
                *left.parent_->current_, *right.parent_->current_)))
            requires indirectly_swappable<base_iterator> {
            ranges::iter_swap(*left.parent_->current_,
                              *right.parent_->current_);
        }
    };

    class chunk_range : public view_interface<chunk_range> {
        chunk_view* parent_;

    public:
        constexpr explicit chunk_range(chunk_view& parent) noexcept
            : parent_(&parent) {}

        constexpr inner_iterator begin() const noexcept {
            return inner_iterator(*parent_);
        }

        constexpr default_sentinel_t end() const noexcept {
            return default_sentinel;
        }

        constexpr size_t size() const
            requires sized_sentinel_for<base_sentinel, base_iterator> {
            if (!parent_->current_ || parent_->remainder_ == 0u) return 0u;
            const auto distance = ranges::end(parent_->base_) -
                                  *parent_->current_;
            const size_t available = distance > 0
                ? static_cast<size_t>(distance) : 0u;
            return available < parent_->remainder_
                ? available : parent_->remainder_;
        }
#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_RESERVE_HINT)
        constexpr size_t reserve_hint() const noexcept {
            return parent_->remainder_;
        }
#endif
    };

    class outer_iterator {
        chunk_view* parent_;

    public:
        using iterator_concept = input_iterator_tag;
        using iterator_category = input_iterator_tag;
        using pointer = void;
        using value_type = chunk_range;
        using reference = value_type;
        using difference_type = range_difference_t<V>;

        constexpr outer_iterator() noexcept : parent_(nullptr) {}
        constexpr explicit outer_iterator(chunk_view& parent) noexcept
            : parent_(&parent) {}

        constexpr value_type operator*() const { return value_type(*parent_); }

        constexpr outer_iterator& operator++() {
            if (!parent_ || !parent_->current_) return *this;
            while (parent_->remainder_ != 0u &&
                   *parent_->current_ != ranges::end(parent_->base_)) {
                ++*parent_->current_;
                --parent_->remainder_;
            }
            parent_->remainder_ = parent_->count_;
            return *this;
        }

        constexpr void operator++(int) { ++*this; }

        friend constexpr bool operator==(const outer_iterator& iterator,
                                         default_sentinel_t) {
            return !iterator.parent_ || !iterator.parent_->current_ ||
                   (*iterator.parent_->current_ ==
                        ranges::end(iterator.parent_->base_) &&
                    iterator.parent_->remainder_ != 0u);
        }

        friend constexpr bool operator==(default_sentinel_t sentinel,
                                         const outer_iterator& iterator) {
            return iterator == sentinel;
        }

        friend constexpr difference_type operator-(
            default_sentinel_t,
            const outer_iterator& iterator)
            requires sized_sentinel_for<base_sentinel, base_iterator> {
            if (!iterator.parent_ || !iterator.parent_->current_ ||
                iterator.parent_->count_ == 0u)
                return 0;
            const difference_type signed_distance =
                ranges::end(iterator.parent_->base_) -
                *iterator.parent_->current_;
            const size_t distance = signed_distance > 0
                ? static_cast<size_t>(signed_distance) : 0u;
            const size_t remainder = iterator.parent_->remainder_;
            const size_t count = iterator.parent_->count_;
            if (distance < remainder)
                return distance == 0u ? 0 : 1;
            if (count == 0u) return 0;
            const size_t after_first = distance - remainder;
            return static_cast<difference_type>(
                after_first / count +
                (after_first % count != 0u ? 1u : 0u) + 1u);
        }

        friend constexpr difference_type operator-(
            const outer_iterator& iterator, default_sentinel_t sentinel)
            requires sized_sentinel_for<base_sentinel, base_iterator> {
            return -(sentinel - iterator);
        }
    };

public:
    chunk_view() requires default_initializable<V> = default;

    constexpr chunk_view(V base, size_t count)
        : base_(std::move(base)), count_(count) {}

    constexpr chunk_view(const chunk_view& other)
        requires copy_constructible<V>
        : base_(other.base_), count_(other.count_) {}

    constexpr chunk_view(const chunk_view&)
        requires (!copy_constructible<V>) = delete;

    constexpr chunk_view(chunk_view&&) = default;

    constexpr chunk_view& operator=(const chunk_view& other)
        requires copyable<V> {
        if (this == &other) return *this;
        current_.reset();
        remainder_ = 0u;
        base_ = other.base_;
        count_ = other.count_;
        return *this;
    }

    constexpr chunk_view& operator=(const chunk_view&)
        requires (!copyable<V>) = delete;

    constexpr chunk_view& operator=(chunk_view&&) = default;

    constexpr V base() const& requires copy_constructible<V> { return base_; }
    constexpr V base() && { return std::move(base_); }

    constexpr outer_iterator begin() {
        if (count_ == 0u) {
            current_.reset();
            remainder_ = 0u;
        } else {
            current_.emplace(ranges::begin(base_));
            remainder_ = count_;
        }
        return outer_iterator(*this);
    }

    constexpr default_sentinel_t end() const noexcept {
        return default_sentinel;
    }

    constexpr size_t size() requires sized_range<V> {
        if (count_ == 0u) return 0u;
        const size_t n = static_cast<size_t>(ranges::size(base_));
        return n / count_ + (n % count_ != 0u ? 1u : 0u);
    }

    constexpr size_t size() const requires sized_range<const V> {
        if (count_ == 0u) return 0u;
        const size_t n = static_cast<size_t>(
            ranges::size(std::as_const(base_)));
        return n / count_ + (n % count_ != 0u ? 1u : 0u);
    }
#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_RESERVE_HINT)
    constexpr auto reserve_hint() requires approximately_sized_range<V> {
        using difference_type = range_difference_t<V>;
        if (count_ == 0u) return make_unsigned_t<difference_type>(0);
        const difference_type hint = static_cast<difference_type>(
            ranges::reserve_hint(base_));
        const difference_type count = static_cast<difference_type>(count_);
        return static_cast<make_unsigned_t<difference_type>>(
            hint / count + (hint % count != 0 ? 1 : 0));
    }
    constexpr auto reserve_hint() const
        requires approximately_sized_range<const V> {
        using difference_type = range_difference_t<const V>;
        if (count_ == 0u) return make_unsigned_t<difference_type>(0);
        const difference_type hint = static_cast<difference_type>(
            ranges::reserve_hint(std::as_const(base_)));
        const difference_type count = static_cast<difference_type>(count_);
        return static_cast<make_unsigned_t<difference_type>>(
            hint / count + (hint % count != 0 ? 1 : 0));
    }
#endif
};

template<typename R>
chunk_view(R&&, size_t) -> chunk_view<owning_view<R>>;

template<typename V>
inline constexpr bool enable_borrowed_range<chunk_view<V>> =
    forward_range<V> && borrowed_range<V>;
#endif

#if __cplusplus > 202002L
/* ???????????????????????????????????????????????????????????????
 * slide_view - ??????? window ?????
 * ???????????????????????????????????????????????????????????????*/

template<typename R>
concept slide_caches_nothing = random_access_range<R> && sized_range<R>;

template<typename R>
concept slide_caches_last = !slide_caches_nothing<R> &&
    bidirectional_range<R> && common_range<R>;

template<typename R>
concept slide_caches_first = !slide_caches_nothing<R> &&
    !slide_caches_last<R>;

template<typename R>
concept slide_simple_view = view<R> && range<const R> &&
    same_as<iterator_t<R>, iterator_t<const R>> &&
    same_as<sentinel_t<R>, sentinel_t<const R>>;

template<typename V>
    requires forward_range<V>
class slide_view : public view_interface<slide_view<V>> {
    using difference_type = range_difference_t<V>;
    using base_iterator = iterator_t<V>;
    using base_sentinel = sentinel_t<V>;

    V base_;
    difference_type count_{};
    non_propagating_cache<base_iterator> first_cache_;
    non_propagating_cache<base_iterator> last_cache_;

    struct sentinel_impl;

    template<bool Const>
    class iterator_impl {
        using Base = conditional_t<Const, const V, V>;
        using BI = iterator_t<Base>;
        using base_difference_type = range_difference_t<Base>;

        BI current_{};
        BI last_ele_{};
        base_difference_type count_{};

        template<bool>
        friend class iterator_impl;
        friend struct sentinel_impl;

    public:
        using iterator_category = input_iterator_tag;
        using iterator_concept = conditional_t<
            random_access_range<Base>, random_access_iterator_tag,
            conditional_t<bidirectional_range<Base>,
                         bidirectional_iterator_tag, forward_iterator_tag>>;
        using value_type = subrange<counted_iterator<BI>, default_sentinel_t>;
        using difference_type = base_difference_type;
        using pointer = void;
        using reference = value_type;

        constexpr iterator_impl() = default;

        constexpr iterator_impl(BI current, base_difference_type count)
            requires (!slide_caches_first<Base>)
            : current_(std::move(current)), count_(count) {}

        constexpr iterator_impl(BI current, BI last_ele,
                                base_difference_type count)
            requires slide_caches_first<Base>
            : current_(std::move(current)), last_ele_(std::move(last_ele)),
              count_(count) {}

        template<bool OtherConst>
        constexpr iterator_impl(iterator_impl<OtherConst> other)
            requires Const && (!OtherConst) &&
                     convertible_to<iterator_t<V>, iterator_t<Base>>
            : current_(std::move(other.current_)),
              count_(static_cast<base_difference_type>(other.count_)) {
            if constexpr (slide_caches_first<Base>) {
                if constexpr (slide_caches_first<V>) {
                    last_ele_ = std::move(other.last_ele_);
                } else {
                    last_ele_ = current_;
                    for (base_difference_type remaining = count_ - 1;
                         remaining > 0; --remaining) {
                        ++last_ele_;
                    }
                }
            }
        }

        constexpr value_type operator*() const {
            return value_type(counted_iterator<BI>(current_, count_),
                              default_sentinel);
        }

        constexpr iterator_impl& operator++() {
            ++current_;
            if constexpr (slide_caches_first<Base>) ++last_ele_;
            return *this;
        }

        constexpr iterator_impl operator++(int) {
            auto copy = *this;
            ++*this;
            return copy;
        }

        constexpr iterator_impl& operator--()
            requires bidirectional_range<Base> {
            --current_;
            if constexpr (slide_caches_first<Base>) --last_ele_;
            return *this;
        }

        constexpr iterator_impl operator--(int)
            requires bidirectional_range<Base> {
            auto copy = *this;
            --*this;
            return copy;
        }

        constexpr iterator_impl& operator+=(difference_type offset)
            requires random_access_range<Base> {
            current_ += offset;
            if constexpr (slide_caches_first<Base>) last_ele_ += offset;
            return *this;
        }

        constexpr iterator_impl& operator-=(difference_type offset)
            requires random_access_range<Base> {
            current_ -= offset;
            if constexpr (slide_caches_first<Base>) last_ele_ -= offset;
            return *this;
        }

        constexpr value_type operator[](difference_type offset) const
            requires random_access_range<Base> {
            return value_type(
                counted_iterator<BI>(current_ + offset, count_),
                default_sentinel);
        }

        friend constexpr bool operator==(const iterator_impl& left,
                                         const iterator_impl& right) {
            if constexpr (slide_caches_first<Base>)
                return left.last_ele_ == right.last_ele_;
            else
                return left.current_ == right.current_;
        }

        friend constexpr bool operator<(const iterator_impl& left,
                                        const iterator_impl& right)
            requires random_access_range<Base> {
            return left.current_ < right.current_;
        }

        friend constexpr bool operator>(const iterator_impl& left,
                                        const iterator_impl& right)
            requires random_access_range<Base> {
            return right < left;
        }

        friend constexpr bool operator<=(const iterator_impl& left,
                                         const iterator_impl& right)
            requires random_access_range<Base> {
            return !(right < left);
        }

        friend constexpr bool operator>=(const iterator_impl& left,
                                         const iterator_impl& right)
            requires random_access_range<Base> {
            return !(left < right);
        }

        friend constexpr auto operator<=>(const iterator_impl& left,
                                          const iterator_impl& right)
            requires random_access_range<Base> &&
                     three_way_comparable<BI> {
            return left.current_ <=> right.current_;
        }

        friend constexpr iterator_impl operator+(
            const iterator_impl& value, difference_type offset)
            requires random_access_range<Base> {
            auto result = value;
            result += offset;
            return result;
        }

        friend constexpr iterator_impl operator+(
            difference_type offset, const iterator_impl& value)
            requires random_access_range<Base> {
            return value + offset;
        }

        friend constexpr iterator_impl operator-(
            const iterator_impl& value, difference_type offset)
            requires random_access_range<Base> {
            auto result = value;
            result -= offset;
            return result;
        }

        friend constexpr difference_type operator-(
            const iterator_impl& left, const iterator_impl& right)
            requires sized_sentinel_for<BI, BI> {
            if constexpr (slide_caches_first<Base>)
                return left.last_ele_ - right.last_ele_;
            else
                return left.current_ - right.current_;
        }
    };

    struct sentinel_impl {
        base_sentinel end_{};

        constexpr sentinel_impl() = default;
        constexpr explicit sentinel_impl(base_sentinel end)
            : end_(std::move(end)) {}

        friend constexpr bool operator==(const iterator_impl<false>& value,
                                         const sentinel_impl& bound) {
            return value.last_ele_ == bound.end_;
        }

        friend constexpr difference_type operator-(
            const iterator_impl<false>& value, const sentinel_impl& bound)
            requires sized_sentinel_for<base_sentinel, base_iterator> {
            return value.last_ele_ - bound.end_;
        }

        friend constexpr difference_type operator-(
            const sentinel_impl& bound, const iterator_impl<false>& value)
            requires sized_sentinel_for<base_sentinel, base_iterator> {
            return bound.end_ - value.last_ele_;
        }
    };

public:
    constexpr slide_view() = default;

    constexpr explicit slide_view(V base, difference_type count)
        : base_(std::move(base)), count_(count > 0 ? count : 0) {}

    constexpr V base() const& requires copy_constructible<V> { return base_; }
    constexpr V base() && { return std::move(base_); }

    constexpr auto begin()
        requires (!(slide_simple_view<V> && slide_caches_nothing<const V>)) {
        auto first = ranges::begin(base_);
        if constexpr (slide_caches_first<V>) {
            if (!first_cache_.has_value()) {
                auto last_ele = first;
                const auto end = ranges::end(base_);
                if (count_ == 0) {
                    while (last_ele != end) ++last_ele;
                } else {
                    difference_type remaining = count_ - 1;
                    while (remaining > 0 && last_ele != end) {
                        ++last_ele;
                        --remaining;
                    }
                }
                first_cache_.emplace(std::move(last_ele));
            }
            return iterator_impl<false>(
                std::move(first), first_cache_.value(), count_);
        } else {
            return iterator_impl<false>(std::move(first), count_);
        }
    }

    constexpr auto begin() const
        requires slide_caches_nothing<const V> {
        using const_difference_type = range_difference_t<const V>;
        return iterator_impl<true>(
            ranges::begin(base_), static_cast<const_difference_type>(count_));
    }

    constexpr auto end()
        requires (!(slide_simple_view<V> && slide_caches_nothing<const V>)) {
        if constexpr (slide_caches_nothing<V>) {
            return begin() + static_cast<difference_type>(size());
        } else if constexpr (slide_caches_last<V>) {
            if (count_ == 0)
                return iterator_impl<false>(ranges::begin(base_), count_);
            if (!last_cache_.has_value()) {
                auto last = ranges::end(base_);
                auto first = ranges::begin(base_);
                difference_type remaining = count_ - 1;
                while (remaining > 0 && last != first) {
                    --last;
                    --remaining;
                }
                last_cache_.emplace(std::move(last));
            }
            return iterator_impl<false>(last_cache_.value(), count_);
        } else if constexpr (common_range<V>) {
            auto last = ranges::end(base_);
            return iterator_impl<false>(last, last, count_);
        } else {
            return sentinel_impl(ranges::end(base_));
        }
    }

    constexpr auto end() const
        requires slide_caches_nothing<const V> {
        using const_difference_type = range_difference_t<const V>;
        return begin() + static_cast<const_difference_type>(size());
    }

    constexpr auto size() requires sized_range<V> {
        using size_type = make_unsigned_t<difference_type>;
        if (count_ == 0) return size_type(0);
        const difference_type distance =
            static_cast<difference_type>(ranges::size(base_));
        const difference_type result = distance - count_ + 1;
        return result > 0 ? static_cast<size_type>(result) : size_type(0);
    }

    constexpr auto size() const requires sized_range<const V> {
        using const_difference_type = range_difference_t<const V>;
        using size_type = make_unsigned_t<const_difference_type>;
        if (count_ == 0) return size_type(0);
        const const_difference_type distance = static_cast<const_difference_type>(
            ranges::size(base_));
        const const_difference_type result =
            distance - static_cast<const_difference_type>(count_) + 1;
        return result > 0 ? static_cast<size_type>(result) : size_type(0);
    }
#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_RESERVE_HINT)
    constexpr auto reserve_hint() requires approximately_sized_range<V> {
        auto hint = static_cast<difference_type>(ranges::reserve_hint(base_));
        auto result = hint - count_ + 1;
        if (result < 0) result = 0;
        return static_cast<make_unsigned_t<difference_type>>(result);
    }
    constexpr auto reserve_hint() const
        requires approximately_sized_range<const V> {
        using const_difference_type = range_difference_t<const V>;
        auto hint = static_cast<const_difference_type>(
            ranges::reserve_hint(std::as_const(base_)));
        auto result = hint - static_cast<const_difference_type>(count_) + 1;
        if (result < 0) result = 0;
        return static_cast<make_unsigned_t<const_difference_type>>(result);
    }
#endif
};

template<typename V>
inline constexpr bool enable_borrowed_range<slide_view<V>> =
    borrowed_range<V>;
#endif

#if __cplusplus > 202002L
/* ???????????????????????????????????????????????????????????????
 * stride_view - ????????????
 * ???????????????????????????????????????????????????????????????*/

template<bool Forward, typename I>
struct stride_iterator_category_base {};

template<typename I>
struct stride_iterator_category_base<true, I> {
    using base_category = typename iterator_traits<I>::iterator_category;
    using iterator_category = conditional_t<
        derived_from<base_category, random_access_iterator_tag>,
        random_access_iterator_tag, base_category>;
};

template<typename R>
concept stride_simple_view = view<R> && range<const R> &&
    same_as<iterator_t<R>, iterator_t<const R>> &&
    same_as<sentinel_t<R>, sentinel_t<const R>>;

template<typename V>
    requires view<V> && input_range<V>
class stride_view : public view_interface<stride_view<V>> {
    using difference_type = range_difference_t<V>;

    V base_;
    difference_type step_{1};
    bool empty_{};

    template<bool Const>
    class iterator_impl : public stride_iterator_category_base<
        forward_range<conditional_t<Const, const V, V>>,
        iterator_t<conditional_t<Const, const V, V>>> {
        using Base = conditional_t<Const, const V, V>;
        using BI = iterator_t<Base>;
        using BS = sentinel_t<Base>;
        using Parent = conditional_t<Const, const stride_view, stride_view>;

        BI current_{};
        BS end_{};
        range_difference_t<Base> step_{};
        range_difference_t<Base> missing_{};
        bool empty_{};

        template<bool>
        friend class iterator_impl;

        static constexpr range_difference_t<Base> div_ceil(
            range_difference_t<Base> value,
            range_difference_t<Base> divisor) {
            return value / divisor + (value % divisor > 0 ? 1 : 0);
        }

        constexpr range_difference_t<Base> advance_bounded(
            range_difference_t<Base> count) {
            while (count > 0 && current_ != end_) {
                ++current_;
                --count;
            }
            return count;
        }

    public:
        using iterator_concept = conditional_t<
            random_access_range<Base>, random_access_iterator_tag,
            conditional_t<bidirectional_range<Base>,
                          bidirectional_iterator_tag,
                          conditional_t<forward_range<Base>,
                                        forward_iterator_tag,
                                        input_iterator_tag>>>;
        using value_type = range_value_t<Base>;
        using difference_type = range_difference_t<Base>;

        constexpr iterator_impl()
            requires default_initializable<BI> = default;

        constexpr iterator_impl(Parent* parent, BI current,
                                difference_type missing = 0,
                                bool empty = false)
            : current_(std::move(current)), end_(ranges::end(parent->base_)),
              step_(static_cast<difference_type>(parent->step_)),
              missing_(missing), empty_(empty || parent->empty_) {}

        template<bool OtherConst>
        constexpr iterator_impl(iterator_impl<OtherConst> other)
            requires Const && (!OtherConst) &&
                     convertible_to<iterator_t<V>, BI> &&
                     convertible_to<sentinel_t<V>, BS>
            : current_(std::move(other.current_)), end_(std::move(other.end_)),
              step_(other.step_),
              missing_(other.missing_), empty_(other.empty_) {}

        constexpr BI&& base() && { return std::move(current_); }
        constexpr const BI& base() const& noexcept { return current_; }

        constexpr decltype(auto) operator*() const { return *current_; }

        constexpr iterator_impl& operator++() {
            if (empty_) return *this;
            missing_ = advance_bounded(step_);
            return *this;
        }

        constexpr void operator++(int)
            requires (!forward_range<Base>) {
            ++*this;
        }

        constexpr iterator_impl operator++(int)
            requires forward_range<Base> {
            auto copy = *this;
            ++*this;
            return copy;
        }

        constexpr iterator_impl& operator--()
            requires bidirectional_range<Base> {
            if (empty_) return *this;
            difference_type remaining = step_ - missing_;
            while (remaining > 0) {
                --current_;
                --remaining;
            }
            missing_ = 0;
            return *this;
        }

        constexpr iterator_impl operator--(int)
            requires bidirectional_range<Base> {
            auto copy = *this;
            --*this;
            return copy;
        }

        constexpr iterator_impl& operator+=(difference_type offset)
            requires random_access_range<Base> {
            if (empty_ || offset == 0) return *this;
            if (offset > 0) {
                current_ += step_ * (offset - 1);
                missing_ = advance_bounded(step_);
            } else {
                current_ += step_ * offset + missing_;
                missing_ = 0;
            }
            return *this;
        }

        constexpr iterator_impl& operator-=(difference_type offset)
            requires random_access_range<Base> {
            return *this += -offset;
        }

        constexpr decltype(auto) operator[](difference_type offset) const
            requires random_access_range<Base> {
            return *(*this + offset);
        }

        friend constexpr bool operator==(const iterator_impl& left,
                                         default_sentinel_t) {
            return left.empty_ || left.current_ == left.end_;
        }

        friend constexpr bool operator==(const iterator_impl& left,
                                         const iterator_impl& right)
            requires equality_comparable<BI> {
            if (left.empty_ || right.empty_)
                return left.empty_ && right.empty_;
            return left.current_ == right.current_;
        }

        friend constexpr bool operator<(const iterator_impl& left,
                                        const iterator_impl& right)
            requires random_access_range<Base> {
            return left.current_ < right.current_;
        }

        friend constexpr bool operator>(const iterator_impl& left,
                                        const iterator_impl& right)
            requires random_access_range<Base> {
            return right < left;
        }

        friend constexpr bool operator<=(const iterator_impl& left,
                                         const iterator_impl& right)
            requires random_access_range<Base> {
            return !(right < left);
        }

        friend constexpr bool operator>=(const iterator_impl& left,
                                         const iterator_impl& right)
            requires random_access_range<Base> {
            return !(left < right);
        }

        friend constexpr auto operator<=>(const iterator_impl& left,
                                          const iterator_impl& right)
            requires random_access_range<Base> && three_way_comparable<BI> {
            return left.current_ <=> right.current_;
        }

        friend constexpr iterator_impl operator+(
            const iterator_impl& value, difference_type offset)
            requires random_access_range<Base> {
            auto result = value;
            result += offset;
            return result;
        }

        friend constexpr iterator_impl operator+(
            difference_type offset, const iterator_impl& value)
            requires random_access_range<Base> {
            return value + offset;
        }

        friend constexpr iterator_impl operator-(
            const iterator_impl& value, difference_type offset)
            requires random_access_range<Base> {
            auto result = value;
            result -= offset;
            return result;
        }

        friend constexpr difference_type operator-(
            const iterator_impl& left, const iterator_impl& right)
            requires sized_sentinel_for<BI, BI> {
            if (left.empty_ || right.empty_) return 0;
            const difference_type distance = left.current_ - right.current_;
            if constexpr (forward_range<Base>) {
                return (distance + left.missing_ - right.missing_) /
                       left.step_;
            } else {
                return distance < 0
                    ? -div_ceil(-distance, left.step_)
                    : div_ceil(distance, left.step_);
            }
        }

        friend constexpr difference_type operator-(
            default_sentinel_t, const iterator_impl& value)
            requires sized_sentinel_for<BS, BI> {
            if (value.empty_) return 0;
            return div_ceil(value.end_ - value.current_, value.step_);
        }

        friend constexpr difference_type operator-(
            const iterator_impl& value, default_sentinel_t sentinel)
            requires sized_sentinel_for<BS, BI> {
            return -(sentinel - value);
        }

        friend constexpr iter_rvalue_reference_t<BI> iter_move(
            const iterator_impl& value)
            noexcept(noexcept(ranges::iter_move(value.current_))) {
            return ranges::iter_move(value.current_);
        }

        friend constexpr void iter_swap(const iterator_impl& left,
                                        const iterator_impl& right)
            noexcept(noexcept(ranges::iter_swap(left.current_,
                                                 right.current_)))
            requires indirectly_swappable<BI> {
            ranges::iter_swap(left.current_, right.current_);
        }
    };

public:
    constexpr stride_view() requires default_initializable<V> = default;

    constexpr explicit stride_view(V base, difference_type step)
        : base_(std::move(base)), step_(step) {
        if (step <= 0) rin_panic("stride must be positive");
    }

    constexpr V base() const& requires copy_constructible<V> { return base_; }
    constexpr V base() && { return std::move(base_); }

    constexpr difference_type stride() const noexcept { return step_; }

    constexpr auto begin()
        requires (!stride_simple_view<V>) {
        return iterator_impl<false>(this, ranges::begin(base_), 0, empty_);
    }

    constexpr auto end()
        requires (!stride_simple_view<V>) {
        if constexpr (common_range<V> && sized_range<V> &&
                      forward_range<V>) {
            const difference_type missing = step_ <= 0
                ? 0
                : (step_ - ranges::distance(base_) % step_) % step_;
            return iterator_impl<false>(
                this, ranges::end(base_), missing, empty_);
        } else if constexpr (common_range<V> &&
                             !bidirectional_range<V>) {
            return iterator_impl<false>(
                this, ranges::end(base_), 0, empty_);
        } else {
            return default_sentinel;
        }
    }

    constexpr auto begin() const
        requires input_range<const V> {
        return iterator_impl<true>(this, ranges::begin(base_), 0, empty_);
    }

    constexpr auto end() const
        requires input_range<const V> {
        if constexpr (common_range<const V> && sized_range<const V> &&
                      forward_range<const V>) {
            using const_difference_type = range_difference_t<const V>;
            const const_difference_type step =
                static_cast<const_difference_type>(step_);
            const const_difference_type missing = step <= 0
                ? 0
                : (step - ranges::distance(base_) % step) % step;
            return iterator_impl<true>(
                this, ranges::end(base_), missing, empty_);
        } else if constexpr (common_range<const V> &&
                             !bidirectional_range<const V>) {
            return iterator_impl<true>(this, ranges::end(base_), 0, empty_);
        } else {
            return default_sentinel;
        }
    }

    constexpr auto size() requires sized_range<V> {
        using size_type = make_unsigned_t<difference_type>;
        if (empty_) return size_type(0);
        const difference_type distance =
            static_cast<difference_type>(ranges::size(base_));
        return static_cast<size_type>(
            distance / step_ + (distance % step_ != 0 ? 1 : 0));
    }

    constexpr auto size() const requires sized_range<const V> {
        using const_difference_type = range_difference_t<const V>;
        using size_type = make_unsigned_t<const_difference_type>;
        if (empty_) return size_type(0);
        const const_difference_type distance =
            static_cast<const_difference_type>(ranges::size(base_));
        const const_difference_type step =
            static_cast<const_difference_type>(step_);
        return static_cast<size_type>(
            distance / step + (distance % step != 0 ? 1 : 0));
    }
#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_RESERVE_HINT)
    constexpr auto reserve_hint() requires approximately_sized_range<V> {
        const difference_type hint = static_cast<difference_type>(
            ranges::reserve_hint(base_));
        /* ceil(hint / step_) without the helper, which is scoped to the iterator. */
        return static_cast<make_unsigned_t<difference_type>>(
            hint / step_ + (hint % step_ != 0 ? 1 : 0));
    }
    constexpr auto reserve_hint() const
        requires approximately_sized_range<const V> {
        using const_difference_type = range_difference_t<const V>;
        const const_difference_type hint = static_cast<const_difference_type>(
            ranges::reserve_hint(std::as_const(base_)));
        const const_difference_type step =
            static_cast<const_difference_type>(step_);
        return static_cast<make_unsigned_t<const_difference_type>>(
            hint / step + (hint % step != 0 ? 1 : 0));
    }
#endif
};

template<typename V>
inline constexpr bool enable_borrowed_range<stride_view<V>> =
    borrowed_range<V>;
#endif

#if __cplusplus > 202002L
/* ???????????????????????????????????????????????????????????????
 * chunk_by_view - ?? predicate ????????
 * ???????????????????????????????????????????????????????????????*/

template<typename V, bool = forward_range<const V>>
struct chunk_by_const_cache_storage {};

template<typename V>
struct chunk_by_const_cache_storage<V, true> {
    non_propagating_cache<iterator_t<const V>> begin_next_;
};

template<typename V, typename Pred>
    requires view<V> && forward_range<V> && is_object_v<Pred> &&
             copy_constructible<Pred> &&
             predicate<Pred&, range_reference_t<V>, range_reference_t<V>>
class chunk_by_view : public view_interface<chunk_by_view<V, Pred>> {
    V base_;
    Pred pred_;
    using base_iterator = iterator_t<V>;
    non_propagating_cache<base_iterator> begin_next_;
    mutable chunk_by_const_cache_storage<V> const_begin_next_;

    template<typename Base, typename Predicate>
    static constexpr iterator_t<Base> find_next_impl(
        Base& base, Predicate& pred, iterator_t<Base> current) {
        auto previous = current;
        const auto end = ranges::end(base);
        if (previous == end) return previous;
        auto next = previous;
        ++next;
        while (next != end && std::invoke(pred, *previous, *next)) {
            previous = next;
            ++next;
        }
        return next;
    }

    template<typename Base, typename Predicate>
    static constexpr iterator_t<Base> find_prev_impl(
        Base& base, Predicate& pred, iterator_t<Base> current)
        requires bidirectional_range<Base> {
        const auto first = ranges::begin(base);
        auto previous = current;
        --previous;
        while (previous != first) {
            auto before = previous;
            --before;
            if (!std::invoke(pred, *before, *previous)) break;
            previous = before;
        }
        return previous;
    }

    constexpr base_iterator find_next(base_iterator current) {
        return find_next_impl(base_, pred_, std::move(current));
    }

    template<typename Base = const V>
    constexpr iterator_t<Base> find_next(iterator_t<Base> current) const
        requires same_as<Base, const V> && forward_range<Base> &&
                 predicate<const Pred&, range_reference_t<Base>,
                           range_reference_t<Base>> {
        return find_next_impl(base_, pred_, std::move(current));
    }

    constexpr base_iterator find_prev(base_iterator current)
        requires bidirectional_range<V> {
        return find_prev_impl(base_, pred_, std::move(current));
    }

    template<typename Base = const V>
    constexpr iterator_t<Base> find_prev(iterator_t<Base> current) const
        requires same_as<Base, const V> && bidirectional_range<Base> &&
                 predicate<const Pred&, range_reference_t<Base>,
                           range_reference_t<Base>> {
        return find_prev_impl(base_, pred_, std::move(current));
    }

    template<bool Const>
    class iterator_impl {
        using Base = conditional_t<Const, const V, V>;
        using BI = iterator_t<Base>;
        using Parent = conditional_t<Const, const chunk_by_view,
                                     chunk_by_view>;

        Parent* parent_ = nullptr;
        BI current_{};
        BI next_{};

        template<bool>
        friend class iterator_impl;

    public:
        using iterator_category = input_iterator_tag;
        using iterator_concept = conditional_t<
            bidirectional_range<Base>, bidirectional_iterator_tag,
            forward_iterator_tag>;
        using value_type = subrange<BI>;
        using difference_type = range_difference_t<Base>;

        constexpr iterator_impl() = default;
        constexpr iterator_impl(Parent& parent, BI current, BI next)
            : parent_(std::addressof(parent)), current_(std::move(current)),
              next_(std::move(next)) {}

        template<bool OtherConst>
        constexpr iterator_impl(iterator_impl<OtherConst> other)
            requires Const && (!OtherConst) &&
                     convertible_to<iterator_t<V>, BI>
            : parent_(other.parent_), current_(std::move(other.current_)),
              next_(std::move(other.next_)) {}

        constexpr value_type operator*() const {
            return value_type(current_, next_);
        }

        constexpr iterator_impl& operator++() {
            current_ = next_;
            next_ = parent_->find_next(current_);
            return *this;
        }

        constexpr iterator_impl operator++(int) {
            auto copy = *this;
            ++*this;
            return copy;
        }

        constexpr iterator_impl& operator--()
            requires bidirectional_range<Base> {
            next_ = current_;
            current_ = parent_->find_prev(next_);
            return *this;
        }

        constexpr iterator_impl operator--(int)
            requires bidirectional_range<Base> {
            auto copy = *this;
            --*this;
            return copy;
        }

        friend constexpr bool operator==(const iterator_impl& a,
                                         const iterator_impl& b) {
            return a.current_ == b.current_;
        }

        friend constexpr bool operator==(const iterator_impl& value,
                                         default_sentinel_t) {
            return value.current_ == value.next_;
        }
    };

public:
    chunk_by_view()
        requires default_initializable<V> && default_initializable<Pred> =
        default;

    constexpr chunk_by_view(V base, Pred pred)
        : base_(std::move(base)), pred_(std::move(pred)) {}

    constexpr V base() const& requires copy_constructible<V> { return base_; }
    constexpr V base() && { return std::move(base_); }

    constexpr const Pred& pred() const noexcept { return pred_; }

    constexpr auto begin() {
        auto first = ranges::begin(base_);
        if (!begin_next_.has_value()) {
            begin_next_.emplace(find_next(first));
        }
        return iterator_impl<false>(*this, std::move(first),
                                    begin_next_.value());
    }

    constexpr auto end() {
        if constexpr (common_range<V>) {
            auto last = ranges::end(base_);
            return iterator_impl<false>(*this, last, last);
        } else {
            return default_sentinel;
        }
    }

    constexpr auto begin() const
        requires forward_range<const V> &&
                 predicate<const Pred&, range_reference_t<const V>,
                           range_reference_t<const V>> {
        auto first = ranges::begin(base_);
        auto& cache = const_begin_next_.begin_next_;
        if (!cache.has_value()) cache.emplace(find_next(first));
        return iterator_impl<true>(*this, std::move(first), cache.value());
    }

    constexpr auto end() const
        requires forward_range<const V> &&
                 predicate<const Pred&, range_reference_t<const V>,
                           range_reference_t<const V>> {
        if constexpr (common_range<const V>) {
            auto last = ranges::end(base_);
            return iterator_impl<true>(*this, last, last);
        } else {
            return default_sentinel;
        }
    }
};

#endif

/* ???????????????????????????????????????????????????????????????
 * views ???? - ??????????
 * ???????????????????????????????????????????????????????????????*/

namespace views {

/* empty */
template<typename T>
inline constexpr empty_view<T> empty{};

/* single */
template<typename T>
concept single_viewable = requires(T&& value) {
    single_view<decay_t<T>>(std::forward<T>(value));
};

struct single_fn {
    template<typename T>
        requires single_viewable<T>
    constexpr auto operator()(T&& value) const {
        return single_view<decay_t<T>>(std::forward<T>(value));
    }
};
inline constexpr single_fn single{};

/* counted - bounded iterator view */
struct counted_fn {
    template<input_or_output_iterator I>
    constexpr auto operator()(I iterator,
                              iter_difference_t<I> count) const {
        if constexpr (signed_integral<iter_difference_t<I>>) {
            if (count < 0) {
                rin_panic("negative counted view length");
            }
        }
        using counted_type = counted_iterator<I>;
        return subrange<counted_type, default_sentinel_t>(
            counted_type(std::move(iterator), count),
            default_sentinel);
    }
};
inline constexpr counted_fn counted{};

/* iota */
struct iota_fn {
    template<typename W>
        requires detail::iota_value<W>
    constexpr auto operator()(W value) const {
        return iota_view<W>(std::move(value));
    }

    template<typename W, typename Bound>
        requires detail::iota_value<W> && detail::iota_bounded<W, Bound>
    constexpr auto operator()(W value, Bound bound) const {
        return iota_view<W, Bound>(std::move(value), std::move(bound));
    }
};
inline constexpr iota_fn iota{};

#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_INDICES)
struct indices_fn {
    template<typename E>
        requires detail::iota_integer_like<remove_cvref_t<E>> &&
                 requires(E&& bound) {
                     iota(remove_cvref_t<E>(0),
                          std::forward<E>(bound));
                 }
    constexpr auto operator()(E&& bound) const {
        using value_type = remove_cvref_t<E>;
        return iota(value_type(0), std::forward<E>(bound));
    }
};
inline constexpr indices_fn indices{};
#endif

/* all - ????????? */
template<typename R>
    requires all_viewable<R>
constexpr auto operator|(R&& r, all_fn) {
    return all(std::forward<R>(r));
}

} /* namespace views */

template<typename R>
concept join_viewable = viewable_range<R> &&
    join_view_base<views::all_t<R>>;

#if __cplusplus > 202002L
template<typename R, typename P>
concept join_with_range_factory_viewable = join_viewable<R> &&
    viewable_range<P> &&
    join_with_view_base<views::all_t<R>, views::all_t<P>>;

template<typename R, typename D>
concept join_with_scalar_factory_viewable = join_viewable<R> &&
    (!viewable_range<D>) &&
    constructible_from<
        range_value_t<range_reference_t<views::all_t<R>>>, D> &&
    join_with_view_base<
        views::all_t<R>,
        single_view<range_value_t<range_reference_t<views::all_t<R>>>>>;
#endif

namespace views {

/* join */
struct join_adaptor {
    template<typename R>
        requires join_viewable<R>
    constexpr auto operator()(R&& range) const {
        auto view = all(std::forward<R>(range));
        return join_view<decltype(view)>(std::move(view));
    }
};

struct join_fn {
    template<typename R>
        requires join_viewable<R>
    constexpr auto operator()(R&& range) const {
        auto view = all(std::forward<R>(range));
        return join_view<decltype(view)>(std::move(view));
    }

    constexpr auto operator()() const { return join_adaptor{}; }
};
inline constexpr join_fn join{};

template<typename R>
    requires join_viewable<R>
constexpr auto operator|(R&& range, join_adaptor) {
    return join(std::forward<R>(range));
}

#if __cplusplus > 202002L
/* join_with */
template<typename Pattern>
struct join_with_adaptor {
    Pattern pattern_;

    template<typename R>
        requires join_with_view_base<views::all_t<R>, Pattern> &&
                 copy_constructible<Pattern>
    constexpr auto operator()(R&& range) const& {
        auto view = all(std::forward<R>(range));
        return join_with_view<decltype(view), Pattern>(
            std::move(view), pattern_);
    }

    template<typename R>
        requires join_with_view_base<views::all_t<R>, Pattern>
    constexpr auto operator()(R&& range) && {
        auto view = all(std::forward<R>(range));
        return join_with_view<decltype(view), Pattern>(
            std::move(view), std::move(pattern_));
    }
};

template<typename D>
struct join_with_scalar_adaptor {
    D delimiter_;

    template<typename R>
        requires join_with_scalar_factory_viewable<R, const D&>
    constexpr auto operator()(R&& range) const& {
        auto view = all(std::forward<R>(range));
        using value_type = range_value_t<range_reference_t<decltype(view)>>;
        using pattern_type = single_view<value_type>;
        return join_with_view<decltype(view), pattern_type>(
            std::move(view),
            pattern_type(in_place, delimiter_));
    }

    template<typename R>
        requires join_with_scalar_factory_viewable<R, D>
    constexpr auto operator()(R&& range) && {
        auto view = all(std::forward<R>(range));
        using value_type = range_value_t<range_reference_t<decltype(view)>>;
        using pattern_type = single_view<value_type>;
        return join_with_view<decltype(view), pattern_type>(
            std::move(view),
            pattern_type(in_place, std::move(delimiter_)));
    }
};

struct join_with_fn {
    template<typename R, typename P>
        requires join_with_range_factory_viewable<R, P>
    constexpr auto operator()(R&& range, P&& pattern) const {
        auto view = all(std::forward<R>(range));
        auto pattern_view = all(std::forward<P>(pattern));
        return join_with_view<decltype(view), decltype(pattern_view)>(
            std::move(view), std::move(pattern_view));
    }

    template<typename R, typename D>
        requires join_with_scalar_factory_viewable<R, D>
    constexpr auto operator()(R&& range, D&& delimiter) const {
        auto view = all(std::forward<R>(range));
        using value_type = range_value_t<range_reference_t<decltype(view)>>;
        using pattern_type = single_view<value_type>;
        return join_with_view<decltype(view), pattern_type>(
            std::move(view),
            pattern_type(in_place, std::forward<D>(delimiter)));
    }

    template<typename D>
        requires (!viewable_range<D>) && single_viewable<D>
    constexpr auto operator()(D&& delimiter) const {
        return join_with_scalar_adaptor<decay_t<D>>{
            std::forward<D>(delimiter)};
    }

    template<typename P>
        requires viewable_range<P> && forward_range<views::all_t<P>>
    constexpr auto operator()(P&& pattern) const {
        auto pattern_view = all(std::forward<P>(pattern));
        return join_with_adaptor<decltype(pattern_view)>{
            std::move(pattern_view)};
    }
};
inline constexpr join_with_fn join_with{};

template<typename R, typename Pattern>
    requires join_with_view_base<views::all_t<R>, Pattern>
constexpr auto operator|(R&& range, join_with_adaptor<Pattern> adaptor) {
    return std::move(adaptor)(std::forward<R>(range));
}

template<typename R, typename D>
    requires join_with_scalar_factory_viewable<R, D>
constexpr auto operator|(
    R&& range, join_with_scalar_adaptor<D> adaptor) {
    return std::move(adaptor)(std::forward<R>(range));
}
#endif

#if __cplusplus > 202002L
/* concat */
template<typename... Rs>
concept concat_factory_viewable =
    (viewable_range<Rs> && ...) &&
    (input_range<views::all_t<Rs>> && ...) &&
    detail::concatable<views::all_t<Rs>...>;

struct concat_fn {
    template<typename R>
        requires viewable_range<R> && input_range<R>
    constexpr auto operator()(R&& range) const {
        return all(std::forward<R>(range));
    }

    template<typename... Rs>
        requires (sizeof...(Rs) > 1) && concat_factory_viewable<Rs...>
    constexpr auto operator()(Rs&&... ranges) const {
        return concat_view<views::all_t<Rs>...>(
            all(std::forward<Rs>(ranges))...);
    }
};
inline constexpr concat_fn concat{};
#endif





template<typename R>
concept split_viewable = viewable_range<R> && forward_range<R>;

template<typename R, typename T>
concept split_value_viewable = split_viewable<R> &&
    requires(range_reference_t<remove_reference_t<R>> value,
             const T& delimiter) {
        value == delimiter;
    };

template<typename R, typename T>
concept lazy_split_value_viewable = viewable_range<R> && input_range<R> &&
    requires(range_reference_t<remove_reference_t<R>> value,
             const T& delimiter) {
        value == delimiter;
    };

template<typename R, typename P>
concept lazy_split_pattern_viewable = viewable_range<R> && input_range<R> &&
    range<P> && forward_range<P> &&
    requires(range_reference_t<remove_reference_t<R>> value,
             range_reference_t<remove_reference_t<P>> pattern) {
        value == pattern;
    };

template<typename R, typename P>
concept split_pattern_viewable = split_viewable<R> && range<P> &&
    forward_range<P> &&
    requires(range_reference_t<remove_reference_t<R>> value,
             range_reference_t<remove_reference_t<P>> pattern) {
        value == pattern;
    };

template<typename R>
concept pairwise_viewable = viewable_range<R> && forward_range<R>;

template<typename R>
concept adjacent_viewable = viewable_range<R> && forward_range<R>;

#if __cplusplus > 202002L
template<typename R>
concept as_rvalue_viewable = viewable_range<R> && input_range<R>;
#endif

template<typename P>
struct split_pattern_adaptor {
    P pattern_;
    template<typename R>
        requires split_pattern_viewable<R, P>
    constexpr auto operator()(R&& range) const {
        auto base = all(std::forward<R>(range));
        return split_pattern_view<decltype(base), P>(std::move(base), pattern_);
    }
};

template<typename T>
struct split_adaptor {
    T delimiter_;
    template<typename R>
        requires split_value_viewable<R, T>
    constexpr auto operator()(R&& range) const {
        auto base = all(std::forward<R>(range));
        return split_view<decltype(base), T>(
            std::move(base), delimiter_);
    }
};

struct split_fn {
    template<typename R, typename P>
        requires split_pattern_viewable<R, P>
    constexpr auto operator()(R&& range, P&& pattern) const {
        auto base = all(std::forward<R>(range));
        auto pat = all(std::forward<P>(pattern));
        return split_pattern_view<decltype(base), decltype(pat)>(std::move(base), std::move(pat));
    }

    template<typename R, typename T>
        requires split_value_viewable<R, remove_cvref_t<T>> &&
                 (!range<remove_cvref_t<T>> )
    constexpr auto operator()(R&& range, T&& delimiter) const {
        auto base = all(std::forward<R>(range));
        return split_view<decltype(base), remove_cvref_t<T>>(
            std::move(base), std::forward<T>(delimiter));
    }
    template<typename P>
        requires range<remove_reference_t<P>>
    constexpr auto operator()(P&& pattern) const {
        auto pat = all(std::forward<P>(pattern));
        return split_pattern_adaptor<decltype(pat)>{std::move(pat)};
    }

    template<typename T>
        requires (!range<remove_cvref_t<T>>)
    constexpr auto operator()(T&& delimiter) const {
        return split_adaptor<decay_t<T>>{std::forward<T>(delimiter)};
    }
};
inline constexpr split_fn split{};

template<typename R, typename P>
    requires split_pattern_viewable<R, P>
constexpr auto operator|(R&& range, split_pattern_adaptor<P> adaptor) {
    return adaptor(std::forward<R>(range));
}

template<typename R, typename T>
    requires split_value_viewable<R, T>
constexpr auto operator|(R&& range, split_adaptor<T> adaptor) {
    return adaptor(std::forward<R>(range));
}

/* lazy_split (C++23): the existing split cursor already performs lazy
 * boundary discovery and supports value or forward-range patterns.  Expose
 * that cursor under the standard lazy_split CPO while preserving its
 * allocation-free subrange publication. */
template<typename V, typename T>
using lazy_split_value_view = split_view<V, T>;

template<typename V, typename P>
using lazy_split_pattern_view = split_pattern_view<V, P>;

template<typename T>
struct lazy_split_adaptor {
    T delimiter_;

    template<typename R>
        requires lazy_split_value_viewable<R, T>
    constexpr auto operator()(R&& range) const {
        auto base = all(std::forward<R>(range));
        if constexpr (forward_range<decltype(base)>) {
            return split_view<decltype(base), T>(
                std::move(base), delimiter_);
        } else {
            return lazy_split_input_view<decltype(base), T>(
                std::move(base), delimiter_);
        }
    }
};

template<typename P>
struct lazy_split_pattern_adaptor {
    P pattern_;

    template<typename R>
        requires lazy_split_pattern_viewable<R, P>
    constexpr auto operator()(R&& range) const {
        auto base = all(std::forward<R>(range));
        if constexpr (forward_range<decltype(base)>) {
            return split_pattern_view<decltype(base), P>(
                std::move(base), pattern_);
        } else {
            return lazy_split_input_pattern_view<decltype(base), P>(
                std::move(base), pattern_);
        }
    }
};

struct lazy_split_fn {
    template<typename R, typename P>
        requires lazy_split_pattern_viewable<R, P>
    constexpr auto operator()(R&& range, P&& pattern) const {
        auto base = all(std::forward<R>(range));
        auto pat = all(std::forward<P>(pattern));
        if constexpr (forward_range<decltype(base)>) {
            return lazy_split_pattern_view<decltype(base), decltype(pat)>(
                std::move(base), std::move(pat));
        } else {
            return lazy_split_input_pattern_view<decltype(base), decltype(pat)>(
                std::move(base), std::move(pat));
        }
    }

    template<typename R, typename T>
        requires lazy_split_value_viewable<R, remove_cvref_t<T>> &&
                 (!range<remove_cvref_t<T>>)
    constexpr auto operator()(R&& range, T&& delimiter) const {
        auto base = all(std::forward<R>(range));
        using base_type = decltype(base);
        using delimiter_type = remove_cvref_t<T>;
        if constexpr (forward_range<base_type>) {
            return split_view<base_type, delimiter_type>(
                std::move(base), std::forward<T>(delimiter));
        } else {
            return lazy_split_input_view<base_type, delimiter_type>(
                std::move(base), std::forward<T>(delimiter));
        }
    }

    template<typename P>
        requires range<remove_reference_t<P>>
    constexpr auto operator()(P&& pattern) const {
        auto pat = all(std::forward<P>(pattern));
        return lazy_split_pattern_adaptor<decltype(pat)>{std::move(pat)};
    }

    template<typename T>
        requires (!range<remove_cvref_t<T>>)
    constexpr auto operator()(T&& delimiter) const {
        return lazy_split_adaptor<decay_t<T>>{std::forward<T>(delimiter)};
    }
};
inline constexpr lazy_split_fn lazy_split{};

template<typename R, typename T>
    requires lazy_split_value_viewable<R, T>
constexpr auto operator|(R&& range, lazy_split_adaptor<T> adaptor) {
    return adaptor(std::forward<R>(range));
}

template<typename R, typename P>
    requires lazy_split_pattern_viewable<R, P>
constexpr auto operator|(R&& range, lazy_split_pattern_adaptor<P> adaptor) {
    return adaptor(std::forward<R>(range));
}

/* adjacent<N> */
template<size_t N, typename R>
concept adjacent_extent_viewable =
    ((N == 0u) && forward_range<R>) ||
    ((N > 0u) && adjacent_viewable<R>);

template<size_t N>
struct adjacent_adaptor {
    template<typename R>
        requires adjacent_extent_viewable<N, R>
    constexpr auto operator()(R&& range) const {
        if constexpr (N == 0u) {
            (void)range;
            return empty_view<tuple<>>{};
        } else {
            auto view = all(std::forward<R>(range));
            return adjacent_view<decltype(view), N>(std::move(view));
        }
    }
};

template<size_t N>
struct adjacent_fn {
    template<typename R>
        requires adjacent_extent_viewable<N, R>
    constexpr auto operator()(R&& range) const {
        return adjacent_adaptor<N>{}(std::forward<R>(range));
    }

    constexpr auto operator()() const {
        return adjacent_adaptor<N>{};
    }
};

template<size_t N>
inline constexpr adjacent_fn<N> adjacent{};

template<typename R, size_t N>
    requires adjacent_extent_viewable<N, R>
constexpr auto operator|(R&& range, adjacent_adaptor<N> adaptor) {
    return adaptor(std::forward<R>(range));
}

template<typename F, typename Tuple, typename Sequence>
struct adjacent_transform_invocable_impl : false_type {};

template<typename F, typename Tuple, size_t... Indices>
struct adjacent_transform_invocable_impl<
    F, Tuple, index_sequence<Indices...>>
    : bool_constant<requires(F& function, Tuple& tuple) {
          std::invoke(function, std::get<Indices>(tuple)...);
      }> {};

template<typename F, typename Tuple>
concept adjacent_transform_invocable =
    adjacent_transform_invocable_impl<
        F, Tuple,
        make_index_sequence<tuple_size<remove_cvref_t<Tuple>>::value>>::value;

template<size_t N, typename R, typename F>
concept adjacent_transform_viewable =
    (((N == 0u) && forward_range<R> &&
      move_constructible<decay_t<F>> &&
      regular_invocable<decay_t<F>&> &&
      is_object_v<decay_t<invoke_result_t<decay_t<F>&>>>) ||
     ((N > 0u) && adjacent_viewable<R> &&
      copy_constructible<decay_t<F>> &&
      adjacent_transform_invocable<
          decay_t<F>,
          range_reference_t<decltype(adjacent<N>(declval<R>()))>>));

template<typename R, typename F>
concept transform_viewable = viewable_range<R> && input_range<R> &&
    copy_constructible<decay_t<F>> &&
    regular_invocable<decay_t<F>&, range_reference_t<remove_reference_t<R>>>;

template<typename R, typename Pred>
concept filter_viewable = viewable_range<R> && input_range<R> &&
    copy_constructible<decay_t<Pred>> &&
    predicate<decay_t<Pred>&, range_reference_t<remove_reference_t<R>>>;
/* transform */
template<typename F>
struct transform_adaptor {
    F func_;

    template<typename R>
        requires transform_viewable<R, F>
    constexpr auto operator()(R&& r) const {
        return transform_view(all(std::forward<R>(r)), func_);
    }
};

struct transform_fn {
    template<typename R, typename F>
        requires transform_viewable<R, F>
    constexpr auto operator()(R&& r, F&& f) const {
        return transform_view(all(std::forward<R>(r)), std::forward<F>(f));
    }

    template<typename F>
        requires copy_constructible<decay_t<F>>
    constexpr auto operator()(F&& f) const {
        return transform_adaptor<decay_t<F>>{std::forward<F>(f)};
    }
};
inline constexpr transform_fn transform{};

#if __cplusplus > 202002L
/* adjacent_transform<N> composes the adjacent reference tuple with a
 * callable.  Keep the tuple as a forwarding value so a callable can observe
 * the same lvalue references exposed by adjacent<N>, while transform_view
 * remains responsible for lazy iteration and sentinel handling. */
template<typename F>
struct adjacent_transform_callable {
    F function_;

    template<typename Tuple>
    constexpr decltype(auto) operator()(Tuple&& tuple) {
        return std::apply(function_, std::forward<Tuple>(tuple));
    }

    template<typename Tuple>
    constexpr decltype(auto) operator()(Tuple&& tuple) const {
        return std::apply(function_, std::forward<Tuple>(tuple));
    }
};

template<typename V, typename F>
    requires range<V> && copy_constructible<F> &&
             adjacent_transform_invocable<F, range_reference_t<V>>
class adjacent_transform_view
    : public view_interface<adjacent_transform_view<V, F>> {
    template<bool Const>
    class iterator {
        using Base = conditional_t<Const, const V, V>;
        using Function = conditional_t<Const, const F, F>;
        using I = iterator_t<Base>;

        I current_{};
        Function* function_ = nullptr;

        template<bool>
        friend class iterator;
        template<bool>
        friend struct sentinel;

        template<typename Current>
        static constexpr decltype(auto) invoke(Function& function,
                                               Current&& current) {
            return std::apply(function, std::forward<Current>(current));
        }

    public:
        using iterator_concept = conditional_t<
            random_access_range<Base>, random_access_iterator_tag,
            conditional_t<bidirectional_range<Base>,
                         bidirectional_iterator_tag, forward_iterator_tag>>;
        using difference_type = range_difference_t<Base>;
        using pointer = void;
        using reference = decltype(invoke(
            std::declval<Function&>(), *std::declval<I&>()));
        using value_type = remove_cvref_t<reference>;
        using base_iterator_category = typename iterator_traits<I>::iterator_category;
        using iterator_category = conditional_t<
            is_reference<reference>::value,
            conditional_t<derived_from<base_iterator_category,
                                       random_access_iterator_tag>,
                         random_access_iterator_tag,
                         conditional_t<derived_from<base_iterator_category,
                                                    bidirectional_iterator_tag>,
                                       bidirectional_iterator_tag,
                                       conditional_t<derived_from<
                                                        base_iterator_category,
                                                        forward_iterator_tag>,
                                                    forward_iterator_tag,
                                                    input_iterator_tag>>>,
            input_iterator_tag>;

        constexpr iterator() = default;
        constexpr iterator(I current, Function* function)
            : current_(std::move(current)), function_(function) {}

        constexpr iterator(iterator<!Const> other)
            requires Const && convertible_to<iterator_t<V>, I>
            : current_(std::move(other.current_)),
              function_(other.function_) {}

        constexpr decltype(auto) operator*() const {
            return invoke(*function_, *current_);
        }

        constexpr iterator& operator++() {
            ++current_;
            return *this;
        }
        constexpr iterator operator++(int) {
            auto copy = *this;
            ++*this;
            return copy;
        }

        constexpr iterator& operator--()
            requires bidirectional_range<Base> {
            --current_;
            return *this;
        }
        constexpr iterator operator--(int)
            requires bidirectional_range<Base> {
            auto copy = *this;
            --*this;
            return copy;
        }

        constexpr iterator& operator+=(difference_type offset)
            requires random_access_range<Base> {
            current_ += offset;
            return *this;
        }
        constexpr iterator& operator-=(difference_type offset)
            requires random_access_range<Base> {
            current_ -= offset;
            return *this;
        }
        constexpr decltype(auto) operator[](difference_type offset) const
            requires random_access_range<Base> {
            return invoke(*function_, current_[offset]);
        }

        friend constexpr bool operator==(const iterator& left,
                                         const iterator& right) {
            return left.current_ == right.current_;
        }
        friend constexpr bool operator<(const iterator& left,
                                        const iterator& right)
            requires random_access_range<Base> {
            return left.current_ < right.current_;
        }
        friend constexpr bool operator>(const iterator& left,
                                        const iterator& right)
            requires random_access_range<Base> {
            return right < left;
        }
        friend constexpr bool operator<=(const iterator& left,
                                         const iterator& right)
            requires random_access_range<Base> {
            return !(right < left);
        }
        friend constexpr bool operator>=(const iterator& left,
                                         const iterator& right)
            requires random_access_range<Base> {
            return !(left < right);
        }
        friend constexpr auto operator<=>(const iterator& left,
                                          const iterator& right)
            requires random_access_range<Base> &&
                     three_way_comparable<I> {
            return left.current_ <=> right.current_;
        }
        friend constexpr iterator operator+(const iterator& value,
                                            difference_type offset)
            requires random_access_range<Base> {
            auto result = value;
            result += offset;
            return result;
        }
        friend constexpr iterator operator+(difference_type offset,
                                            const iterator& value)
            requires random_access_range<Base> {
            return value + offset;
        }
        friend constexpr iterator operator-(const iterator& value,
                                            difference_type offset)
            requires random_access_range<Base> {
            auto result = value;
            result -= offset;
            return result;
        }
        friend constexpr difference_type operator-(const iterator& left,
                                                   const iterator& right)
            requires sized_sentinel_for<I, I> {
            return left.current_ - right.current_;
        }
    };

    template<bool Const>
    struct sentinel {
        using Base = conditional_t<Const, const V, V>;
        using S = sentinel_t<Base>;
        S end_{};

        template<bool>
        friend struct sentinel;

    public:
        constexpr sentinel() = default;
        constexpr explicit sentinel(S end) : end_(std::move(end)) {}

        template<bool OtherConst>
        constexpr sentinel(sentinel<OtherConst> other)
            requires Const && (!OtherConst) &&
                     convertible_to<sentinel_t<V>, S>
            : end_(std::move(other.end_)) {}

        template<bool OtherConst>
            requires sentinel_for<
                S, iterator_t<conditional_t<OtherConst, const V, V>>>
        friend constexpr bool operator==(const iterator<OtherConst>& value,
                                         const sentinel& bound) {
            return value.current_ == bound.end_;
        }

        template<bool OtherConst>
            requires sized_sentinel_for<
                S, iterator_t<conditional_t<OtherConst, const V, V>>>
        friend constexpr range_difference_t<conditional_t<
            OtherConst, const V, V>>
        operator-(const iterator<OtherConst>& value,
                  const sentinel& bound) {
            return value.current_ - bound.end_;
        }

        template<bool OtherConst>
            requires sized_sentinel_for<
                S, iterator_t<conditional_t<OtherConst, const V, V>>>
        friend constexpr range_difference_t<conditional_t<
            OtherConst, const V, V>>
        operator-(const sentinel& bound,
                  const iterator<OtherConst>& value) {
            return bound.end_ - value.current_;
        }
    };

    V base_;
    F function_;

public:
    constexpr adjacent_transform_view(V base, F function)
        : base_(std::move(base)), function_(std::move(function)) {}

    constexpr auto base() const& requires copy_constructible<V> {
        return base_;
    }

    constexpr auto base() && {
        return std::move(base_);
    }

    constexpr auto begin() {
        return iterator<false>{ranges::begin(base_), &function_};
    }
    constexpr auto end() {
        if constexpr (common_range<V>)
            return iterator<false>{ranges::end(base_), &function_};
        else
            return sentinel<false>{ranges::end(base_)};
    }

    constexpr auto begin() const
        requires range<const V> &&
                 adjacent_transform_invocable<
                     const F, range_reference_t<const V>> {
        return iterator<true>{
            ranges::begin(std::as_const(base_)), &function_};
    }
    constexpr auto end() const
        requires range<const V> &&
                 adjacent_transform_invocable<
                     const F, range_reference_t<const V>> {
        if constexpr (common_range<const V>)
            return iterator<true>{ranges::end(std::as_const(base_)),
                                  &function_};
        else
            return sentinel<true>{ranges::end(std::as_const(base_))};
    }

    constexpr auto size() requires sized_range<V> {
        return ranges::size(base_);
    }

    constexpr auto size() const requires sized_range<const V> {
        return ranges::size(std::as_const(base_));
    }
#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_RESERVE_HINT)
    constexpr auto reserve_hint() requires approximately_sized_range<V> {
        return ranges::reserve_hint(base_);
    }
    constexpr auto reserve_hint() const
        requires approximately_sized_range<const V> {
        return ranges::reserve_hint(std::as_const(base_));
    }
#endif
};

template<size_t N, typename F>
struct adjacent_transform_adaptor {
    F function_;

    template<typename R>
        requires adjacent_transform_viewable<N, R, F>
    constexpr auto operator()(R&& range) const {
        auto adjacent_range = adjacent<N>(std::forward<R>(range));
        return adjacent_transform_view<decltype(adjacent_range), F>(
            std::move(adjacent_range), function_);
    }
};

template<size_t N>
struct adjacent_transform_fn {
    template<typename R, typename F>
        requires adjacent_transform_viewable<N, R, F>
    constexpr auto operator()(R&& range, F&& function) const {
        if constexpr (N == 0u) {
            using result_type =
                decay_t<invoke_result_t<decay_t<F>&>>;
            (void)range;
            (void)function;
            return empty_view<result_type>{};
        } else {
            return adjacent_transform_adaptor<N, decay_t<F>>{
                std::forward<F>(function)}(std::forward<R>(range));
        }
    }

    template<typename F>
        requires (N > 0) && copy_constructible<decay_t<F>>
    constexpr auto operator()(F&& function) const {
        return adjacent_transform_adaptor<N, decay_t<F>>{
            std::forward<F>(function)};
    }
};

template<size_t N>
inline constexpr adjacent_transform_fn<N> adjacent_transform{};

template<typename R, size_t N, typename F>
    requires adjacent_transform_viewable<N, R, F>
constexpr auto operator|(
    R&& range, adjacent_transform_adaptor<N, F> adaptor) {
    return adaptor(std::forward<R>(range));
}
#endif

#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_AS_INPUT)
struct as_input_fn {
    template<typename R>
        requires viewable_range<R> && input_range<R>
    constexpr auto operator()(R&& range) const {
        auto base = all(std::forward<R>(range));
        if constexpr (!forward_range<decltype(base)> &&
                      !common_range<decltype(base)>) {
            return std::move(base);
        } else {
            return as_input_view<decltype(base)>(std::move(base));
        }
    }
};
inline constexpr as_input_fn as_input{};

template<typename R>
    requires viewable_range<R> && input_range<R>
constexpr auto operator|(R&& range, as_input_fn) {
    return as_input(std::forward<R>(range));
}
#endif

#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_CACHE_LATEST)
struct cache_latest_fn {
    template<typename R>
        requires viewable_range<R> && input_range<R>
    constexpr auto operator()(R&& range) const {
        auto base = all(std::forward<R>(range));
        return cache_latest_view<decltype(base)>(std::move(base));
    }
};
inline constexpr cache_latest_fn cache_latest{};

template<typename R>
    requires viewable_range<R> && input_range<R>
constexpr auto operator|(R&& range, cache_latest_fn) {
    return cache_latest(std::forward<R>(range));
}
#endif

#if __cplusplus > 202002L
struct as_rvalue_fn {
    template<typename R>
        requires as_rvalue_viewable<R>
    constexpr auto operator()(R&& range) const {
        return transform(std::forward<R>(range),
            [](auto&& value) -> decltype(auto) {
                return std::move(value);
            });
    }
};
inline constexpr as_rvalue_fn as_rvalue{};

template<typename R>
    requires as_rvalue_viewable<R>
constexpr auto operator|(R&& range, as_rvalue_fn) {
    return as_rvalue(std::forward<R>(range));
}
#endif

template<size_t Index, typename R>
concept elements_viewable = viewable_range<R> && input_range<R> && requires {
    std::get<Index>(declval<range_reference_t<remove_reference_t<R>>>());
};

/* elements / keys / values: lazy tuple-like projections built on the
 * existing transform_view so mutable pair fields remain writable. */
template<size_t Index>
struct elements_fn {
    template<typename R>
        requires elements_viewable<Index, R>
    constexpr auto operator()(R&& range) const {
        return transform(std::forward<R>(range),
            [](auto&& value) -> decltype(auto) {
                return std::get<Index>(
                    std::forward<decltype(value)>(value));
            });
    }
};

template<size_t Index>
inline constexpr elements_fn<Index> elements{};

inline constexpr elements_fn<0> keys{};
inline constexpr elements_fn<1> values{};
template<typename R, size_t Index>
    requires elements_viewable<Index, R>
constexpr auto operator|(R&& range, elements_fn<Index>) {
    return elements<Index>(std::forward<R>(range));
}

/* filter */
template<typename Pred>
struct filter_adaptor {
    Pred pred_;

    template<typename R>
        requires filter_viewable<R, Pred>
    constexpr auto operator()(R&& r) const {
        return filter_view(all(std::forward<R>(r)), pred_);
    }
};

struct filter_fn {
    template<typename R, typename Pred>
        requires filter_viewable<R, Pred>
    constexpr auto operator()(R&& r, Pred&& pred) const {
        return filter_view(all(std::forward<R>(r)), std::forward<Pred>(pred));
    }

    template<typename Pred>
        requires copy_constructible<decay_t<Pred>>
    constexpr auto operator()(Pred&& pred) const {
        return filter_adaptor<decay_t<Pred>>{std::forward<Pred>(pred)};
    }
};
inline constexpr filter_fn filter{};

template<typename R, typename F>
    requires transform_viewable<R, F>
constexpr auto operator|(R&& range, transform_adaptor<F> adaptor) {
    return adaptor(std::forward<R>(range));
}

template<typename R, typename Pred>
    requires filter_viewable<R, Pred>
constexpr auto operator|(R&& range, filter_adaptor<Pred> adaptor) {
    return adaptor(std::forward<R>(range));
}
/* take_while / drop_while */
/* common */
template<typename R>
concept common_viewable = viewable_range<R> && input_range<R>;
struct common_fn {
    template<typename R>
        requires common_viewable<R>
    constexpr auto operator()(R&& range) const {
        auto base = all(std::forward<R>(range));
        return common_view<decltype(base)>(std::move(base));
    }
};
inline constexpr common_fn common{};
template<typename R>
    requires common_viewable<R>
constexpr auto operator|(R&& range, common_fn) {
    return common(std::forward<R>(range));
}

template<typename R, typename Pred>
concept take_while_viewable = viewable_range<R> && input_range<R> &&
    copy_constructible<decay_t<Pred>> &&
    predicate<decay_t<Pred>&, range_reference_t<remove_reference_t<R>>>;

template<typename R, typename Pred>
concept drop_while_viewable = viewable_range<R> && input_range<R> &&
    copy_constructible<decay_t<Pred>> &&
    predicate<decay_t<Pred>&, range_reference_t<remove_reference_t<R>>>;

template<typename Pred>
struct take_while_adaptor_for {
    Pred pred_;

    template<typename R>
        requires take_while_viewable<R, Pred>
    constexpr auto operator()(R&& r) const {
        return take_while_view(all(std::forward<R>(r)), pred_);
    }
};

struct take_while_fn {
    template<typename R, typename Pred>
        requires take_while_viewable<R, Pred>
    constexpr auto operator()(R&& r, Pred&& pred) const {
        return take_while_view(all(std::forward<R>(r)),
                               std::forward<Pred>(pred));
    }

    template<typename Pred>
        requires copy_constructible<decay_t<Pred>>
    constexpr auto operator()(Pred&& pred) const {
        return take_while_adaptor_for<decay_t<Pred>>{
            std::forward<Pred>(pred)};
    }
};
inline constexpr take_while_fn take_while{};

template<typename Pred>
struct drop_while_adaptor {
    Pred pred_;

    template<typename R>
        requires drop_while_viewable<R, Pred>
    constexpr auto operator()(R&& r) const {
        return drop_while_view(all(std::forward<R>(r)), pred_);
    }
};

struct drop_while_fn {
    template<typename R, typename Pred>
        requires drop_while_viewable<R, Pred>
    constexpr auto operator()(R&& r, Pred&& pred) const {
        return drop_while_view(all(std::forward<R>(r)),
                               std::forward<Pred>(pred));
    }

    template<typename Pred>
        requires copy_constructible<decay_t<Pred>>
    constexpr auto operator()(Pred&& pred) const {
        return drop_while_adaptor<decay_t<Pred>>{
            std::forward<Pred>(pred)};
    }
};
inline constexpr drop_while_fn drop_while{};

template<typename R, typename Pred>
    requires take_while_viewable<R, Pred>
constexpr auto operator|(R&& range, take_while_adaptor_for<Pred> adaptor) {
    return adaptor(std::forward<R>(range));
}

template<typename R, typename Pred>
    requires drop_while_viewable<R, Pred>
constexpr auto operator|(R&& range, drop_while_adaptor<Pred> adaptor) {
    return adaptor(std::forward<R>(range));
}

/* take */
template<typename R>
concept take_viewable = viewable_range<R> && input_range<R>;

template<typename R>
concept drop_viewable = viewable_range<R> && input_range<R>;

template<typename R>
concept reverse_viewable = viewable_range<R> &&
    bidirectional_range<R> && common_range<R>;

struct take_adaptor {
    ptrdiff_t count_;

    template<typename R>
        requires take_viewable<R>
    constexpr auto operator()(R&& r) const {
        auto base = all(std::forward<R>(r));
        return take_view<decltype(base)>(std::move(base), count_);
    }
};

struct take_fn {
    template<typename R>
        requires take_viewable<R>
    constexpr auto operator()(R&& r, ptrdiff_t count) const {
        auto base = all(std::forward<R>(r));
        return take_view<decltype(base)>(std::move(base), count);
    }

    constexpr auto operator()(ptrdiff_t count) const {
        return take_adaptor{count};
    }
};
inline constexpr take_fn take{};

/* drop */
struct drop_adaptor {
    ptrdiff_t count_;

    template<typename R>
        requires drop_viewable<R>
    constexpr auto operator()(R&& r) const {
        auto base = all(std::forward<R>(r));
        return drop_view<decltype(base)>(std::move(base), count_);
    }
};

struct drop_fn {
    template<typename R>
        requires drop_viewable<R>
    constexpr auto operator()(R&& r, ptrdiff_t count) const {
        auto base = all(std::forward<R>(r));
        return drop_view<decltype(base)>(std::move(base), count);
    }

    constexpr auto operator()(ptrdiff_t count) const {
        return drop_adaptor{count};
    }
};
inline constexpr drop_fn drop{};

/* reverse */
struct reverse_fn {
    template<typename R>
        requires reverse_viewable<R>
    constexpr auto operator()(R&& r) const {
        auto base = all(std::forward<R>(r));
        return reverse_view<decltype(base)>(std::move(base));
    }
};
inline constexpr reverse_fn reverse{};

template<typename R>
    requires take_viewable<R>
constexpr auto operator|(R&& range, take_adaptor adaptor) {
    return adaptor(std::forward<R>(range));
}

template<typename R>
    requires drop_viewable<R>
constexpr auto operator|(R&& range, drop_adaptor adaptor) {
    return adaptor(std::forward<R>(range));
}

template<typename R>
    requires reverse_viewable<R>
constexpr auto operator|(R&& range, reverse_fn) {
    return reverse(std::forward<R>(range));
}

#if __cplusplus > 202002L
template<typename R>
concept as_const_viewable = viewable_range<R> && input_range<R>;

struct as_const_fn {
    template<typename R>
        requires as_const_viewable<R>
    constexpr auto operator()(R&& range) const {
        auto view = all(std::forward<R>(range));
        if constexpr (constant_range<decltype(view)>) {
            return view;
        } else if constexpr (std::detail::is_span_specialization<
                                 remove_cvref_t<R>>::value) {
            using span_type = remove_cvref_t<R>;
            using const_span = std::span<
                const typename span_type::element_type, span_type::extent>;
            return const_span(std::forward<R>(range));
        } else if constexpr (is_empty_view<remove_cvref_t<R>>::value) {
            using element_type = typename
                is_empty_view<remove_cvref_t<R>>::element_type;
            return empty_view<const element_type>{};
        } else if constexpr (is_lvalue_reference_v<R> &&
                             constant_range<const remove_reference_t<R>> &&
                             !std::ranges::view<remove_cvref_t<R>>) {
            return all(std::as_const(range));
        } else {
            return as_const_view<decltype(view)>(std::move(view));
        }
    }
};
inline constexpr as_const_fn as_const{};

template<typename R>
    requires as_const_viewable<R>
constexpr auto operator|(R&& range, as_const_fn) {
    return as_const(std::forward<R>(range));
}

template<typename R>
concept zip_viewable = viewable_range<R> && input_range<R>;

template<typename F, typename... Rs>
concept zip_transform_viewable = (zip_viewable<Rs> && ...) &&
    copy_constructible<decay_t<F>> &&
    regular_invocable<decay_t<F>&, range_reference_t<remove_reference_t<Rs>>...>;

template<typename F>
concept zip_transform_zero_viewable =
    move_constructible<decay_t<F>> && regular_invocable<decay_t<F>&> &&
    is_object_v<decay_t<invoke_result_t<decay_t<F>&>>>;

struct zip_fn {
    constexpr auto operator()() const {
        return empty_view<tuple<>>{};
    }

    template<typename... Rs>
        requires (sizeof...(Rs) > 0u) && (zip_viewable<Rs> && ...)
    constexpr auto operator()(Rs&&... ranges) const {
        return zip_view<decltype(all(std::forward<Rs>(ranges)))...>(
            all(std::forward<Rs>(ranges))...);
    }
};
inline constexpr zip_fn zip{};

struct zip_transform_fn {
    template<typename F>
        requires zip_transform_zero_viewable<F>
    constexpr auto operator()(F&& function) const {
        using result_type = decay_t<invoke_result_t<decay_t<F>&>>;
        (void)function;
        return empty_view<result_type>{};
    }

    template<typename F, typename R1, typename R2>
        requires zip_transform_viewable<F, R1, R2>
    constexpr auto operator()(F&& function, R1&& first, R2&& second) const {
        auto first_view = all(std::forward<R1>(first));
        auto second_view = all(std::forward<R2>(second));
        return zip_transform_view<decltype(first_view), decltype(second_view),
                                  decay_t<F>>(
            std::move(first_view), std::move(second_view),
            std::forward<F>(function));
    }

#if __cplusplus > 202002L
    template<typename F, typename R1, typename R2, typename... Rs>
        requires zip_transform_viewable<F, R1, R2, Rs...>
    constexpr auto operator()(F&& function, R1&& first, R2&& second,
                              Rs&&... rest) const {
        auto first_view = all(std::forward<R1>(first));
        auto second_view = all(std::forward<R2>(second));
        auto rest_views = tuple<decltype(all(std::forward<Rs>(rest)))...>(
            all(std::forward<Rs>(rest))...);
        return zip_transform_view_variadic<
            decay_t<F>, decltype(first_view), decltype(second_view),
            decltype(all(std::forward<Rs>(rest)))...>(
            tuple_cat(
                tuple<decltype(first_view), decltype(second_view)>(
                    std::move(first_view), std::move(second_view)),
                std::move(rest_views)),
            std::forward<F>(function));
    }
#endif
};
inline constexpr zip_transform_fn zip_transform{};

struct pairwise_fn {
    template<typename R>
        requires pairwise_viewable<R>
    constexpr auto operator()(R&& range) const {
        auto view = all(std::forward<R>(range));
        return pairwise_view<decltype(view)>(std::move(view));
    }
};
inline constexpr pairwise_fn pairwise{};

template<typename R>
    requires pairwise_viewable<R>
constexpr auto operator|(R&& range, pairwise_fn) {
    return pairwise(std::forward<R>(range));
}

struct cartesian_product_fn {
    constexpr auto operator()() const {
        return single_view<tuple<>>{};
    }

    template<typename R, typename... Rs>
        requires cartesian_product_viewable<R> &&
                 (cartesian_product_inner_viewable<Rs> && ...)
    constexpr auto operator()(R&& first, Rs&&... rest) const {
        auto first_view = all(std::forward<R>(first));
        return cartesian_product_view<decltype(first_view),
                                      decltype(all(std::forward<Rs>(rest)))...>(
            std::move(first_view), all(std::forward<Rs>(rest))...);
    }
};
inline constexpr cartesian_product_fn cartesian_product{};

#if __cplusplus > 202002L
template<typename R>
concept enumerate_viewable = viewable_range<R> &&
    enumerate_range_with_movable_references<R>;


struct enumerate_fn {
    template<typename R>
        requires enumerate_viewable<R>
    constexpr auto operator()(R&& range) const {
        auto view = all(std::forward<R>(range));
        return enumerate_view<decltype(view)>(std::move(view));
    }
};
inline constexpr enumerate_fn enumerate{};

template<typename R>
    requires enumerate_viewable<R>
constexpr auto operator|(R&& range, enumerate_fn) {
    return enumerate(std::forward<R>(range));
}

#if __cplusplus > 202002L
template<typename T>
concept repeat_value_viewable = move_constructible<decay_t<T>> && is_object_v<decay_t<T>>;

template<typename T, typename Count>
concept repeat_bounded_viewable = repeat_value_viewable<T> && integral<remove_cvref_t<Count>>;

struct repeat_fn {
    template<typename T>
        requires repeat_value_viewable<T>
    constexpr auto operator()(T&& value) const {
        return repeat_view<decay_t<T>, unreachable_sentinel_t>(
            std::forward<T>(value));
    }

    template<typename T, typename Count>
        requires repeat_bounded_viewable<T, Count>
    constexpr auto operator()(T&& value, Count count) const {
        using count_type = remove_cvref_t<Count>;
        if constexpr (signed_integral<count_type>) {
            if (count < 0) {
                rin_panic("negative repeat bound");
            }
        }
        return repeat_view<decay_t<T>, count_type>(
            std::forward<T>(value), static_cast<count_type>(count));
    }
};
inline constexpr repeat_fn repeat{};
#endif
#endif

#if __cplusplus > 202002L
template<typename R>
concept chunk_viewable = viewable_range<R> && input_range<R>;

template<typename R>
concept slide_viewable = viewable_range<R> && forward_range<R>;

template<typename R>
concept stride_viewable = viewable_range<R> && input_range<R>;

template<typename R, typename Pred>
concept chunk_by_viewable = viewable_range<R> && forward_range<R> &&
    copy_constructible<remove_cvref_t<Pred>> &&
    predicate<remove_cvref_t<Pred>&, range_reference_t<R>, range_reference_t<R>>;

struct chunk_adaptor {
    size_t count_;

    template<typename R>
        requires chunk_viewable<R>
    constexpr auto operator()(R&& range) const {
        auto base = all(std::forward<R>(range));
        return chunk_view<decltype(base)>(std::move(base), count_);
    }
};

struct chunk_fn {
    template<typename R>
        requires chunk_viewable<R>
    constexpr auto operator()(R&& range, size_t count) const {
        auto base = all(std::forward<R>(range));
        return chunk_view<decltype(base)>(std::move(base), count);
    }

    constexpr auto operator()(size_t count) const {
        return chunk_adaptor{count};
    }
};
inline constexpr chunk_fn chunk{};

template<typename R>
    requires chunk_viewable<R>
constexpr auto operator|(R&& range, chunk_adaptor adaptor) {
    return adaptor(std::forward<R>(range));
}

template<typename Count>
struct slide_adaptor {
    Count count_;
    template<typename R>
        requires slide_viewable<R>
    constexpr auto operator()(R&& range) const {
        auto base = all(std::forward<R>(range));
        using difference_type = range_difference_t<decltype(base)>;
        if (!in_range<difference_type>(count_)) {
            rin_panic("slide count out of range");
        }
        return slide_view<decltype(base)>(
            std::move(base), static_cast<difference_type>(count_));
    }
};

struct slide_fn {
    template<typename R, typename Count>
        requires slide_viewable<R> && integral<remove_cvref_t<Count>>
    constexpr auto operator()(R&& range, Count count) const {
        auto base = all(std::forward<R>(range));
        using difference_type = range_difference_t<decltype(base)>;
        if (!in_range<difference_type>(count)) {
            rin_panic("slide count out of range");
        }
        return slide_view<decltype(base)>(
            std::move(base), static_cast<difference_type>(count));
    }

    template<typename Count>
        requires integral<remove_cvref_t<Count>>
    constexpr auto operator()(Count count) const {
        using count_type = remove_cvref_t<Count>;
        return slide_adaptor<count_type>{static_cast<count_type>(count)};
    }
};
inline constexpr slide_fn slide{};

template<typename R, typename Count>
    requires slide_viewable<R>
constexpr auto operator|(R&& range, slide_adaptor<Count> adaptor) {
    return adaptor(std::forward<R>(range));
}

template<typename Step>
struct stride_adaptor {
    Step step_;
    template<typename R>
        requires stride_viewable<R>
    constexpr auto operator()(R&& range) const {
        auto base = all(std::forward<R>(range));
        using difference_type = range_difference_t<decltype(base)>;
        if (!in_range<difference_type>(step_)) {
            rin_panic("stride count out of range");
        }
        return stride_view<decltype(base)>(
            std::move(base), static_cast<difference_type>(step_));
    }
};

struct stride_fn {
    template<typename R, typename Step>
        requires stride_viewable<R> && integral<remove_cvref_t<Step>>
    constexpr auto operator()(R&& range, Step step) const {
        auto base = all(std::forward<R>(range));
        using difference_type = range_difference_t<decltype(base)>;
        if (!in_range<difference_type>(step)) {
            rin_panic("stride count out of range");
        }
        return stride_view<decltype(base)>(
            std::move(base), static_cast<difference_type>(step));
    }

    template<typename Step>
        requires integral<remove_cvref_t<Step>>
    constexpr auto operator()(Step step) const {
        using step_type = remove_cvref_t<Step>;
        return stride_adaptor<step_type>{static_cast<step_type>(step)};
    }
};
inline constexpr stride_fn stride{};

template<typename R, typename Step>
    requires stride_viewable<R>
constexpr auto operator|(R&& range, stride_adaptor<Step> adaptor) {
    return adaptor(std::forward<R>(range));
}

template<typename Pred>
struct chunk_by_adaptor {
    Pred pred_;
    template<typename R>
        requires chunk_by_viewable<R, Pred>
    constexpr auto operator()(R&& range) const {
        auto base = all(std::forward<R>(range));
        return chunk_by_view<decltype(base), Pred>(
            std::move(base), pred_);
    }
};

struct chunk_by_fn {
    template<typename R, typename Pred>
        requires chunk_by_viewable<R, Pred>
    constexpr auto operator()(R&& range, Pred&& pred) const {
        auto base = all(std::forward<R>(range));
        return chunk_by_view<decltype(base), decay_t<Pred>>(
            std::move(base), std::forward<Pred>(pred));
    }
    template<typename Pred>
        requires copy_constructible<decay_t<Pred>>
    constexpr auto operator()(Pred&& pred) const {
        return chunk_by_adaptor<decay_t<Pred>>{std::forward<Pred>(pred)};
    }
};
inline constexpr chunk_by_fn chunk_by{};

template<typename R, typename Pred>
    requires chunk_by_viewable<R, Pred>
constexpr auto operator|(R&& range, chunk_by_adaptor<Pred> adaptor) {
    return adaptor(std::forward<R>(range));
}
#endif
#endif

} /* namespace views */

#if __cplusplus > 202002L
template<typename... Rs>
zip_view(Rs&&...) -> zip_view<views::all_t<Rs>...>;

template<typename First, typename... Vs>
cartesian_product_view(First&&, Vs&&...)
    -> cartesian_product_view<views::all_t<First>, views::all_t<Vs>...>;

template<typename R>
enumerate_view(R&&) -> enumerate_view<views::all_t<R>>;
#endif

#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_AS_INPUT)
template<typename R>
as_input_view(R&&) -> as_input_view<views::all_t<R>>;
#endif

#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_CACHE_LATEST)
template<typename R>
cache_latest_view(R&&) -> cache_latest_view<views::all_t<R>>;
#endif

#if __cplusplus > 202002L
template<typename R>
slide_view(R&&, range_difference_t<views::all_t<R>>)
    -> slide_view<views::all_t<R>>;

template<typename R>
stride_view(R&&, range_difference_t<views::all_t<R>>)
    -> stride_view<views::all_t<R>>;

template<typename R, typename Pred>
chunk_by_view(R&&, Pred) -> chunk_by_view<views::all_t<R>, Pred>;
#endif

#if __cplusplus > 202002L
template<typename V, typename F>
inline constexpr bool enable_borrowed_range<views::adjacent_transform_view<V, F>> =
    borrowed_range<V>;
#endif

#if __cplusplus > 202002L
/* ???????????????????????????????????????????????????????????????
 * ranges::to - iterator?sentinel ?? container ???
 * ???????????????????????????????????????????????????????????????*/

namespace detail {

template<typename R>
concept legacy_input_iterator_range = ranges::common_range<R> &&
    requires {
        typename iterator_traits<ranges::iterator_t<R>>::iterator_category;
    } &&
    derived_from<
        typename iterator_traits<ranges::iterator_t<R>>::iterator_category,
        input_iterator_tag>;

template<typename Container, typename Ref>
concept container_appendable = requires(Container& container, Ref&& ref) {
    requires (
        requires { container.emplace_back(std::forward<Ref>(ref)); } ||
        requires { container.push_back(std::forward<Ref>(ref)); } ||
        requires {
            container.emplace_hint(container.end(),
                                   std::forward<Ref>(ref));
        } ||
        requires { container.insert(container.end(),
                                    std::forward<Ref>(ref)); });
};

template<typename Container>
concept reservable_container = ranges::sized_range<Container> &&
    requires(Container& container,
             decltype(ranges::size(container)) count) {
        container.reserve(count);
        { container.capacity() } -> same_as<decltype(count)>;
        { container.max_size() } -> same_as<decltype(count)>;
    };

template<typename Container, typename R>
concept container_from_range_constructible =
    requires(R&& range) {
        Container(std::forward<R>(range));
    } ||
    requires(R&& range) {
        Container(from_range, std::forward<R>(range));
    } ||
    (legacy_input_iterator_range<R> && requires(R&& range) {
        Container(ranges::begin(range), ranges::end(range));
    }) ||
    (default_initializable<Container> &&
     (requires(Container& container, R&& range) {
          container.append_range(std::forward<R>(range));
      } ||
      container_appendable<Container, ranges::range_reference_t<R>> ||
      (ranges::input_range<ranges::range_reference_t<R>> &&
       requires { typename Container::value_type; } &&
       container_appendable<Container,
                            typename Container::value_type&&>)));

template<typename Container, typename R, typename... Args>
concept container_from_range_with_args =
    requires(R&& range, Args&&... args) {
        Container(std::forward<R>(range), std::forward<Args>(args)...);
    } ||
    requires(R&& range, Args&&... args) {
        Container(from_range, std::forward<R>(range),
                  std::forward<Args>(args)...);
    } ||
    (legacy_input_iterator_range<R> &&
     requires(R&& range, Args&&... args) {
        Container(ranges::begin(range), ranges::end(range),
                  std::forward<Args>(args)...);
    }) ||
    (requires(Args&&... args) {
         Container(std::forward<Args>(args)...);
     } &&
     (requires(Container& container, R&& range) {
          container.append_range(std::forward<R>(range));
      } ||
      container_appendable<Container, ranges::range_reference_t<R>> ||
      (ranges::input_range<ranges::range_reference_t<R>> &&
       requires { typename Container::value_type; } &&
       container_appendable<Container,
                            typename Container::value_type&&>)));

} /* namespace detail */

template<typename Container>
struct to_fn {
    template<typename R>
        requires input_range<R> &&
                 detail::container_from_range_constructible<Container, R>
    constexpr Container operator()(R&& range) const {
        return std::detail::make_container_from_range<Container>(
            std::forward<R>(range));
    }

    template<typename R, typename... Args>
        requires (sizeof...(Args) > 0) && input_range<R> &&
                 detail::container_from_range_with_args<Container, R, Args...>
    constexpr Container operator()(R&& range, Args&&... args) const {
        auto arguments = std::tuple<Args&&...>(std::forward<Args>(args)...);
        return std::detail::make_container_from_range_args<Container>(
            std::forward<R>(range), std::move(arguments),
            make_index_sequence<sizeof...(Args)>());
    }
};
template<typename Container>
inline constexpr to_fn<Container> to{};

template<typename R, typename Container>
    requires input_range<R>
constexpr auto operator|(R&& range, to_fn<Container> adaptor) {
    return adaptor(std::forward<R>(range));
}
#endif

/* ???????????????????????????????????????????????????????????????
 * identity - ?????????????
 * ???????????????????????????????????????????????????????????????*/

struct identity {
    template<typename T>
    constexpr T&& operator()(T&& t) const noexcept {
        return std::forward<T>(t);
    }
};

namespace detail {

/* `ranges::find` uses an equality comparison between the projected iterator
 * value and the searched value.  Keep the expression SFINAE-friendly so that
 * an invalid projection/value pair removes the CPO overload instead of
 * failing while instantiating its loop body. */
template<typename Proj, typename I, typename T, typename = void>
struct find_projection_valid : false_type {};

template<typename Proj, typename I, typename T>
struct find_projection_valid<
    Proj, I, T,
    void_t<
        decltype(std::invoke(declval<Proj&>(), *declval<I&>())),
        decltype(std::invoke(declval<Proj&>(), *declval<I&>()) ==
                 declval<const T&>())>>
    : is_convertible<decltype(
          std::invoke(declval<Proj&>(), *declval<I&>()) ==
          declval<const T&>()), bool> {};

} /* namespace detail */

/* ???????????????????????????????????????????????????????????????
 * find / contains range algorithms
 * ???????????????????????????????????????????????????????????????*/

struct find_fn {
    template<typename I, typename S, typename T, typename Proj = identity,
             enable_if_t<input_iterator<I> && sentinel_for<S, I> &&
                             detail::find_projection_valid<Proj, I, T>::value,
                         int> = 0>
    constexpr I operator()(I first, S last, const T& value,
                           Proj proj = {}) const {
        while (first != last &&
               !static_cast<bool>(std::invoke(proj, *first) == value)) {
            ++first;
        }
        return first;
    }

    template<typename R, typename T, typename Proj = identity,
             enable_if_t<range<R> &&
                             detail::find_projection_valid<
                                 Proj, iterator_t<R>, T>::value,
                         int> = 0>
    constexpr borrowed_iterator_t<R> operator()(R&& range, const T& value,
                                                 Proj proj = {}) const {
        auto first = ranges::begin(range);
        auto last = ranges::end(range);
        auto result = (*this)(first, last, value, std::move(proj));
        if constexpr (borrowed_range<R>) {
            return result;
        } else {
            return dangling(result);
        }
    }
};

inline constexpr find_fn find{};

namespace detail {

template<typename Pred, typename Proj1, typename Proj2, typename I1,
         typename I2, typename = void>
struct binary_predicate_valid : false_type {};

template<typename Pred, typename Proj1, typename Proj2, typename I1,
         typename I2>
struct binary_predicate_valid<
    Pred, Proj1, Proj2, I1, I2,
    void_t<decltype(std::invoke(
        declval<Pred&>(),
        std::invoke(declval<Proj1&>(), *declval<I1&>()),
        std::invoke(declval<Proj2&>(), *declval<I2&>())))>>
    : is_convertible<decltype(std::invoke(
          declval<Pred&>(),
          std::invoke(declval<Proj1&>(), *declval<I1&>()),
          std::invoke(declval<Proj2&>(), *declval<I2&>()))), bool> {};

template<typename Pred, typename Proj, typename I, typename = void>
struct unary_predicate_valid : false_type {};

template<typename Pred, typename Proj, typename I>
struct unary_predicate_valid<
    Pred, Proj, I,
    void_t<decltype(std::invoke(
        declval<Pred&>(), std::invoke(declval<Proj&>(), *declval<I&>())))>>
    : is_convertible<decltype(std::invoke(
          declval<Pred&>(),
          std::invoke(declval<Proj&>(), *declval<I&>()))), bool> {};

template<typename Pred, typename Proj, typename I, typename T,
         typename = void>
struct value_predicate_valid : false_type {};

template<typename Pred, typename Proj, typename I, typename T>
struct value_predicate_valid<
    Pred, Proj, I, T,
    void_t<decltype(std::invoke(
               declval<Pred&>(),
               std::invoke(declval<Proj&>(), *declval<I&>()),
               declval<const T&>())),
           decltype(std::invoke(
               declval<Pred&>(), declval<const T&>(),
               std::invoke(declval<Proj&>(), *declval<I&>())))>>
    : integral_constant<bool,
          is_convertible<decltype(std::invoke(
              declval<Pred&>(),
              std::invoke(declval<Proj&>(), *declval<I&>()),
              declval<const T&>())), bool>::value &&
          is_convertible<decltype(std::invoke(
              declval<Pred&>(), declval<const T&>(),
              std::invoke(declval<Proj&>(), *declval<I&>()))), bool>::value> {};

} /* namespace detail */

/* ???????????????????????????????????????????????????????????????
 * equal / count range algorithms
 * ???????????????????????????????????????????????????????????????*/

struct equal_fn {
    template<typename I1, typename S1, typename I2, typename S2,
             typename Pred = equal_to<>, typename Proj1 = identity,
             typename Proj2 = identity,
             enable_if_t<input_iterator<I1> && sentinel_for<S1, I1> &&
                             input_iterator<I2> && sentinel_for<S2, I2> &&
                             detail::binary_predicate_valid<
                                 Pred, Proj1, Proj2, I1, I2>::value,
                         int> = 0>
    constexpr bool operator()(I1 first1, S1 last1, I2 first2, S2 last2,
                              Pred pred = {}, Proj1 proj1 = {},
                              Proj2 proj2 = {}) const {
        while (first1 != last1 && first2 != last2) {
            if (!static_cast<bool>(std::invoke(
                    pred, std::invoke(proj1, *first1),
                    std::invoke(proj2, *first2)))) {
                return false;
            }
            ++first1;
            ++first2;
        }
        return first1 == last1 && first2 == last2;
    }

    template<typename R1, typename R2, typename Pred = equal_to<>,
             typename Proj1 = identity, typename Proj2 = identity,
             enable_if_t<range<R1> && range<R2> &&
                             detail::binary_predicate_valid<
                                 Pred, Proj1, Proj2,
                                 iterator_t<R1>, iterator_t<R2>>::value,
                         int> = 0>
    constexpr bool operator()(R1&& range1, R2&& range2, Pred pred = {},
                              Proj1 proj1 = {}, Proj2 proj2 = {}) const {
        return (*this)(ranges::begin(range1), ranges::end(range1),
                       ranges::begin(range2), ranges::end(range2),
                       std::move(pred), std::move(proj1), std::move(proj2));
    }
};

inline constexpr equal_fn equal{};

struct count_fn {
    template<typename I, typename S, typename T, typename Proj = identity,
             enable_if_t<input_iterator<I> && sentinel_for<S, I> &&
                             detail::find_projection_valid<Proj, I, T>::value,
                         int> = 0>
    constexpr iter_difference_t<I> operator()(I first, S last,
                                              const T& value,
                                              Proj proj = {}) const {
        iter_difference_t<I> result = 0;
        for (; first != last; ++first) {
            if (static_cast<bool>(std::invoke(proj, *first) == value))
                ++result;
        }
        return result;
    }

    template<typename R, typename T, typename Proj = identity,
             enable_if_t<range<R> &&
                             detail::find_projection_valid<
                                 Proj, iterator_t<R>, T>::value,
                         int> = 0>
    constexpr iter_difference_t<iterator_t<R>> operator()(R&& range,
                                                          const T& value,
                                                          Proj proj = {}) const {
        return (*this)(ranges::begin(range), ranges::end(range), value,
                       std::move(proj));
    }
};

inline constexpr count_fn count{};

struct count_if_fn {
    template<typename I, typename S, typename Pred, typename Proj = identity,
             enable_if_t<input_iterator<I> && sentinel_for<S, I> &&
                             detail::unary_predicate_valid<
                                 Pred, Proj, I>::value,
                         int> = 0>
    constexpr iter_difference_t<I> operator()(I first, S last, Pred pred,
                                              Proj proj = {}) const {
        iter_difference_t<I> result = 0;
        for (; first != last; ++first) {
            if (static_cast<bool>(std::invoke(
                    pred, std::invoke(proj, *first)))) {
                ++result;
            }
        }
        return result;
    }

    template<typename R, typename Pred, typename Proj = identity,
             enable_if_t<range<R> &&
                             detail::unary_predicate_valid<
                                 Pred, Proj, iterator_t<R>>::value,
                         int> = 0>
    constexpr iter_difference_t<iterator_t<R>> operator()(R&& range, Pred pred,
                                                          Proj proj = {}) const {
        return (*this)(ranges::begin(range), ranges::end(range),
                       std::move(pred), std::move(proj));
    }
};

inline constexpr count_if_fn count_if{};

struct find_if_fn {
    template<typename I, typename S, typename Pred, typename Proj = identity,
             enable_if_t<input_iterator<I> && sentinel_for<S, I> &&
                             detail::unary_predicate_valid<
                                 Pred, Proj, I>::value,
                         int> = 0>
    constexpr I operator()(I first, S last, Pred pred,
                           Proj proj = {}) const {
        while (first != last && !static_cast<bool>(std::invoke(
                   pred, std::invoke(proj, *first)))) {
            ++first;
        }
        return first;
    }

    template<typename R, typename Pred, typename Proj = identity,
             enable_if_t<range<R> &&
                             detail::unary_predicate_valid<
                                 Pred, Proj, iterator_t<R>>::value,
                         int> = 0>
    constexpr borrowed_iterator_t<R> operator()(R&& range, Pred pred,
                                                Proj proj = {}) const {
        auto first = ranges::begin(range);
        auto last = ranges::end(range);
        auto result = (*this)(first, last, std::move(pred), std::move(proj));
        if constexpr (borrowed_range<R>) {
            return result;
        } else {
            return dangling(result);
        }
    }
};

inline constexpr find_if_fn find_if{};

struct find_if_not_fn {
    template<typename I, typename S, typename Pred, typename Proj = identity,
             enable_if_t<input_iterator<I> && sentinel_for<S, I> &&
                             detail::unary_predicate_valid<
                                 Pred, Proj, I>::value,
                         int> = 0>
    constexpr I operator()(I first, S last, Pred pred,
                           Proj proj = {}) const {
        while (first != last && static_cast<bool>(std::invoke(
                   pred, std::invoke(proj, *first)))) {
            ++first;
        }
        return first;
    }

    template<typename R, typename Pred, typename Proj = identity,
             enable_if_t<range<R> &&
                             detail::unary_predicate_valid<
                                 Pred, Proj, iterator_t<R>>::value,
                         int> = 0>
    constexpr borrowed_iterator_t<R> operator()(R&& range, Pred pred,
                                                Proj proj = {}) const {
        auto first = ranges::begin(range);
        auto last = ranges::end(range);
        auto result = (*this)(first, last, std::move(pred), std::move(proj));
        if constexpr (borrowed_range<R>) {
            return result;
        } else {
            return dangling(result);
        }
    }
};

inline constexpr find_if_not_fn find_if_not{};

#if __cplusplus > 202002L
/* ???????????????????????????????????????????????????????????????
 * find_last range algorithms (C++23)
 * ???????????????????????????????????????????????????????????????*/

struct find_last_if_fn {
    template<typename I, typename S, typename Pred, typename Proj = identity,
             enable_if_t<forward_iterator<I> && sentinel_for<S, I> &&
                             detail::unary_predicate_valid<Pred, Proj, I>::value,
                         int> = 0>
    constexpr I operator()(I first, S last, Pred pred,
                           Proj proj = {}) const {
        I end = first;
        while (end != last) ++end;
        I result = end;
        for (; first != last; ++first) {
            if (static_cast<bool>(std::invoke(
                    pred, std::invoke(proj, *first)))) {
                result = first;
            }
        }
        return result;
    }

    template<typename R, typename Pred, typename Proj = identity,
             enable_if_t<forward_range<R> &&
                             detail::unary_predicate_valid<Pred, Proj,
                                 iterator_t<R>>::value,
                         int> = 0>
    constexpr borrowed_iterator_t<R> operator()(R&& range, Pred pred,
                                                 Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range),
                              std::move(pred), std::move(proj));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result);
    }
};

inline constexpr find_last_if_fn find_last_if{};

struct find_last_if_not_fn {
    template<typename I, typename S, typename Pred, typename Proj = identity,
             enable_if_t<forward_iterator<I> && sentinel_for<S, I> &&
                             detail::unary_predicate_valid<Pred, Proj, I>::value,
                         int> = 0>
    constexpr I operator()(I first, S last, Pred pred,
                           Proj proj = {}) const {
        I end = first;
        while (end != last) ++end;
        I result = end;
        for (; first != last; ++first) {
            if (!static_cast<bool>(std::invoke(
                    pred, std::invoke(proj, *first)))) {
                result = first;
            }
        }
        return result;
    }

    template<typename R, typename Pred, typename Proj = identity,
             enable_if_t<forward_range<R> &&
                             detail::unary_predicate_valid<Pred, Proj,
                                 iterator_t<R>>::value,
                         int> = 0>
    constexpr borrowed_iterator_t<R> operator()(R&& range, Pred pred,
                                                Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range),
                              std::move(pred), std::move(proj));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result);
    }
};

inline constexpr find_last_if_not_fn find_last_if_not{};

struct find_last_fn {
    template<typename I, typename S, typename T, typename Proj = identity,
             enable_if_t<forward_iterator<I> && sentinel_for<S, I> &&
                             detail::find_projection_valid<Proj, I, T>::value,
                         int> = 0>
    constexpr I operator()(I first, S last, const T& value,
                           Proj proj = {}) const {
        return find_last_if_fn{}(first, last,
            [&](const auto& element) {
                return static_cast<bool>(std::invoke(proj, element) == value);
            });
    }

    template<typename R, typename T, typename Proj = identity,
             enable_if_t<forward_range<R> &&
                             detail::find_projection_valid<Proj,
                                 iterator_t<R>, T>::value,
                         int> = 0>
    constexpr borrowed_iterator_t<R> operator()(R&& range, const T& value,
                                                 Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range), value,
                              std::move(proj));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result);
    }
};

inline constexpr find_last_fn find_last{};

struct contains_subrange_fn {
    template<typename I1, typename S1, typename I2, typename S2,
             typename Pred = equal_to<>, typename Proj1 = identity,
             typename Proj2 = identity,
             enable_if_t<forward_iterator<I1> && sentinel_for<S1, I1> &&
                             forward_iterator<I2> && sentinel_for<S2, I2> &&
                             detail::binary_predicate_valid<
                                 Pred, Proj1, Proj2, I1, I2>::value,
                         int> = 0>
    constexpr bool operator()(I1 first1, S1 last1, I2 first2, S2 last2,
                              Pred pred = {}, Proj1 proj1 = {},
                              Proj2 proj2 = {}) const {
        if (first2 == last2) return true;
        I1 end1 = first1;
        while (end1 != last1) ++end1;
        for (I1 candidate = first1; candidate != end1; ++candidate) {
            I1 current1 = candidate;
            I2 current2 = first2;
            while (current1 != end1 && current2 != last2 &&
                   static_cast<bool>(std::invoke(
                       pred, std::invoke(proj1, *current1),
                       std::invoke(proj2, *current2)))) {
                ++current1;
                ++current2;
            }
            if (current2 == last2) return true;
            if (current1 == end1) return false;
        }
        return false;
    }

    template<typename R1, typename R2, typename Pred = equal_to<>,
             typename Proj1 = identity, typename Proj2 = identity,
             enable_if_t<forward_range<R1> && forward_range<R2> &&
                             detail::binary_predicate_valid<
                                 Pred, Proj1, Proj2,
                                 iterator_t<R1>, iterator_t<R2>>::value,
                         int> = 0>
    constexpr bool operator()(R1&& range1, R2&& range2, Pred pred = {},
                              Proj1 proj1 = {}, Proj2 proj2 = {}) const {
        return (*this)(ranges::begin(range1), ranges::end(range1),
                       ranges::begin(range2), ranges::end(range2),
                       std::move(pred), std::move(proj1), std::move(proj2));
    }
};

inline constexpr contains_subrange_fn contains_subrange{};
#endif

/* ???????????????????????????????????????????????????????????????
 * search / adjacent-find / permutation range algorithms
 * ???????????????????????????????????????????????????????????????*/

struct adjacent_find_fn {
    template<typename I, typename S, typename Pred = equal_to<>,
             typename Proj = identity,
             enable_if_t<forward_iterator<I> && sentinel_for<S, I> &&
                             detail::binary_predicate_valid<
                                 Pred, Proj, Proj, I, I>::value,
                         int> = 0>
    constexpr I operator()(I first, S last, Pred pred = {},
                           Proj proj = {}) const {
        if (first == last) return first;
        I next = first;
        ++next;
        for (; next != last; ++next, ++first) {
            if (static_cast<bool>(std::invoke(
                    pred, std::invoke(proj, *first),
                    std::invoke(proj, *next)))) {
                return first;
            }
        }
        return next;
    }

    template<typename R, typename Pred = equal_to<>, typename Proj = identity,
             enable_if_t<forward_range<R> &&
                             detail::binary_predicate_valid<
                                 Pred, Proj, Proj,
                                 iterator_t<R>, iterator_t<R>>::value,
                         int> = 0>
    constexpr borrowed_iterator_t<R> operator()(R&& range, Pred pred = {},
                                                 Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range),
                              std::move(pred), std::move(proj));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result);
    }
};

inline constexpr adjacent_find_fn adjacent_find{};

struct search_fn {
    template<typename I1, typename S1, typename I2, typename S2,
             typename Pred = equal_to<>, typename Proj1 = identity,
             typename Proj2 = identity,
             enable_if_t<forward_iterator<I1> && sentinel_for<S1, I1> &&
                             forward_iterator<I2> && sentinel_for<S2, I2> &&
                             detail::binary_predicate_valid<
                                 Pred, Proj1, Proj2, I1, I2>::value,
                         int> = 0>
    constexpr subrange<I1> operator()(I1 first1, S1 last1, I2 first2,
                                      S2 last2, Pred pred = {},
                                      Proj1 proj1 = {}, Proj2 proj2 = {}) const {
        I1 end1 = first1;
        while (end1 != last1) ++end1;
        I2 end2 = first2;
        while (end2 != last2) ++end2;
        if (first2 == end2) return {first1, first1};

        for (I1 candidate = first1; candidate != end1; ++candidate) {
            I1 current1 = candidate;
            I2 current2 = first2;
            while (current1 != end1 && current2 != end2 &&
                   static_cast<bool>(std::invoke(
                       pred, std::invoke(proj1, *current1),
                       std::invoke(proj2, *current2)))) {
                ++current1;
                ++current2;
            }
            if (current2 == end2) return {candidate, current1};
            if (current1 == end1) return {end1, end1};
        }
        return {end1, end1};
    }

    template<typename R1, typename R2, typename Pred = equal_to<>,
             typename Proj1 = identity, typename Proj2 = identity,
             enable_if_t<forward_range<R1> && forward_range<R2> &&
                             detail::binary_predicate_valid<
                                 Pred, Proj1, Proj2,
                                 iterator_t<R1>, iterator_t<R2>>::value,
                         int> = 0>
    constexpr auto operator()(R1&& range1, R2&& range2, Pred pred = {},
                              Proj1 proj1 = {}, Proj2 proj2 = {}) const {
        auto result = (*this)(ranges::begin(range1), ranges::end(range1),
                              ranges::begin(range2), ranges::end(range2),
                              std::move(pred), std::move(proj1),
                              std::move(proj2));
        if constexpr (borrowed_range<R1>) return result;
        else return dangling(result.begin());
    }
};

inline constexpr search_fn search{};

struct search_n_fn {
    template<typename I, typename S, typename Size, typename T,
             typename Pred = equal_to<>, typename Proj = identity,
             enable_if_t<forward_iterator<I> && sentinel_for<S, I> &&
                             detail::value_predicate_valid<
                                 Pred, Proj, I, T>::value,
                         int> = 0>
    constexpr I operator()(I first, S last, Size count, const T& value,
                           Pred pred = {}, Proj proj = {}) const {
        if (count <= 0) return first;
        for (I candidate = first; candidate != last; ++candidate) {
            if (!static_cast<bool>(std::invoke(
                    pred, std::invoke(proj, *candidate), value))) {
                continue;
            }
            I current = candidate;
            Size remaining = count;
            while (current != last && static_cast<bool>(std::invoke(
                       pred, std::invoke(proj, *current), value))) {
                --remaining;
                if (remaining == 0) return candidate;
                ++current;
            }
        }
        I end = first;
        while (end != last) ++end;
        return end;
    }

    template<typename R, typename Size, typename T,
             typename Pred = equal_to<>, typename Proj = identity,
             enable_if_t<forward_range<R> &&
                             detail::value_predicate_valid<
                                 Pred, Proj, iterator_t<R>, T>::value,
                         int> = 0>
    constexpr borrowed_iterator_t<R> operator()(R&& range, Size count,
                                                 const T& value,
                                                 Pred pred = {},
                                                 Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range), count,
                              value, std::move(pred), std::move(proj));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result);
    }
};

inline constexpr search_n_fn search_n{};

struct find_end_fn {
    template<typename I1, typename S1, typename I2, typename S2,
             typename Pred = equal_to<>, typename Proj1 = identity,
             typename Proj2 = identity,
             enable_if_t<forward_iterator<I1> && sentinel_for<S1, I1> &&
                             forward_iterator<I2> && sentinel_for<S2, I2> &&
                             detail::binary_predicate_valid<
                                 Pred, Proj1, Proj2, I1, I2>::value,
                         int> = 0>
    constexpr subrange<I1> operator()(I1 first1, S1 last1, I2 first2,
                                      S2 last2, Pred pred = {},
                                      Proj1 proj1 = {}, Proj2 proj2 = {}) const {
        I1 end1 = first1;
        while (end1 != last1) ++end1;
        I2 end2 = first2;
        while (end2 != last2) ++end2;
        if (first2 == end2) return {end1, end1};

        subrange<I1> result{end1, end1};
        I1 cursor = first1;
        while (cursor != end1) {
            auto match = search_fn{}(cursor, end1, first2, end2, pred, proj1,
                                     proj2);
            if (match.begin() == end1) break;
            result = match;
            cursor = match.begin();
            ++cursor;
        }
        return result;
    }

    template<typename R1, typename R2, typename Pred = equal_to<>,
             typename Proj1 = identity, typename Proj2 = identity,
             enable_if_t<forward_range<R1> && forward_range<R2> &&
                             detail::binary_predicate_valid<
                                 Pred, Proj1, Proj2,
                                 iterator_t<R1>, iterator_t<R2>>::value,
                         int> = 0>
    constexpr auto operator()(R1&& range1, R2&& range2, Pred pred = {},
                              Proj1 proj1 = {}, Proj2 proj2 = {}) const {
        auto result = (*this)(ranges::begin(range1), ranges::end(range1),
                              ranges::begin(range2), ranges::end(range2),
                              std::move(pred), std::move(proj1),
                              std::move(proj2));
        if constexpr (borrowed_range<R1>) return result;
        else return dangling(result.begin());
    }
};

inline constexpr find_end_fn find_end{};

struct is_permutation_fn {
    template<typename I1, typename S1, typename I2, typename S2,
             typename Pred = equal_to<>, typename Proj1 = identity,
             typename Proj2 = identity,
             enable_if_t<forward_iterator<I1> && sentinel_for<S1, I1> &&
                             forward_iterator<I2> && sentinel_for<S2, I2> &&
                             detail::binary_predicate_valid<
                                 Pred, Proj1, Proj2, I1, I2>::value,
                         int> = 0>
    constexpr bool operator()(I1 first1, S1 last1, I2 first2, S2 last2,
                              Pred pred = {}, Proj1 proj1 = {},
                              Proj2 proj2 = {}) const {
        while (first1 != last1 && first2 != last2 &&
               static_cast<bool>(std::invoke(
                   pred, std::invoke(proj1, *first1),
                   std::invoke(proj2, *first2)))) {
            ++first1;
            ++first2;
        }
        if (first1 == last1 || first2 == last2)
            return first1 == last1 && first2 == last2;

        for (I1 candidate = first1; candidate != last1; ++candidate) {
            bool counted = false;
            for (I1 previous = first1; previous != candidate; ++previous) {
                if (static_cast<bool>(std::invoke(
                        pred, std::invoke(proj1, *previous),
                        std::invoke(proj1, *candidate)))) {
                    counted = true;
                    break;
                }
            }
            if (counted) continue;

            iter_difference_t<I1> count1 = 0;
            for (I1 it = candidate; it != last1; ++it) {
                if (static_cast<bool>(std::invoke(
                        pred, std::invoke(proj1, *it),
                        std::invoke(proj1, *candidate)))) {
                    ++count1;
                }
            }
            iter_difference_t<I2> count2 = 0;
            for (I2 it = first2; it != last2; ++it) {
                if (static_cast<bool>(std::invoke(
                        pred, std::invoke(proj1, *candidate),
                        std::invoke(proj2, *it)))) {
                    ++count2;
                }
            }
            if (count1 != count2) return false;
        }
        return true;
    }

    template<typename R1, typename R2, typename Pred = equal_to<>,
             typename Proj1 = identity, typename Proj2 = identity,
             enable_if_t<forward_range<R1> && forward_range<R2> &&
                             detail::binary_predicate_valid<
                                 Pred, Proj1, Proj2,
                                 iterator_t<R1>, iterator_t<R2>>::value,
                         int> = 0>
    constexpr bool operator()(R1&& range1, R2&& range2, Pred pred = {},
                              Proj1 proj1 = {}, Proj2 proj2 = {}) const {
        return (*this)(ranges::begin(range1), ranges::end(range1),
                       ranges::begin(range2), ranges::end(range2),
                       std::move(pred), std::move(proj1), std::move(proj2));
    }
};

inline constexpr is_permutation_fn is_permutation{};

struct all_of_fn {
    template<typename I, typename S, typename Pred, typename Proj = identity,
             enable_if_t<input_iterator<I> && sentinel_for<S, I> &&
                             detail::unary_predicate_valid<
                                 Pred, Proj, I>::value,
                         int> = 0>
    constexpr bool operator()(I first, S last, Pred pred,
                              Proj proj = {}) const {
        for (; first != last; ++first) {
            if (!static_cast<bool>(std::invoke(
                    pred, std::invoke(proj, *first)))) {
                return false;
            }
        }
        return true;
    }

    template<typename R, typename Pred, typename Proj = identity,
             enable_if_t<range<R> &&
                             detail::unary_predicate_valid<
                                 Pred, Proj, iterator_t<R>>::value,
                         int> = 0>
    constexpr bool operator()(R&& range, Pred pred, Proj proj = {}) const {
        return (*this)(ranges::begin(range), ranges::end(range),
                       std::move(pred), std::move(proj));
    }
};

inline constexpr all_of_fn all_of{};

struct any_of_fn {
    template<typename I, typename S, typename Pred, typename Proj = identity,
             enable_if_t<input_iterator<I> && sentinel_for<S, I> &&
                             detail::unary_predicate_valid<
                                 Pred, Proj, I>::value,
                         int> = 0>
    constexpr bool operator()(I first, S last, Pred pred,
                              Proj proj = {}) const {
        for (; first != last; ++first) {
            if (static_cast<bool>(std::invoke(
                    pred, std::invoke(proj, *first)))) {
                return true;
            }
        }
        return false;
    }

    template<typename R, typename Pred, typename Proj = identity,
             enable_if_t<range<R> &&
                             detail::unary_predicate_valid<
                                 Pred, Proj, iterator_t<R>>::value,
                         int> = 0>
    constexpr bool operator()(R&& range, Pred pred, Proj proj = {}) const {
        return (*this)(ranges::begin(range), ranges::end(range),
                       std::move(pred), std::move(proj));
    }
};

inline constexpr any_of_fn any_of{};

struct none_of_fn {
    template<typename I, typename S, typename Pred, typename Proj = identity,
             enable_if_t<input_iterator<I> && sentinel_for<S, I> &&
                             detail::unary_predicate_valid<
                                 Pred, Proj, I>::value,
                         int> = 0>
    constexpr bool operator()(I first, S last, Pred pred,
                              Proj proj = {}) const {
        for (; first != last; ++first) {
            if (static_cast<bool>(std::invoke(
                    pred, std::invoke(proj, *first)))) {
                return false;
            }
        }
        return true;
    }

    template<typename R, typename Pred, typename Proj = identity,
             enable_if_t<range<R> &&
                             detail::unary_predicate_valid<
                                 Pred, Proj, iterator_t<R>>::value,
                         int> = 0>
    constexpr bool operator()(R&& range, Pred pred, Proj proj = {}) const {
        return (*this)(ranges::begin(range), ranges::end(range),
                       std::move(pred), std::move(proj));
    }
};

inline constexpr none_of_fn none_of{};

template<typename I, typename F>
struct in_fun_result {
    I in;
    F fun;

    template<typename I2, typename F2>
    requires convertible_to<const I&, I2> && convertible_to<const F&, F2>
    constexpr operator in_fun_result<I2, F2>() const & {
        return {in, fun};
    }

    template<typename I2, typename F2>
    requires convertible_to<I, I2> && convertible_to<F, F2>
    constexpr operator in_fun_result<I2, F2>() && {
        return {std::move(in), std::move(fun)};
    }
};

struct for_each_fn {
    template<typename I, typename S, typename F, typename Proj = identity,
             enable_if_t<input_iterator<I> && sentinel_for<S, I> &&
                             is_invocable<Proj&, iter_reference_t<I>>::value &&
                             is_invocable<F&, decltype(std::invoke(
                                 declval<Proj&>(), *declval<I&>()))>::value,
                         int> = 0>
    constexpr in_fun_result<I, F> operator()(I first, S last, F fun,
                                             Proj proj = {}) const {
        for (; first != last; ++first) {
            std::invoke(fun, std::invoke(proj, *first));
        }
        return {first, std::move(fun)};
    }

    template<typename R, typename F, typename Proj = identity,
             enable_if_t<range<R> &&
                             is_invocable<Proj&, iter_reference_t<
                                 iterator_t<R>>>::value &&
                             is_invocable<F&, decltype(std::invoke(
                                 declval<Proj&>(), *declval<
                                     iterator_t<R>&>()))>::value,
                         int> = 0>
    constexpr in_fun_result<borrowed_iterator_t<R>, F>
    operator()(R&& range, F fun, Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range),
                              std::move(fun), std::move(proj));
        if constexpr (borrowed_range<R>) {
            return {result.in, std::move(result.fun)};
        } else {
            return {dangling(result.in), std::move(result.fun)};
        }
    }
};

inline constexpr for_each_fn for_each{};

struct for_each_n_fn {
    template<typename I, typename F, typename Proj = identity,
             enable_if_t<input_iterator<I> &&
                             is_invocable<Proj&, iter_reference_t<I>>::value &&
                             is_invocable<F&, decltype(std::invoke(
                                 declval<Proj&>(), *declval<I&>()))>::value,
                         int> = 0>
    constexpr in_fun_result<I, F> operator()(I first,
                                             iter_difference_t<I> count,
                                             F fun, Proj proj = {}) const {
        while (count > 0) {
            std::invoke(fun, std::invoke(proj, *first));
            ++first;
            --count;
        }
        return {first, std::move(fun)};
    }
};

inline constexpr for_each_n_fn for_each_n{};

template<typename I, typename O>
struct in_out_result {
    I in;
    O out;

    template<typename I2, typename O2>
    requires convertible_to<const I&, I2> && convertible_to<const O&, O2>
    constexpr operator in_out_result<I2, O2>() const & {
        return {in, out};
    }

    template<typename I2, typename O2>
    requires convertible_to<I, I2> && convertible_to<O, O2>
    constexpr operator in_out_result<I2, O2>() && {
        return {std::move(in), std::move(out)};
    }
};

namespace detail {

template<typename I, typename O, typename = void>
struct copy_assignment_valid : false_type {};

template<typename I, typename O>
struct copy_assignment_valid<I, O,
    void_t<decltype(*declval<O&>() = *declval<I&>())>> : true_type {};

template<typename I, typename O, typename = void>
struct move_assignment_valid : false_type {};

template<typename I, typename O>
struct move_assignment_valid<I, O,
    void_t<decltype(*declval<O&>() = declval<iter_value_t<I>&&>())>>
    : true_type {};

template<typename O, typename T, typename = void>
struct fill_assignment_valid : false_type {};

template<typename O, typename T>
struct fill_assignment_valid<O, T,
    void_t<decltype(*declval<O&>() = declval<const T&>())>> : true_type {};

template<typename F, typename = void>
struct generator_valid : false_type {};

template<typename F>
struct generator_valid<F, void_t<decltype(std::invoke(declval<F&>()))>>
    : true_type {};

template<typename I1, typename I2, typename = void>
struct swap_ranges_valid : false_type {};

using std::swap;

template<typename I1, typename I2>
struct swap_ranges_valid<I1, I2,
    void_t<decltype(swap(*declval<I1&>(), *declval<I2&>()))>>
    : true_type {};

} /* namespace detail */

template<typename I1, typename I2>
struct in_in_result {
    I1 in1;
    I2 in2;

    template<typename J1, typename J2>
    requires convertible_to<const I1&, J1> && convertible_to<const I2&, J2>
    constexpr operator in_in_result<J1, J2>() const & {
        return {in1, in2};
    }

    template<typename J1, typename J2>
    requires convertible_to<I1, J1> && convertible_to<I2, J2>
    constexpr operator in_in_result<J1, J2>() && {
        return {std::move(in1), std::move(in2)};
    }
};

struct copy_fn {
    template<typename I, typename S, typename O,
             enable_if_t<input_iterator<I> && sentinel_for<S, I> &&
                             input_or_output_iterator<O> &&
                             detail::copy_assignment_valid<I, O>::value,
                         int> = 0>
    constexpr in_out_result<I, O> operator()(I first, S last, O result) const {
        while (first != last) {
            *result = *first;
            ++first;
            ++result;
        }
        return {first, result};
    }

    template<typename R, typename O,
             enable_if_t<range<R> && input_or_output_iterator<O> &&
                             detail::copy_assignment_valid<
                                 iterator_t<R>, O>::value,
                         int> = 0>
    constexpr in_out_result<borrowed_iterator_t<R>, O>
    operator()(R&& range, O result) const {
        auto copied = (*this)(ranges::begin(range), ranges::end(range), result);
        if constexpr (borrowed_range<R>) {
            return {copied.in, copied.out};
        } else {
            return {dangling(copied.in), copied.out};
        }
    }
};

inline constexpr copy_fn copy{};

struct copy_n_fn {
    template<typename I, typename O,
             enable_if_t<input_iterator<I> && input_or_output_iterator<O> &&
                             detail::copy_assignment_valid<I, O>::value,
                         int> = 0>
    constexpr in_out_result<I, O> operator()(I first, iter_difference_t<I> count,
                                             O result) const {
        while (count > 0) {
            *result = *first;
            ++first;
            ++result;
            --count;
        }
        return {first, result};
    }
};

inline constexpr copy_n_fn copy_n{};

struct move_fn {
    template<typename I, typename S, typename O,
             enable_if_t<input_iterator<I> && sentinel_for<S, I> &&
                             input_or_output_iterator<O> &&
                             detail::move_assignment_valid<I, O>::value,
                         int> = 0>
    constexpr in_out_result<I, O> operator()(I first, S last, O result) const {
        while (first != last) {
            *result = std::move(*first);
            ++first;
            ++result;
        }
        return {first, result};
    }

    template<typename R, typename O,
             enable_if_t<range<R> && input_or_output_iterator<O> &&
                             detail::move_assignment_valid<
                                 iterator_t<R>, O>::value,
                         int> = 0>
    constexpr in_out_result<borrowed_iterator_t<R>, O>
    operator()(R&& range, O result) const {
        auto moved = (*this)(ranges::begin(range), ranges::end(range), result);
        if constexpr (borrowed_range<R>) {
            return {moved.in, moved.out};
        } else {
            return {dangling(moved.in), moved.out};
        }
    }
};

inline constexpr move_fn move{};

struct copy_if_fn {
    template<typename I, typename S, typename O, typename Pred,
             typename Proj = identity,
             enable_if_t<input_iterator<I> && sentinel_for<S, I> &&
                             input_or_output_iterator<O> &&
                             detail::unary_predicate_valid<Pred, Proj, I>::value &&
                             detail::copy_assignment_valid<I, O>::value,
                         int> = 0>
    constexpr in_out_result<I, O> operator()(I first, S last, O result,
                                             Pred pred, Proj proj = {}) const {
        for (; first != last; ++first) {
            if (static_cast<bool>(std::invoke(
                    pred, std::invoke(proj, *first)))) {
                *result = *first;
                ++result;
            }
        }
        return {first, result};
    }

    template<typename R, typename O, typename Pred, typename Proj = identity,
             enable_if_t<range<R> && input_or_output_iterator<O> &&
                             detail::unary_predicate_valid<Pred, Proj,
                                 iterator_t<R>>::value &&
                             detail::copy_assignment_valid<iterator_t<R>, O>::value,
                         int> = 0>
    constexpr in_out_result<borrowed_iterator_t<R>, O>
    operator()(R&& range, O result, Pred pred, Proj proj = {}) const {
        auto copied = (*this)(ranges::begin(range), ranges::end(range), result,
                              std::move(pred), std::move(proj));
        if constexpr (borrowed_range<R>) {
            return {copied.in, copied.out};
        } else {
            return {dangling(copied.in), copied.out};
        }
    }
};

inline constexpr copy_if_fn copy_if{};

struct copy_backward_fn {
    template<typename I, typename S, typename O,
             enable_if_t<bidirectional_iterator<I> && sentinel_for<S, I> &&
                             bidirectional_iterator<O> &&
                             detail::copy_assignment_valid<I, O>::value,
                         int> = 0>
    constexpr in_out_result<I, O> operator()(I first, S last, O result) const {
        I tail = first;
        while (tail != last) ++tail;
        while (tail != first) {
            --tail;
            --result;
            *result = *tail;
        }
        return {first, result};
    }

    template<typename R, typename O,
             enable_if_t<bidirectional_range<R> && bidirectional_iterator<O> &&
                             detail::copy_assignment_valid<iterator_t<R>, O>::value,
                         int> = 0>
    constexpr in_out_result<borrowed_iterator_t<R>, O>
    operator()(R&& range, O result) const {
        auto copied = (*this)(ranges::begin(range), ranges::end(range), result);
        if constexpr (borrowed_range<R>) {
            return {copied.in, copied.out};
        } else {
            return {dangling(copied.in), copied.out};
        }
    }
};

inline constexpr copy_backward_fn copy_backward{};

struct move_backward_fn {
    template<typename I, typename S, typename O,
             enable_if_t<bidirectional_iterator<I> && sentinel_for<S, I> &&
                             bidirectional_iterator<O> &&
                             detail::move_assignment_valid<I, O>::value,
                         int> = 0>
    constexpr in_out_result<I, O> operator()(I first, S last, O result) const {
        I tail = first;
        while (tail != last) ++tail;
        while (tail != first) {
            --tail;
            --result;
            *result = std::move(*tail);
        }
        return {first, result};
    }

    template<typename R, typename O,
             enable_if_t<bidirectional_range<R> && bidirectional_iterator<O> &&
                             detail::move_assignment_valid<iterator_t<R>, O>::value,
                         int> = 0>
    constexpr in_out_result<borrowed_iterator_t<R>, O>
    operator()(R&& range, O result) const {
        auto moved = (*this)(ranges::begin(range), ranges::end(range), result);
        if constexpr (borrowed_range<R>) {
            return {moved.in, moved.out};
        } else {
            return {dangling(moved.in), moved.out};
        }
    }
};

inline constexpr move_backward_fn move_backward{};

struct reverse_copy_fn {
    template<typename I, typename S, typename O,
             enable_if_t<bidirectional_iterator<I> && sentinel_for<S, I> &&
                             input_or_output_iterator<O> &&
                             detail::copy_assignment_valid<I, O>::value,
                         int> = 0>
    constexpr in_out_result<I, O> operator()(I first, S last, O result) const {
        I tail = first;
        while (tail != last) ++tail;
        while (tail != first) {
            --tail;
            *result = *tail;
            ++result;
        }
        return {first, result};
    }

    template<typename R, typename O,
             enable_if_t<bidirectional_range<R> && input_or_output_iterator<O> &&
                             detail::copy_assignment_valid<iterator_t<R>, O>::value,
                         int> = 0>
    constexpr in_out_result<borrowed_iterator_t<R>, O>
    operator()(R&& range, O result) const {
        auto copied = (*this)(ranges::begin(range), ranges::end(range), result);
        if constexpr (borrowed_range<R>) {
            return {copied.in, copied.out};
        } else {
            return {dangling(copied.in), copied.out};
        }
    }
};

inline constexpr reverse_copy_fn reverse_copy{};

struct replace_copy_fn {
    template<typename I, typename S, typename O, typename T1, typename T2,
             typename Proj = identity,
             enable_if_t<input_iterator<I> && sentinel_for<S, I> &&
                             input_or_output_iterator<O> &&
                             detail::find_projection_valid<Proj, I, T1>::value &&
                             detail::copy_assignment_valid<I, O>::value &&
                             detail::fill_assignment_valid<O, T2>::value,
                         int> = 0>
    constexpr in_out_result<I, O> operator()(I first, S last, O result,
                                             const T1& old_value,
                                             const T2& new_value,
                                             Proj proj = {}) const {
        for (; first != last; ++first, ++result) {
            if (static_cast<bool>(std::invoke(proj, *first) == old_value))
                *result = new_value;
            else *result = *first;
        }
        return {first, result};
    }

    template<typename R, typename O, typename T1, typename T2,
             typename Proj = identity,
             enable_if_t<range<R> && input_or_output_iterator<O> &&
                             detail::find_projection_valid<Proj,
                                 iterator_t<R>, T1>::value &&
                             detail::copy_assignment_valid<iterator_t<R>, O>::value &&
                             detail::fill_assignment_valid<O, T2>::value,
                         int> = 0>
    constexpr in_out_result<borrowed_iterator_t<R>, O>
    operator()(R&& range, O result, const T1& old_value,
               const T2& new_value, Proj proj = {}) const {
        auto copied = (*this)(ranges::begin(range), ranges::end(range), result,
                              old_value, new_value, std::move(proj));
        if constexpr (borrowed_range<R>) return {copied.in, copied.out};
        else return {dangling(copied.in), copied.out};
    }
};

inline constexpr replace_copy_fn replace_copy{};

struct replace_copy_if_fn {
    template<typename I, typename S, typename O, typename Pred, typename T,
             typename Proj = identity,
             enable_if_t<input_iterator<I> && sentinel_for<S, I> &&
                             input_or_output_iterator<O> &&
                             detail::unary_predicate_valid<Pred, Proj, I>::value &&
                             detail::copy_assignment_valid<I, O>::value &&
                             detail::fill_assignment_valid<O, T>::value,
                         int> = 0>
    constexpr in_out_result<I, O> operator()(I first, S last, O result,
                                             Pred pred,
                                             const T& new_value,
                                             Proj proj = {}) const {
        for (; first != last; ++first, ++result) {
            if (static_cast<bool>(std::invoke(
                    pred, std::invoke(proj, *first)))) *result = new_value;
            else *result = *first;
        }
        return {first, result};
    }

    template<typename R, typename O, typename Pred, typename T,
             typename Proj = identity,
             enable_if_t<range<R> && input_or_output_iterator<O> &&
                             detail::unary_predicate_valid<Pred, Proj,
                                 iterator_t<R>>::value &&
                             detail::copy_assignment_valid<iterator_t<R>, O>::value &&
                             detail::fill_assignment_valid<O, T>::value,
                         int> = 0>
    constexpr in_out_result<borrowed_iterator_t<R>, O>
    operator()(R&& range, O result, Pred pred, const T& new_value,
               Proj proj = {}) const {
        auto copied = (*this)(ranges::begin(range), ranges::end(range), result,
                              std::move(pred), new_value, std::move(proj));
        if constexpr (borrowed_range<R>) return {copied.in, copied.out};
        else return {dangling(copied.in), copied.out};
    }
};

inline constexpr replace_copy_if_fn replace_copy_if{};

struct mismatch_fn {
    template<typename I1, typename S1, typename I2, typename S2,
             typename Pred = equal_to<>, typename Proj1 = identity,
             typename Proj2 = identity,
             enable_if_t<input_iterator<I1> && sentinel_for<S1, I1> &&
                             input_iterator<I2> && sentinel_for<S2, I2> &&
                             detail::binary_predicate_valid<
                                 Pred, Proj1, Proj2, I1, I2>::value,
                         int> = 0>
    constexpr in_in_result<I1, I2> operator()(I1 first1, S1 last1,
                                              I2 first2, S2 last2,
                                              Pred pred = {},
                                              Proj1 proj1 = {},
                                              Proj2 proj2 = {}) const {
        while (first1 != last1 && first2 != last2 &&
               static_cast<bool>(std::invoke(
                   pred, std::invoke(proj1, *first1),
                   std::invoke(proj2, *first2)))) {
            ++first1;
            ++first2;
        }
        return {first1, first2};
    }

    template<typename R1, typename R2, typename Pred = equal_to<>,
             typename Proj1 = identity, typename Proj2 = identity,
             enable_if_t<range<R1> && range<R2> &&
                             detail::binary_predicate_valid<
                                 Pred, Proj1, Proj2,
                                 iterator_t<R1>, iterator_t<R2>>::value,
                         int> = 0>
    constexpr in_in_result<borrowed_iterator_t<R1>, borrowed_iterator_t<R2>>
    operator()(R1&& range1, R2&& range2, Pred pred = {},
               Proj1 proj1 = {}, Proj2 proj2 = {}) const {
        auto result = (*this)(ranges::begin(range1), ranges::end(range1),
                              ranges::begin(range2), ranges::end(range2),
                              std::move(pred), std::move(proj1),
                              std::move(proj2));
        if constexpr (borrowed_range<R1> && borrowed_range<R2>) return result;
        else return {borrowed_range<R1> ? result.in1 : dangling(result.in1),
                     borrowed_range<R2> ? result.in2 : dangling(result.in2)};
    }
};

inline constexpr mismatch_fn mismatch{};

struct lexicographical_compare_fn {
    template<typename I1, typename S1, typename I2, typename S2,
             typename Comp = less<>, typename Proj1 = identity,
             typename Proj2 = identity,
             enable_if_t<input_iterator<I1> && sentinel_for<S1, I1> &&
                             input_iterator<I2> && sentinel_for<S2, I2> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj1, Proj2, I1, I2>::value,
                         int> = 0>
    constexpr bool operator()(I1 first1, S1 last1, I2 first2, S2 last2,
                              Comp comp = {}, Proj1 proj1 = {},
                              Proj2 proj2 = {}) const {
        while (first1 != last1 && first2 != last2) {
            auto&& left = std::invoke(proj1, *first1);
            auto&& right = std::invoke(proj2, *first2);
            if (static_cast<bool>(std::invoke(comp, left, right))) return true;
            if (static_cast<bool>(std::invoke(comp, right, left))) return false;
            ++first1;
            ++first2;
        }
        return first1 == last1 && first2 != last2;
    }

    template<typename R1, typename R2, typename Comp = less<>,
             typename Proj1 = identity, typename Proj2 = identity,
             enable_if_t<range<R1> && range<R2> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj1, Proj2,
                                 iterator_t<R1>, iterator_t<R2>>::value,
                         int> = 0>
    constexpr bool operator()(R1&& range1, R2&& range2, Comp comp = {},
                              Proj1 proj1 = {}, Proj2 proj2 = {}) const {
        return (*this)(ranges::begin(range1), ranges::end(range1),
                       ranges::begin(range2), ranges::end(range2),
                       std::move(comp), std::move(proj1), std::move(proj2));
    }
};

inline constexpr lexicographical_compare_fn lexicographical_compare{};

namespace detail {

template<typename Comp, typename Proj1, typename Proj2, typename I1,
         typename I2, typename = void>
struct lexicographical_three_way_valid : false_type {};

template<typename Comp, typename Proj1, typename Proj2, typename I1,
         typename I2>
struct lexicographical_three_way_valid<
    Comp, Proj1, Proj2, I1, I2,
    void_t<decltype(std::invoke(
               declval<Comp&>(),
               std::invoke(declval<Proj1&>(), *declval<I1&>()),
               std::invoke(declval<Proj2&>(), *declval<I2&>()))),
           decltype(remove_cvref_t<decltype(std::invoke(
               declval<Comp&>(),
               std::invoke(declval<Proj1&>(), *declval<I1&>()),
               std::invoke(declval<Proj2&>(), *declval<I2&>())))>::less),
           decltype(remove_cvref_t<decltype(std::invoke(
               declval<Comp&>(),
               std::invoke(declval<Proj1&>(), *declval<I1&>()),
               std::invoke(declval<Proj2&>(), *declval<I2&>())))>::greater),
           decltype(remove_cvref_t<decltype(std::invoke(
               declval<Comp&>(),
               std::invoke(declval<Proj1&>(), *declval<I1&>()),
               std::invoke(declval<Proj2&>(), *declval<I2&>())))>::equivalent)> >
    : true_type {};

} /* namespace detail */

struct lexicographical_compare_three_way_fn {
    template<typename I1, typename S1, typename I2, typename S2,
             typename Comp = compare_three_way, typename Proj1 = identity,
             typename Proj2 = identity,
             enable_if_t<input_iterator<I1> && sentinel_for<S1, I1> &&
                             input_iterator<I2> && sentinel_for<S2, I2> &&
                             detail::lexicographical_three_way_valid<
                                 Comp, Proj1, Proj2, I1, I2>::value,
                         int> = 0>
    constexpr auto operator()(I1 first1, S1 last1, I2 first2, S2 last2,
                              Comp comp = {}, Proj1 proj1 = {},
                              Proj2 proj2 = {}) const
        -> decltype(std::invoke(comp,
                                std::invoke(proj1, *first1),
                                std::invoke(proj2, *first2))) {
        using result_type = remove_cvref_t<decltype(std::invoke(
            comp, std::invoke(proj1, *first1),
            std::invoke(proj2, *first2)))>;
        while (first1 != last1 && first2 != last2) {
            auto result = std::invoke(comp, std::invoke(proj1, *first1),
                                      std::invoke(proj2, *first2));
            if (result != 0) return result;
            ++first1;
            ++first2;
        }
        if (first1 == last1 && first2 == last2) return result_type::equivalent;
        return first1 == last1 ? result_type::less : result_type::greater;
    }

    template<typename R1, typename R2, typename Comp = compare_three_way,
             typename Proj1 = identity, typename Proj2 = identity,
             enable_if_t<input_range<R1> && input_range<R2> &&
                             detail::lexicographical_three_way_valid<
                                 Comp, Proj1, Proj2,
                                 iterator_t<R1>, iterator_t<R2>>::value,
                         int> = 0>
    constexpr auto operator()(R1&& range1, R2&& range2, Comp comp = {},
                              Proj1 proj1 = {}, Proj2 proj2 = {}) const
        -> decltype((*this)(ranges::begin(range1), ranges::end(range1),
                            ranges::begin(range2), ranges::end(range2),
                            std::move(comp), std::move(proj1),
                            std::move(proj2))) {
        return (*this)(ranges::begin(range1), ranges::end(range1),
                       ranges::begin(range2), ranges::end(range2),
                       std::move(comp), std::move(proj1), std::move(proj2));
    }
};

inline constexpr lexicographical_compare_three_way_fn
    lexicographical_compare_three_way{};

struct unique_fn {
    template<typename I, typename S, typename Comp = equal_to<>,
             typename Proj = identity,
             enable_if_t<forward_iterator<I> && sentinel_for<S, I> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj, Proj, I, I>::value &&
                             detail::move_assignment_valid<I, I>::value,
                         int> = 0>
    constexpr subrange<I, S> operator()(I first, S last, Comp comp = {},
                                        Proj proj = {}) const {
        if (first == last) return {first, last};
        I result = first;
        I cursor = first;
        ++cursor;
        for (; cursor != last; ++cursor) {
            if (!static_cast<bool>(std::invoke(
                    comp, std::invoke(proj, *result),
                    std::invoke(proj, *cursor)))) {
                ++result;
                *result = std::move(*cursor);
            }
        }
        ++result;
        return {result, last};
    }

    template<typename R, typename Comp = equal_to<>, typename Proj = identity,
             enable_if_t<forward_range<R> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj, Proj,
                                 iterator_t<R>, iterator_t<R>>::value &&
                             detail::move_assignment_valid<iterator_t<R>,
                                 iterator_t<R>>::value,
                         int> = 0>
    constexpr auto operator()(R&& range, Comp comp = {}, Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range),
                              std::move(comp), std::move(proj));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result.begin());
    }
};

inline constexpr unique_fn unique{};

struct unique_copy_fn {
    template<typename I, typename S, typename O, typename Comp = equal_to<>,
             typename Proj = identity,
             enable_if_t<input_iterator<I> && sentinel_for<S, I> &&
                             input_or_output_iterator<O> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj, Proj, I, I>::value &&
                             detail::copy_assignment_valid<I, O>::value,
                         int> = 0>
    constexpr in_out_result<I, O> operator()(I first, S last, O result,
                                             Comp comp = {},
                                             Proj proj = {}) const {
        if (first == last) return {first, result};
        iter_value_t<I> previous = *first;
        *result = previous;
        ++result;
        ++first;
        for (; first != last; ++first) {
            if (!static_cast<bool>(std::invoke(
                    comp, std::invoke(proj, previous),
                    std::invoke(proj, *first)))) {
                previous = *first;
                *result = *first;
                ++result;
            }
        }
        return {first, result};
    }

    template<typename R, typename O, typename Comp = equal_to<>,
             typename Proj = identity,
             enable_if_t<input_range<R> && input_or_output_iterator<O> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj, Proj,
                                 iterator_t<R>, iterator_t<R>>::value &&
                             detail::copy_assignment_valid<iterator_t<R>, O>::value,
                         int> = 0>
    constexpr in_out_result<borrowed_iterator_t<R>, O>
    operator()(R&& range, O result, Comp comp = {}, Proj proj = {}) const {
        auto copied = (*this)(ranges::begin(range), ranges::end(range), result,
                              std::move(comp), std::move(proj));
        if constexpr (borrowed_range<R>) return {copied.in, copied.out};
        else return {dangling(copied.in), copied.out};
    }
};

inline constexpr unique_copy_fn unique_copy{};

#if __cplusplus > 202002L
struct contains_fn {
    template<typename R, typename T, typename Proj = identity,
             enable_if_t<range<R> &&
                             detail::find_projection_valid<
                                 Proj, iterator_t<R>, T>::value,
                         int> = 0>
    constexpr bool operator()(R&& range, const T& value,
                              Proj proj = {}) const {
        auto first = ranges::begin(range);
        auto last = ranges::end(range);
        return find_fn{}(first, last, value, std::move(proj)) != last;
    }
};

inline constexpr contains_fn contains{};
#endif

/* ???????????????????????????????????????????????????????????????
 * fill / generate range algorithms
 * ???????????????????????????????????????????????????????????????*/

struct fill_fn {
    template<typename I, typename S, typename T,
             enable_if_t<input_or_output_iterator<I> && sentinel_for<S, I> &&
                             detail::fill_assignment_valid<I, T>::value,
                         int> = 0>
    constexpr I operator()(I first, S last, const T& value) const {
        for (; first != last; ++first) *first = value;
        return first;
    }

    template<typename R, typename T,
             enable_if_t<range<R> &&
                             detail::fill_assignment_valid<iterator_t<R>, T>::value,
                         int> = 0>
    constexpr borrowed_iterator_t<R> operator()(R&& range, const T& value) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range), value);
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result);
    }
};

inline constexpr fill_fn fill{};

struct fill_n_fn {
    template<typename I, typename T,
             enable_if_t<input_or_output_iterator<I> &&
                             detail::fill_assignment_valid<I, T>::value,
                         int> = 0>
    constexpr I operator()(I first, iter_difference_t<I> count,
                           const T& value) const {
        while (count > 0) {
            *first = value;
            ++first;
            --count;
        }
        return first;
    }
};

inline constexpr fill_n_fn fill_n{};

struct generate_fn {
    template<typename I, typename S, typename F,
             enable_if_t<input_or_output_iterator<I> && sentinel_for<S, I> &&
                             detail::generator_valid<F>::value &&
                             detail::fill_assignment_valid<I,
                                 remove_cvref_t<invoke_result_t<F&>>>::value,
                         int> = 0>
    constexpr I operator()(I first, S last, F gen) const {
        for (; first != last; ++first) *first = std::invoke(gen);
        return first;
    }

    template<typename R, typename F,
             enable_if_t<range<R> && detail::generator_valid<F>::value &&
                             detail::fill_assignment_valid<iterator_t<R>,
                                 remove_cvref_t<invoke_result_t<F&>>>::value,
                         int> = 0>
    constexpr borrowed_iterator_t<R> operator()(R&& range, F gen) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range),
                              std::move(gen));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result);
    }
};

inline constexpr generate_fn generate{};

struct generate_n_fn {
    template<typename I, typename F,
             enable_if_t<input_or_output_iterator<I> &&
                             detail::generator_valid<F>::value &&
                             detail::fill_assignment_valid<I,
                                 remove_cvref_t<invoke_result_t<F&>>>::value,
                         int> = 0>
    constexpr I operator()(I first, iter_difference_t<I> count, F gen) const {
        while (count > 0) {
            *first = std::invoke(gen);
            ++first;
            --count;
        }
        return first;
    }
};

inline constexpr generate_n_fn generate_n{};

/* ???????????????????????????????????????????????????????????????
 * replace / remove / swap range algorithms
 * ???????????????????????????????????????????????????????????????*/

struct replace_fn {
    template<typename I, typename S, typename T1, typename T2,
             typename Proj = identity,
             enable_if_t<input_or_output_iterator<I> && sentinel_for<S, I> &&
                             detail::find_projection_valid<Proj, I, T1>::value &&
                             detail::fill_assignment_valid<I, T2>::value,
                         int> = 0>
    constexpr I operator()(I first, S last, const T1& old_value,
                           const T2& new_value, Proj proj = {}) const {
        for (; first != last; ++first)
            if (static_cast<bool>(std::invoke(proj, *first) == old_value))
                *first = new_value;
        return first;
    }

    template<typename R, typename T1, typename T2, typename Proj = identity,
             enable_if_t<range<R> &&
                             detail::find_projection_valid<Proj,
                                 iterator_t<R>, T1>::value &&
                             detail::fill_assignment_valid<iterator_t<R>, T2>::value,
                         int> = 0>
    constexpr borrowed_iterator_t<R> operator()(R&& range,
                                                 const T1& old_value,
                                                  const T2& new_value,
                                                  Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range),
                              old_value, new_value, std::move(proj));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result);
    }
};

inline constexpr replace_fn replace{};

struct replace_if_fn {
    template<typename I, typename S, typename Pred, typename T,
             typename Proj = identity,
             enable_if_t<input_or_output_iterator<I> && sentinel_for<S, I> &&
                             detail::unary_predicate_valid<Pred, Proj, I>::value &&
                             detail::fill_assignment_valid<I, T>::value,
                         int> = 0>
    constexpr I operator()(I first, S last, Pred pred,
                           const T& new_value, Proj proj = {}) const {
        for (; first != last; ++first)
            if (static_cast<bool>(std::invoke(
                    pred, std::invoke(proj, *first))))
                *first = new_value;
        return first;
    }

    template<typename R, typename Pred, typename T, typename Proj = identity,
             enable_if_t<range<R> &&
                             detail::unary_predicate_valid<Pred, Proj,
                                 iterator_t<R>>::value &&
                             detail::fill_assignment_valid<iterator_t<R>, T>::value,
                         int> = 0>
    constexpr borrowed_iterator_t<R> operator()(R&& range, Pred pred,
                                                  const T& new_value,
                                                  Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range),
                              std::move(pred), new_value, std::move(proj));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result);
    }
};

inline constexpr replace_if_fn replace_if{};

struct remove_if_fn {
    template<typename I, typename S, typename Pred, typename Proj = identity,
             enable_if_t<forward_iterator<I> && sentinel_for<S, I> &&
                             detail::unary_predicate_valid<Pred, Proj, I>::value &&
                             detail::move_assignment_valid<I, I>::value,
                         int> = 0>
    constexpr subrange<I, S> operator()(I first, S last, Pred pred,
                                        Proj proj = {}) const {
        first = find_if_fn{}(first, last, pred, proj);
        if (first == last) return {first, last};
        auto cursor = first;
        ++cursor;
        for (; cursor != last; ++cursor) {
            if (!static_cast<bool>(std::invoke(
                    pred, std::invoke(proj, *cursor)))) {
                *first = std::move(*cursor);
                ++first;
            }
        }
        return {first, last};
    }

    template<typename R, typename Pred, typename Proj = identity,
             enable_if_t<forward_range<R> &&
                             detail::unary_predicate_valid<Pred, Proj,
                                 iterator_t<R>>::value &&
                             detail::move_assignment_valid<iterator_t<R>,
                                 iterator_t<R>>::value,
                         int> = 0>
    constexpr auto operator()(R&& range, Pred pred, Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range),
                              std::move(pred), std::move(proj));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result.begin());
    }
};

inline constexpr remove_if_fn remove_if{};

struct remove_fn {
    template<typename I, typename S, typename T, typename Proj = identity,
             enable_if_t<forward_iterator<I> && sentinel_for<S, I> &&
                             detail::find_projection_valid<Proj, I, T>::value &&
                             detail::move_assignment_valid<I, I>::value,
                         int> = 0>
    constexpr subrange<I, S> operator()(I first, S last,
                                        const T& value, Proj proj = {}) const {
        return remove_if_fn{}(first, last,
            [&](const auto& element) { return std::invoke(proj, element) == value; });
    }

    template<typename R, typename T, typename Proj = identity,
             enable_if_t<forward_range<R> &&
                             detail::find_projection_valid<Proj,
                                 iterator_t<R>, T>::value &&
                             detail::move_assignment_valid<iterator_t<R>,
                                 iterator_t<R>>::value,
                         int> = 0>
    constexpr auto operator()(R&& range, const T& value, Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range), value,
                              std::move(proj));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result.begin());
    }
};

inline constexpr remove_fn remove{};

struct remove_copy_if_fn {
    template<typename I, typename S, typename O, typename Pred,
             typename Proj = identity,
             enable_if_t<input_iterator<I> && sentinel_for<S, I> &&
                             input_or_output_iterator<O> &&
                             detail::unary_predicate_valid<Pred, Proj, I>::value &&
                             detail::copy_assignment_valid<I, O>::value,
                         int> = 0>
    constexpr in_out_result<I, O> operator()(I first, S last, O result,
                                             Pred pred, Proj proj = {}) const {
        for (; first != last; ++first) {
            if (!static_cast<bool>(std::invoke(
                    pred, std::invoke(proj, *first)))) {
                *result = *first;
                ++result;
            }
        }
        return {first, result};
    }

    template<typename R, typename O, typename Pred, typename Proj = identity,
             enable_if_t<input_range<R> && input_or_output_iterator<O> &&
                             detail::unary_predicate_valid<Pred, Proj,
                                 iterator_t<R>>::value &&
                             detail::copy_assignment_valid<iterator_t<R>, O>::value,
                         int> = 0>
    constexpr in_out_result<borrowed_iterator_t<R>, O>
    operator()(R&& range, O result, Pred pred, Proj proj = {}) const {
        auto copied = (*this)(ranges::begin(range), ranges::end(range), result,
                              std::move(pred), std::move(proj));
        if constexpr (borrowed_range<R>) {
            return {copied.in, copied.out};
        } else {
            return {dangling(copied.in), copied.out};
        }
    }
};

inline constexpr remove_copy_if_fn remove_copy_if{};

struct remove_copy_fn {
    template<typename I, typename S, typename O, typename T,
             typename Proj = identity,
             enable_if_t<input_iterator<I> && sentinel_for<S, I> &&
                             input_or_output_iterator<O> &&
                             detail::find_projection_valid<Proj, I, T>::value &&
                             detail::copy_assignment_valid<I, O>::value,
                         int> = 0>
    constexpr in_out_result<I, O> operator()(I first, S last, O result,
                                             const T& value,
                                             Proj proj = {}) const {
        return remove_copy_if_fn{}(
            first, last, result,
            [&](const auto& element) {
                return static_cast<bool>(std::invoke(proj, element) == value);
            });
    }

    template<typename R, typename O, typename T, typename Proj = identity,
             enable_if_t<input_range<R> && input_or_output_iterator<O> &&
                             detail::find_projection_valid<Proj,
                                 iterator_t<R>, T>::value &&
                             detail::copy_assignment_valid<iterator_t<R>, O>::value,
                         int> = 0>
    constexpr in_out_result<borrowed_iterator_t<R>, O>
    operator()(R&& range, O result, const T& value, Proj proj = {}) const {
        auto copied = (*this)(ranges::begin(range), ranges::end(range), result,
                              value, std::move(proj));
        if constexpr (borrowed_range<R>) {
            return {copied.in, copied.out};
        } else {
            return {dangling(copied.in), copied.out};
        }
    }
};

inline constexpr remove_copy_fn remove_copy{};

struct swap_ranges_fn {
    template<typename I1, typename S1, typename I2, typename S2,
             enable_if_t<forward_iterator<I1> && sentinel_for<S1, I1> &&
                             forward_iterator<I2> && sentinel_for<S2, I2> &&
                             detail::swap_ranges_valid<I1, I2>::value,
                         int> = 0>
    constexpr in_in_result<I1, I2> operator()(I1 first1, S1 last1,
                                              I2 first2, S2 last2) const {
        while (first1 != last1 && first2 != last2) {
            std::swap(*first1, *first2);
            ++first1;
            ++first2;
        }
        return {first1, first2};
    }

    template<typename R1, typename R2,
             enable_if_t<forward_range<R1> && forward_range<R2> &&
                             detail::swap_ranges_valid<iterator_t<R1>,
                                 iterator_t<R2>>::value,
                         int> = 0>
    constexpr in_in_result<borrowed_iterator_t<R1>, borrowed_iterator_t<R2>>
    operator()(R1&& range1, R2&& range2) const {
        auto result = (*this)(ranges::begin(range1), ranges::end(range1),
                              ranges::begin(range2), ranges::end(range2));
        if constexpr (borrowed_range<R1> && borrowed_range<R2>) {
            return result;
        } else {
            return {borrowed_range<R1> ? result.in1 : dangling(result.in1),
                    borrowed_range<R2> ? result.in2 : dangling(result.in2)};
        }
    }
};

inline constexpr swap_ranges_fn swap_ranges{};

struct rotate_fn {
private:
    template<typename I>
    static constexpr I rotate_impl(I first, I middle, I last) {
        if (first == middle) return last;
        if (middle == last) return first;
        I read = middle;
        I write = first;
        I next_read = first;
        while (read != last) {
            if (write == next_read) next_read = read;
            std::swap(*write, *read);
            ++write;
            ++read;
        }
        return rotate_impl(write, next_read, last);
    }

public:
    template<typename I, typename S,
             enable_if_t<forward_iterator<I> && sentinel_for<S, I>, int> = 0>
    constexpr subrange<I, S> operator()(I first, I middle, S last) const {
        I tail = first;
        while (tail != last) ++tail;
        I new_middle = first;
        for (I cursor = middle; cursor != tail; ++cursor) ++new_middle;
        rotate_impl(first, middle, tail);
        return {new_middle, last};
    }

    template<typename R, enable_if_t<forward_range<R>, int> = 0>
    constexpr auto operator()(R&& range, iterator_t<R> middle) const {
        auto result = (*this)(ranges::begin(range), middle, ranges::end(range));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result.begin());
    }
};

inline constexpr rotate_fn rotate{};

struct rotate_copy_fn {
    template<typename I, typename S, typename O,
             enable_if_t<forward_iterator<I> && sentinel_for<S, I> &&
                             input_or_output_iterator<O> &&
                             detail::copy_assignment_valid<I, O>::value,
                         int> = 0>
    constexpr in_out_result<I, O> operator()(I first, I middle, S last,
                                             O result) const {
        I tail = first;
        while (tail != last) ++tail;
        for (I cursor = middle; cursor != tail; ++cursor, ++result)
            *result = *cursor;
        for (I cursor = first; cursor != middle; ++cursor, ++result)
            *result = *cursor;
        return {tail, result};
    }

    template<typename R, typename O,
             enable_if_t<forward_range<R> && input_or_output_iterator<O> &&
                             detail::copy_assignment_valid<iterator_t<R>, O>::value,
                         int> = 0>
    constexpr in_out_result<borrowed_iterator_t<R>, O>
    operator()(R&& range, iterator_t<R> middle, O result) const {
        auto copied = (*this)(ranges::begin(range), middle, ranges::end(range),
                              result);
        if constexpr (borrowed_range<R>) return {copied.in, copied.out};
        else return {dangling(copied.in), copied.out};
    }
};

inline constexpr rotate_copy_fn rotate_copy{};

template<typename I, typename O1, typename O2>
struct in_out_out_result {
    I in;
    O1 out1;
    O2 out2;

    template<typename I2, typename O12, typename O22>
    requires convertible_to<const I&, I2> &&
        convertible_to<const O1&, O12> && convertible_to<const O2&, O22>
    constexpr operator in_out_out_result<I2, O12, O22>() const & {
        return {in, out1, out2};
    }

    template<typename I2, typename O12, typename O22>
    requires convertible_to<I, I2> && convertible_to<O1, O12> &&
        convertible_to<O2, O22>
    constexpr operator in_out_out_result<I2, O12, O22>() && {
        return {std::move(in), std::move(out1), std::move(out2)};
    }
};

struct partition_copy_fn {
    template<typename I, typename S, typename O1, typename O2,
             typename Pred, typename Proj = identity,
             enable_if_t<input_iterator<I> && sentinel_for<S, I> &&
                             input_or_output_iterator<O1> &&
                             input_or_output_iterator<O2> &&
                             detail::unary_predicate_valid<Pred, Proj, I>::value &&
                             detail::copy_assignment_valid<I, O1>::value &&
                             detail::copy_assignment_valid<I, O2>::value,
                         int> = 0>
    constexpr in_out_out_result<I, O1, O2>
    operator()(I first, S last, O1 out_true, O2 out_false, Pred pred,
               Proj proj = {}) const {
        for (; first != last; ++first) {
            if (static_cast<bool>(std::invoke(
                    pred, std::invoke(proj, *first)))) {
                *out_true = *first;
                ++out_true;
            } else {
                *out_false = *first;
                ++out_false;
            }
        }
        return {first, out_true, out_false};
    }

    template<typename R, typename O1, typename O2, typename Pred,
             typename Proj = identity,
             enable_if_t<input_range<R> && input_or_output_iterator<O1> &&
                             input_or_output_iterator<O2> &&
                             detail::unary_predicate_valid<Pred, Proj,
                                 iterator_t<R>>::value &&
                             detail::copy_assignment_valid<iterator_t<R>, O1>::value &&
                             detail::copy_assignment_valid<iterator_t<R>, O2>::value,
                         int> = 0>
    constexpr in_out_out_result<borrowed_iterator_t<R>, O1, O2>
    operator()(R&& range, O1 out_true, O2 out_false, Pred pred,
               Proj proj = {}) const {
        auto copied = (*this)(ranges::begin(range), ranges::end(range), out_true,
                              out_false, std::move(pred), std::move(proj));
        if constexpr (borrowed_range<R>) {
            return {copied.in, copied.out1, copied.out2};
        } else {
            return {dangling(copied.in), copied.out1, copied.out2};
        }
    }
};

inline constexpr partition_copy_fn partition_copy{};

struct is_partitioned_fn {
    template<typename I, typename S, typename Pred, typename Proj = identity,
             enable_if_t<input_iterator<I> && sentinel_for<S, I> &&
                             detail::unary_predicate_valid<Pred, Proj, I>::value,
                         int> = 0>
    constexpr bool operator()(I first, S last, Pred pred,
                              Proj proj = {}) const {
        while (first != last && static_cast<bool>(std::invoke(
                   pred, std::invoke(proj, *first)))) ++first;
        for (; first != last; ++first) {
            if (static_cast<bool>(std::invoke(
                    pred, std::invoke(proj, *first)))) return false;
        }
        return true;
    }

    template<typename R, typename Pred, typename Proj = identity,
             enable_if_t<input_range<R> &&
                             detail::unary_predicate_valid<Pred, Proj,
                                 iterator_t<R>>::value,
                         int> = 0>
    constexpr bool operator()(R&& range, Pred pred, Proj proj = {}) const {
        return (*this)(ranges::begin(range), ranges::end(range),
                       std::move(pred), std::move(proj));
    }
};

inline constexpr is_partitioned_fn is_partitioned{};

struct partition_fn {
    template<typename I, typename S, typename Pred, typename Proj = identity,
             enable_if_t<forward_iterator<I> && sentinel_for<S, I> &&
                             detail::unary_predicate_valid<Pred, Proj, I>::value &&
                             detail::swap_ranges_valid<I, I>::value,
                         int> = 0>
    constexpr subrange<I, S> operator()(I first, S last, Pred pred,
                                        Proj proj = {}) const {
        I middle = first;
        while (middle != last && static_cast<bool>(std::invoke(
                   pred, std::invoke(proj, *middle)))) ++middle;
        if (middle == last) return {middle, last};
        I cursor = middle;
        ++cursor;
        for (; cursor != last; ++cursor) {
            if (static_cast<bool>(std::invoke(
                    pred, std::invoke(proj, *cursor)))) {
                std::swap(*middle, *cursor);
                ++middle;
            }
        }
        return {middle, last};
    }

    template<typename R, typename Pred, typename Proj = identity,
             enable_if_t<forward_range<R> &&
                             detail::unary_predicate_valid<Pred, Proj,
                                 iterator_t<R>>::value &&
                             detail::swap_ranges_valid<iterator_t<R>,
                                 iterator_t<R>>::value,
                         int> = 0>
    constexpr auto operator()(R&& range, Pred pred, Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range),
                              std::move(pred), std::move(proj));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result.begin());
    }
};

inline constexpr partition_fn partition{};

struct stable_partition_fn {
    template<typename I, typename S, typename Pred, typename Proj = identity,
             enable_if_t<bidirectional_iterator<I> && sentinel_for<S, I> &&
                             detail::unary_predicate_valid<Pred, Proj, I>::value &&
                             detail::swap_ranges_valid<I, I>::value,
                         int> = 0>
    constexpr subrange<I, S> operator()(I first, S last, Pred pred,
                                        Proj proj = {}) const {
        I end = first;
        while (end != last) ++end;
        I middle = std::stable_partition(
            first, end,
            [&](const auto& value) {
                return static_cast<bool>(std::invoke(
                    pred, std::invoke(proj, value)));
            });
        return {middle, last};
    }

    template<typename R, typename Pred, typename Proj = identity,
             enable_if_t<bidirectional_range<R> &&
                             detail::unary_predicate_valid<Pred, Proj,
                                 iterator_t<R>>::value &&
                             detail::swap_ranges_valid<iterator_t<R>,
                                 iterator_t<R>>::value,
                         int> = 0>
    constexpr auto operator()(R&& range, Pred pred, Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range),
                              std::move(pred), std::move(proj));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result.begin());
    }
};

inline constexpr stable_partition_fn stable_partition{};

struct partition_point_fn {
    template<typename I, typename S, typename Pred, typename Proj = identity,
             enable_if_t<forward_iterator<I> && sentinel_for<S, I> &&
                             detail::unary_predicate_valid<Pred, Proj, I>::value,
                         int> = 0>
    constexpr I operator()(I first, S last, Pred pred,
                           Proj proj = {}) const {
        while (first != last && static_cast<bool>(std::invoke(
                   pred, std::invoke(proj, *first)))) ++first;
        return first;
    }

    template<typename R, typename Pred, typename Proj = identity,
             enable_if_t<forward_range<R> &&
                             detail::unary_predicate_valid<Pred, Proj,
                                 iterator_t<R>>::value,
                         int> = 0>
    constexpr borrowed_iterator_t<R> operator()(R&& range, Pred pred,
                                                 Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range),
                              std::move(pred), std::move(proj));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result);
    }
};

inline constexpr partition_point_fn partition_point{};

template<typename I1, typename I2, typename O>
struct in_in_out_result {
    I1 in1;
    I2 in2;
    O out;

    template<typename J1, typename J2, typename O2>
    requires convertible_to<const I1&, J1> && convertible_to<const I2&, J2> &&
        convertible_to<const O&, O2>
    constexpr operator in_in_out_result<J1, J2, O2>() const & {
        return {in1, in2, out};
    }

    template<typename J1, typename J2, typename O2>
    requires convertible_to<I1, J1> && convertible_to<I2, J2> &&
        convertible_to<O, O2>
    constexpr operator in_in_out_result<J1, J2, O2>() && {
        return {std::move(in1), std::move(in2), std::move(out)};
    }
};

template<typename R1, typename R2, typename I1, typename I2, typename O>
constexpr in_in_out_result<borrowed_iterator_t<R1>, borrowed_iterator_t<R2>, O>
make_in_in_out_result(in_in_out_result<I1, I2, O> result) {
    if constexpr (borrowed_range<R1> && borrowed_range<R2>) {
        return {result.in1, result.in2, result.out};
    } else if constexpr (borrowed_range<R1>) {
        return {result.in1, dangling(result.in2), result.out};
    } else if constexpr (borrowed_range<R2>) {
        return {dangling(result.in1), result.in2, result.out};
    } else {
        return {dangling(result.in1), dangling(result.in2), result.out};
    }
}

struct inplace_merge_fn {
    template<typename I, typename S, typename Comp = less<>,
             typename Proj = identity,
             enable_if_t<bidirectional_iterator<I> && sentinel_for<S, I> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj, Proj, I, I>::value &&
                             detail::swap_ranges_valid<I, I>::value,
                         int> = 0>
    constexpr I operator()(I first, I middle, S last, Comp comp = {},
                           Proj proj = {}) const {
        I end = first;
        while (end != last) ++end;
        std::inplace_merge(
            first, middle, end,
            [&](const auto& left, const auto& right) {
                return static_cast<bool>(std::invoke(
                    comp, std::invoke(proj, left),
                    std::invoke(proj, right)));
            });
        return end;
    }

    template<typename R, typename Comp = less<>, typename Proj = identity,
             enable_if_t<bidirectional_range<R> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj, Proj,
                                 iterator_t<R>, iterator_t<R>>::value &&
                             detail::swap_ranges_valid<iterator_t<R>,
                                 iterator_t<R>>::value,
                         int> = 0>
    constexpr borrowed_iterator_t<R> operator()(R&& range,
                                                 iterator_t<R> middle,
                                                 Comp comp = {},
                                                 Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), middle, ranges::end(range),
                              std::move(comp), std::move(proj));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result);
    }
};

inline constexpr inplace_merge_fn inplace_merge{};

namespace detail {

template<typename G, typename = void>
struct uniform_random_valid : false_type {};

template<typename G>
struct uniform_random_valid<
    G, void_t<typename remove_reference<G>::type::result_type,
              decltype(remove_reference_t<G>::min()),
              decltype(remove_reference_t<G>::max()),
              decltype(declval<G&>()())>>
    : integral_constant<bool,
          is_integral<typename remove_reference<G>::type::result_type>::value &&
          is_unsigned<typename remove_reference<G>::type::result_type>::value &&
          is_convertible<decltype(remove_reference_t<G>::min()),
                         typename remove_reference<G>::type::result_type>::value &&
          is_convertible<decltype(remove_reference_t<G>::max()),
                         typename remove_reference<G>::type::result_type>::value> {};

} /* namespace detail */

struct shuffle_fn {
    template<typename I, typename S, typename G,
             enable_if_t<random_access_iterator<I> && sentinel_for<S, I> &&
                             detail::uniform_random_valid<G>::value &&
                             detail::swap_ranges_valid<I, I>::value,
                         int> = 0>
    constexpr I operator()(I first, S last, G&& generator) const {
        I end = first;
        while (end != last) ++end;
        std::shuffle(first, end, std::forward<G>(generator));
        return end;
    }

    template<typename R, typename G,
             enable_if_t<random_access_range<R> &&
                             detail::uniform_random_valid<G>::value &&
                             detail::swap_ranges_valid<iterator_t<R>,
                                 iterator_t<R>>::value,
                         int> = 0>
    constexpr borrowed_iterator_t<R> operator()(R&& range,
                                                 G&& generator) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range),
                              std::forward<G>(generator));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result);
    }
};

inline constexpr shuffle_fn shuffle{};

struct sample_fn {
    template<typename I, typename S, typename O, typename D, typename G,
             enable_if_t<input_iterator<I> && sentinel_for<S, I> &&
                             input_or_output_iterator<O> &&
                             detail::uniform_random_valid<G>::value &&
                             detail::copy_assignment_valid<I, O>::value,
                         int> = 0>
    constexpr in_out_result<I, O> operator()(I first, S last, O output,
                                             D count, G&& generator) const {
        I end = first;
        while (end != last) ++end;
        O result = std::sample(first, end, output, count,
                               std::forward<G>(generator));
        return {end, result};
    }

    template<typename R, typename O, typename D, typename G,
             enable_if_t<input_range<R> && input_or_output_iterator<O> &&
                             detail::uniform_random_valid<G>::value &&
                             detail::copy_assignment_valid<iterator_t<R>, O>::value,
                         int> = 0>
    constexpr in_out_result<borrowed_iterator_t<R>, O>
    operator()(R&& range, O output, D count, G&& generator) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range), output,
                              count, std::forward<G>(generator));
        if constexpr (borrowed_range<R>) {
            return {result.in, result.out};
        } else {
            return {dangling(result.in), result.out};
        }
    }
};

inline constexpr sample_fn sample{};

struct merge_fn {
    template<typename I1, typename S1, typename I2, typename S2, typename O,
             typename Comp = less<>, typename Proj1 = identity,
             typename Proj2 = identity,
             enable_if_t<input_iterator<I1> && sentinel_for<S1, I1> &&
                             input_iterator<I2> && sentinel_for<S2, I2> &&
                             input_or_output_iterator<O> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj1, Proj2, I1, I2>::value &&
                             detail::copy_assignment_valid<I1, O>::value &&
                             detail::copy_assignment_valid<I2, O>::value,
                         int> = 0>
    constexpr in_in_out_result<I1, I2, O>
    operator()(I1 first1, S1 last1, I2 first2, S2 last2, O result,
               Comp comp = {}, Proj1 proj1 = {}, Proj2 proj2 = {}) const {
        while (first1 != last1 && first2 != last2) {
            if (static_cast<bool>(std::invoke(
                    comp, std::invoke(proj2, *first2),
                    std::invoke(proj1, *first1)))) {
                *result = *first2;
                ++first2;
            } else {
                *result = *first1;
                ++first1;
            }
            ++result;
        }
        while (first1 != last1) {
            *result = *first1;
            ++first1;
            ++result;
        }
        while (first2 != last2) {
            *result = *first2;
            ++first2;
            ++result;
        }
        return {first1, first2, result};
    }

    template<typename R1, typename R2, typename O, typename Comp = less<>,
             typename Proj1 = identity, typename Proj2 = identity,
             enable_if_t<input_range<R1> && input_range<R2> &&
                             input_or_output_iterator<O> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj1, Proj2,
                                 iterator_t<R1>, iterator_t<R2>>::value &&
                             detail::copy_assignment_valid<iterator_t<R1>, O>::value &&
                             detail::copy_assignment_valid<iterator_t<R2>, O>::value,
                         int> = 0>
    constexpr in_in_out_result<borrowed_iterator_t<R1>, borrowed_iterator_t<R2>, O>
    operator()(R1&& range1, R2&& range2, O result, Comp comp = {},
               Proj1 proj1 = {}, Proj2 proj2 = {}) const {
        auto merged = (*this)(ranges::begin(range1), ranges::end(range1),
                              ranges::begin(range2), ranges::end(range2),
                              result, std::move(comp), std::move(proj1),
                              std::move(proj2));
        return make_in_in_out_result<R1, R2>(merged);
    }
};

inline constexpr merge_fn merge{};

struct set_union_fn {
    template<typename I1, typename S1, typename I2, typename S2, typename O,
             typename Comp = less<>, typename Proj1 = identity,
             typename Proj2 = identity,
             enable_if_t<input_iterator<I1> && sentinel_for<S1, I1> &&
                             input_iterator<I2> && sentinel_for<S2, I2> &&
                             input_or_output_iterator<O> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj1, Proj2, I1, I2>::value &&
                             detail::copy_assignment_valid<I1, O>::value &&
                             detail::copy_assignment_valid<I2, O>::value,
                         int> = 0>
    constexpr in_in_out_result<I1, I2, O>
    operator()(I1 first1, S1 last1, I2 first2, S2 last2, O result,
               Comp comp = {}, Proj1 proj1 = {}, Proj2 proj2 = {}) const {
        while (first1 != last1 && first2 != last2) {
            auto&& left = std::invoke(proj1, *first1);
            auto&& right = std::invoke(proj2, *first2);
            if (static_cast<bool>(std::invoke(comp, left, right))) {
                *result = *first1;
                ++first1;
            } else if (static_cast<bool>(std::invoke(comp, right, left))) {
                *result = *first2;
                ++first2;
            } else {
                *result = *first1;
                ++first1;
                ++first2;
            }
            ++result;
        }
        while (first1 != last1) { *result = *first1; ++first1; ++result; }
        while (first2 != last2) { *result = *first2; ++first2; ++result; }
        return {first1, first2, result};
    }

    template<typename R1, typename R2, typename O, typename Comp = less<>,
             typename Proj1 = identity, typename Proj2 = identity,
             enable_if_t<input_range<R1> && input_range<R2> &&
                             input_or_output_iterator<O> &&
                             detail::binary_predicate_valid<Comp, Proj1, Proj2,
                                 iterator_t<R1>, iterator_t<R2>>::value &&
                             detail::copy_assignment_valid<iterator_t<R1>, O>::value &&
                             detail::copy_assignment_valid<iterator_t<R2>, O>::value,
                         int> = 0>
    constexpr in_in_out_result<borrowed_iterator_t<R1>, borrowed_iterator_t<R2>, O>
    operator()(R1&& range1, R2&& range2, O result, Comp comp = {},
               Proj1 proj1 = {}, Proj2 proj2 = {}) const {
        auto merged = (*this)(ranges::begin(range1), ranges::end(range1),
                              ranges::begin(range2), ranges::end(range2),
                              result, std::move(comp), std::move(proj1),
                              std::move(proj2));
        return make_in_in_out_result<R1, R2>(merged);
    }
};

inline constexpr set_union_fn set_union{};

struct set_intersection_fn {
    template<typename I1, typename S1, typename I2, typename S2, typename O,
             typename Comp = less<>, typename Proj1 = identity,
             typename Proj2 = identity,
             enable_if_t<input_iterator<I1> && sentinel_for<S1, I1> &&
                             input_iterator<I2> && sentinel_for<S2, I2> &&
                             input_or_output_iterator<O> &&
                             detail::binary_predicate_valid<Comp, Proj1, Proj2,
                                 I1, I2>::value &&
                             detail::copy_assignment_valid<I1, O>::value &&
                             detail::copy_assignment_valid<I2, O>::value,
                         int> = 0>
    constexpr in_in_out_result<I1, I2, O>
    operator()(I1 first1, S1 last1, I2 first2, S2 last2, O result,
               Comp comp = {}, Proj1 proj1 = {}, Proj2 proj2 = {}) const {
        while (first1 != last1 && first2 != last2) {
            auto&& left = std::invoke(proj1, *first1);
            auto&& right = std::invoke(proj2, *first2);
            if (static_cast<bool>(std::invoke(comp, left, right))) ++first1;
            else if (static_cast<bool>(std::invoke(comp, right, left))) ++first2;
            else { *result = *first1; ++result; ++first1; ++first2; }
        }
        return {first1, first2, result};
    }

    template<typename R1, typename R2, typename O, typename Comp = less<>,
             typename Proj1 = identity, typename Proj2 = identity,
             enable_if_t<input_range<R1> && input_range<R2> &&
                             input_or_output_iterator<O> &&
                             detail::binary_predicate_valid<Comp, Proj1, Proj2,
                                 iterator_t<R1>, iterator_t<R2>>::value &&
                             detail::copy_assignment_valid<iterator_t<R1>, O>::value &&
                             detail::copy_assignment_valid<iterator_t<R2>, O>::value,
                         int> = 0>
    constexpr in_in_out_result<borrowed_iterator_t<R1>, borrowed_iterator_t<R2>, O>
    operator()(R1&& range1, R2&& range2, O result, Comp comp = {},
               Proj1 proj1 = {}, Proj2 proj2 = {}) const {
        auto merged = (*this)(ranges::begin(range1), ranges::end(range1),
                              ranges::begin(range2), ranges::end(range2), result,
                              std::move(comp), std::move(proj1), std::move(proj2));
        return make_in_in_out_result<R1, R2>(merged);
    }
};

inline constexpr set_intersection_fn set_intersection{};

struct set_difference_fn {
    template<typename I1, typename S1, typename I2, typename S2, typename O,
             typename Comp = less<>, typename Proj1 = identity,
             typename Proj2 = identity,
             enable_if_t<input_iterator<I1> && sentinel_for<S1, I1> &&
                             input_iterator<I2> && sentinel_for<S2, I2> &&
                             input_or_output_iterator<O> &&
                             detail::binary_predicate_valid<Comp, Proj1, Proj2,
                                 I1, I2>::value &&
                             detail::copy_assignment_valid<I1, O>::value &&
                             detail::copy_assignment_valid<I2, O>::value,
                         int> = 0>
    constexpr in_in_out_result<I1, I2, O>
    operator()(I1 first1, S1 last1, I2 first2, S2 last2, O result,
               Comp comp = {}, Proj1 proj1 = {}, Proj2 proj2 = {}) const {
        while (first1 != last1 && first2 != last2) {
            auto&& left = std::invoke(proj1, *first1);
            auto&& right = std::invoke(proj2, *first2);
            if (static_cast<bool>(std::invoke(comp, left, right))) {
                *result = *first1; ++result; ++first1;
            } else if (static_cast<bool>(std::invoke(comp, right, left))) ++first2;
            else { ++first1; ++first2; }
        }
        while (first1 != last1) { *result = *first1; ++first1; ++result; }
        return {first1, first2, result};
    }

    template<typename R1, typename R2, typename O, typename Comp = less<>,
             typename Proj1 = identity, typename Proj2 = identity,
             enable_if_t<input_range<R1> && input_range<R2> &&
                             input_or_output_iterator<O> &&
                             detail::binary_predicate_valid<Comp, Proj1, Proj2,
                                 iterator_t<R1>, iterator_t<R2>>::value &&
                             detail::copy_assignment_valid<iterator_t<R1>, O>::value &&
                             detail::copy_assignment_valid<iterator_t<R2>, O>::value,
                         int> = 0>
    constexpr in_in_out_result<borrowed_iterator_t<R1>, borrowed_iterator_t<R2>, O>
    operator()(R1&& range1, R2&& range2, O result, Comp comp = {},
               Proj1 proj1 = {}, Proj2 proj2 = {}) const {
        auto merged = (*this)(ranges::begin(range1), ranges::end(range1),
                              ranges::begin(range2), ranges::end(range2), result,
                              std::move(comp), std::move(proj1), std::move(proj2));
        return make_in_in_out_result<R1, R2>(merged);
    }
};

inline constexpr set_difference_fn set_difference{};

struct set_symmetric_difference_fn {
    template<typename I1, typename S1, typename I2, typename S2, typename O,
             typename Comp = less<>, typename Proj1 = identity,
             typename Proj2 = identity,
             enable_if_t<input_iterator<I1> && sentinel_for<S1, I1> &&
                             input_iterator<I2> && sentinel_for<S2, I2> &&
                             input_or_output_iterator<O> &&
                             detail::binary_predicate_valid<Comp, Proj1, Proj2,
                                 I1, I2>::value &&
                             detail::copy_assignment_valid<I1, O>::value &&
                             detail::copy_assignment_valid<I2, O>::value,
                         int> = 0>
    constexpr in_in_out_result<I1, I2, O>
    operator()(I1 first1, S1 last1, I2 first2, S2 last2, O result,
               Comp comp = {}, Proj1 proj1 = {}, Proj2 proj2 = {}) const {
        while (first1 != last1 && first2 != last2) {
            auto&& left = std::invoke(proj1, *first1);
            auto&& right = std::invoke(proj2, *first2);
            if (static_cast<bool>(std::invoke(comp, left, right))) {
                *result = *first1; ++result; ++first1;
            } else if (static_cast<bool>(std::invoke(comp, right, left))) {
                *result = *first2; ++result; ++first2;
            } else { ++first1; ++first2; }
        }
        while (first1 != last1) { *result = *first1; ++first1; ++result; }
        while (first2 != last2) { *result = *first2; ++first2; ++result; }
        return {first1, first2, result};
    }

    template<typename R1, typename R2, typename O, typename Comp = less<>,
             typename Proj1 = identity, typename Proj2 = identity,
             enable_if_t<input_range<R1> && input_range<R2> &&
                             input_or_output_iterator<O> &&
                             detail::binary_predicate_valid<Comp, Proj1, Proj2,
                                 iterator_t<R1>, iterator_t<R2>>::value &&
                             detail::copy_assignment_valid<iterator_t<R1>, O>::value &&
                             detail::copy_assignment_valid<iterator_t<R2>, O>::value,
                         int> = 0>
    constexpr in_in_out_result<borrowed_iterator_t<R1>, borrowed_iterator_t<R2>, O>
    operator()(R1&& range1, R2&& range2, O result, Comp comp = {},
               Proj1 proj1 = {}, Proj2 proj2 = {}) const {
        auto merged = (*this)(ranges::begin(range1), ranges::end(range1),
                              ranges::begin(range2), ranges::end(range2), result,
                              std::move(comp), std::move(proj1), std::move(proj2));
        return make_in_in_out_result<R1, R2>(merged);
    }
};

inline constexpr set_symmetric_difference_fn set_symmetric_difference{};

struct includes_fn {
    template<typename I1, typename S1, typename I2, typename S2,
             typename Comp = less<>, typename Proj1 = identity,
             typename Proj2 = identity,
             enable_if_t<input_iterator<I1> && sentinel_for<S1, I1> &&
                             input_iterator<I2> && sentinel_for<S2, I2> &&
                             detail::binary_predicate_valid<Comp, Proj1, Proj2,
                                 I1, I2>::value,
                         int> = 0>
    constexpr bool operator()(I1 first1, S1 last1, I2 first2, S2 last2,
                              Comp comp = {}, Proj1 proj1 = {},
                              Proj2 proj2 = {}) const {
        while (first2 != last2) {
            if (first1 == last1) return false;
            auto&& left = std::invoke(proj1, *first1);
            auto&& right = std::invoke(proj2, *first2);
            if (static_cast<bool>(std::invoke(comp, left, right))) {
                ++first1;
            } else if (static_cast<bool>(std::invoke(comp, right, left))) {
                return false;
            } else {
                ++first1;
                ++first2;
            }
        }
        return true;
    }

    template<typename R1, typename R2, typename Comp = less<>,
             typename Proj1 = identity, typename Proj2 = identity,
             enable_if_t<input_range<R1> && input_range<R2> &&
                             detail::binary_predicate_valid<Comp, Proj1, Proj2,
                                 iterator_t<R1>, iterator_t<R2>>::value,
                         int> = 0>
    constexpr bool operator()(R1&& range1, R2&& range2, Comp comp = {},
                              Proj1 proj1 = {}, Proj2 proj2 = {}) const {
        return (*this)(ranges::begin(range1), ranges::end(range1),
                       ranges::begin(range2), ranges::end(range2),
                       std::move(comp), std::move(proj1), std::move(proj2));
    }
};

inline constexpr includes_fn includes{};

struct make_heap_fn {
    template<typename I, typename S, typename Comp = less<>, typename Proj = identity,
             enable_if_t<random_access_iterator<I> && sentinel_for<S, I> &&
                             detail::binary_predicate_valid<Comp, Proj, Proj, I, I>::value,
                         int> = 0>
    constexpr I operator()(I first, S last, Comp comp = {}, Proj proj = {}) const {
        I tail = first;
        while (tail != last) ++tail;
        std::make_heap(first, tail, [&](const auto& left, const auto& right) {
            return static_cast<bool>(std::invoke(comp, std::invoke(proj, left),
                                                 std::invoke(proj, right)));
        });
        return tail;
    }

    template<typename R, typename Comp = less<>, typename Proj = identity,
             enable_if_t<random_access_range<R> &&
                             detail::binary_predicate_valid<Comp, Proj, Proj,
                                 iterator_t<R>, iterator_t<R>>::value,
                         int> = 0>
    constexpr borrowed_iterator_t<R> operator()(R&& range, Comp comp = {},
                                                 Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range),
                              std::move(comp), std::move(proj));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result);
    }
};

inline constexpr make_heap_fn make_heap{};

struct push_heap_fn {
    template<typename I, typename S, typename Comp = less<>, typename Proj = identity,
             enable_if_t<random_access_iterator<I> && sentinel_for<S, I> &&
                             detail::binary_predicate_valid<Comp, Proj, Proj, I, I>::value,
                         int> = 0>
    constexpr I operator()(I first, S last, Comp comp = {}, Proj proj = {}) const {
        I tail = first;
        while (tail != last) ++tail;
        std::push_heap(first, tail, [&](const auto& left, const auto& right) {
            return static_cast<bool>(std::invoke(comp, std::invoke(proj, left),
                                                 std::invoke(proj, right)));
        });
        return tail;
    }

    template<typename R, typename Comp = less<>, typename Proj = identity,
             enable_if_t<random_access_range<R> &&
                             detail::binary_predicate_valid<Comp, Proj, Proj,
                                 iterator_t<R>, iterator_t<R>>::value,
                         int> = 0>
    constexpr borrowed_iterator_t<R> operator()(R&& range, Comp comp = {},
                                                 Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range),
                              std::move(comp), std::move(proj));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result);
    }
};

inline constexpr push_heap_fn push_heap{};

struct pop_heap_fn {
    template<typename I, typename S, typename Comp = less<>, typename Proj = identity,
             enable_if_t<random_access_iterator<I> && sentinel_for<S, I> &&
                             detail::binary_predicate_valid<Comp, Proj, Proj, I, I>::value,
                         int> = 0>
    constexpr I operator()(I first, S last, Comp comp = {}, Proj proj = {}) const {
        I tail = first;
        while (tail != last) ++tail;
        std::pop_heap(first, tail, [&](const auto& left, const auto& right) {
            return static_cast<bool>(std::invoke(comp, std::invoke(proj, left),
                                                 std::invoke(proj, right)));
        });
        return tail;
    }

    template<typename R, typename Comp = less<>, typename Proj = identity,
             enable_if_t<random_access_range<R> &&
                             detail::binary_predicate_valid<Comp, Proj, Proj,
                                 iterator_t<R>, iterator_t<R>>::value,
                         int> = 0>
    constexpr borrowed_iterator_t<R> operator()(R&& range, Comp comp = {},
                                                 Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range),
                              std::move(comp), std::move(proj));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result);
    }
};

inline constexpr pop_heap_fn pop_heap{};

struct sort_heap_fn {
    template<typename I, typename S, typename Comp = less<>, typename Proj = identity,
             enable_if_t<random_access_iterator<I> && sentinel_for<S, I> &&
                             detail::binary_predicate_valid<Comp, Proj, Proj, I, I>::value,
                         int> = 0>
    constexpr I operator()(I first, S last, Comp comp = {}, Proj proj = {}) const {
        I tail = first;
        while (tail != last) ++tail;
        std::sort_heap(first, tail, [&](const auto& left, const auto& right) {
            return static_cast<bool>(std::invoke(comp, std::invoke(proj, left),
                                                 std::invoke(proj, right)));
        });
        return tail;
    }

    template<typename R, typename Comp = less<>, typename Proj = identity,
             enable_if_t<random_access_range<R> &&
                             detail::binary_predicate_valid<Comp, Proj, Proj,
                                 iterator_t<R>, iterator_t<R>>::value,
                         int> = 0>
    constexpr borrowed_iterator_t<R> operator()(R&& range, Comp comp = {},
                                                 Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range),
                              std::move(comp), std::move(proj));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result);
    }
};

inline constexpr sort_heap_fn sort_heap{};

struct is_heap_until_fn {
    template<typename I, typename S, typename Comp = less<>, typename Proj = identity,
             enable_if_t<random_access_iterator<I> && sentinel_for<S, I> &&
                             detail::binary_predicate_valid<Comp, Proj, Proj, I, I>::value,
                         int> = 0>
    constexpr I operator()(I first, S last, Comp comp = {}, Proj proj = {}) const {
        I tail = first;
        while (tail != last) ++tail;
        auto length = tail - first;
        for (decltype(length) index = 1; index < length; ++index) {
            I parent = first + (index - 1) / 2;
            I child = first + index;
            if (static_cast<bool>(std::invoke(
                    comp, std::invoke(proj, *parent),
                    std::invoke(proj, *child)))) {
                return child;
            }
        }
        return tail;
    }

    template<typename R, typename Comp = less<>, typename Proj = identity,
             enable_if_t<random_access_range<R> &&
                             detail::binary_predicate_valid<Comp, Proj, Proj,
                                 iterator_t<R>, iterator_t<R>>::value,
                         int> = 0>
    constexpr borrowed_iterator_t<R> operator()(R&& range, Comp comp = {},
                                                 Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range),
                              std::move(comp), std::move(proj));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result);
    }
};

inline constexpr is_heap_until_fn is_heap_until{};

struct is_heap_fn {
    template<typename I, typename S, typename Comp = less<>, typename Proj = identity,
             enable_if_t<random_access_iterator<I> && sentinel_for<S, I> &&
                             detail::binary_predicate_valid<Comp, Proj, Proj, I, I>::value,
                         int> = 0>
    constexpr bool operator()(I first, S last, Comp comp = {}, Proj proj = {}) const {
        return is_heap_until_fn{}(first, last, std::move(comp), std::move(proj)) == last;
    }

    template<typename R, typename Comp = less<>, typename Proj = identity,
             enable_if_t<random_access_range<R> &&
                             detail::binary_predicate_valid<Comp, Proj, Proj,
                                 iterator_t<R>, iterator_t<R>>::value,
                         int> = 0>
    constexpr bool operator()(R&& range, Comp comp = {}, Proj proj = {}) const {
        return is_heap_until_fn{}(ranges::begin(range), ranges::end(range),
                                  std::move(comp), std::move(proj)) ==
               ranges::end(range);
    }
};

inline constexpr is_heap_fn is_heap{};

namespace detail {

template<typename Comp, typename Proj, typename I, typename T,
         typename = void>
struct value_compare_valid : false_type {};

template<typename Comp, typename Proj, typename I, typename T>
struct value_compare_valid<
    Comp, Proj, I, T,
    void_t<decltype(std::invoke(
                      declval<Comp&>(),
                      std::invoke(declval<Proj&>(), *declval<I&>()),
                      declval<const T&>())),
           decltype(std::invoke(
                      declval<Comp&>(), declval<const T&>(),
                      std::invoke(declval<Proj&>(), *declval<I&>())))>>
    : integral_constant<bool,
          is_convertible<decltype(std::invoke(
              declval<Comp&>(),
              std::invoke(declval<Proj&>(), *declval<I&>()),
              declval<const T&>())), bool>::value &&
          is_convertible<decltype(std::invoke(
              declval<Comp&>(), declval<const T&>(),
              std::invoke(declval<Proj&>(), *declval<I&>()))), bool>::value> {};

} /* namespace detail */

struct is_sorted_until_fn {
    template<typename I, typename S, typename Comp = less<>,
             typename Proj = identity,
             enable_if_t<forward_iterator<I> && sentinel_for<S, I> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj, Proj, I, I>::value,
                         int> = 0>
    constexpr I operator()(I first, S last, Comp comp = {},
                           Proj proj = {}) const {
        if (first == last) return first;
        I next = first;
        ++next;
        for (; next != last; ++first, ++next) {
            if (static_cast<bool>(std::invoke(
                    comp, std::invoke(proj, *next),
                    std::invoke(proj, *first)))) {
                return next;
            }
        }
        return next;
    }

    template<typename R, typename Comp = less<>, typename Proj = identity,
             enable_if_t<forward_range<R> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj, Proj,
                                 iterator_t<R>, iterator_t<R>>::value,
                         int> = 0>
    constexpr borrowed_iterator_t<R> operator()(R&& range, Comp comp = {},
                                                 Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range),
                              std::move(comp), std::move(proj));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result);
    }
};

inline constexpr is_sorted_until_fn is_sorted_until{};

struct is_sorted_fn {
    template<typename I, typename S, typename Comp = less<>,
             typename Proj = identity,
             enable_if_t<forward_iterator<I> && sentinel_for<S, I> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj, Proj, I, I>::value,
                         int> = 0>
    constexpr bool operator()(I first, S last, Comp comp = {},
                              Proj proj = {}) const {
        return is_sorted_until_fn{}(first, last, std::move(comp),
                                    std::move(proj)) == last;
    }

    template<typename R, typename Comp = less<>, typename Proj = identity,
             enable_if_t<forward_range<R> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj, Proj,
                                 iterator_t<R>, iterator_t<R>>::value,
                         int> = 0>
    constexpr bool operator()(R&& range, Comp comp = {}, Proj proj = {}) const {
        return is_sorted_until_fn{}(ranges::begin(range), ranges::end(range),
                                    std::move(comp), std::move(proj)) ==
               ranges::end(range);
    }
};

inline constexpr is_sorted_fn is_sorted{};

struct binary_search_fn {
    template<typename I, typename S, typename T, typename Comp = less<>,
             typename Proj = identity,
             enable_if_t<forward_iterator<I> && sentinel_for<S, I> &&
                             detail::value_compare_valid<Comp, Proj, I, T>::value,
                         int> = 0>
    constexpr bool operator()(I first, S last, const T& value,
                              Comp comp = {}, Proj proj = {}) const {
        for (; first != last; ++first) {
            auto&& element = std::invoke(proj, *first);
            if (static_cast<bool>(std::invoke(comp, element, value))) continue;
            if (static_cast<bool>(std::invoke(comp, value, element))) return false;
            return true;
        }
        return false;
    }

    template<typename R, typename T, typename Comp = less<>,
             typename Proj = identity,
             enable_if_t<forward_range<R> &&
                             detail::value_compare_valid<Comp, Proj,
                                 iterator_t<R>, T>::value,
                         int> = 0>
    constexpr bool operator()(R&& range, const T& value, Comp comp = {},
                              Proj proj = {}) const {
        return (*this)(ranges::begin(range), ranges::end(range), value,
                       std::move(comp), std::move(proj));
    }
};

inline constexpr binary_search_fn binary_search{};

#if __cplusplus > 202002L
namespace detail {

template<typename Pred, typename Proj1, typename Proj2, typename I1,
         typename I2, typename = void>
struct starts_ends_predicate_valid : false_type {};

template<typename Pred, typename Proj1, typename Proj2, typename I1,
         typename I2>
struct starts_ends_predicate_valid<
    Pred, Proj1, Proj2, I1, I2,
    void_t<decltype(std::invoke(
        declval<Pred&>(),
        std::invoke(declval<Proj1&>(), *declval<I1&>()),
        std::invoke(declval<Proj2&>(), *declval<I2&>())))>>
    : is_convertible<decltype(std::invoke(
          declval<Pred&>(),
          std::invoke(declval<Proj1&>(), *declval<I1&>()),
          std::invoke(declval<Proj2&>(), *declval<I2&>()))), bool> {};

} /* namespace detail */

/* ???????????????????????????????????????????????????????????????
 * starts_with / ends_with range algorithms
 * ???????????????????????????????????????????????????????????????*/

struct starts_with_fn {
    template<typename I1, typename S1, typename I2, typename S2,
             typename Pred = equal_to<>, typename Proj1 = identity,
             typename Proj2 = identity,
             enable_if_t<input_iterator<I1> && sentinel_for<S1, I1> &&
                             input_iterator<I2> && sentinel_for<S2, I2> &&
                             detail::starts_ends_predicate_valid<
                                 Pred, Proj1, Proj2, I1, I2>::value,
                         int> = 0>
    constexpr bool operator()(I1 first1, S1 last1, I2 first2, S2 last2,
                              Pred pred = {}, Proj1 proj1 = {},
                              Proj2 proj2 = {}) const {
        while (first2 != last2) {
            if (first1 == last1 || !static_cast<bool>(std::invoke(
                    pred, std::invoke(proj1, *first1),
                    std::invoke(proj2, *first2)))) {
                return false;
            }
            ++first1;
            ++first2;
        }
        return true;
    }

    template<typename R1, typename R2, typename Pred = equal_to<>,
             typename Proj1 = identity, typename Proj2 = identity,
             enable_if_t<range<R1> && range<R2> &&
                             detail::starts_ends_predicate_valid<
                                 Pred, Proj1, Proj2,
                                 iterator_t<R1>, iterator_t<R2>>::value,
                         int> = 0>
    constexpr bool operator()(R1&& range1, R2&& range2, Pred pred = {},
                              Proj1 proj1 = {}, Proj2 proj2 = {}) const {
        return (*this)(ranges::begin(range1), ranges::end(range1),
                       ranges::begin(range2), ranges::end(range2),
                       std::move(pred), std::move(proj1), std::move(proj2));
    }
};

inline constexpr starts_with_fn starts_with{};

struct ends_with_fn {
    template<typename I1, typename S1, typename I2, typename S2,
             typename Pred = equal_to<>, typename Proj1 = identity,
             typename Proj2 = identity,
             enable_if_t<forward_iterator<I1> && sentinel_for<S1, I1> &&
                             forward_iterator<I2> && sentinel_for<S2, I2> &&
                             detail::starts_ends_predicate_valid<
                                 Pred, Proj1, Proj2, I1, I2>::value,
                         int> = 0>
    constexpr bool operator()(I1 first1, S1 last1, I2 first2, S2 last2,
                              Pred pred = {}, Proj1 proj1 = {},
                              Proj2 proj2 = {}) const {
        ptrdiff_t first_size = 0;
        ptrdiff_t second_size = 0;
        for (I1 cursor = first1; cursor != last1; ++cursor) ++first_size;
        for (I2 cursor = first2; cursor != last2; ++cursor) ++second_size;
        if (second_size > first_size) return false;
        for (ptrdiff_t skip = first_size - second_size; skip != 0; --skip)
            ++first1;
        while (first2 != last2) {
            if (!static_cast<bool>(std::invoke(
                    pred, std::invoke(proj1, *first1),
                    std::invoke(proj2, *first2)))) {
                return false;
            }
            ++first1;
            ++first2;
        }
        return true;
    }

    template<typename R1, typename R2, typename Pred = equal_to<>,
             typename Proj1 = identity, typename Proj2 = identity,
             enable_if_t<range<R1> && range<R2> &&
                             detail::starts_ends_predicate_valid<
                                 Pred, Proj1, Proj2,
                                 iterator_t<R1>, iterator_t<R2>>::value,
                         int> = 0>
    constexpr bool operator()(R1&& range1, R2&& range2, Pred pred = {},
                              Proj1 proj1 = {}, Proj2 proj2 = {}) const {
        return (*this)(ranges::begin(range1), ranges::end(range1),
                       ranges::begin(range2), ranges::end(range2),
                       std::move(pred), std::move(proj1), std::move(proj2));
    }
};

inline constexpr ends_with_fn ends_with{};
#endif

/* ???????????????????????????????????????????????????????????????
 * lower_bound - ??? (??????????)
 * ???????????????????????????????????????????????????????????????*/

template<typename I, typename S, typename T, typename Comp = less<>,
         typename Proj = identity,
         enable_if_t<forward_iterator<I> && sentinel_for<S, I> &&
                         detail::value_compare_valid<Comp, Proj, I, T>::value,
                     int> = 0>
constexpr I lower_bound(I first, S last, const T& value, Comp comp = {},
                        Proj proj = {}) {
    iter_difference_t<I> length = 0;
    for (I cursor = first; cursor != last; ++cursor) ++length;
    while (length > 0) {
        iter_difference_t<I> half = length / 2;
        I middle = first;
        for (iter_difference_t<I> i = 0; i < half; ++i) ++middle;
        if (static_cast<bool>(std::invoke(
                comp, std::invoke(proj, *middle), value))) {
            first = middle;
            ++first;
            length -= half + 1;
        } else {
            length = half;
        }
    }
    return first;
}

template<typename R, typename T, typename Comp = less<>, typename Proj = identity,
         enable_if_t<range<R> && detail::value_compare_valid<Comp, Proj,
                             iterator_t<R>, T>::value, int> = 0>
constexpr auto lower_bound(R&& range, const T& value, Comp comp = {}, Proj proj = {}) {
    auto first = ranges::begin(range);
    auto last = ranges::end(range);

    /* Calculate size by iterating */
    ptrdiff_t len = 0;
    for (auto it = first; it != last; ++it) {
        ++len;
    }

    while (len > 0) {
        ptrdiff_t half = len / 2;
        auto mid = first;
        for (ptrdiff_t i = 0; i < half; ++i) ++mid;

        if (comp(std::invoke(proj, *mid), value)) {
            first = mid;
            ++first;
            len = len - half - 1;
        } else {
            len = half;
        }
    }

    return first;
}

/* ???????????????????????????????????????????????????????????????
 * upper_bound - ??? (??????????)
 * ???????????????????????????????????????????????????????????????*/

template<typename I, typename S, typename T, typename Comp = less<>,
         typename Proj = identity,
         enable_if_t<forward_iterator<I> && sentinel_for<S, I> &&
                         detail::value_compare_valid<Comp, Proj, I, T>::value,
                     int> = 0>
constexpr I upper_bound(I first, S last, const T& value, Comp comp = {},
                        Proj proj = {}) {
    iter_difference_t<I> length = 0;
    for (I cursor = first; cursor != last; ++cursor) ++length;
    while (length > 0) {
        iter_difference_t<I> half = length / 2;
        I middle = first;
        for (iter_difference_t<I> i = 0; i < half; ++i) ++middle;
        if (!static_cast<bool>(std::invoke(
                comp, value, std::invoke(proj, *middle)))) {
            first = middle;
            ++first;
            length -= half + 1;
        } else {
            length = half;
        }
    }
    return first;
}

template<typename R, typename T, typename Comp = less<>, typename Proj = identity,
         enable_if_t<range<R> && detail::value_compare_valid<Comp, Proj,
                             iterator_t<R>, T>::value, int> = 0>
constexpr auto upper_bound(R&& range, const T& value, Comp comp = {}, Proj proj = {}) {
    auto first = ranges::begin(range);
    auto last = ranges::end(range);

    /* Calculate size by iterating */
    ptrdiff_t len = 0;
    for (auto it = first; it != last; ++it) {
        ++len;
    }

    while (len > 0) {
        ptrdiff_t half = len / 2;
        auto mid = first;
        for (ptrdiff_t i = 0; i < half; ++i) ++mid;

        if (!comp(value, std::invoke(proj, *mid))) {
            first = mid;
            ++first;
            len = len - half - 1;
        } else {
            len = half;
        }
    }

    return first;
}

template<typename I, typename S, typename T, typename Comp = less<>,
         typename Proj = identity,
         enable_if_t<forward_iterator<I> && sentinel_for<S, I> &&
                         detail::value_compare_valid<Comp, Proj, I, T>::value,
                     int> = 0>
constexpr subrange<I, S> equal_range(I first, S last, const T& value,
                                    Comp comp = {}, Proj proj = {}) {
    I lower = ranges::lower_bound(first, last, value, comp, proj);
    I upper = ranges::upper_bound(lower, last, value, comp, proj);
    return {lower, upper};
}

template<typename R, typename T, typename Comp = less<>, typename Proj = identity,
         enable_if_t<range<R> && detail::value_compare_valid<Comp, Proj,
                             iterator_t<R>, T>::value, int> = 0>
constexpr auto equal_range(R&& range, const T& value, Comp comp = {},
                           Proj proj = {}) {
    auto result = ranges::equal_range(ranges::begin(range), ranges::end(range),
                                      value, std::move(comp), std::move(proj));
    if constexpr (borrowed_range<R>) return result;
    else return dangling(result.begin());
}

/* ???????????????????????????????????????????????????????????????
 * ?????? |
 * ???????????????????????????????????????????????????????????????*/

template<typename R, typename F>
    requires views::transform_viewable<R, F>
constexpr auto operator|(R&& r, views::transform_adaptor<F> adaptor) {
    return adaptor(std::forward<R>(r));
}

template<typename R, typename Pred>
    requires views::filter_viewable<R, Pred>
constexpr auto operator|(R&& r, views::filter_adaptor<Pred> adaptor) {
    return adaptor(std::forward<R>(r));
}

template<typename R>
    requires views::take_viewable<R>
constexpr auto operator|(R&& r, views::take_adaptor adaptor) {
    return adaptor(std::forward<R>(r));
}

template<typename R>
    requires views::drop_viewable<R>
constexpr auto operator|(R&& r, views::drop_adaptor adaptor) {
    return adaptor(std::forward<R>(r));
}

template<typename R>
    requires views::reverse_viewable<R>
constexpr auto operator|(R&& r, views::reverse_fn) {
    return views::reverse(std::forward<R>(r));
}

#if __cplusplus > 202002L
template<typename R>
    requires views::as_const_viewable<R>
constexpr auto operator|(R&& r, views::as_const_fn) {
    return views::as_const(std::forward<R>(r));
}

template<typename R>
constexpr auto operator|(R&& r, views::chunk_adaptor adaptor) {
    return adaptor(std::forward<R>(r));
}
#endif

template<typename R>
    requires views::all_viewable<R>
constexpr auto operator|(R&& r, views::all_fn) {
    return views::all(std::forward<R>(r));
}

/* ???????????????????????????????????????????????????????????????
 * ranges search/order/transform algorithms
 * ???????????????????????????????????????????????????????????????*/

struct find_first_of_fn {
    template<typename I1, typename S1, typename I2, typename S2,
             typename Pred = equal_to<>, typename Proj1 = identity,
             typename Proj2 = identity,
             enable_if_t<input_iterator<I1> && sentinel_for<S1, I1> &&
                             forward_iterator<I2> && sentinel_for<S2, I2> &&
                             detail::binary_predicate_valid<
                                 Pred, Proj1, Proj2, I1, I2>::value,
                         int> = 0>
    constexpr I1 operator()(I1 first1, S1 last1, I2 first2, S2 last2,
                            Pred pred = {}, Proj1 proj1 = {},
                            Proj2 proj2 = {}) const {
        for (; first1 != last1; ++first1) {
            for (I2 cursor = first2; cursor != last2; ++cursor) {
                if (static_cast<bool>(std::invoke(
                        pred, std::invoke(proj1, *first1),
                        std::invoke(proj2, *cursor)))) {
                    return first1;
                }
            }
        }
        return first1;
    }

    template<typename R1, typename R2, typename Pred = equal_to<>,
             typename Proj1 = identity, typename Proj2 = identity,
             enable_if_t<input_range<R1> && forward_range<R2> &&
                             detail::binary_predicate_valid<
                                 Pred, Proj1, Proj2,
                                 iterator_t<R1>, iterator_t<R2>>::value,
                         int> = 0>
    constexpr borrowed_iterator_t<R1> operator()(R1&& range1, R2&& range2,
                                                 Pred pred = {},
                                                 Proj1 proj1 = {},
                                                 Proj2 proj2 = {}) const {
        auto result = (*this)(ranges::begin(range1), ranges::end(range1),
                              ranges::begin(range2), ranges::end(range2),
                              std::move(pred), std::move(proj1),
                              std::move(proj2));
        if constexpr (borrowed_range<R1>) return result;
        else return dangling(result);
    }
};

inline constexpr find_first_of_fn find_first_of{};

template<typename I>
struct minmax_result {
    I min;
    I max;

    template<typename I2>
    requires convertible_to<const I&, I2>
    constexpr operator minmax_result<I2>() const & {
        return {min, max};
    }

    template<typename I2>
    requires convertible_to<I, I2>
    constexpr operator minmax_result<I2>() && {
        return {std::move(min), std::move(max)};
    }
};

namespace detail {

template<typename Comp, typename Proj, typename I, typename O,
         typename = void>
struct partial_sort_copy_valid : false_type {};

template<typename Comp, typename Proj, typename I, typename O>
struct partial_sort_copy_valid<
    Comp, Proj, I, O,
    void_t<decltype(std::invoke(
               declval<Comp&>(),
               std::invoke(declval<Proj&>(), *declval<I&>()),
               std::invoke(declval<Proj&>(), *declval<O&>()))),
           decltype(std::invoke(
               declval<Comp&>(),
               std::invoke(declval<Proj&>(), *declval<O&>()),
               std::invoke(declval<Proj&>(), *declval<I&>()))),
           decltype(std::invoke(
               declval<Comp&>(),
               std::invoke(declval<Proj&>(), *declval<O&>()),
               std::invoke(declval<Proj&>(), *declval<O&>())))>>
    : integral_constant<bool,
          is_convertible<decltype(std::invoke(
              declval<Comp&>(),
              std::invoke(declval<Proj&>(), *declval<I&>()),
              std::invoke(declval<Proj&>(), *declval<O&>()))), bool>::value &&
          is_convertible<decltype(std::invoke(
              declval<Comp&>(),
              std::invoke(declval<Proj&>(), *declval<O&>()),
              std::invoke(declval<Proj&>(), *declval<I&>()))), bool>::value &&
          is_convertible<decltype(std::invoke(
              declval<Comp&>(),
              std::invoke(declval<Proj&>(), *declval<O&>()),
              std::invoke(declval<Proj&>(), *declval<O&>()))), bool>::value> {};

} /* namespace detail */

struct partial_sort_copy_fn {
    template<typename I, typename S, typename O, typename OS,
             typename Comp = less<>, typename Proj = identity,
             enable_if_t<input_iterator<I> && sentinel_for<S, I> &&
                             random_access_iterator<O> && sentinel_for<OS, O> &&
                             detail::copy_assignment_valid<I, O>::value &&
                             detail::swap_ranges_valid<O, O>::value &&
                             detail::partial_sort_copy_valid<
                                 Comp, Proj, I, O>::value,
                         int> = 0>
    constexpr in_out_result<I, O> operator()(I first, S last, O result_first,
                                             OS result_last,
                                             Comp comp = {}, Proj proj = {}) const {
        O result_end = result_first;
        while (result_end != result_last) ++result_end;
        O output = result_first;
        for (; first != last && output != result_end; ++first, ++output) {
            *output = *first;
        }
        O selected_end = output;
        const auto selected = selected_end - result_first;
        if (selected == 0) {
            while (first != last) ++first;
            return {first, selected_end};
        }

        auto less_projected = [&](const auto& left, const auto& right) {
            return static_cast<bool>(std::invoke(
                comp, std::invoke(proj, left), std::invoke(proj, right)));
        };
        std::make_heap(result_first, selected_end, less_projected);
        for (; first != last; ++first) {
            if (static_cast<bool>(std::invoke(
                    comp, std::invoke(proj, *first),
                    std::invoke(proj, *result_first)))) {
                *result_first = *first;
                std::make_heap(result_first, selected_end, less_projected);
            }
        }
        std::sort(result_first, selected_end, less_projected);
        return {first, selected_end};
    }

    template<typename R, typename O, typename OS, typename Comp = less<>,
             typename Proj = identity,
             enable_if_t<input_range<R> && random_access_iterator<O> &&
                             sentinel_for<OS, O> &&
                             detail::copy_assignment_valid<
                                 iterator_t<R>, O>::value &&
                             detail::swap_ranges_valid<O, O>::value &&
                             detail::partial_sort_copy_valid<
                                 Comp, Proj, iterator_t<R>, O>::value,
                         int> = 0>
    constexpr in_out_result<borrowed_iterator_t<R>, O>
    operator()(R&& range, O result_first, OS result_last, Comp comp = {},
               Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range),
                              result_first, result_last, std::move(comp),
                              std::move(proj));
        if constexpr (borrowed_range<R>) {
            return {result.in, result.out};
        } else {
            return {dangling(result.in), result.out};
        }
    }
};

inline constexpr partial_sort_copy_fn partial_sort_copy{};

struct min_fn {
    template<typename T, typename Comp = less<>, typename Proj = identity,
             enable_if_t<detail::value_compare_valid<
                                 Comp, Proj, const T*, T>::value,
                         int> = 0>
    constexpr const T& operator()(const T& left, const T& right,
                                  Comp comp = {}, Proj proj = {}) const {
        return static_cast<bool>(std::invoke(
            comp, std::invoke(proj, right), std::invoke(proj, left)))
                   ? right
                   : left;
    }

    template<typename T, typename Comp = less<>, typename Proj = identity,
             enable_if_t<detail::value_compare_valid<
                                 Comp, Proj, const T*, T>::value,
                         int> = 0>
    constexpr T operator()(initializer_list<T> values, Comp comp = {},
                           Proj proj = {}) const {
        if (values.size() == 0) __builtin_trap();
        auto first = values.begin();
        auto result = *first++;
        for (; first != values.end(); ++first) {
            if (static_cast<bool>(std::invoke(
                    comp, std::invoke(proj, *first),
                    std::invoke(proj, result)))) {
                result = *first;
            }
        }
        return result;
    }

    template<typename R, typename Comp = less<>, typename Proj = identity,
             enable_if_t<input_range<R> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj, Proj,
                                 iterator_t<R>, iterator_t<R>>::value,
                         int> = 0>
    constexpr range_value_t<R> operator()(R&& range, Comp comp = {},
                                           Proj proj = {}) const {
        auto first = ranges::begin(range);
        auto last = ranges::end(range);
        if (first == last) __builtin_trap();
        range_value_t<R> result = *first++;
        for (; first != last; ++first) {
            if (static_cast<bool>(std::invoke(
                    comp, std::invoke(proj, *first),
                    std::invoke(proj, result)))) {
                result = *first;
            }
        }
        return result;
    }
};

inline constexpr min_fn min{};

struct max_fn {
    template<typename T, typename Comp = less<>, typename Proj = identity,
             enable_if_t<detail::value_compare_valid<
                                 Comp, Proj, const T*, T>::value,
                         int> = 0>
    constexpr const T& operator()(const T& left, const T& right,
                                  Comp comp = {}, Proj proj = {}) const {
        return static_cast<bool>(std::invoke(
            comp, std::invoke(proj, left), std::invoke(proj, right)))
                   ? right
                   : left;
    }

    template<typename T, typename Comp = less<>, typename Proj = identity,
             enable_if_t<detail::value_compare_valid<
                                 Comp, Proj, const T*, T>::value,
                         int> = 0>
    constexpr T operator()(initializer_list<T> values, Comp comp = {},
                           Proj proj = {}) const {
        if (values.size() == 0) __builtin_trap();
        auto first = values.begin();
        auto result = *first++;
        for (; first != values.end(); ++first) {
            if (static_cast<bool>(std::invoke(
                    comp, std::invoke(proj, result),
                    std::invoke(proj, *first)))) {
                result = *first;
            }
        }
        return result;
    }

    template<typename R, typename Comp = less<>, typename Proj = identity,
             enable_if_t<input_range<R> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj, Proj,
                                 iterator_t<R>, iterator_t<R>>::value,
                         int> = 0>
    constexpr range_value_t<R> operator()(R&& range, Comp comp = {},
                                           Proj proj = {}) const {
        auto first = ranges::begin(range);
        auto last = ranges::end(range);
        if (first == last) __builtin_trap();
        range_value_t<R> result = *first++;
        for (; first != last; ++first) {
            if (static_cast<bool>(std::invoke(
                    comp, std::invoke(proj, result),
                    std::invoke(proj, *first)))) {
                result = *first;
            }
        }
        return result;
    }
};

inline constexpr max_fn max{};

struct minmax_fn {
    template<typename T, typename Comp = less<>, typename Proj = identity,
             enable_if_t<detail::value_compare_valid<
                                 Comp, Proj, const T*, T>::value,
                         int> = 0>
    constexpr minmax_result<const T&> operator()(const T& left,
                                                 const T& right,
                                                 Comp comp = {},
                                                 Proj proj = {}) const {
        const T* minimum = &left;
        const T* maximum = &right;
        if (static_cast<bool>(std::invoke(
                comp, std::invoke(proj, right), std::invoke(proj, left)))) {
            minimum = &right;
        }
        if (static_cast<bool>(std::invoke(
                comp, std::invoke(proj, right), std::invoke(proj, left)))) {
            maximum = &left;
        }
        return {*minimum, *maximum};
    }

    template<typename T, typename Comp = less<>, typename Proj = identity,
             enable_if_t<detail::value_compare_valid<
                                 Comp, Proj, const T*, T>::value,
                         int> = 0>
    constexpr minmax_result<T> operator()(initializer_list<T> values,
                                          Comp comp = {}, Proj proj = {}) const {
        if (values.size() == 0) __builtin_trap();
        auto first = values.begin();
        T minimum = *first;
        T maximum = *first++;
        for (; first != values.end(); ++first) {
            if (static_cast<bool>(std::invoke(
                    comp, std::invoke(proj, *first),
                    std::invoke(proj, minimum)))) {
                minimum = *first;
            }
            if (!static_cast<bool>(std::invoke(
                    comp, std::invoke(proj, *first),
                    std::invoke(proj, maximum)))) {
                maximum = *first;
            }
        }
        return {minimum, maximum};
    }

    template<typename R, typename Comp = less<>, typename Proj = identity,
             enable_if_t<input_range<R> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj, Proj,
                                 iterator_t<R>, iterator_t<R>>::value,
                         int> = 0>
    constexpr minmax_result<range_value_t<R>> operator()(R&& range,
                                                         Comp comp = {},
                                                         Proj proj = {}) const {
        auto first = ranges::begin(range);
        auto last = ranges::end(range);
        if (first == last) __builtin_trap();
        range_value_t<R> minimum = *first;
        range_value_t<R> maximum = minimum;
        ++first;
        for (; first != last; ++first) {
            if (static_cast<bool>(std::invoke(
                    comp, std::invoke(proj, *first),
                    std::invoke(proj, minimum)))) {
                minimum = *first;
            }
            if (!static_cast<bool>(std::invoke(
                    comp, std::invoke(proj, *first),
                    std::invoke(proj, maximum)))) {
                maximum = *first;
            }
        }
        return {minimum, maximum};
    }
};

inline constexpr minmax_fn minmax{};

struct min_element_fn {
    template<typename I, typename S, typename Comp = less<>,
             typename Proj = identity,
             enable_if_t<forward_iterator<I> && sentinel_for<S, I> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj, Proj, I, I>::value,
                         int> = 0>
    constexpr I operator()(I first, S last, Comp comp = {},
                           Proj proj = {}) const {
        if (first == last) return first;
        I result = first;
        I cursor = first;
        ++cursor;
        for (; cursor != last; ++cursor) {
            if (static_cast<bool>(std::invoke(
                    comp, std::invoke(proj, *cursor),
                    std::invoke(proj, *result)))) {
                result = cursor;
            }
        }
        return result;
    }

    template<typename R, typename Comp = less<>, typename Proj = identity,
             enable_if_t<forward_range<R> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj, Proj,
                                 iterator_t<R>, iterator_t<R>>::value,
                         int> = 0>
    constexpr borrowed_iterator_t<R> operator()(R&& range, Comp comp = {},
                                                 Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range),
                              std::move(comp), std::move(proj));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result);
    }
};

inline constexpr min_element_fn min_element{};

struct max_element_fn {
    template<typename I, typename S, typename Comp = less<>,
             typename Proj = identity,
             enable_if_t<forward_iterator<I> && sentinel_for<S, I> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj, Proj, I, I>::value,
                         int> = 0>
    constexpr I operator()(I first, S last, Comp comp = {},
                           Proj proj = {}) const {
        if (first == last) return first;
        I result = first;
        I cursor = first;
        ++cursor;
        for (; cursor != last; ++cursor) {
            if (static_cast<bool>(std::invoke(
                    comp, std::invoke(proj, *result),
                    std::invoke(proj, *cursor)))) {
                result = cursor;
            }
        }
        return result;
    }

    template<typename R, typename Comp = less<>, typename Proj = identity,
             enable_if_t<forward_range<R> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj, Proj,
                                 iterator_t<R>, iterator_t<R>>::value,
                         int> = 0>
    constexpr borrowed_iterator_t<R> operator()(R&& range, Comp comp = {},
                                                 Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range),
                              std::move(comp), std::move(proj));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result);
    }
};

inline constexpr max_element_fn max_element{};

struct minmax_element_fn {
    template<typename I, typename S, typename Comp = less<>,
             typename Proj = identity,
             enable_if_t<forward_iterator<I> && sentinel_for<S, I> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj, Proj, I, I>::value,
                         int> = 0>
    constexpr minmax_result<I> operator()(I first, S last, Comp comp = {},
                                          Proj proj = {}) const {
        if (first == last) return {first, first};
        I minimum = first;
        I maximum = first;
        I cursor = first;
        ++cursor;
        for (; cursor != last; ++cursor) {
            if (static_cast<bool>(std::invoke(
                    comp, std::invoke(proj, *cursor),
                    std::invoke(proj, *minimum)))) {
                minimum = cursor;
            }
            if (!static_cast<bool>(std::invoke(
                    comp, std::invoke(proj, *cursor),
                    std::invoke(proj, *maximum)))) {
                maximum = cursor;
            }
        }
        return {minimum, maximum};
    }

    template<typename R, typename Comp = less<>, typename Proj = identity,
             enable_if_t<forward_range<R> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj, Proj,
                                 iterator_t<R>, iterator_t<R>>::value,
                         int> = 0>
    constexpr auto operator()(R&& range, Comp comp = {}, Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range),
                              std::move(comp), std::move(proj));
        if constexpr (borrowed_range<R>) {
            return result;
        } else {
            return minmax_result<dangling>{dangling(result.min),
                                           dangling(result.max)};
        }
    }
};

inline constexpr minmax_element_fn minmax_element{};

struct sort_fn {
    template<typename I, typename S, typename Comp = less<>,
             typename Proj = identity,
             enable_if_t<random_access_iterator<I> && sentinel_for<S, I> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj, Proj, I, I>::value &&
                             detail::swap_ranges_valid<I, I>::value,
                         int> = 0>
    constexpr I operator()(I first, S last, Comp comp = {},
                           Proj proj = {}) const {
        I end = first;
        while (end != last) ++end;
        std::sort(first, end, [&](const auto& left, const auto& right) {
            return static_cast<bool>(std::invoke(
                comp, std::invoke(proj, left), std::invoke(proj, right)));
        });
        return end;
    }

    template<typename R, typename Comp = less<>, typename Proj = identity,
             enable_if_t<random_access_range<R> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj, Proj,
                                 iterator_t<R>, iterator_t<R>>::value &&
                             detail::swap_ranges_valid<iterator_t<R>,
                                 iterator_t<R>>::value,
                         int> = 0>
    constexpr borrowed_iterator_t<R> operator()(R&& range, Comp comp = {},
                                                 Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range),
                              std::move(comp), std::move(proj));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result);
    }
};

inline constexpr sort_fn sort{};

struct stable_sort_fn {
    template<typename I, typename S, typename Comp = less<>,
             typename Proj = identity,
             enable_if_t<random_access_iterator<I> && sentinel_for<S, I> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj, Proj, I, I>::value &&
                             detail::swap_ranges_valid<I, I>::value,
                         int> = 0>
    constexpr I operator()(I first, S last, Comp comp = {},
                           Proj proj = {}) const {
        I end = first;
        while (end != last) ++end;
        std::stable_sort(first, end,
                         [&](const auto& left, const auto& right) {
                             return static_cast<bool>(std::invoke(
                                 comp, std::invoke(proj, left),
                                 std::invoke(proj, right)));
                         });
        return end;
    }

    template<typename R, typename Comp = less<>, typename Proj = identity,
             enable_if_t<random_access_range<R> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj, Proj,
                                 iterator_t<R>, iterator_t<R>>::value &&
                             detail::swap_ranges_valid<iterator_t<R>,
                                 iterator_t<R>>::value,
                         int> = 0>
    constexpr borrowed_iterator_t<R> operator()(R&& range, Comp comp = {},
                                                 Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), ranges::end(range),
                              std::move(comp), std::move(proj));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result);
    }
};

inline constexpr stable_sort_fn stable_sort{};

struct partial_sort_fn {
    template<typename I, typename S, typename Comp = less<>,
             typename Proj = identity,
             enable_if_t<random_access_iterator<I> && sentinel_for<S, I> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj, Proj, I, I>::value &&
                             detail::swap_ranges_valid<I, I>::value,
                         int> = 0>
    constexpr I operator()(I first, I middle, S last, Comp comp = {},
                           Proj proj = {}) const {
        I end = first;
        while (end != last) ++end;
        std::partial_sort(first, middle, end,
                          [&](const auto& left, const auto& right) {
                              return static_cast<bool>(std::invoke(
                                  comp, std::invoke(proj, left),
                                  std::invoke(proj, right)));
                          });
        return end;
    }

    template<typename R, typename Comp = less<>, typename Proj = identity,
             enable_if_t<random_access_range<R> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj, Proj,
                                 iterator_t<R>, iterator_t<R>>::value &&
                             detail::swap_ranges_valid<iterator_t<R>,
                                 iterator_t<R>>::value,
                         int> = 0>
    constexpr borrowed_iterator_t<R> operator()(R&& range,
                                                 iterator_t<R> middle,
                                                 Comp comp = {},
                                                 Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), middle, ranges::end(range),
                              std::move(comp), std::move(proj));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result);
    }
};

inline constexpr partial_sort_fn partial_sort{};

struct nth_element_fn {
    template<typename I, typename S, typename Comp = less<>,
             typename Proj = identity,
             enable_if_t<random_access_iterator<I> && sentinel_for<S, I> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj, Proj, I, I>::value &&
                             detail::swap_ranges_valid<I, I>::value,
                         int> = 0>
    constexpr I operator()(I first, I nth, S last, Comp comp = {},
                           Proj proj = {}) const {
        I end = first;
        while (end != last) ++end;
        std::nth_element(first, nth, end,
                         [&](const auto& left, const auto& right) {
                             return static_cast<bool>(std::invoke(
                                 comp, std::invoke(proj, left),
                                 std::invoke(proj, right)));
                         });
        return end;
    }

    template<typename R, typename Comp = less<>, typename Proj = identity,
             enable_if_t<random_access_range<R> &&
                             detail::binary_predicate_valid<
                                 Comp, Proj, Proj,
                                 iterator_t<R>, iterator_t<R>>::value &&
                             detail::swap_ranges_valid<iterator_t<R>,
                                 iterator_t<R>>::value,
                         int> = 0>
    constexpr borrowed_iterator_t<R> operator()(R&& range,
                                                 iterator_t<R> nth,
                                                 Comp comp = {},
                                                 Proj proj = {}) const {
        auto result = (*this)(ranges::begin(range), nth, ranges::end(range),
                              std::move(comp), std::move(proj));
        if constexpr (borrowed_range<R>) return result;
        else return dangling(result);
    }
};

inline constexpr nth_element_fn nth_element{};

namespace detail {

template<typename F, typename Proj, typename I, typename O,
         typename = void>
struct transform_unary_valid : false_type {};

template<typename F, typename Proj, typename I, typename O>
struct transform_unary_valid<
    F, Proj, I, O,
    void_t<decltype(*declval<O&>() = std::invoke(
        declval<F&>(), std::invoke(declval<Proj&>(), *declval<I&>())))>>
    : true_type {};

template<typename F, typename Proj1, typename Proj2, typename I1,
         typename I2, typename O, typename = void>
struct transform_binary_valid : false_type {};

template<typename F, typename Proj1, typename Proj2, typename I1,
         typename I2, typename O>
struct transform_binary_valid<
    F, Proj1, Proj2, I1, I2, O,
    void_t<decltype(*declval<O&>() = std::invoke(
        declval<F&>(),
        std::invoke(declval<Proj1&>(), *declval<I1&>()),
        std::invoke(declval<Proj2&>(), *declval<I2&>())))>>
    : true_type {};

} /* namespace detail */

struct transform_fn {
    template<typename I, typename S, typename O, typename F,
             typename Proj = identity,
             enable_if_t<input_iterator<I> && sentinel_for<S, I> &&
                             input_or_output_iterator<O> &&
                             detail::transform_unary_valid<
                                 F, Proj, I, O>::value,
                         int> = 0>
    constexpr in_out_result<I, O> operator()(I first, S last, O result, F op,
                                             Proj proj = {}) const {
        for (; first != last; ++first, ++result) {
            *result = std::invoke(op, std::invoke(proj, *first));
        }
        return {first, result};
    }

    template<typename R, typename O, typename F, typename Proj = identity,
             enable_if_t<input_range<R> && input_or_output_iterator<O> &&
                             detail::transform_unary_valid<
                                 F, Proj, iterator_t<R>, O>::value,
                         int> = 0>
    constexpr in_out_result<borrowed_iterator_t<R>, O>
    operator()(R&& range, O result, F op, Proj proj = {}) const {
        auto transformed = (*this)(ranges::begin(range), ranges::end(range),
                                   result, std::move(op), std::move(proj));
        if constexpr (borrowed_range<R>) {
            return {transformed.in, transformed.out};
        } else {
            return {dangling(transformed.in), transformed.out};
        }
    }

    template<typename I1, typename S1, typename I2, typename S2, typename O,
             typename F, typename Proj1 = identity, typename Proj2 = identity,
             enable_if_t<input_iterator<I1> && sentinel_for<S1, I1> &&
                             input_iterator<I2> && sentinel_for<S2, I2> &&
                             input_or_output_iterator<O> &&
                             detail::transform_binary_valid<
                                 F, Proj1, Proj2, I1, I2, O>::value,
                         int> = 0>
    constexpr in_in_out_result<I1, I2, O>
    operator()(I1 first1, S1 last1, I2 first2, S2 last2, O result, F op,
               Proj1 proj1 = {}, Proj2 proj2 = {}) const {
        while (first1 != last1 && first2 != last2) {
            *result = std::invoke(op, std::invoke(proj1, *first1),
                                  std::invoke(proj2, *first2));
            ++first1;
            ++first2;
            ++result;
        }
        return {first1, first2, result};
    }

    template<typename R1, typename R2, typename O, typename F,
             typename Proj1 = identity, typename Proj2 = identity,
             enable_if_t<input_range<R1> && input_range<R2> &&
                             input_or_output_iterator<O> &&
                             detail::transform_binary_valid<
                                 F, Proj1, Proj2,
                                 iterator_t<R1>, iterator_t<R2>, O>::value,
                         int> = 0>
    constexpr in_in_out_result<borrowed_iterator_t<R1>, borrowed_iterator_t<R2>, O>
    operator()(R1&& range1, R2&& range2, O result, F op,
               Proj1 proj1 = {}, Proj2 proj2 = {}) const {
        auto transformed = (*this)(ranges::begin(range1), ranges::end(range1),
                                   ranges::begin(range2), ranges::end(range2),
                                   result, std::move(op), std::move(proj1),
                                   std::move(proj2));
        return make_in_in_out_result<R1, R2>(transformed);
    }
};

inline constexpr transform_fn transform{};

} /* namespace ranges */

template<typename I, typename S, ranges::subrange_kind K>
struct tuple_size<ranges::subrange<I, S, K>>
    : integral_constant<size_t, 2> {};

template<typename I, typename S, ranges::subrange_kind K>
struct tuple_size<const ranges::subrange<I, S, K>>
    : integral_constant<size_t, 2> {};

template<typename I, typename S, ranges::subrange_kind K>
struct tuple_size<volatile ranges::subrange<I, S, K>>
    : integral_constant<size_t, 2> {};

template<typename I, typename S, ranges::subrange_kind K>
struct tuple_size<const volatile ranges::subrange<I, S, K>>
    : integral_constant<size_t, 2> {};

template<size_t Index, typename I, typename S, ranges::subrange_kind K>
struct tuple_element<Index, ranges::subrange<I, S, K>> {
    static_assert(Index < 2, "subrange tuple element index out of bounds");
    using type = conditional_t<Index == 0, I, S>;
};

template<size_t Index, typename I, typename S, ranges::subrange_kind K>
struct tuple_element<Index, const ranges::subrange<I, S, K>> {
    static_assert(Index < 2, "subrange tuple element index out of bounds");
    using type = const conditional_t<Index == 0, I, S>;
};

template<size_t Index, typename I, typename S, ranges::subrange_kind K>
struct tuple_element<Index, volatile ranges::subrange<I, S, K>> {
    static_assert(Index < 2, "subrange tuple element index out of bounds");
    using type = volatile conditional_t<Index == 0, I, S>;
};

template<size_t Index, typename I, typename S, ranges::subrange_kind K>
struct tuple_element<Index, const volatile ranges::subrange<I, S, K>> {
    static_assert(Index < 2, "subrange tuple element index out of bounds");
    using type = const volatile conditional_t<Index == 0, I, S>;
};

#if __cplusplus > 202002L
namespace detail {

template<typename R, typename T>
concept container_compatible_range =
    ranges::input_range<R> && convertible_to<ranges::range_reference_t<R>, T>;

/* A sized range can prove emptiness without touching its input iterator.  The
 * adaptor push_range operations use this narrow helper before constructing a
 * transactional candidate, so an empty vector/array does not allocate or
 * copy the existing adaptor state.  Unsized single-pass ranges deliberately
 * return false: probing begin/end would consume or otherwise perturb some
 * input views before the actual append. */
template<typename R>
constexpr bool container_range_known_empty_impl(R&& range, true_type) {
    return ranges::size(range) == 0;
}

template<typename R>
constexpr bool container_range_known_empty_impl(R&&, false_type) {
    return false;
}

template<typename R>
constexpr bool container_range_known_empty(R&& range) {
    return container_range_known_empty_impl(
        std::forward<R>(range),
        integral_constant<bool, ranges::sized_range<R>>());
}

template<typename Container, typename Ref>
constexpr void append_container_element(Container& container, Ref&& element) {
    if constexpr (ranges::detail::container_appendable<Container, Ref>) {
        if constexpr (requires {
                          container.emplace_back(
                              std::forward<Ref>(element));
                      }) {
            container.emplace_back(std::forward<Ref>(element));
        } else if constexpr (requires {
                                 container.push_back(
                                     std::forward<Ref>(element));
                             }) {
            container.push_back(std::forward<Ref>(element));
        } else if constexpr (requires {
                                 container.emplace_hint(
                                     container.end(),
                                     std::forward<Ref>(element));
                             }) {
            container.emplace_hint(container.end(),
                                   std::forward<Ref>(element));
        } else {
            container.insert(container.end(),
                             std::forward<Ref>(element));
        }
    } else {
        using value_type = typename Container::value_type;
        auto converted = ranges::to<value_type>(
            std::forward<Ref>(element));
        append_container_element(container, std::move(converted));
    }
}

template<typename Container, typename R>
constexpr void reserve_container_for_range(Container& container, R&& range) {
    if constexpr (ranges::detail::reservable_container<Container>) {
        using size_type = decltype(ranges::size(container));
#if __cplusplus > 202302L || defined(RIN_ENABLE_CXX26_RANGES_RESERVE_HINT)
        if constexpr (ranges::approximately_sized_range<R>) {
            using difference_type = ranges::range_difference_t<R>;
            using unsigned_difference_type = make_unsigned_t<difference_type>;
            using comparison_type =
                common_type_t<size_type, unsigned_difference_type>;
            const difference_type signed_hint = static_cast<difference_type>(
                ranges::reserve_hint(range));
            if (signed_hint < 0) return;

            const size_type current_size = ranges::size(container);
            const size_type maximum_size = container.max_size();
            if (current_size > maximum_size) return;

            const comparison_type additional_size =
                static_cast<comparison_type>(
                    static_cast<unsigned_difference_type>(signed_hint));
            const comparison_type available = static_cast<comparison_type>(
                maximum_size - current_size);
            if (additional_size <= available) {
                container.reserve(static_cast<size_type>(
                    current_size + static_cast<size_type>(signed_hint)));
            }
        }
#else
        if constexpr (ranges::sized_range<R>) {
        using range_size_type = remove_cv_t<decltype(ranges::size(range))>;
        using comparison_type = common_type_t<size_type, range_size_type>;
        const comparison_type current_size =
            static_cast<comparison_type>(ranges::size(container));
        const comparison_type maximum_size =
            static_cast<comparison_type>(container.max_size());
        const comparison_type additional_size =
            static_cast<comparison_type>(ranges::size(range));
        if (additional_size <= maximum_size - current_size) {
            container.reserve(static_cast<size_type>(
                current_size + additional_size));
        }
        }
#endif
    }
}

template<typename Container, typename R>
constexpr void append_container_range(Container& container, R&& range) {
    reserve_container_for_range(container, range);
    if constexpr (requires {
                      container.append_range(std::forward<R>(range));
                  }) {
        container.append_range(std::forward<R>(range));
    } else {
        auto first = ranges::begin(range);
        auto last = ranges::end(range);
        for (; first != last; ++first) {
            append_container_element(container, *first);
        }
    }
}

template<typename Container, typename R>
constexpr Container make_container_from_range(R&& range) {
    if constexpr (requires {
                      Container(std::forward<R>(range));
                  }) {
        return Container(std::forward<R>(range));
    } else if constexpr (requires {
                      Container(from_range, std::forward<R>(range));
                  }) {
        return Container(from_range, std::forward<R>(range));
    } else if constexpr (ranges::common_range<R> && requires {
                             Container(ranges::begin(range),
                                       ranges::end(range));
                         }) {
        return Container(ranges::begin(range), ranges::end(range));
    } else {
        Container container;
        append_container_range(container, std::forward<R>(range));
        return container;
    }
}

template<typename Container, typename R, typename Tuple, size_t... Is>
constexpr Container make_container_from_range_args(
    R&& range, Tuple&& args, index_sequence<Is...>) {
    if constexpr (requires {
                      Container(std::forward<R>(range),
                                std::get<Is>(std::forward<Tuple>(args))...);
                  }) {
        return Container(std::forward<R>(range),
                         std::get<Is>(std::forward<Tuple>(args))...);
    } else if constexpr (requires {
                      Container(from_range, std::forward<R>(range),
                                std::get<Is>(std::forward<Tuple>(args))...);
                  }) {
        return Container(from_range, std::forward<R>(range),
                         std::get<Is>(std::forward<Tuple>(args))...);
    } else if constexpr (ranges::common_range<R> && requires {
                             Container(
                                 ranges::begin(range), ranges::end(range),
                                 std::get<Is>(std::forward<Tuple>(args))...);
                         }) {
        return Container(
            ranges::begin(range), ranges::end(range),
            std::get<Is>(std::forward<Tuple>(args))...);
    } else {
        Container container(
            std::get<Is>(std::forward<Tuple>(args))...);
        append_container_range(container, std::forward<R>(range));
        return container;
    }
}
template<typename Container, typename R, typename Alloc>
constexpr Container make_container_from_range(R&& range, const Alloc& alloc) {
    if constexpr (requires {
                      Container(std::forward<R>(range), alloc);
                  }) {
        return Container(std::forward<R>(range), alloc);
    } else if constexpr (requires {
                      Container(from_range, std::forward<R>(range), alloc);
                  }) {
        return Container(from_range, std::forward<R>(range), alloc);
    } else if constexpr (ranges::common_range<R> && requires {
                             Container(ranges::begin(range),
                                       ranges::end(range), alloc);
                         }) {
        return Container(ranges::begin(range), ranges::end(range), alloc);
    } else {
        Container container(alloc);
        append_container_range(container, std::forward<R>(range));
        return container;
    }
}

} /* namespace detail */
#endif

/* ???????????????????????????????????????????????????????????????
 * std???????????
 * ???????????????????????????????????????????????????????????????*/

namespace ranges {

/* basic_istream_view is a single-pass range whose iterator owns the current
 * extracted value.  Extraction is attempted only by begin() and increment();
 * a stream failure transitions the cursor to the default sentinel without
 * publishing a partially parsed value. */
template<typename T, typename CharT = char,
         typename Traits = char_traits<CharT>>
    requires default_initializable<T>
class basic_istream_view {
    basic_istream<CharT, Traits>* stream_;

public:
    class iterator {
        basic_istream<CharT, Traits>* stream_;
        T value_;

        constexpr void read() {
            if (!stream_) return;
            *stream_ >> value_;
            if (stream_->fail()) stream_ = nullptr;
        }

    public:
        using iterator_category = input_iterator_tag;
        using iterator_concept = input_iterator_tag;
        using value_type = T;
        using difference_type = ptrdiff_t;
        using pointer = const T*;
        using reference = const T&;

        constexpr iterator() : stream_(nullptr), value_() {}
        explicit iterator(basic_istream<CharT, Traits>& stream)
            : stream_(&stream), value_() { read(); }

        reference operator*() const { return value_; }
        pointer operator->() const { return &value_; }

        iterator& operator++() { read(); return *this; }
        iterator operator++(int) {
            iterator before(*this);
            ++(*this);
            return before;
        }

        friend bool operator==(const iterator& left, const iterator& right) {
            return left.stream_ == right.stream_;
        }
        friend bool operator!=(const iterator& left, const iterator& right) {
            return !(left == right);
        }
        friend bool operator==(const iterator& value, default_sentinel_t) {
            return value.stream_ == nullptr;
        }
        friend bool operator==(default_sentinel_t sentinel, const iterator& value) {
            return value == sentinel;
        }
        friend bool operator!=(const iterator& value, default_sentinel_t sentinel) {
            return !(value == sentinel);
        }
        friend bool operator!=(default_sentinel_t sentinel, const iterator& value) {
            return !(sentinel == value);
        }
    };

    explicit basic_istream_view(basic_istream<CharT, Traits>& stream)
        : stream_(&stream) {}

    iterator begin() { return iterator(*stream_); }
    default_sentinel_t end() const noexcept { return default_sentinel; }
};

namespace views {
template<typename T>
struct istream_fn {
    template<typename CharT, typename Traits>
    constexpr auto operator()(basic_istream<CharT, Traits>& stream) const
        -> basic_istream_view<T, CharT, Traits> {
        return basic_istream_view<T, CharT, Traits>(stream);
    }
};
} /* namespace views */

} /* namespace ranges */

namespace ranges::views {
template<typename T>
inline constexpr istream_fn<T> istream{};
}

namespace views = ranges::views;

} /* namespace std */

#endif /* __cplusplus >= 202002L */

#endif /* RINCXX_RANGES_H */
