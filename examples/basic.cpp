#include <iostream>
#include <mathgroup/direct_sum.hpp>
#include <mathgroup/group.hpp>

namespace {
// Example: Z_3 under addition.
struct Z3 {
    int v;
    int value() const { return v; }
    bool equals(const Z3& other) const { return v == other.v; }
};

inline bool operator==(const Z3& a, const Z3& b) { return a.v == b.v; }
inline bool operator!=(const Z3& a, const Z3& b) { return !(a == b); }

// A second Z3 element type, just to demonstrate isomorphism across different element types.
struct Z3Alt {
    int v;
    int value() const { return v; }
    bool equals(const Z3Alt& other) const { return v == other.v; }
};

inline bool operator==(const Z3Alt& a, const Z3Alt& b) { return a.v == b.v; }
inline bool operator!=(const Z3Alt& a, const Z3Alt& b) { return !(a == b); }
} // namespace

int main() {
    mathgroup::group<Z3>::builder b;
    b.setOrder(3)
        .addElement(Z3{0})
        .addElement(Z3{1})
        .addElement(Z3{2});

    // Cayley table for addition mod 3
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            b.setOperation(i, j, (i + j) % 3);
        }
    }

    const auto Z_add = b.build();

    // Build an isomorphic copy of Z3 under addition, but with a different labeling of indices:
    // 0 -> 0, 1 -> 2, 2 -> 1.
    mathgroup::group<Z3Alt>::builder b2;
    b2.setOrder(3).addElement(Z3Alt{0}).addElement(Z3Alt{1}).addElement(Z3Alt{2});

    auto label_to_std = [](int x) {
        if (x == 1) return 2;
        if (x == 2) return 1;
        return 0;
    };
    auto std_to_label = [](int x) {
        if (x == 2) return 1;
        if (x == 1) return 2;
        return 0;
    };

    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            const int res_std = (label_to_std(i) + label_to_std(j)) % 3;
            b2.setOperation(i, j, std_to_label(res_std));
        }
    }
    const auto Z_add_relabelled = b2.build();

    int a = 1;
    int c = 2;
    std::cout << a << " + " << c << " (mod 3) = " << Z_add.operate(a, c).value() << "\n";
    std::cout << "inv(" << a << ") = " << Z_add.inverse(a).value() << "\n";
    std::cout << "e = " << Z_add.identity().value() << "\n";

    // Isomorphism: get the actual mapping f: Z_add -> Z_add_relabelled
    // where f[i] is the index in the relabelled group corresponding to i in the original.
    if (const auto mapping = Z_add.isIsomorphic(Z_add_relabelled); mapping) {
        std::cout << "Z3 isomorphic mapping (original -> relabelled):\n";
        for (std::size_t i = 0; i < mapping->size(); ++i) {
            std::cout << "  " << i << " -> " << (*mapping)[i] << "\n";
        }
        std::cout << "operator== (isomorphic): " << ((Z_add == Z_add_relabelled) ? "True":"False") << "\n";
        std::cout << "operator!= (not isomorphic): " << ((Z_add != Z_add_relabelled) ? "True":"False")  << "\n";
    } else {
        std::cout << "Groups are NOT isomorphic (unexpected)\n";
    }

    // Direct sum example: Z3 + Z3
    const auto ds = Z_add + Z_add;
    std::cout << "DirectSum order = " << ds.order() << "\n";
    const auto& p = ds.element(1 * 3 + 2); // (1,2)
    const auto& q = ds.operate(p, p);
    std::cout << "(1,2)+(1,2) = (" << q.left.value() << "," << q.right.value() << ")\n";
    return 0;
}








