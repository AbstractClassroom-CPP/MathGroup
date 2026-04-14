#include <gtest/gtest.h>

#include <mathgroup/direct_sum.hpp>
#include <mathgroup/group.hpp>

namespace {
struct Z3 {
    int v;
    int value() const { return v; }
    bool equals(const Z3& other) const { return v == other.v; }
};

inline bool operator==(const Z3& a, const Z3& b) { return a.v == b.v; }
inline bool operator!=(const Z3& a, const Z3& b) { return !(a == b); }

mathgroup::group<Z3> make_Z3_add() {
    mathgroup::group<Z3>::builder b;
    b.setOrder(3).addElement(Z3{0}).addElement(Z3{1}).addElement(Z3{2});
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            b.setOperation(i, j, (i + j) % 3);
        }
    }
    return b.build();
}
} // namespace

TEST(Group, OrderOperationIdentityInverseWork) {
    const auto g = make_Z3_add();
    EXPECT_EQ(g.order(), 3u);
    EXPECT_EQ(g.identity().value(), 0);
    EXPECT_EQ(g.operate(1, 2).value(), 0);
    EXPECT_EQ(g.inverse(1).value(), 2);
}

TEST(Group, MissingIdentityThrowsOnBuild) {
    mathgroup::group<Z3>::builder b;
    // Construct an operation table with no identity element.
    // For this table: 0*0=1, 0*1=1, 1*0=1, 1*1=1, so neither 0 nor 1 is an identity.
    b.setOrder(2).addElement(Z3{0}).addElement(Z3{1});
    b.setOperation(0, 0, 1);
    b.setOperation(0, 1, 1);
    b.setOperation(1, 0, 1);
    b.setOperation(1, 1, 1);
    EXPECT_THROW((void)b.build(), std::invalid_argument);
}

TEST(Group, MissingOperationTableThrowsOnBuild) {
    mathgroup::group<Z3>::builder b;
    b.setOrder(1).addElement(Z3{0});
    EXPECT_THROW((void)b.build(), std::invalid_argument);
}

namespace {
struct Z2 {
    int v;
    int value() const { return v; }
    bool equals(const Z2& other) const { return v == other.v; }
};
inline bool operator==(const Z2& a, const Z2& b) { return a.v == b.v; }
inline bool operator!=(const Z2& a, const Z2& b) { return !(a == b); }

mathgroup::group<Z2> make_Z2_add() {
    mathgroup::group<Z2>::builder b;
    b.setOrder(2).addElement(Z2{0}).addElement(Z2{1});
    for (int i = 0; i < 2; ++i) {
        for (int j = 0; j < 2; ++j) {
            b.setOperation(i, j, (i + j) % 2);
        }
    }
    return b.build();
}
} // namespace

TEST(DirectSum, Z2PlusZ3ProducesComponentwiseGroup) {
    const auto z2 = make_Z2_add();
    const auto z3 = make_Z3_add();

    const auto ds = z2 + z3;
    EXPECT_EQ(ds.order(), 6u);

    // Identity should be (0,0)
    EXPECT_EQ(ds.identity().left.value(), 0);
    EXPECT_EQ(ds.identity().right.value(), 0);

    // (1,2) + (1,2) = (0,1)
    const auto& a = ds.element(1 * 3 + 2);
    const auto& b = ds.element(1 * 3 + 2);
    const auto& c = ds.operate(a, b);
    EXPECT_EQ(c.left.value(), 0);
    EXPECT_EQ(c.right.value(), 1);

    // inverse of (1,2) is (1,1) in Z2xZ3 under addition
    const auto& inv = ds.inverse(a);
    EXPECT_EQ(inv.left.value(), 1);
    EXPECT_EQ(inv.right.value(), 1);
}

TEST(DirectSum, DirectSumPlusRegularGroup) {
    const auto z2 = make_Z2_add();
    const auto z3 = make_Z3_add();

    const auto ds = z2 + z3;      // Z2 x Z3
    const auto ds2 = ds + z3;     // (Z2 x Z3) x Z3
    EXPECT_EQ(ds2.order(), 18u);

    // Identity should be ((0,0),0)
    const auto& e = ds2.identity();
    EXPECT_EQ(e.left.left.value(), 0);
    EXPECT_EQ(e.left.right.value(), 0);
    EXPECT_EQ(e.right.value(), 0);

    // Pick x = ((1,2), 1). Its inverse should be ((1,1), 2).
    const auto& x = ds2.element( ( (1u * 3u + 2u) * 3u ) + 1u );
    const auto& invx = ds2.inverse(x);
    EXPECT_EQ(invx.left.left.value(), 1);
    EXPECT_EQ(invx.left.right.value(), 1);
    EXPECT_EQ(invx.right.value(), 2);
}

TEST(DirectSum, DirectSumOfDirectSums) {
    const auto z2 = make_Z2_add();
    const auto z3 = make_Z3_add();

    const auto ds = z2 + z3;      // order 6
    const auto dsds = ds + ds;    // order 36
    EXPECT_EQ(dsds.order(), 36u);

    // Identity should be ((0,0),(0,0))
    const auto& e = dsds.identity();
    EXPECT_EQ(e.left.left.value(), 0);
    EXPECT_EQ(e.left.right.value(), 0);
    EXPECT_EQ(e.right.left.value(), 0);
    EXPECT_EQ(e.right.right.value(), 0);

    // Element ((1,2),(1,2)) has inverse ((1,1),(1,1))
    const auto& x = dsds.element((1u * 3u + 2u) * 6u + (1u * 3u + 2u));
    const auto& invx = dsds.inverse(x);
    EXPECT_EQ(invx.left.left.value(), 1);
    EXPECT_EQ(invx.left.right.value(), 1);
    EXPECT_EQ(invx.right.left.value(), 1);
    EXPECT_EQ(invx.right.right.value(), 1);
}

namespace {
struct Z3Alt {
    int v;
    int value() const { return v; }
    bool equals(const Z3Alt& other) const { return v == other.v; }
};
inline bool operator==(const Z3Alt& a, const Z3Alt& b) { return a.v == b.v; }
inline bool operator!=(const Z3Alt& a, const Z3Alt& b) { return !(a == b); }

// Z3 but with a different labeling of indices: 0->0, 1->2, 2->1.
mathgroup::group<Z3Alt> make_Z3_add_relabelled() {
    mathgroup::group<Z3Alt>::builder b;
    b.setOrder(3).addElement(Z3Alt{0}).addElement(Z3Alt{1}).addElement(Z3Alt{2});

    auto label_to_std = [](int x) {
        // in this group, index 1 means "standard 2", and index 2 means "standard 1"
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
            b.setOperation(i, j, std_to_label(res_std));
        }
    }
    return b.build();
}
} // namespace

TEST(Isomorphism, ElementOrderAndIsomorphism) {
    const auto z3 = make_Z3_add();
    EXPECT_EQ(z3.elementOrder(0), 1u);
    EXPECT_EQ(z3.elementOrder(1), 3u);
    EXPECT_EQ(z3.elementOrder(2), 3u);

    const auto z3r = make_Z3_add_relabelled();
    const auto mapping = z3.isIsomorphic(z3r);
    ASSERT_TRUE(mapping.has_value());
    ASSERT_EQ(mapping->size(), z3.order());

    // Identity must map to identity.
    EXPECT_EQ((*mapping)[z3.identityIndex()], z3r.identityIndex());

    // Mapping must preserve operation.
    for (std::size_t a = 0; a < z3.order(); ++a) {
        for (std::size_t b = 0; b < z3.order(); ++b) {
            const auto ab = z3.operateIndex(a, b);
            const auto fab = z3r.operateIndex((*mapping)[a], (*mapping)[b]);
            EXPECT_EQ(fab, (*mapping)[ab]);
        }
    }

    // Free function wrapper.
    EXPECT_TRUE(mathgroup::isIsomorphic(z3, z3r).has_value());
    EXPECT_TRUE(z3 == z3r);
    EXPECT_FALSE(z3 != z3r);
}









