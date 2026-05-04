#pragma once
#include <vector>
#include <algorithm>

class SegmentTree {
public:
    SegmentTree(const std::vector<float>& values);
    float query(int start, int end); // e.g., find max danger in a path segment

private:
    std::vector<float> tree;
    int n;
    void build(const std::vector<float>& values, int v, int tl, int tr);
    float query(int v, int tl, int tr, int l, int r);
};
