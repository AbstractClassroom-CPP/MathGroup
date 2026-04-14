#pragma once

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <functional>
#include <limits>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>
#include <ostream>

namespace mathgroup {

// GroupElement concept: any element type E must provide a value() accessor.
// The value is used as the key within the group implementation.
template <class E>
concept GroupElement = requires(const E& e) {
    { e.value() };
    { e.equals(e) } -> std::convertible_to<bool>;
    { e == e } -> std::convertible_to<bool>;
    { e != e } -> std::convertible_to<bool>;
};

template <GroupElement E>
inline std::ostream& operator<<(std::ostream& os, const E& e) {
    return os << e.value();
}

template <GroupElement E>
class group {
public:
    using element_type = E;
    using value_type = typename std::remove_cvref<decltype(std::declval<const E&>().value())>::type;

    class builder {
    public:
        builder& setOrder(std::size_t order) {
            order_ = order;
            return *this;
        }

        // Add/replace an element object.
        // Requirement: element.value() must be a valid index in [0, order).
        builder& addElement(E element) {
            if (!order_ || *order_ == 0) {
                throw std::invalid_argument("setOrder(...) must be called before addElement(...)");
            }
            const auto idx = static_cast<std::size_t>(element.value());
            if (idx >= *order_) {
                throw std::invalid_argument("element.value() must be in [0, order)");
            }
            ensure_elements();

            // Enforce that no two elements in the group are equal.
            // (Skip the slot we are about to fill/replace.)
            for (std::size_t i = 0; i < *order_; ++i) {
                if (i == idx) continue;
                if (!(*elements_)[i].has_value()) continue;
                const auto& existing = *(*elements_)[i];
                if (element == existing || element.equals(existing)) {
                    throw std::invalid_argument("cannot add element: a different element already equals it");
                }
            }

            (*elements_)[idx] = std::move(element);
            return *this;
        }

        // Define a single entry in the operation (Cayley) table.
        // This corresponds to: result = leftOperand * rightOperand
        builder& setOperation(const value_type& leftOperand,
                              const value_type& rightOperand,
                              value_type result) {
            ensure_table();
            const auto li = as_index(leftOperand);
            const auto ri = as_index(rightOperand);
            const auto res = as_index(result);
            (*table_)[li][ri] = static_cast<value_type>(res);
            return *this;
        }

        // Convenience: construct the group. After build(), returned group is immutable.
        [[nodiscard]] group build() const {
            if (!order_ || *order_ == 0) {
                throw std::invalid_argument("group order must be set to a positive value");
            }

            if (!elements_) {
                throw std::invalid_argument("elements must be provided via addElement(...)");
            }
            if (elements_->size() != *order_) {
                throw std::invalid_argument("elements array must have size == order");
            }
            for (std::size_t i = 0; i < *order_; ++i) {
                if (!(*elements_)[i].has_value()) {
                    throw std::invalid_argument("all elements [0..order) must be provided via addElement(...)");
                }
                const auto vi = static_cast<std::size_t>((*elements_)[i]->value());
                if (vi != i) {
                    throw std::invalid_argument("element.value() must equal its index in the elements array");
                }
            }

            if (!table_) {
                throw std::invalid_argument("operation table must be provided via setOperation");
            }

            if (table_->size() != *order_) {
                throw std::invalid_argument("operation table must have order() rows");
            }
            for (const auto& row : *table_) {
                if (row.size() != *order_) {
                    throw std::invalid_argument("operation table must be order() x order()");
                }
            }

            // Ensure all table values are valid indices.
            for (const auto& row : *table_) {
                for (const auto& v : row) {
                    const auto idx = as_index(v);
                    (void)idx;
                }
            }

            // Determine identity element index e, if it exists: e*x=x and x*e=x for all x.
            std::optional<std::size_t> identity_idx;
            for (std::size_t e = 0; e < *order_; ++e) {
                bool ok = true;
                for (std::size_t x = 0; x < *order_; ++x) {
                    if (as_index((*table_)[e][x]) != x || as_index((*table_)[x][e]) != x) {
                        ok = false;
                        break;
                    }
                }
                if (ok) {
                    identity_idx = e;
                    break;
                }
            }
            if (!identity_idx) {
                throw std::invalid_argument("no identity element found in operation table");
            }

            // Verify associativity: (a*b)*c == a*(b*c) for all a,b,c.
            for (std::size_t a = 0; a < *order_; ++a) {
                for (std::size_t b = 0; b < *order_; ++b) {
                    for (std::size_t c = 0; c < *order_; ++c) {
                        const auto left = as_index((*table_)[as_index((*table_)[a][b])][c]);
                        const auto right = as_index((*table_)[a][as_index((*table_)[b][c])]);
                        if (left != right) {
                            throw std::invalid_argument("operation is not associative");
                        }
                    }
                }
            }

            // Determine inverse for every element: for each a, find b such that a*b=e and b*a=e.
            std::vector<std::size_t> inverse_index(*order_);
            for (std::size_t a = 0; a < *order_; ++a) {
                std::optional<std::size_t> inv;
                for (std::size_t b = 0; b < *order_; ++b) {
                    const bool right_ok = as_index((*table_)[a][b]) == *identity_idx;
                    const bool left_ok = as_index((*table_)[b][a]) == *identity_idx;
                    if (right_ok && left_ok) {
                        inv = b;
                        break;
                    }
                }
                if (!inv) {
                    throw std::invalid_argument("not every element has an inverse");
                }
                inverse_index[a] = *inv;
            }

            // Materialize elements vector.
            std::vector<E> elems;
            elems.reserve(*order_);
            for (const auto& opt : *elements_) {
                elems.push_back(*opt);
            }

            return group(*order_, std::move(elems), *identity_idx, std::move(inverse_index), *table_);
        }

    private:
        void ensure_elements() {
            if (!elements_) {
                elements_.emplace(*order_);
            }
            if (elements_->size() != *order_) {
                throw std::invalid_argument("elements array must have size == order");
            }
        }

        void ensure_table() {
            if (!order_ || *order_ == 0) {
                throw std::invalid_argument("setOrder(...) must be called before setOperation(...)");
            }
            if (!table_) {
                table_.emplace(*order_, std::vector<value_type>(*order_));
            }
        }

        std::size_t as_index(const value_type& v) const {
            static_assert(std::is_integral_v<value_type>,
                          "For the current group implementation, element.value() must be an integral index type");
            const auto idx = static_cast<std::size_t>(v);
            if (!order_ || idx >= *order_) {
                throw std::invalid_argument("value must be a valid index in [0, order)");
            }
            return idx;
        }

        std::optional<std::size_t> order_;
        std::optional<std::vector<std::optional<E>>> elements_;
        std::optional<std::vector<std::vector<value_type>>> table_;
    };

    group() = delete;

    [[nodiscard]] std::size_t order() const noexcept { return order_; }

    // Returns the order of the element at elementIndex, i.e. the smallest k>0 such that a^k = e.
    // Throws if elementIndex is out of range.
    [[nodiscard]] std::size_t elementOrder(std::size_t elementIndex) const {
        if (elementIndex >= order_) {
            throw std::out_of_range("elementIndex out of range");
        }

        std::size_t power = elementIndex;
        for (std::size_t k = 1; k <= order_; ++k) {
            if (power == identity_index_) {
                return k;
            }
            power = as_index(table_[power][elementIndex]);
        }
        // In a valid finite group, this must be found by k <= |G|.
        throw std::logic_error("elementOrder: failed to find order within group size");
    }

    [[nodiscard]] const E& identity() const {
        return elements_.at(identity_index_);
    }

    [[nodiscard]] const E& element(const value_type& v) const {
        return elements_.at(as_index(v));
    }

    [[nodiscard]] const E& operate(const value_type& leftOperand, const value_type& rightOperand) const {
        const auto i = as_index(leftOperand);
        const auto j = as_index(rightOperand);
        return element(table_[i][j]);
    }

    // Operation on indices (internal / for structural algorithms)
    [[nodiscard]] std::size_t operateIndex(std::size_t leftIndex, std::size_t rightIndex) const {
        if (leftIndex >= order_ || rightIndex >= order_) {
            throw std::out_of_range("operateIndex: index out of range");
        }
        return as_index(table_[leftIndex][rightIndex]);
    }

    [[nodiscard]] const E& operate(const E& leftOperand, const E& rightOperand) const {
        return operate(leftOperand.value(), rightOperand.value());
    }

    [[nodiscard]] const E& inverse(const value_type& v) const {
        const auto i = as_index(v);
        return elements_.at(inverse_index_.at(i));
    }

    [[nodiscard]] const E& inverse(const E& element) const { return inverse(element.value()); }

    [[nodiscard]] std::size_t identityIndex() const noexcept { return identity_index_; }

    // Returns an isomorphism mapping from *this to other if one exists.
    // The mapping is a vector f where f[i] is the index in `other` corresponding to index i in `*this`.
    // If no isomorphism exists, returns std::nullopt.
    template <GroupElement OtherE>
    [[nodiscard]] std::optional<std::vector<std::size_t>> isIsomorphic(const group<OtherE>& other) const {
        const std::size_t n = order();
        if (n != other.order()) return std::nullopt;
        if (n == 0) return std::vector<std::size_t>{};

        const auto e1 = identityIndex();
        const auto e2 = other.identityIndex();

        std::vector<std::size_t> ord1(n), ord2(n);
        for (std::size_t i = 0; i < n; ++i) {
            ord1[i] = elementOrder(i);
            ord2[i] = other.elementOrder(i);
        }

        std::vector<std::vector<std::size_t>> candidates(n);
        for (std::size_t i = 0; i < n; ++i) {
            if (i == e1) {
                candidates[i] = {e2};
                continue;
            }
            for (std::size_t j = 0; j < n; ++j) {
                if (j == e2) continue;
                if (ord1[i] == ord2[j]) candidates[i].push_back(j);
            }
            if (candidates[i].empty()) return std::nullopt;
        }

        std::vector<std::size_t> vars;
        vars.reserve(n);
        for (std::size_t i = 0; i < n; ++i) vars.push_back(i);
        std::sort(vars.begin(), vars.end(), [&](std::size_t a, std::size_t b) {
            return candidates[a].size() < candidates[b].size();
        });

        std::vector<std::optional<std::size_t>> f(n);
        std::vector<bool> used(n, false);
        f[e1] = e2;
        used[e2] = true;

        auto consistent_partial = [&](std::size_t a, std::size_t b) -> bool {
            if (!f[a] || !f[b]) return true;
            const std::size_t ab = operateIndex(a, b);
            if (!f[ab]) return true;
            const std::size_t lhs = other.operateIndex(*f[a], *f[b]);
            return lhs == *f[ab];
        };

        std::function<bool(std::size_t)> dfs = [&](std::size_t k) -> bool {
            if (k == vars.size()) {
                for (std::size_t a = 0; a < n; ++a) {
                    for (std::size_t b = 0; b < n; ++b) {
                        const std::size_t ab = operateIndex(a, b);
                        if (other.operateIndex(*f[a], *f[b]) != *f[ab]) return false;
                    }
                }
                return true;
            }

            const std::size_t x = vars[k];
            if (f[x]) return dfs(k + 1);

            for (const auto y : candidates[x]) {
                if (used[y]) continue;
                f[x] = y;
                used[y] = true;

                bool ok = true;
                for (std::size_t a = 0; a < n && ok; ++a) {
                    ok = consistent_partial(x, a) && consistent_partial(a, x);
                }

                if (ok && dfs(k + 1)) return true;

                used[y] = false;
                f[x].reset();
            }
            return false;
        };

        if (!dfs(0)) return std::nullopt;

        std::vector<std::size_t> mapping(n);
        for (std::size_t i = 0; i < n; ++i) {
            mapping[i] = *f[i];
        }
        return mapping;
    }

private:
    group(std::size_t order,
          std::vector<E> elements,
          std::size_t identity_index,
          std::vector<std::size_t> inverse_index,
          std::vector<std::vector<value_type>> table)
        : order_(order),
          elements_(std::move(elements)),
          identity_index_(identity_index),
          inverse_index_(std::move(inverse_index)),
          table_(std::move(table)) {}

    [[nodiscard]] std::size_t as_index(const value_type& v) const {
        static_assert(std::is_integral_v<value_type>,
                      "For the current group implementation, element.value() must be an integral index type");
        const auto idx = static_cast<std::size_t>(v);
        if (idx >= order_) {
            throw std::out_of_range("value must be a valid index in [0, order)");
        }
        return idx;
    }

    std::size_t order_;
    std::vector<E> elements_;
    std::size_t identity_index_;
    std::vector<std::size_t> inverse_index_;
    std::vector<std::vector<value_type>> table_;
};

// Free function wrapper.
template <GroupElement A, GroupElement B>
[[nodiscard]] std::optional<std::vector<std::size_t>> isIsomorphic(const group<A>& g1, const group<B>& g2) {
    return g1.isIsomorphic(g2);
}

template <GroupElement A, GroupElement B>
[[nodiscard]] bool operator==(const group<A>& g1, const group<B>& g2) {
    return static_cast<bool>(g1.isIsomorphic(g2));
}

template <GroupElement A, GroupElement B>
[[nodiscard]] bool operator!=(const group<A>& g1, const group<B>& g2) {
    return !(g1 == g2);
}

} // namespace mathgroup

