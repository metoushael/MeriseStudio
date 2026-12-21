#include "../src/core/layout.h"
#include <cassert>
#include <iostream>
#include <vector>

using namespace merise::layout;

static void checkNoOverlaps(const std::vector<Node>& nodes, const std::vector<merise::geom::PointD>& pos) {
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        Node a = nodes[i];
        a.x = pos[i].x;
        a.y = pos[i].y;
        for (std::size_t j = i + 1; j < nodes.size(); ++j) {
            Node b = nodes[j];
            b.x = pos[j].x;
            b.y = pos[j].y;
            assert(!rectsOverlap(a, b, 5.0, 5.0));
        }
    }
}

int main() {
    // 1. Overlapping stacked entities get separated cleanly
    std::vector<Node> stacked = {
        {0, 0, 140, 80, 0},
        {0, 0, 140, 80, 0},
        {0, 0, 140, 80, 0},
        {0, 0, 160, 90, 0}
    };
    std::vector<Edge> star = {{0, 1, false}, {0, 2, false}, {0, 3, false}};
    auto res1 = computeAutoLayout(stacked, star);
    assert(res1.size() == 4);
    checkNoOverlaps(stacked, res1);

    // 2. Inheritance hierarchy puts parent above children
    std::vector<Node> hier = {
        {0, 0, 140, 70, 0}, // 0: parent
        {0, 0, 60, 50, 0},  // 1: inheritance triangle
        {0, 0, 140, 70, 0}, // 2: child A
        {0, 0, 140, 70, 0}  // 3: child B
    };
    std::vector<Edge> hierEdges = {
        {0, 1, true},
        {1, 2, true},
        {1, 3, true}
    };
    auto res2 = computeAutoLayout(hier, hierEdges);
    checkNoOverlaps(hier, res2);
    assert(res2[0].y < res2[1].y);
    assert(res2[1].y < res2[2].y);
    assert(res2[1].y < res2[3].y);

    // 3. Single node centers at origin
    auto res3 = computeAutoLayout({{42, -99, 140, 70, 0}}, {});
    assert(res3.size() == 1 && res3[0].x == 0.0 && res3[0].y == 0.0);

    std::cout << "test_layout: ALL PASSED" << std::endl;
    return 0;
}
