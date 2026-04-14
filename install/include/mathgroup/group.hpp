#pragma once

#include <functional>
#include <optional>
#include <stdexcept>
#include <utility>

namespace mathgroup {

// A minimal runtime representation of a group (G, op).
// - This is NOT intended to be maximally efficient; it's a small utility type.
// - The client supplies the binary operation and (optionally) identity/inverse.

template <class T>
class group {
public:
    using value_type = T;
    using op_type = std::function<T(const T&, const T&)>;
    using inv_type = std::function<T(const T&)>;
    using eq_type = std::function<bool(const T&, const T&)>;

    explicit group(op_type op,
                   eq_type eq = std::equal_to<T>{},
                   std::optional<T> identity = std::nullopt,
                   inv_type inv = nullptr)
        : op_(std::move(op)), eq_(std::move(eq)), identity_(std::move(identity)), inv_(std::move(inv)) {
        if (!op_) {
            throw std::invalid_argument("group operation must be provided");
        }
    }

    [[nodiscard]] T op(const T& a, const T& b) const { return op_(a, b); }
    [[nodiscard]] bool eq(const T& a, const T& b) const { return eq_(a, b); }

    [[nodiscard]] bool has_identity() const { return identity_.has_value(); }
    [[nodiscard]] const T& identity() const {
        if (!identity_) throw std::logic_error("no identity set");
        return *identity_;
    }

    [[nodiscard]] bool has_inverse() const { return static_cast<bool>(inv_); }
    [[nodiscard]] T inverse(const T& a) const {
        if (!inv_) throw std::logic_error("no inverse function set");
        return inv_(a);
    }

private:
    op_type op_;
    eq_type eq_;
    std::optional<T> identity_;
    inv_type inv_;
};

} // namespace mathgroup


