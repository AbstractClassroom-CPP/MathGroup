#pragma once

#include <concepts>
#include <cstddef>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <ostream>

#include <mathgroup/group.hpp>

namespace mathgroup {

// Direct sum element: ordered pair (a,b) with component-wise equality.
// The value() is an index into the DirectSum group's element array.
// NOTE: The actual index is assigned by DirectSum::builder when materializing all pairs.

template <GroupElement L, GroupElement R>
struct direct_sum_element {
    using left_type = L;
    using right_type = R;

    std::size_t idx{};
    L left;
    R right;

    [[nodiscard]] std::size_t value() const { return idx; }

    [[nodiscard]] bool equals(const direct_sum_element& other) const {
        return left.equals(other.left) && right.equals(other.right);
    }

    friend bool operator==(const direct_sum_element& a, const direct_sum_element& b) {
        return (a.left == b.left) && (a.right == b.right);
    }

    friend bool operator!=(const direct_sum_element& a, const direct_sum_element& b) { return !(a == b); }

    friend std::ostream& operator<<(std::ostream& os, const direct_sum_element& e) {
        return os << "(" << e.left << ", " << e.right << ")";
    }
};

// A DirectSum is itself a group with elements being all ordered pairs from G x H.
// Operation is component-wise: (g1,h1) * (g2,h2) = (g1*g2, h1*h2)

template <GroupElement L, GroupElement R>
using DirectSum = group<direct_sum_element<L, R>>;

namespace detail {

template <GroupElement E>
struct element_index_lookup {
    // Build a mapping from the E.value() to its contiguous index in [0, order)
    // Requires that group uses values 0..order-1 (true for our group implementation).
    static std::size_t index_of(const group<E>& g, const E& e) {
        const auto v = static_cast<std::size_t>(e.value());
        if (v >= g.order()) throw std::out_of_range("element value out of range");
        return v;
    }
};

} // namespace detail

// Build direct sum group from two groups.
// The result order is |G| * |H|.

template <GroupElement L, GroupElement R>
[[nodiscard]] DirectSum<L, R> directSum(const group<L>& g, const group<R>& h) {
    using Elem = direct_sum_element<L, R>;
    typename DirectSum<L, R>::builder b;

    const std::size_t n = g.order();
    const std::size_t m = h.order();
    if (n == 0 || m == 0) {
        throw std::invalid_argument("directSum: component groups must have positive order");
    }

    const std::size_t order = n * m;
    b.setOrder(order);

    auto pair_index = [m](std::size_t gi, std::size_t hi) { return gi * m + hi; };

    // Add all elements (gi,hi) in lexicographic order.
    for (std::size_t gi = 0; gi < n; ++gi) {
        for (std::size_t hi = 0; hi < m; ++hi) {
            const std::size_t idx = pair_index(gi, hi);
            b.addElement(Elem{idx, g.element(static_cast<typename group<L>::value_type>(gi)),
                              h.element(static_cast<typename group<R>::value_type>(hi))});
        }
    }

    // Build operation table using component-wise operation.
    for (std::size_t a = 0; a < n; ++a) {
        for (std::size_t bgi = 0; bgi < n; ++bgi) {
            const auto gl = g.operate(static_cast<typename group<L>::value_type>(a),
                                      static_cast<typename group<L>::value_type>(bgi));
            const std::size_t go = static_cast<std::size_t>(gl.value());

            for (std::size_t c = 0; c < m; ++c) {
                for (std::size_t dhi = 0; dhi < m; ++dhi) {
                    const auto hr = h.operate(static_cast<typename group<R>::value_type>(c),
                                              static_cast<typename group<R>::value_type>(dhi));
                    const std::size_t ho = static_cast<std::size_t>(hr.value());

                    const std::size_t left_idx = pair_index(a, c);
                    const std::size_t right_idx = pair_index(bgi, dhi);
                    const std::size_t res_idx = pair_index(go, ho);
                    b.setOperation(left_idx, right_idx, res_idx);
                }
            }
        }
    }

    return b.build();
}

// "Anytime two groups have + operation it should result in a direct sum"
// Provide operator+ for two group types.

template <GroupElement L, GroupElement R>
[[nodiscard]] DirectSum<L, R> operator+(const group<L>& g, const group<R>& h) {
    return directSum(g, h);
}

} // namespace mathgroup

