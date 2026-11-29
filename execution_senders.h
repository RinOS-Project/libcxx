/*
 * RinOS C++ sender/receiver core (P2300 subset)
 *
 * This header provides a freestanding subset of std::execution. Sender value
 * metadata uses sync_value_type: a single value type, void, or
 * sender_values<Vs...> for a multi-argument set_value completion. Adaptors
 * that keep temporary operation state accept only explicitly known inline
 * senders; asynchronous operation-state ownership is not implemented here.
 */

#ifndef RINCXX_EXECUTION_SENDERS_H
#define RINCXX_EXECUTION_SENDERS_H

#include "rincxx.h"
#include "version.h"

#if defined(RIN_LIBCXX_CXX23_DIALECT)

#include "deque.h"
#include "exception.h"
#include "functional.h"
#include "memory.h"
#include "optional.h"
#include "atomic.h"
#include "tuple.h"
#include "type_traits.h"
#include "utility.h"

namespace std {
namespace execution {

/* Multi-value channel: a sender whose value is several arguments publishes
 * sender_values<Vs...>.  One value publishes the value itself; none publishes void. */
template<class... Vs>
struct sender_values {};

template<class... Vs>
struct value_shape {
    using type = sender_values<Vs...>;
};

template<class V>
struct value_shape<V> {
    using type = V;
};

template<>
struct value_shape<> {
    using type = void;
};

/* An operation state is neither copyable nor movable: the pin member deletes both,
 * and connect returns the operation as a prvalue, which guaranteed copy elision allows. */
namespace detail {

struct operation_pin {
    operation_pin() = default;
    operation_pin(const operation_pin&) = delete;
    operation_pin(operation_pin&&) = delete;
    operation_pin& operator=(const operation_pin&) = delete;
    operation_pin& operator=(operation_pin&&) = delete;
};

} /* namespace detail */

namespace detail {

/* Only senders explicitly known to complete from start() may be composed by
 * adaptors whose operation state currently lives on the caller's stack. */
template<class S>
struct sender_completes_inline : false_type {};

template<class Pack>
struct value_shape_of;

template<class... Vs>
struct value_shape_of<sender_values<Vs...>> {
    using type = typename value_shape<Vs...>::type;
};

} /* namespace detail */


template<class T>
using senders_remove_cvref_t = remove_cvref_t<T>;

namespace detail {

/* Receiver completions dispatch to a tag_invoke overload found by ADL when one
 * exists, and otherwise to the receiver's member function. */
struct set_value_fn {
    template<class R, class... Vs>
        requires requires(set_value_fn t, R&& r, Vs&&... vs) {
            tag_invoke(t, std::forward<R>(r), std::forward<Vs>(vs)...);
        }
    constexpr void operator()(R&& r, Vs&&... vs) const {
        tag_invoke(*this, std::forward<R>(r), std::forward<Vs>(vs)...);
    }

    template<class R, class... Vs>
        requires(!requires(set_value_fn t, R&& r, Vs&&... vs) {
                     tag_invoke(t, std::forward<R>(r), std::forward<Vs>(vs)...);
                 } && requires(R&& r, Vs&&... vs) { std::forward<R>(r).set_value(std::forward<Vs>(vs)...); })
    constexpr void operator()(R&& r, Vs&&... vs) const {
        std::forward<R>(r).set_value(std::forward<Vs>(vs)...);
    }
};

struct set_error_fn {
    template<class R, class E>
        requires requires(set_error_fn t, R&& r, E&& e) {
            tag_invoke(t, std::forward<R>(r), std::forward<E>(e));
        }
    constexpr void operator()(R&& r, E&& e) const {
        tag_invoke(*this, std::forward<R>(r), std::forward<E>(e));
    }

    template<class R, class E>
        requires(!requires(set_error_fn t, R&& r, E&& e) {
                     tag_invoke(t, std::forward<R>(r), std::forward<E>(e));
                 } && requires(R&& r, E&& e) { std::forward<R>(r).set_error(std::forward<E>(e)); })
    constexpr void operator()(R&& r, E&& e) const {
        std::forward<R>(r).set_error(std::forward<E>(e));
    }
};

struct set_stopped_fn {
    template<class R>
        requires requires(set_stopped_fn t, R&& r) { tag_invoke(t, std::forward<R>(r)); }
    constexpr void operator()(R&& r) const {
        tag_invoke(*this, std::forward<R>(r));
    }

    template<class R>
        requires(!requires(set_stopped_fn t, R&& r) { tag_invoke(t, std::forward<R>(r)); } &&
                 requires(R&& r) { std::forward<R>(r).set_stopped(); })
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

/* Result type used by sync_wait: a value, tuple of values, or bool when the
 * sender completes with no value. */
template<class V>
struct senders_sync_result {
    using type = optional<V>;
};

template<>
struct senders_sync_result<void> {
    using type = bool;
};

template<class... Vs>
struct senders_sync_result<sender_values<Vs...>> {
    using type = optional<tuple<Vs...>>;
};

} /* namespace detail */

namespace detail {

template<class... Vs>
struct senders_just_value {
    using type = void;
};

template<class V>
struct senders_just_value<V> {
    using type = V;
};

template<class V, class W, class... Rest>
struct senders_just_value<V, W, Rest...> {
    using type = sender_values<V, W, Rest...>;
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
        public:
        detail::operation_pin pin_{};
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
        public:
        detail::operation_pin pin_{};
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
        public:
        detail::operation_pin pin_{};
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

template<class F, class... Vs>
struct senders_then_result<sender_values<Vs...>, F> {
    using type = decltype(invoke(declval<F&>(), declval<Vs>()...));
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
            *result = typename senders_sync_result<V>::type::value_type(std::forward<Vs>(vs)...);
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

        /* The receiver is copied into both completion paths; only one runs. */
        template<class R>
        struct operation {
            R receiver;
            run_loop* loop;

            constexpr void start() noexcept {
                R complete_copy = receiver;
                loop->enqueue(task{
                    [r = std::move(complete_copy)]() mutable {
                        execution::set_value(std::move(r));
                    },
                    [r = receiver]() mutable {
                        execution::set_stopped(std::move(r));
                    }});
            }
            public:
            detail::operation_pin pin_{};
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

    /* A queued unit of work and its cancellation path. */
    struct task {
        function<void()> complete;
        function<void()> cancel;
    };

    run_loop() = default;
    run_loop(const run_loop&) = delete;
    run_loop& operator=(const run_loop&) = delete;

    scheduler get_scheduler() noexcept { return scheduler(this); }

    /* Requests stop: queued work completes with set_stopped, and later
     * schedules are cancelled as soon as they are started. */
    void request_stop() noexcept { stop_requested_ = true; }
    bool stop_requested() const noexcept { return stop_requested_ || external_stop_requested(); }

    /* Binds an external stop predicate (for example a stop token's stop_requested).
     * Queued work is cancelled once the predicate reports a stop. */
    void bind_stop(function<bool()> predicate) { external_stop_ = std::move(predicate); }

    /* Runs queued work until the queue is empty. */
    void run() {
        while (!queue_.empty()) {
            task next = std::move(queue_.front());
            queue_.pop_front();
            if (stop_requested()) {
                next.cancel();
            } else {
                next.complete();
            }
        }
    }

private:
    void enqueue(task t) {
        if (stop_requested()) {
            t.cancel();
            return;
        }
        queue_.push_back(std::move(t));
    }

    bool external_stop_requested() const {
        return external_stop_ && external_stop_();
    }

    bool stop_requested_ = false;
    function<bool()> external_stop_{};
    deque<task> queue_;
};

/* ------------------------------------------------------------------ */
/* when_all                                                            */
/* ------------------------------------------------------------------ */

namespace detail {

/* Marker for a child that completes with no value, so it contributes no argument. */
struct when_all_void_t {};

/* Packs a child's value as the argument list it contributes. */
template<class T>
struct when_all_contrib {
    using type = sender_values<T>;
};

template<>
struct when_all_contrib<void> {
    using type = sender_values<>;
};

template<class... Vs>
struct when_all_contrib<sender_values<Vs...>> {
    using type = sender_values<Vs...>;
};

template<class... Packs>
struct when_all_concat;

template<>
struct when_all_concat<> {
    using type = sender_values<>;
};

template<class... A>
struct when_all_concat<sender_values<A...>> {
    using type = sender_values<A...>;
};

template<class... A, class... B, class... Rest>
struct when_all_concat<sender_values<A...>, sender_values<B...>, Rest...> {
    using type = typename when_all_concat<sender_values<A..., B...>, Rest...>::type;
};

template<class... Senders>
using when_all_values_t = typename when_all_concat<
    typename when_all_contrib<typename Senders::sync_value_type>::type...>::type;

/* A child contributes zero, one, or several completion arguments. */
template<class V>
struct when_all_slot {
    optional<V> value{};

    template<class U>
    constexpr void store(U&& v) {
        value = V(std::forward<U>(v));
    }

    constexpr tuple<V> take() {
        return tuple<V>(std::move(*value));
    }
};

template<>
struct when_all_slot<void> {
    constexpr void store() noexcept {}
    constexpr tuple<> take() const noexcept { return {}; }
};

template<class... Vs>
struct when_all_slot<sender_values<Vs...>> {
    tuple<optional<Vs>...> values{};

    template<class... Us>
        requires(sizeof...(Us) == sizeof...(Vs))
    constexpr void store(Us&&... vs) {
        store_values(make_index_sequence<sizeof...(Vs)>(), std::forward<Us>(vs)...);
    }

    constexpr tuple<Vs...> take() {
        return apply([](auto&... slots) {
            return tuple<Vs...>(std::move(*slots)...);
        }, values);
    }

private:
    template<size_t... I, class... Us>
    constexpr void store_values(index_sequence<I...>, Us&&... vs) {
        ((get<I>(values) = Vs(std::forward<Us>(vs))), ...);
    }
};

/* Shared state is local because this subset accepts only senders proven to
 * complete inline.  Multi-value children are flattened into one set_value. */
template<class R, class... ChildValues>
struct when_all_state {
    R receiver;
    tuple<when_all_slot<ChildValues>...> slots{};
    size_t remaining = sizeof...(ChildValues);
    bool finished = false;

    template<size_t I, class... Vs>
    constexpr void complete_value(Vs&&... vs) {
        if (finished) return;
        get<I>(slots).store(std::forward<Vs>(vs)...);
        if (--remaining == 0) {
            finished = true;
            deliver(make_index_sequence<sizeof...(ChildValues)>());
        }
    }

    template<class E>
    constexpr void complete_error(E&& e) {
        if (finished) return;
        finished = true;
        execution::set_error(std::move(receiver), std::forward<E>(e));
    }

    constexpr void complete_stopped() {
        if (finished) return;
        finished = true;
        execution::set_stopped(std::move(receiver));
    }

    template<size_t I>
    constexpr auto contribution() {
        return get<I>(slots).take();
    }

    template<size_t... I>
    constexpr void deliver(index_sequence<I...>) {
        auto args = tuple_cat(contribution<I>()...);
        apply([this](auto&&... xs) {
            execution::set_value(std::move(receiver), std::forward<decltype(xs)>(xs)...);
        }, std::move(args));
    }
};

template<class State, size_t I>
struct when_all_child_receiver {
    std::shared_ptr<State> state;

    template<class... Vs>
    constexpr void set_value(Vs&&... vs) && {
        state->template complete_value<I>(std::forward<Vs>(vs)...);
    }

    template<class E>
    constexpr void set_error(E&& e) && {
        state->complete_error(std::forward<E>(e));
    }

    constexpr void set_stopped() && {
        state->complete_stopped();
    }
};

} /* namespace detail */

/* when_all: completes with one set_value carrying all child value arguments, or
 * with the first error or stop. Children are started in order from start(). */
template<class... Senders>
struct when_all_sender {
    using sync_value_type = typename detail::value_shape_of<detail::when_all_values_t<Senders...>>::type;

    tuple<Senders...> children;

    template<class R>
    struct operation {
        using state_type = detail::when_all_state<R, typename Senders::sync_value_type...>;

        R receiver;
        tuple<Senders...> children;

        constexpr void start() noexcept {
            /* Shared ownership: children may complete after start() returns. */
            auto state = std::make_shared<state_type>(std::move(receiver));
            if constexpr (sizeof...(Senders) == 0) {
                state->finished = true;
                execution::set_value(std::move(state->receiver));
            } else {
                start_all(state, make_index_sequence<sizeof...(Senders)>());
            }
        }

    private:
        template<size_t... I>
        constexpr void start_all(const std::shared_ptr<state_type>& state, index_sequence<I...>) {
            (run_child<I>(state), ...);
        }

        template<size_t I>
        constexpr void run_child(const std::shared_ptr<state_type>& state) {
            auto op = execution::connect(get<I>(children),
                                         detail::when_all_child_receiver<state_type, I>{state});
            execution::start(op);
        }
        public:
        detail::operation_pin pin_{};
    };

    template<class R>
    constexpr operation<remove_cvref_t<R>> connect(R&& r) const {
        return operation<remove_cvref_t<R>>{std::forward<R>(r), children};
    }
};

template<class... Senders>
constexpr when_all_sender<remove_cvref_t<Senders>...> when_all(Senders&&... senders) {
    return {tuple<remove_cvref_t<Senders>...>(std::forward<Senders>(senders)...)};
}

/* ------------------------------------------------------------------ */
/* Heap-owned inner operations                                         */
/* ------------------------------------------------------------------ */

namespace detail {

/* An inner operation state that adaptors start from inside a completion (let_*,
 * stop_when).  It is type-erased and owned through a shared box, so it outlives the
 * start call even when the inner sender completes asynchronously. */
struct owned_op_base {
    virtual ~owned_op_base() = default;
    virtual void start() = 0;
};

template<class Op>
struct owned_op_model final : owned_op_base {
    Op op;

    /* Constructs the operation from a prvalue, so the non-movable state is elided. */
    template<class F>
    explicit owned_op_model(F&& make) : op(make()) {}

    void start() override {
        execution::start(op);
    }
};

struct owned_op_box {
    unique_ptr<owned_op_base> op;
};

/* Forwards completions and releases the box at completion, which breaks the
 * box-to-operation-to-receiver cycle once the inner sender has completed. */
template<class R>
struct owned_receiver {
    R receiver;
    shared_ptr<owned_op_box> box;

    template<class... Vs>
    constexpr void set_value(Vs&&... vs) && {
        auto keep = std::move(box);
        execution::set_value(std::move(receiver), std::forward<Vs>(vs)...);
    }

    template<class E>
    constexpr void set_error(E&& e) && {
        auto keep = std::move(box);
        execution::set_error(std::move(receiver), std::forward<E>(e));
    }

    constexpr void set_stopped() && {
        auto keep = std::move(box);
        execution::set_stopped(std::move(receiver));
    }
};

/* Connects the sender to the receiver, owns the operation, and starts it. */
template<class S, class R>
void start_owned(S&& s, R&& r) {
    auto box = make_shared<owned_op_box>();
    auto connect_owned = [&]() {
        return execution::connect(std::forward<S>(s),
                                  owned_receiver<remove_cvref_t<R>>{std::forward<R>(r), box});
    };
    using Op = decltype(connect_owned());
    box->op = make_unique<owned_op_model<Op>>(connect_owned);
    box->op->start();
}

} /* namespace detail */

/* ------------------------------------------------------------------ */
/* let_value                                                           */
/* ------------------------------------------------------------------ */

namespace detail {

/* The sender returned by the callback is connected and started from inside
 * set_value.  The current operation-state model therefore requires that
 * continuation to complete inline; asynchronous continuation ownership remains
 * outside this subset. */
template<class F, class R>
struct let_value_receiver {
    R receiver;
    F function;

    template<class... Vs>
    constexpr void set_value(Vs&&... vs) && {
        auto next = invoke(function, std::forward<Vs>(vs)...);
        detail::start_owned(std::move(next), std::move(receiver));
    }

    template<class E>
    constexpr void set_error(E&& e) && {
        execution::set_error(std::move(receiver), std::forward<E>(e));
    }

    constexpr void set_stopped() && {
        execution::set_stopped(std::move(receiver));
    }
};

template<class V, class F>
struct let_value_result {
    using type = decltype(invoke(declval<F&>(), declval<V>()));
};

template<class F>
struct let_value_result<void, F> {
    using type = decltype(invoke(declval<F&>()));
};

template<class F, class... Vs>
struct let_value_result<sender_values<Vs...>, F> {
    using type = decltype(invoke(declval<F&>(), declval<Vs>()...));
};

} /* namespace detail */

template<class S, class F>
struct let_value_sender {
    using sync_value_type = typename detail::let_value_result<typename S::sync_value_type, F>::type::sync_value_type;

    S sender;
    F function;

    template<class R>
    constexpr auto connect(R&& r) const {
        using next_sender = typename detail::let_value_result<typename S::sync_value_type, F>::type;
        return execution::connect(sender, detail::let_value_receiver<F, remove_cvref_t<R>>{
                                              std::forward<R>(r), function});
    }
};

template<class S, class F>
constexpr let_value_sender<remove_cvref_t<S>, remove_cvref_t<F>> let_value(S&& s, F&& f) {
    return {std::forward<S>(s), std::forward<F>(f)};
}

/* ------------------------------------------------------------------ */
/* let_error and let_stopped                                           */
/* ------------------------------------------------------------------ */

namespace detail {

template<class F, class R>
struct let_error_receiver {
    R receiver;
    F function;

    template<class... Vs>
    constexpr void set_value(Vs&&... vs) && {
        execution::set_value(std::move(receiver), std::forward<Vs>(vs)...);
    }

    template<class E>
    constexpr void set_error(E&& e) && {
        auto next = invoke(function, std::forward<E>(e));
        detail::start_owned(std::move(next), std::move(receiver));
    }

    constexpr void set_stopped() && {
        execution::set_stopped(std::move(receiver));
    }
};

template<class F, class R>
struct let_stopped_receiver {
    R receiver;
    F function;

    template<class... Vs>
    constexpr void set_value(Vs&&... vs) && {
        execution::set_value(std::move(receiver), std::forward<Vs>(vs)...);
    }

    template<class E>
    constexpr void set_error(E&& e) && {
        execution::set_error(std::move(receiver), std::forward<E>(e));
    }

    constexpr void set_stopped() && {
        auto next = invoke(function);
        detail::start_owned(std::move(next), std::move(receiver));
    }
};

template<class SV, class Next>
struct let_completion_value {
    using type = conditional_t<is_void_v<SV>, typename Next::sync_value_type, SV>;
};

} /* namespace detail */

/* let_error: the callback receives the error and supplies the continuation.
 * The sender's value type is unchanged, and the callback's value is what the
 * outer receiver sees. */
template<class S, class F>
struct let_error_sender {
    using sync_value_type = typename detail::let_completion_value<typename S::sync_value_type,
        decltype(invoke(declval<F&>(), declval<exception_ptr>()))>::type;

    S sender;
    F function;

    template<class R>
    constexpr auto connect(R&& r) const {
        using next_sender = decltype(invoke(declval<F&>(), declval<exception_ptr>()));
        return execution::connect(sender, detail::let_error_receiver<F, remove_cvref_t<R>>{
                                              std::forward<R>(r), function});
    }
};

template<class S, class F>
constexpr let_error_sender<remove_cvref_t<S>, remove_cvref_t<F>> let_error(S&& s, F&& f) {
    return {std::forward<S>(s), std::forward<F>(f)};
}

/* let_stopped: the callback runs on stop and supplies the continuation. */
template<class S, class F>
struct let_stopped_sender {
    using sync_value_type = typename detail::let_completion_value<typename S::sync_value_type,
        decltype(invoke(declval<F&>()))>::type;

    S sender;
    F function;

    template<class R>
    constexpr auto connect(R&& r) const {
        using next_sender = decltype(invoke(declval<F&>()));
        return execution::connect(sender, detail::let_stopped_receiver<F, remove_cvref_t<R>>{
                                              std::forward<R>(r), function});
    }
};

template<class S, class F>
constexpr let_stopped_sender<remove_cvref_t<S>, remove_cvref_t<F>> let_stopped(S&& s, F&& f) {
    return {std::forward<S>(s), std::forward<F>(f)};
}

/* ------------------------------------------------------------------ */
/* bulk                                                                */
/* ------------------------------------------------------------------ */

namespace detail {

/* bulk applies f(index, value...) for every index in [0, shape) before
 * forwarding the source's value.  Indices run in increasing order on the
 * completing thread; the callback's result is discarded. */
template<class Shape, class F, class R>
struct bulk_receiver {
    R receiver;
    Shape shape;
    F function;

    template<class... Vs>
    constexpr void set_value(Vs&&... vs) && {
        for (Shape i = 0; i < shape; ++i) {
            invoke(function, i, vs...);
        }
        execution::set_value(std::move(receiver), std::forward<Vs>(vs)...);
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

template<class S, class Shape, class F>
struct bulk_sender {
    using sync_value_type = typename S::sync_value_type;

    S sender;
    Shape shape;
    F function;

    template<class R>
    constexpr auto connect(R&& r) const {
        return execution::connect(sender, detail::bulk_receiver<Shape, F, remove_cvref_t<R>>{
                                              std::forward<R>(r), shape, function});
    }
};

template<class S, class Shape, class F>
constexpr bulk_sender<remove_cvref_t<S>, Shape, remove_cvref_t<F>> bulk(S&& s, Shape shape, F&& f) {
    return {std::forward<S>(s), shape, std::forward<F>(f)};
}

/* ------------------------------------------------------------------ */
/* Stop tokens and stop_when                                           */
/* ------------------------------------------------------------------ */

namespace detail {

struct stop_state {
    atomic<bool> requested{false};
};

} /* namespace detail */

/* stop_source owns the shared request state; stop_token observes it.  The
 * source must outlive every token and every operation that holds one. */
class stop_source {
public:
    constexpr stop_source() noexcept = default;
    stop_source(const stop_source&) = delete;
    stop_source& operator=(const stop_source&) = delete;

    /* Release/acquire: a stop requested on one thread is observed by tokens on others. */
    void request_stop() noexcept { state_.requested.store(true, memory_order_release); }
    bool stop_requested() const noexcept { return state_.requested.load(memory_order_acquire); }

    constexpr const detail::stop_state* state() const noexcept { return &state_; }

private:
    detail::stop_state state_{};
};

class stop_token {
public:
    constexpr stop_token() noexcept = default;
    constexpr explicit stop_token(const stop_source& source) noexcept : state_(source.state()) {}

    bool stop_requested() const noexcept {
        return state_ != nullptr && state_->requested.load(memory_order_acquire);
    }

private:
    const detail::stop_state* state_ = nullptr;
};

namespace detail {

template<class R>
struct stop_when_receiver {
    R receiver;
    stop_token token;

    template<class... Vs>
    constexpr void set_value(Vs&&... vs) && {
        execution::set_value(std::move(receiver), std::forward<Vs>(vs)...);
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

/* stop_when: if the token is already requested when the operation starts, the
 * sender is not started and the receiver completes with set_stopped. */
template<class S>
struct stop_when_sender {
    using sync_value_type = typename S::sync_value_type;

    S sender;
    stop_token token;

    template<class R>
    struct operation {
        R receiver;
        S sender;
        stop_token token;

        constexpr void start() noexcept {
            if (token.stop_requested()) {
                execution::set_stopped(std::move(receiver));
                return;
            }
            detail::start_owned(std::move(sender), std::move(receiver));
        }
        public:
        detail::operation_pin pin_{};
    };

    template<class R>
    constexpr operation<remove_cvref_t<R>> connect(R&& r) const {
        return operation<remove_cvref_t<R>>{std::forward<R>(r), sender, token};
    }
};

template<class S>
constexpr stop_when_sender<remove_cvref_t<S>> stop_when(S&& s, stop_token token) {
    return {std::forward<S>(s), token};
}

namespace detail {

template<class... Vs>
struct sender_completes_inline<just_sender<Vs...>> : true_type {};

template<class E>
struct sender_completes_inline<just_error_sender<E>> : true_type {};

template<>
struct sender_completes_inline<just_stopped_sender> : true_type {};

template<class S, class F>
struct sender_completes_inline<then_sender<S, F>> : sender_completes_inline<S> {};

template<class S, class F>
struct sender_completes_inline<let_value_sender<S, F>>
    : bool_constant<sender_completes_inline<S>::value &&
                    sender_completes_inline<
                        typename let_value_result<typename S::sync_value_type, F>::type>::value> {};

template<class S, class F>
struct sender_completes_inline<let_error_sender<S, F>>
    : bool_constant<sender_completes_inline<S>::value &&
                    sender_completes_inline<decltype(invoke(declval<F&>(), declval<exception_ptr>()))>::value> {};

template<class S, class F>
struct sender_completes_inline<let_stopped_sender<S, F>>
    : bool_constant<sender_completes_inline<S>::value &&
                    sender_completes_inline<decltype(invoke(declval<F&>()))>::value> {};

template<class S, class Shape, class F>
struct sender_completes_inline<bulk_sender<S, Shape, F>> : sender_completes_inline<S> {};

template<class S>
struct sender_completes_inline<stop_when_sender<S>> : sender_completes_inline<S> {};

template<class... Senders>
struct sender_completes_inline<when_all_sender<Senders...>>
    : bool_constant<(sender_completes_inline<Senders>::value && ...)> {};

} /* namespace detail */

/* ------------------------------------------------------------------ */
/* Completion signatures (P2300 form)                                  */
/* ------------------------------------------------------------------ */

/* A completion signature is a function type: set_value_t(Vs...),
 * set_error_t(E), or set_stopped_t().  completion_signatures lists them.
 * sender_completions<S>::type gives the list for a sender type S. */
template<class... Sigs>
struct completion_signatures {};

using set_value_t = detail::set_value_fn;
using set_error_t = detail::set_error_fn;
using set_stopped_t = detail::set_stopped_fn;

namespace detail {

template<class Sig>
struct sig_is_value : false_type {};

template<class... Vs>
struct sig_is_value<set_value_t(Vs...)> : true_type {};

template<class Sig, class Sigs>
struct prepend_sig;

template<class Sig, class... Sigs>
struct prepend_sig<Sig, completion_signatures<Sigs...>> {
    using type = completion_signatures<Sig, Sigs...>;
};

template<class Sigs>
struct has_value_sig : false_type {};

template<class... Sigs>
struct has_value_sig<completion_signatures<Sigs...>>
    : bool_constant<(sig_is_value<Sigs>::value || ...)> {};

template<class Sigs>
struct non_value_sigs;

template<>
struct non_value_sigs<completion_signatures<>> {
    using type = completion_signatures<>;
};

template<class Head, class... Rest>
struct non_value_sigs<completion_signatures<Head, Rest...>> {
    using tail = typename non_value_sigs<completion_signatures<Rest...>>::type;
    using type = conditional_t<sig_is_value<Head>::value, tail, typename prepend_sig<Head, tail>::type>;
};

template<class A, class B>
struct concat_sigs;

template<class... A, class... B>
struct concat_sigs<completion_signatures<A...>, completion_signatures<B...>> {
    using type = completion_signatures<A..., B...>;
};

/* The value signature of a then over a source whose result is R. */
template<class R>
struct then_value_sig {
    using type = set_value_t(R);
};

template<>
struct then_value_sig<void> {
    using type = set_value_t();
};

} /* namespace detail */

template<class S>
struct sender_completions;

template<class... Vs>
struct sender_completions<just_sender<Vs...>> {
    using type = completion_signatures<set_value_t(Vs...)>;
};

template<class E>
struct sender_completions<just_error_sender<E>> {
    using type = completion_signatures<set_error_t(E)>;
};

template<>
struct sender_completions<just_stopped_sender> {
    using type = completion_signatures<set_stopped_t()>;
};

/* A then keeps the source's error and stopped signatures and replaces its value
 * signature with the callback's result.  A source without a value signature
 * stays without one. */
template<class S, class F>
struct sender_completions<then_sender<S, F>> {
    using source = typename sender_completions<S>::type;
    using source_has_value = typename detail::has_value_sig<source>;
    using result = typename detail::senders_then_result<typename S::sync_value_type, F>::type;
    using value_part = conditional_t<source_has_value::value,
                                     completion_signatures<typename detail::then_value_sig<result>::type>,
                                     completion_signatures<>>;
    using type = typename detail::concat_sigs<value_part,
                                              typename detail::non_value_sigs<source>::type>::type;
};

/* bulk keeps its source's completion signatures. */
template<class S, class Shape, class F>
struct sender_completions<bulk_sender<S, Shape, F>> {
    using type = typename sender_completions<S>::type;
};

/* stop_when adds set_stopped_t() to its source's signatures. */
template<class S>
struct sender_completions<stop_when_sender<S>> {
    using type = typename detail::concat_sigs<typename sender_completions<S>::type,
                                              completion_signatures<set_stopped_t()>>::type;
};

/* let_value completes as the continuation sender does, and keeps the source's
 * error and stopped signatures. */
template<class S, class F>
struct sender_completions<let_value_sender<S, F>> {
    using continuation = typename detail::let_value_result<typename S::sync_value_type, F>::type;
    using continuation_sigs = typename sender_completions<continuation>::type;
    using source_sigs = typename detail::non_value_sigs<typename sender_completions<S>::type>::type;
    using type = typename detail::concat_sigs<continuation_sigs, source_sigs>::type;
};

namespace detail {

template<class Sig>
struct sig_is_error : false_type {};

template<class E>
struct sig_is_error<set_error_t(E)> : true_type {};

template<class Sig>
struct sig_is_stopped : false_type {};

template<>
struct sig_is_stopped<set_stopped_t()> : true_type {};

/* Keeps the signatures for which Pred<Sig> is false. */
/* True when some signature in the list satisfies Pred. */
template<template<class> class Pred, class Sigs>
struct any_sig : false_type {};

template<template<class> class Pred, class... Sigs>
struct any_sig<Pred, completion_signatures<Sigs...>> : bool_constant<(Pred<Sigs>::value || ...)> {};

template<template<class> class Pred, class Sigs>
struct drop_sigs;

template<template<class> class Pred>
struct drop_sigs<Pred, completion_signatures<>> {
    using type = completion_signatures<>;
};

template<template<class> class Pred, class Head, class... Rest>
struct drop_sigs<Pred, completion_signatures<Head, Rest...>> {
    using tail = typename drop_sigs<Pred, completion_signatures<Rest...>>::type;
    using type = conditional_t<Pred<Head>::value, tail, typename prepend_sig<Head, tail>::type>;
};

} /* namespace detail */

/* let_error replaces the source's error signatures with the continuation's
 * (the callback applied to exception_ptr); value and stopped signatures of the
 * source are kept. */
template<class S, class F>
struct sender_completions<let_error_sender<S, F>> {
    using source = typename sender_completions<S>::type;
    using continuation = decltype(invoke(declval<F&>(), declval<exception_ptr>()));
    using replaced = typename detail::concat_sigs<
        typename detail::drop_sigs<detail::sig_is_error, source>::type,
        typename sender_completions<continuation>::type>::type;
    /* The continuation runs only on error, so a source without an error signature
     * keeps its own signatures. */
    using type = conditional_t<detail::any_sig<detail::sig_is_error, source>::value, replaced, source>;
};

/* let_stopped replaces the source's stopped signature with the continuation's
 * (the callback applied to no arguments); value and error signatures are kept. */
template<class S, class F>
struct sender_completions<let_stopped_sender<S, F>> {
    using source = typename sender_completions<S>::type;
    using continuation = decltype(invoke(declval<F&>()));
    using replaced = typename detail::concat_sigs<
        typename detail::drop_sigs<detail::sig_is_stopped, source>::type,
        typename sender_completions<continuation>::type>::type;
    using type = conditional_t<detail::any_sig<detail::sig_is_stopped, source>::value, replaced, source>;
};

/* when_all completes with one set_value_t(Vs...) carrying every non-void child's
 * value, plus the children's error and stopped signatures. */
template<class... Sigs>
struct sender_completions_concat_all;

template<>
struct sender_completions_concat_all<> {
    using type = completion_signatures<>;
};

template<class... A>
struct sender_completions_concat_all<completion_signatures<A...>> {
    using type = completion_signatures<A...>;
};

template<class... A, class... B, class... Rest>
struct sender_completions_concat_all<completion_signatures<A...>, completion_signatures<B...>, Rest...> {
    using type = typename sender_completions_concat_all<completion_signatures<A..., B...>, Rest...>::type;
};

template<class Pack>
struct when_all_value_sig;

template<class... Vs>
struct when_all_value_sig<sender_values<Vs...>> {
    using type = completion_signatures<set_value_t(Vs...)>;
};

template<class... Senders>
struct sender_completions<when_all_sender<Senders...>> {
    using type = typename detail::concat_sigs<
        typename when_all_value_sig<detail::when_all_values_t<Senders...>>::type,
        typename sender_completions_concat_all<
            typename detail::non_value_sigs<typename sender_completions<Senders>::type>::type...>::type>::type;
};

} /* namespace execution */
} /* namespace std */

#endif /* RIN_LIBCXX_CXX23_DIALECT */
#endif /* RINCXX_EXECUTION_SENDERS_H */
