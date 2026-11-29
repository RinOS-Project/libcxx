/*
 * RinOS C++ sender/receiver core (P2300 subset)
 *
 * Implemented in std::execution:
 *   - customization points set_value, set_error, set_stopped, connect, start,
 *     schedule (member-function dispatch)
 *   - senders just, just_error, just_stopped, then
 *   - sync_wait for senders with at most one value
 *   - run_loop: a single-threaded queue with a scheduler
 *
 * Each sender publishes sync_value_type: the single value type, or void.
 * Not implemented: get_completion_signatures, let-style and when_all adaptors,
 * tag_invoke customization, and multi-value sync_wait.
 */

#ifndef RINCXX_EXECUTION_SENDERS_H
#define RINCXX_EXECUTION_SENDERS_H

#include "rincxx.h"
#include "version.h"

#if defined(RIN_LIBCXX_CXX23_DIALECT)

#include "deque.h"
#include "exception.h"
#include "functional.h"
#include "optional.h"
#include "tuple.h"
#include "type_traits.h"
#include "utility.h"

namespace std {
namespace execution {

template<class T>
using senders_remove_cvref_t = remove_cvref_t<T>;

namespace detail {

struct set_value_fn {
    template<class R, class... Vs>
        requires requires(R&& r, Vs&&... vs) { std::forward<R>(r).set_value(std::forward<Vs>(vs)...); }
    constexpr void operator()(R&& r, Vs&&... vs) const {
        std::forward<R>(r).set_value(std::forward<Vs>(vs)...);
    }
};

struct set_error_fn {
    template<class R, class E>
        requires requires(R&& r, E&& e) { std::forward<R>(r).set_error(std::forward<E>(e)); }
    constexpr void operator()(R&& r, E&& e) const {
        std::forward<R>(r).set_error(std::forward<E>(e));
    }
};

struct set_stopped_fn {
    template<class R>
        requires requires(R&& r) { std::forward<R>(r).set_stopped(); }
    constexpr void operator()(R&& r) const {
        std::forward<R>(r).set_stopped();
    }
};

struct connect_fn {
    template<class S, class R>
        requires requires(S&& s, R&& r) { std::forward<S>(s).connect(std::forward<R>(r)); }
    constexpr auto operator()(S&& s, R&& r) const {
        return std::forward<S>(s).connect(std::forward<R>(r));
    }
};

struct start_fn {
    template<class Op>
        requires requires(Op& op) { op.start(); }
    constexpr void operator()(Op& op) const noexcept {
        op.start();
    }
};

struct schedule_fn {
    template<class Sch>
        requires requires(const Sch& s) { s.schedule(); }
    constexpr auto operator()(const Sch& s) const {
        return s.schedule();
    }
};

} /* namespace detail */

inline constexpr detail::set_value_fn set_value{};
inline constexpr detail::set_error_fn set_error{};
inline constexpr detail::set_stopped_fn set_stopped{};
inline constexpr detail::connect_fn connect{};
inline constexpr detail::start_fn start{};
inline constexpr detail::schedule_fn schedule{};

/* ------------------------------------------------------------------ */
/* Basic senders                                                       */
/* ------------------------------------------------------------------ */

namespace detail {

/* Result type used by sync_wait: the single value type, or bool when the
 * sender completes with no value. */
template<class V>
struct senders_sync_result {
    using type = optional<V>;
};

template<>
struct senders_sync_result<void> {
    using type = bool;
};

} /* namespace detail */

namespace detail {

template<class... Vs>
struct senders_just_value {
    using type = void;
};

template<class V, class... Rest>
struct senders_just_value<V, Rest...> {
    using type = V;
};

} /* namespace detail */

template<class... Vs>
struct just_sender {
    using sync_value_type = typename detail::senders_just_value<Vs...>::type;

    tuple<Vs...> values;

    template<class R>
    struct operation {
        R receiver;
        tuple<Vs...> values;

        constexpr void start() noexcept {
            apply([this](auto&&... vs) {
                set_value(std::move(receiver), std::forward<decltype(vs)>(vs)...);
            }, std::move(values));
        }
    };

    template<class R>
    constexpr operation<senders_remove_cvref_t<R>> connect(R&& r) const {
        return operation<senders_remove_cvref_t<R>>{std::forward<R>(r), values};
    }
};

template<class... Vs>
constexpr just_sender<senders_remove_cvref_t<Vs>...> just(Vs&&... vs) {
    return {tuple<senders_remove_cvref_t<Vs>...>(std::forward<Vs>(vs)...)};
}

template<class E>
struct just_error_sender {
    using sync_value_type = void;
    E error;

    template<class R>
    struct operation {
        R receiver;
        E error;

        constexpr void start() noexcept {
            set_error(std::move(receiver), std::move(error));
        }
    };

    template<class R>
    constexpr operation<senders_remove_cvref_t<R>> connect(R&& r) const {
        return operation<senders_remove_cvref_t<R>>{std::forward<R>(r), error};
    }
};

template<class E>
constexpr just_error_sender<senders_remove_cvref_t<E>> just_error(E&& e) {
    return {std::forward<E>(e)};
}

struct just_stopped_sender {
    using sync_value_type = void;

    template<class R>
    struct operation {
        R receiver;

        constexpr void start() noexcept {
            set_stopped(std::move(receiver));
        }
    };

    template<class R>
    constexpr operation<senders_remove_cvref_t<R>> connect(R&& r) const {
        return operation<senders_remove_cvref_t<R>>{std::forward<R>(r)};
    }
};

constexpr just_stopped_sender just_stopped() { return {}; }

namespace detail {

template<class F, class R>
struct then_receiver {
    R receiver;
    F function;

    template<class... Vs>
    constexpr void set_value(Vs&&... vs) && {
        if constexpr (is_void_v<decltype(invoke(function, std::forward<Vs>(vs)...))>) {
            invoke(function, std::forward<Vs>(vs)...);
            execution::set_value(std::move(receiver));
        } else {
            execution::set_value(std::move(receiver), invoke(function, std::forward<Vs>(vs)...));
        }
    }

    template<class E>
    constexpr void set_error(E&& e) && {
        execution::set_error(std::move(receiver), std::forward<E>(e));
    }

    constexpr void set_stopped() && {
        execution::set_stopped(std::move(receiver));
    }
};

} /* namespace detail */

namespace detail {

template<class V, class F>
struct senders_then_result {
    using type = decltype(invoke(declval<F&>(), declval<V>()));
};

template<class F>
struct senders_then_result<void, F> {
    using type = decltype(invoke(declval<F&>()));
};

} /* namespace detail */

template<class S, class F>
struct then_sender {
    using sync_value_type = typename detail::senders_then_result<typename S::sync_value_type, F>::type;

    S sender;
    F function;

    template<class R>
    constexpr auto connect(R&& r) const {
        return execution::connect(sender, detail::then_receiver<F, senders_remove_cvref_t<R>>{
                                              std::forward<R>(r), function});
    }
};

template<class S, class F>
constexpr then_sender<senders_remove_cvref_t<S>, senders_remove_cvref_t<F>> then(S&& s, F&& f) {
    return {std::forward<S>(s), std::forward<F>(f)};
}

/* ------------------------------------------------------------------ */
/* sync_wait                                                           */
/* ------------------------------------------------------------------ */

namespace detail {

template<class V>
struct sync_wait_receiver {
    typename senders_sync_result<V>::type* result;
    exception_ptr* error;

    template<class... Vs>
    constexpr void set_value(Vs&&... vs) && {
        if constexpr (is_void_v<V>) {
            *result = true;
        } else {
            *result = V(std::forward<Vs>(vs)...);
        }
    }

    template<class E>
    constexpr void set_error(E&& e) && {
        if constexpr (is_same_v<remove_cvref_t<E>, exception_ptr>) {
            *error = e;
        } else {
            *error = make_exception_ptr(std::forward<E>(e));
        }
    }

    constexpr void set_stopped() && {}
};

} /* namespace detail */

/* Connects, starts and returns the completion value.  Returns nullopt (or false
 * for void senders) when the sender completes with set_stopped, and rethrows
 * any error. */
template<class S>
auto sync_wait(S&& s) {
    using V = typename senders_remove_cvref_t<S>::sync_value_type;
    using Result = typename detail::senders_sync_result<V>::type;
    Result result{};
    exception_ptr error;
    auto op = execution::connect(std::forward<S>(s),
                                 detail::sync_wait_receiver<V>{&result, &error});
    execution::start(op);
    if (error) rethrow_exception(error);
    return result;
}

/* ------------------------------------------------------------------ */
/* run_loop                                                            */
/* ------------------------------------------------------------------ */

class run_loop {
public:
    class scheduler {
    public:
        constexpr explicit scheduler(run_loop* loop) noexcept : loop_(loop) {}

        template<class R>
        struct operation {
            R receiver;
            run_loop* loop;

            constexpr void start() noexcept {
                loop->push([r = std::move(receiver)]() mutable {
                    execution::set_value(std::move(r));
                });
            }
        };

        struct sender {
            using sync_value_type = void;
            run_loop* loop;

            template<class R>
            constexpr operation<senders_remove_cvref_t<R>> connect(R&& r) const {
                return operation<senders_remove_cvref_t<R>>{std::forward<R>(r), loop};
            }
        };

        constexpr sender schedule() const noexcept { return {loop_}; }

        friend constexpr bool operator==(const scheduler& a, const scheduler& b) noexcept {
            return a.loop_ == b.loop_;
        }

    private:
        run_loop* loop_;
    };

    run_loop() = default;
    run_loop(const run_loop&) = delete;
    run_loop& operator=(const run_loop&) = delete;

    scheduler get_scheduler() noexcept { return scheduler(this); }

    /* Runs queued work until the queue is empty. */
    void run() {
        while (!queue_.empty()) {
            auto task = std::move(queue_.front());
            queue_.pop_front();
            task();
        }
    }

private:
    void push(function<void()> task) {
        queue_.push_back(std::move(task));
    }

    deque<function<void()>> queue_;
};

} /* namespace execution */
} /* namespace std */

#endif /* RIN_LIBCXX_CXX23_DIALECT */
#endif /* RINCXX_EXECUTION_SENDERS_H */
