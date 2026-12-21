#include "../src/core/geometry.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

using namespace merise::geom;

static bool approx(double a, double b, double eps = 1e-4) {
    return std::abs(a - b) < eps;
}

int main() {
    // 1. Snapping value & point
    assert(approx(snapValue(29.0, 20), 20.0));
    assert(approx(snapValue(31.0, 20), 40.0));
    assert(approx(snapValue(-11.0, 20), -20.0));
    assert(approx(snapValue(17.5, 0), 17.5));

    // 2. TopLeft snapping keeps odd half-width edges ON grid lines
    const SizeD oddSize{130.0, 50.0}; // half = 65, 25
    const PointD pTL = snapCenterForRect(PointD{5.0, 7.0}, oddSize, 20, SnapTarget::TopLeft);
    // left = 5 - 65 = -60 -> snaps to -60 -> cx = 5; top = 7 - 25 = -18 -> snaps to -20 -> cy = 5
    assert(approx(pTL.x - oddSize.w * 0.5, -60.0));
    assert(approx(pTL.y - oddSize.h * 0.5, -20.0));
    assert(std::fmod(std::abs(pTL.x - oddSize.w * 0.5), 20.0) < 1e-4);
    assert(std::fmod(std::abs(pTL.y - oddSize.h * 0.5), 20.0) < 1e-4);

    // Center snapping
    const PointD pC = snapCenterForRect(PointD{12.0, 28.0}, oddSize, 20, SnapTarget::Center);
    assert(approx(pC.x, 20.0));
    assert(approx(pC.y, 20.0));

    // 3. Alignment modes
    const std::vector<RectD> rects = {
        RectD{10.0, 20.0, 100.0, 40.0},  // cx=60, cy=40, right=110, bottom=60
        RectD{50.0, 100.0, 140.0, 60.0}, // cx=120, cy=130, right=190, bottom=160
        RectD{30.0, 0.0, 60.0, 20.0}     // cx=60, cy=10, right=90, bottom=20
    };
    auto leftA = computeAlignedCenters(rects, AlignMode::Left);
    assert(approx(leftA[0].x - 50.0, 10.0));
    assert(approx(leftA[1].x - 70.0, 10.0));
    assert(approx(leftA[2].x - 30.0, 10.0));

    auto rightA = computeAlignedCenters(rects, AlignMode::Right);
    assert(approx(rightA[0].x + 50.0, 190.0));
    assert(approx(rightA[1].x + 70.0, 190.0));
    assert(approx(rightA[2].x + 30.0, 190.0));

    auto topA = computeAlignedCenters(rects, AlignMode::Top);
    assert(approx(topA[0].y - 20.0, 0.0));
    assert(approx(topA[1].y - 30.0, 0.0));
    assert(approx(topA[2].y - 10.0, 0.0));

    auto botA = computeAlignedCenters(rects, AlignMode::Bottom);
    assert(approx(botA[0].y + 20.0, 160.0));
    assert(approx(botA[1].y + 30.0, 160.0));
    assert(approx(botA[2].y + 10.0, 160.0));

    auto chA = computeAlignedCenters(rects, AlignMode::CenterH);
    assert(approx(chA[0].x, 80.0));
    assert(approx(chA[1].x, 80.0));
    assert(approx(chA[2].x, 80.0));

    auto cvA = computeAlignedCenters(rects, AlignMode::CenterV);
    assert(approx(cvA[0].y, 60.0));
    assert(approx(cvA[1].y, 60.0));
    assert(approx(cvA[2].y, 60.0));

    // 4. Distribution H & V
    const std::vector<RectD> distRects = {
        RectD{0.0, 0.0, 40.0, 20.0},   // right=40
        RectD{60.0, 0.0, 40.0, 20.0},  // moved to create equal gap
        RectD{200.0, 0.0, 40.0, 20.0}  // right=240, total span=240, sumW=120, gap=60
    };
    auto dh = computeDistributedCenters(distRects, DistributeMode::Horizontal);
    assert(approx(dh[0].x, 20.0));
    assert(approx(dh[1].x, 120.0)); // left=100, right=140 -> gaps 60 and 60
    assert(approx(dh[2].x, 220.0));

    const std::vector<RectD> distV = {
        RectD{0.0, 0.0, 40.0, 20.0},
        RectD{0.0, 30.0, 40.0, 20.0},
        RectD{0.0, 100.0, 40.0, 20.0} // span=120, sumH=60, gap=30
    };
    auto dv = computeDistributedCenters(distV, DistributeMode::Vertical);
    assert(approx(dv[0].y, 10.0));
    assert(approx(dv[1].y, 60.0)); // top=50, bottom=70 -> gaps 30 and 30
    assert(approx(dv[2].y, 110.0));

    // 5. Match size
    auto mw = computeMatchedSizes(rects, MatchSizeMode::Width);
    assert(approx(mw[0].w, 140.0) && approx(mw[0].h, 40.0));
    auto mh = computeMatchedSizes(rects, MatchSizeMode::Height);
    assert(approx(mh[2].w, 60.0) && approx(mh[2].h, 60.0));
    auto mb = computeMatchedSizes(rects, MatchSizeMode::Both);
    assert(approx(mb[2].w, 140.0) && approx(mb[2].h, 60.0));

    // 6. Smart alignment guides
    const RectD moving{98.0, 103.0, 100.0, 40.0}; // left=98 (2px from 100), centerY=123 (2px from 125 vs top 3px from 100)
    const std::vector<RectD> others = {
        RectD{100.0, 100.0, 80.0, 50.0} // left=100, centerY=125
    };
    auto g = computeAlignmentGuides(moving, others, 6.0);
    assert(g.guides.size() == 2);
    assert(approx(g.snappedCenter.x - 50.0, 100.0)); // left edge snapped to 100
    assert(approx(g.snappedCenter.y, 125.0));        // closer centerY snapped to 125

    // Top-edge snap when top is closest
    auto gTop = computeAlignmentGuides(RectD{300.0, 101.0, 100.0, 40.0}, others, 6.0);
    assert(gTop.guides.size() == 1 && !gTop.guides[0].vertical);
    assert(approx(gTop.snappedCenter.y - 20.0, 100.0));

    // Out of tolerance -> no guides
    auto gFar = computeAlignmentGuides(RectD{300.0, 300.0, 50.0, 50.0}, others, 6.0);
    assert(gFar.guides.empty());

    std::cout << "test_geometry: ALL PASSED" << std::endl;
    return 0;
}
