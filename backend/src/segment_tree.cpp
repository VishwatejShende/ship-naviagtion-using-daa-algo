#include "segment_tree.h"
#include <algorithm>

SegmentTree::SegmentTree(const std::vector<float>& values) {
    n = values.size();
    if (n == 0) return;
    tree.resize(4 * n);
    build(values, 1, 0, n - 1);
}

void SegmentTree::build(const std::vector<float>& values, int v, int tl, int tr) {
    if (tl == tr) {
        tree[v] = values[tl];
    } else {
        int tm = (tl + tr) / 2;
        build(values, v * 2, tl, tm);
        build(values, v * 2 + 1, tm + 1, tr);
        tree[v] = std::max(tree[v * 2], tree[v * 2 + 1]);
    }
}

float SegmentTree::query(int start, int end) {
    if (n == 0 || start > end) return 0.0f;
    return query(1, 0, n - 1, start, end);
}

float SegmentTree::query(int v, int tl, int tr, int l, int r) {
    if (l > r) {
        return -1.0f; // Negative infinity for max query
    }
    if (l == tl && r == tr) {
        return tree[v];
    }
    int tm = (tl + tr) / 2;
    float left_max = query(v * 2, tl, tm, l, std::min(r, tm));
    float right_max = query(v * 2 + 1, tm + 1, tr, std::max(l, tm + 1), r);
    return std::max(left_max, right_max);
}
