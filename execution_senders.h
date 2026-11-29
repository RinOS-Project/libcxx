/*
 * RinOS C++ sender/receiver core (P2300 subset)
 *
 * This header provides a freestanding subset of std::execution. Sender value
 * metadata uses sync_value_type: a single value type, void, or
 * sender_values<Vs...> for a multi-argument set_value completion. Adaptors
 * keep connected operation states alive across asynchronous completions. Stop
 * requests propagate through receiver environments, and run_loop provides a
 * bounded multi-worker queue; the full standard execution surface is not
 * implemented here.
 */

#ifndef RINCXX_EXECUTION_SENDERS_H
#define RINCXX_EXECUTION_SENDERS_H

#include "rincxx.h"
#include "version.h"

#if defined(RIN_LIBCXX_CXX23_DIALECT)

#include "exception.h"
#include "functional.h"
#include "memory.h"
#include "optional.h"
#include "atomic.h"
#include "mutex.h"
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

struct stop_subscription;
class stop_registration;

struct stop_state {
    bool requested = false;
    shared_ptr<stop_state> first{};
    shared_ptr<stop_state> second{};
    mutable mutex callbacks_mutex{};
    shared_ptr<stop_subscription> callbacks{};

    bool stop_requested() const noexcept {
        bool local_requested;
        {
            lock_guard<mutex> lock(callbacks_mutex);
            local_requested = requested;
        }
        return local_requested ||
               (first != nullptr && first->stop_requested()) ||
               (second != nullptr && second->stop_requested());
    }

    bool add_callback(const shared_ptr<stop_subscription>& callback);
    void remove_callback(const stop_subscription* callback) noexcept;
    bool request_stop() noexcept;
};

struct stop_callback_record {
    function<void()> callback;
    mutex state_mutex{};
    bool activated = false;
    bool requested = false;
    bool invoked = false;

    explicit stop_callback_record(function<void()> value) : callback(std::move(value)) {}

    void notify() noexcept {
        bool invoke;
        {
            lock_guard<mutex> lock(state_mutex);
            requested = true;
            invoke = activated && !invoked;
            invoked = invoked || invoke;
        }
        if (invoke) callback();
    }

    void activate() noexcept {
        bool invoke;
        {
            lock_guard<mutex> lock(state_mutex);
            activated = true;
            invoke = requested && !invoked;
            invoked = invoked || invoke;
        }
        if (invoke) callback();
    }

    void disable() noexcept {
        lock_guard<mutex> lock(state_mutex);
        invoked = true;
    }
};

struct stop_subscription {
    weak_ptr<stop_state> state;
    shared_ptr<stop_callback_record> record;
    shared_ptr<stop_subscription> state_next{};
    shared_ptr<stop_subscription> registration_next{};
};

inline bool stop_state::add_callback(const shared_ptr<stop_subscription>& callback) {
    lock_guard<mutex> lock(callbacks_mutex);
    if (requested) return true;
    callback->state_next = callbacks;
    callbacks = callback;
    return false;
}

inline void stop_state::remove_callback(const stop_subscription* callback) noexcept {
    lock_guard<mutex> lock(callbacks_mutex);
    shared_ptr<stop_subscription>* link = &callbacks;
    while (*link != nullptr) {
        if (link->get() == callback) {
            auto removed = std::move(*link);
            *link = std::move(removed->state_next);
            break;
        }
        link = &(*link)->state_next;
    }
}

inline bool stop_state::request_stop() noexcept {
    shared_ptr<stop_subscription> pending;
    {
        lock_guard<mutex> lock(callbacks_mutex);
        if (requested) return false;
        requested = true;
        pending = std::move(callbacks);
    }

    while (pending != nullptr) {
        auto current = std::move(pending);
        pending = std::move(current->state_next);
        current->record->notify();
    }
    return true;
}

struct empty_env {};

} /* namespace detail */

class stop_token;
template<class S>
struct stop_when_sender;

class stop_source {
public:
    stop_source() : state_(make_shared<detail::stop_state>()) {}
    stop_source(const stop_source&) noexcept = default;
    stop_source(stop_source&&) noexcept = default;
    stop_source& operator=(const stop_source&) noexcept = default;
    stop_source& operator=(stop_source&&) noexcept = default;

    bool request_stop() const noexcept {
        return state_ != nullptr && state_->request_stop();
    }

    bool stop_requested() const noexcept {
        return state_ != nullptr && state_->stop_requested();
    }

private:
    shared_ptr<detail::stop_state> state_;
    friend class ::std::execution::stop_token;
};

class stop_token {
public:
    stop_token() noexcept = default;
    explicit stop_token(const stop_source& source) noexcept : state_(source.state_) {}

    static stop_token combine(const stop_token& local, const stop_token& inherited) {
        if (local.state_ == nullptr) return inherited;
        if (inherited.state_ == nullptr || local.state_ == inherited.state_) return local;
        auto combined = make_shared<detail::stop_state>();
        combined->first = local.state_;
        combined->second = inherited.state_;
        return stop_token(std::move(combined));
    }

    bool stop_requested() const noexcept {
        return state_ != nullptr && state_->stop_requested();
    }

private:
    detail::stop_registration register_callback(function<void()> callback) const;

    explicit stop_token(shared_ptr<detail::stop_state> state) noexcept
        : state_(std::move(state)) {}

    shared_ptr<detail::stop_state> state_;
    friend struct stop_env;
    template<class>
    friend struct stop_when_sender;
};

namespace detail {

class stop_registration {
public:
    stop_registration() noexcept = default;
    stop_registration(const stop_registration&) = delete;
    stop_registration& operator=(const stop_registration&) = delete;
    stop_registration(stop_registration&& other) noexcept
        : record_(std::move(other.record_)), subscriptions_(std::move(other.subscriptions_)) {}

    stop_registration& operator=(stop_registration&& other) noexcept {
        if (this == &other) return *this;
        reset();
        record_ = std::move(other.record_);
        subscriptions_ = std::move(other.subscriptions_);
        return *this;
    }

    ~stop_registration() { reset(); }

    void activate() noexcept {
        if (record_ != nullptr) record_->activate();
    }

    void reset() noexcept {
        if (record_ == nullptr) return;
        record_->disable();
        auto current = std::move(subscriptions_);
        while (current != nullptr) {
            auto next = std::move(current->registration_next);
            if (auto state = current->state.lock()) state->remove_callback(current.get());
            current = std::move(next);
        }
        record_.reset();
    }

private:
    shared_ptr<stop_callback_record> record_{};
    shared_ptr<stop_subscription> subscriptions_{};

    friend class ::std::execution::stop_token;
};

inline void subscribe_stop_state(const shared_ptr<stop_state>& state,
                                 const shared_ptr<stop_callback_record>& record,
                                 shared_ptr<stop_subscription>& subscriptions) {
    if (state->first != nullptr || state->second != nullptr) {
        if (state->first != nullptr) subscribe_stop_state(state->first, record, subscriptions);
        if (state->second != nullptr) subscribe_stop_state(state->second, record, subscriptions);
        return;
    }

    auto subscription = make_shared<stop_subscription>();
    subscription->state = state;
    subscription->record = record;
    subscription->registration_next = std::move(subscriptions);
    subscriptions = subscription;
    if (state->add_callback(subscription)) record->notify();
}

} /* namespace detail */

inline detail::stop_registration stop_token::register_callback(
    function<void()> callback) const {
    detail::stop_registration registration;
    if (state_ == nullptr) return registration;
    registration.record_ = make_shared<detail::stop_callback_record>(std::move(callback));
    detail::subscribe_stop_state(state_, registration.record_, registration.subscriptions_);
    return registration;
}

struct stop_env {
    stop_token token_;

    explicit stop_env(stop_token token) noexcept : token_(std::move(token)) {}

    stop_env(stop_token local, stop_token inherited)
        : token_(stop_token::combine(local, inherited)) {}

    stop_token get_stop_token() const noexcept { return token_; }
};

namespace detail {

struct get_env_fn {
    template<class R>
        requires requires(get_env_fn cpo, const R& receiver) { tag_invoke(cpo, receiver); }
    auto operator()(const R& receiver) const noexcept(noexcept(tag_invoke(*this, receiver))) {
        return tag_invoke(*this, receiver);
    }

    template<class R>
        requires(!requires(get_env_fn cpo, const R& receiver) { tag_invoke(cpo, receiver); } &&
                 requires(const R& receiver) { receiver.get_env(); })
    auto operator()(const R& receiver) const noexcept(noexcept(receiver.get_env())) {
        return receiver.get_env();
    }

    template<class R>
        requires(!requires(get_env_fn cpo, const R& receiver) { tag_invoke(cpo, receiver); } &&
                 !requires(const R& receiver) { receiver.get_env(); })
    detail::empty_env operator()(const R&) const noexcept { return {}; }
};

struct get_stop_token_fn {
    template<class Env>
        requires requires(get_stop_token_fn cpo, const Env& env) { tag_invoke(cpo, env); }
    auto operator()(const Env& env) const noexcept(noexcept(tag_invoke(*this, env))) {
        return tag_invoke(*this, env);
    }

    template<class Env>
        requires(!requires(get_stop_token_fn cpo, const Env& env) { tag_invoke(cpo, env); } &&
                 requires(const Env& env) { env.get_stop_token(); })
    auto operator()(const Env& env) const noexcept(noexcept(env.get_stop_token())) {
        return env.get_stop_token();
    }

    template<class Env>
        requires(!requires(get_stop_token_fn cpo, const Env& env) { tag_invoke(cpo, env); } &&
                 !requires(const Env& env) { env.get_stop_token(); })
    stop_token operator()(const Env&) const noexcept { return {}; }
};

} /* namespace detail */

inline constexpr detail::get_env_fn get_env{};
inline constexpr detail::get_stop_token_fn get_stop_token{};

namespace detail {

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

    auto get_env() const noexcept(noexcept(execution::get_env(receiver))) {
        return execution::get_env(receiver);
    }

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

struct run_loop_error {
    enum class reason : unsigned char { queue_full } cause;
};

namespace detail {

template<class R>
struct run_loop_completion {
    mutex completion_mutex{};
    bool completed = false;
    R receiver;

    explicit run_loop_completion(R value) : receiver(std::move(value)) {}

    void complete_value() {
        optional<R> delivery;
        {
            lock_guard<mutex> lock(completion_mutex);
            if (completed) return;
            completed = true;
            delivery.emplace(std::move(receiver));
        }
        execution::set_value(std::move(*delivery));
    }

    void complete_stopped() {
        optional<R> delivery;
        {
            lock_guard<mutex> lock(completion_mutex);
            if (completed) return;
            completed = true;
            delivery.emplace(std::move(receiver));
        }
        execution::set_stopped(std::move(*delivery));
    }

    void complete_error(run_loop_error error) {
        optional<R> delivery;
        {
            lock_guard<mutex> lock(completion_mutex);
            if (completed) return;
            completed = true;
            delivery.emplace(std::move(receiver));
        }
        execution::set_error(std::move(*delivery), error);
    }
};

} /* namespace detail */

class run_loop {
public:
    static constexpr size_t queue_capacity = 256;

    struct task {
        function<void()> complete;
        function<void()> cancel;
        function<void()> fail;
        stop_token token;
    };

    class scheduler {
    public:
        constexpr explicit scheduler(run_loop* loop) noexcept : loop_(loop) {}

        /* A single shared receiver state selects exactly one terminal path. */
        template<class R>
        struct operation {
            R receiver;
            run_loop* loop;

            void start() noexcept {
                const auto token = execution::get_stop_token(execution::get_env(receiver));
                auto completion = make_shared<detail::run_loop_completion<R>>(
                    std::move(receiver));
                loop->enqueue(task{
                    [completion] {
                        completion->complete_value();
                    },
                    [completion] {
                        completion->complete_stopped();
                    },
                    [completion] {
                        completion->complete_error(
                            run_loop_error{run_loop_error::reason::queue_full});
                    }, token});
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

    run_loop() : queue_(new task[queue_capacity]) {}
    run_loop(const run_loop&) = delete;
    run_loop& operator=(const run_loop&) = delete;
    ~run_loop() {
        request_stop();
        (void)pthread_cond_destroy(&worker_condition_);
        (void)pthread_mutex_destroy(&worker_wait_mutex_);
    }

    scheduler get_scheduler() noexcept { return scheduler(this); }

    /* Closes admission and completes every queued task as stopped. Tasks that
     * have already been removed by a worker observe the same closed flag. */
    void request_stop() noexcept {
        {
            lock_guard<mutex> lock(queue_mutex_);
            stop_requested_ = true;
        }
        notify_workers(true);
        for (;;) {
            task next;
            {
                lock_guard<mutex> lock(queue_mutex_);
                if (queue_size_ == 0) break;
                next = std::move(queue_[queue_head_]);
                queue_[queue_head_] = task{};
                queue_head_ = (queue_head_ + 1) % queue_capacity;
                --queue_size_;
            }
            next.cancel();
        }
    }

    bool stop_requested() const {
        bool closed;
        {
            lock_guard<mutex> lock(queue_mutex_);
            closed = stop_requested_;
        }
        return closed || external_stop_requested();
    }

    /* Bind before publishing the loop to workers. A bound external predicate
     * is checked when work is consumed; call request_stop() to wake idle workers. */
    void bind_stop(function<bool()> predicate) { external_stop_ = std::move(predicate); }

    /* Any number of workers may drain the bounded queue concurrently. */
    void run() {
        for (;;) {
            task next;
            {
                lock_guard<mutex> lock(queue_mutex_);
                if (queue_size_ == 0) return;
                next = std::move(queue_[queue_head_]);
                queue_[queue_head_] = task{};
                queue_head_ = (queue_head_ + 1) % queue_capacity;
                --queue_size_;
            }
            if (stop_requested() || next.token.stop_requested()) {
                next.cancel();
            } else {
                next.complete();
            }
        }
    }

    /* Blocks a worker until work arrives or the loop is stopped. Shutdown
     * wakes all workers; each returns after the pending queue has been drained.
     * Join every worker before destroying the loop. */
    void run_worker() {
        lock_worker_wait();
        for (;;) {
            task next;
            bool has_task = false;
            bool should_exit = false;
            {
                lock_guard<mutex> lock(queue_mutex_);
                if (queue_size_ != 0) {
                    next = std::move(queue_[queue_head_]);
                    queue_[queue_head_] = task{};
                    queue_head_ = (queue_head_ + 1) % queue_capacity;
                    --queue_size_;
                    has_task = true;
                } else {
                    should_exit = stop_requested_;
                }
            }
            if (should_exit) {
                unlock_worker_wait();
                return;
            }
            if (!has_task) {
                const int result = pthread_cond_wait(
                    &worker_condition_, &worker_wait_mutex_);
                if (result != 0) {
                    unlock_worker_wait();
                    rin_panic("execution run_loop worker wait failed");
                }
                continue;
            }

            unlock_worker_wait();
            if (stop_requested() || next.token.stop_requested()) {
                next.cancel();
            } else {
                next.complete();
            }
            lock_worker_wait();
        }
    }

private:
    void enqueue(task t) {
        if (stop_requested() || t.token.stop_requested()) {
            t.cancel();
            return;
        }

        bool closed = false;
        bool full = false;
        bool accepted = false;
        {
            lock_guard<mutex> lock(queue_mutex_);
            if (stop_requested_ || t.token.stop_requested()) {
                closed = true;
            } else if (queue_size_ == queue_capacity) {
                full = true;
            } else {
                queue_[queue_tail_] = std::move(t);
                queue_tail_ = (queue_tail_ + 1) % queue_capacity;
                ++queue_size_;
                accepted = true;
            }
        }

        if (closed) t.cancel();
        else if (full) t.fail();
        else if (accepted) notify_workers(false);
    }

    bool external_stop_requested() const {
        return external_stop_ && external_stop_();
    }

    void lock_worker_wait() noexcept {
        if (pthread_mutex_lock(&worker_wait_mutex_) != 0)
            rin_panic("execution run_loop worker mutex lock failed");
    }

    void unlock_worker_wait() noexcept {
        if (pthread_mutex_unlock(&worker_wait_mutex_) != 0)
            rin_panic("execution run_loop worker mutex unlock failed");
    }

    void notify_workers(bool all) noexcept {
        lock_worker_wait();
        const int result = all
            ? pthread_cond_broadcast(&worker_condition_)
            : pthread_cond_signal(&worker_condition_);
        unlock_worker_wait();
        if (result != 0) rin_panic("execution run_loop worker notify failed");
    }

    bool stop_requested_ = false;
    function<bool()> external_stop_{};
    mutable mutex queue_mutex_{};
    pthread_mutex_t worker_wait_mutex_ = PTHREAD_MUTEX_INITIALIZER;
    pthread_cond_t worker_condition_ = PTHREAD_COND_INITIALIZER;
    unique_ptr<task[]> queue_;
    size_t queue_head_ = 0;
    size_t queue_tail_ = 0;
    size_t queue_size_ = 0;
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

template<class R>
struct when_all_error_base {
    virtual ~when_all_error_base() = default;
    virtual void complete(R&& receiver) = 0;
};

template<class R, class E>
struct when_all_error_model final : when_all_error_base<R> {
    E error;

    explicit when_all_error_model(E&& value) : error(std::move(value)) {}

    void complete(R&& receiver) override {
        execution::set_error(std::move(receiver), std::move(error));
    }
};

/* Each child contributes zero, one, or several values. Completion is deferred
 * until every child operation has completed so the parent operation state can
 * safely own all child operation states through terminal delivery. */
template<class R, class... ChildValues>
struct when_all_state {
    stop_token inherited_stop;
    R receiver;
    tuple<when_all_slot<ChildValues>...> slots{};
    stop_source stop{};
    mutex state_mutex{};
    size_t remaining = sizeof...(ChildValues);
    bool stopped = false;
    unique_ptr<when_all_error_base<R>> first_error{};

    explicit when_all_state(R value)
        : inherited_stop(execution::get_stop_token(execution::get_env(value))),
          receiver(std::move(value)) {}

    template<size_t I, class... Vs>
    void complete_value(Vs&&... vs) {
        bool last;
        {
            lock_guard<mutex> lock(state_mutex);
            get<I>(slots).store(std::forward<Vs>(vs)...);
            last = --remaining == 0;
        }
        if (last) finish();
    }

    template<class E>
    void complete_error(E&& e) {
        using error_type = remove_cvref_t<E>;
        auto candidate = make_unique<when_all_error_model<R, error_type>>(
            error_type(std::forward<E>(e)));
        bool last;
        {
            lock_guard<mutex> lock(state_mutex);
            if (!first_error) first_error = std::move(candidate);
            last = --remaining == 0;
        }
        stop.request_stop();
        if (last) finish();
    }

    void complete_stopped() {
        bool last;
        {
            lock_guard<mutex> lock(state_mutex);
            stopped = true;
            last = --remaining == 0;
        }
        stop.request_stop();
        if (last) finish();
    }

    void complete_empty() {
        execution::set_value(std::move(receiver));
    }

    template<size_t I>
    constexpr auto contribution() {
        return get<I>(slots).take();
    }

    template<size_t... I>
    void deliver(index_sequence<I...>) {
        auto args = tuple_cat(contribution<I>()...);
        apply([this](auto&&... xs) {
            execution::set_value(std::move(receiver), std::forward<decltype(xs)>(xs)...);
        }, std::move(args));
    }

private:
    void finish() {
        unique_ptr<when_all_error_base<R>> error;
        bool was_stopped;
        {
            lock_guard<mutex> lock(state_mutex);
            error = std::move(first_error);
            was_stopped = stopped;
        }
        if (error) {
            error->complete(std::move(receiver));
        } else if (was_stopped) {
            execution::set_stopped(std::move(receiver));
        } else {
            deliver(make_index_sequence<sizeof...(ChildValues)>());
        }
    }
};

template<class State, size_t I>
struct when_all_child_receiver {
    std::shared_ptr<State> state;
    stop_token token;

    explicit when_all_child_receiver(std::shared_ptr<State> value)
        : state(std::move(value)),
          token(stop_token::combine(stop_token{state->stop}, state->inherited_stop)) {}

    stop_env get_env() const noexcept { return stop_env{token}; }

    template<class... Vs>
    void set_value(Vs&&... vs) && {
        auto keep = state;
        keep->template complete_value<I>(std::forward<Vs>(vs)...);
    }

    template<class E>
    void set_error(E&& e) && {
        auto keep = state;
        keep->complete_error(std::forward<E>(e));
    }

    void set_stopped() && {
        auto keep = state;
        keep->complete_stopped();
    }
};

struct when_all_child_op_base {
    virtual ~when_all_child_op_base() = default;
    virtual void start() = 0;
};

template<class Op>
struct when_all_child_op_model final : when_all_child_op_base {
    Op operation;

    template<class Factory>
    explicit when_all_child_op_model(Factory&& make) : operation(make()) {}

    void start() override {
        execution::start(operation);
    }
};

template<class S, class R>
unique_ptr<when_all_child_op_base> connect_when_all_child(S&& sender, R&& receiver) {
    auto connect_operation = [&]() {
        return execution::connect(std::forward<S>(sender), std::forward<R>(receiver));
    };
    using operation_type = decltype(connect_operation());
    return make_unique<when_all_child_op_model<operation_type>>(connect_operation);
}

template<class State, class Children, class Sequence>
struct when_all_child_ops;

template<class State, class... Senders, size_t... I>
struct when_all_child_ops<State, tuple<Senders...>, index_sequence<I...>> {
    template<size_t>
    using child_op_slot = unique_ptr<when_all_child_op_base>;

    using type = tuple<child_op_slot<I>...>;

    static type connect(tuple<Senders...>& children,
                        const shared_ptr<State>& state) {
        return type{connect_when_all_child(
            get<I>(children), when_all_child_receiver<State, I>{state})...};
    }

    static void start(type& operations) {
        (get<I>(operations)->start(), ...);
    }
};

} /* namespace detail */

/* when_all: completes after all child operations finish, carrying all value
 * arguments unless any child completes with an error or stop. */
template<class... Senders>
struct when_all_sender {
    using sync_value_type = typename detail::value_shape_of<detail::when_all_values_t<Senders...>>::type;

    tuple<Senders...> children;

    template<class R>
    struct operation {
        using state_type = detail::when_all_state<R, typename Senders::sync_value_type...>;
        using children_type = tuple<Senders...>;
        using child_ops_builder = detail::when_all_child_ops<
            state_type, children_type, make_index_sequence<sizeof...(Senders)>>;

        shared_ptr<state_type> state;
        typename child_ops_builder::type child_operations;
        detail::operation_pin pin_{};

        operation(R receiver, children_type children)
            : state(make_shared<state_type>(std::move(receiver))),
              child_operations(child_ops_builder::connect(children, state)) {}

        void start() noexcept {
            if constexpr (sizeof...(Senders) == 0) {
                state->complete_empty();
            } else {
                child_ops_builder::start(child_operations);
            }
        }
    };

    template<class R>
    operation<remove_cvref_t<R>> connect(R&& r) const {
        return operation<remove_cvref_t<R>>(std::forward<R>(r), children);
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
    atomic<unsigned> lifecycle{0u};

    static constexpr unsigned starting = 1u;
    static constexpr unsigned completed = 2u;

    void start() {
        lifecycle.fetch_or(starting, memory_order_acq_rel);
        op->start();
        const unsigned previous = lifecycle.fetch_and(~starting, memory_order_acq_rel);
        if ((previous & completed) != 0u) op.reset();
    }

    void complete() {
        const unsigned previous = lifecycle.fetch_or(completed, memory_order_acq_rel);
        if ((previous & starting) == 0u) op.reset();
    }
};

/* Forwards completions and releases the box at completion, which breaks the
 * box-to-operation-to-receiver cycle once the inner sender has completed. */
template<class R>
struct owned_receiver {
    R receiver;
    shared_ptr<owned_op_box> box;

    auto get_env() const noexcept(noexcept(execution::get_env(receiver))) {
        return execution::get_env(receiver);
    }

    template<class... Vs>
    constexpr void set_value(Vs&&... vs) && {
        auto keep = std::move(box);
        execution::set_value(std::move(receiver), std::forward<Vs>(vs)...);
        keep->complete();
    }

    template<class E>
    constexpr void set_error(E&& e) && {
        auto keep = std::move(box);
        execution::set_error(std::move(receiver), std::forward<E>(e));
        keep->complete();
    }

    constexpr void set_stopped() && {
        auto keep = std::move(box);
        execution::set_stopped(std::move(receiver));
        keep->complete();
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
    box->start();
}

} /* namespace detail */

/* ------------------------------------------------------------------ */
/* let_value                                                           */
/* ------------------------------------------------------------------ */

namespace detail {

/* The sender returned by the callback is connected and started from inside
 * set_value.  Its operation is heap-owned until a value, error, or stopped
 * completion releases that ownership. */
template<class F, class R>
struct let_value_receiver {
    R receiver;
    F function;

    auto get_env() const noexcept(noexcept(execution::get_env(receiver))) {
        return execution::get_env(receiver);
    }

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

    auto get_env() const noexcept(noexcept(execution::get_env(receiver))) {
        return execution::get_env(receiver);
    }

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

    auto get_env() const noexcept(noexcept(execution::get_env(receiver))) {
        return execution::get_env(receiver);
    }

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

    auto get_env() const noexcept(noexcept(execution::get_env(receiver))) {
        return execution::get_env(receiver);
    }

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

template<class R>
struct stop_when_state {
    mutex completion_mutex{};
    bool completed = false;
    R receiver;
    stop_source local_stop{};

    explicit stop_when_state(R value) : receiver(std::move(value)) {}

    void complete_stopped() {
        local_stop.request_stop();
        optional<R> delivery;
        {
            lock_guard<mutex> lock(completion_mutex);
            if (completed) return;
            completed = true;
            delivery.emplace(std::move(receiver));
        }
        execution::set_stopped(std::move(*delivery));
    }

    template<class... Vs>
    void complete_value(Vs&&... vs) {
        optional<R> delivery;
        {
            lock_guard<mutex> lock(completion_mutex);
            if (completed) return;
            completed = true;
            delivery.emplace(std::move(receiver));
        }
        execution::set_value(std::move(*delivery), std::forward<Vs>(vs)...);
    }

    template<class E>
    void complete_error(E&& e) {
        optional<R> delivery;
        {
            lock_guard<mutex> lock(completion_mutex);
            if (completed) return;
            completed = true;
            delivery.emplace(std::move(receiver));
        }
        execution::set_error(std::move(*delivery), std::forward<E>(e));
    }

    bool is_completed() {
        lock_guard<mutex> lock(completion_mutex);
        return completed;
    }
};

template<class R>
struct stop_when_receiver {
    shared_ptr<stop_when_state<R>> state;
    stop_token inherited;

    stop_env get_env() const {
        return stop_env{stop_token{state->local_stop}, inherited};
    }

    template<class... Vs>
    void set_value(Vs&&... vs) && {
        auto keep = state;
        keep->complete_value(std::forward<Vs>(vs)...);
    }

    template<class E>
    void set_error(E&& e) && {
        auto keep = state;
        keep->complete_error(std::forward<E>(e));
    }

    void set_stopped() && {
        auto keep = state;
        keep->complete_stopped();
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
        detail::stop_registration cancellation;

        void start() noexcept {
            auto state = make_shared<detail::stop_when_state<R>>(std::move(receiver));
            if (token.stop_requested()) {
                state->complete_stopped();
                return;
            }
            cancellation = token.register_callback([state] {
                state->complete_stopped();
            });
            cancellation.activate();
            if (!state->is_completed()) {
                detail::start_owned(std::move(sender),
                                    detail::stop_when_receiver<R>{state, token});
            }
        }
        public:
        detail::operation_pin pin_{};
    };

    template<class R>
    constexpr operation<remove_cvref_t<R>> connect(R&& r) const {
        return operation<remove_cvref_t<R>>{std::forward<R>(r), sender, token, {}};
    }
};

template<class S>
stop_when_sender<remove_cvref_t<S>> stop_when(S&& s, stop_token token) {
    return {std::forward<S>(s), token};
}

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

template<>
struct sender_completions<run_loop::scheduler::sender> {
    using type = completion_signatures<set_value_t(),
                                       set_error_t(run_loop_error),
                                       set_stopped_t()>;
};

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
