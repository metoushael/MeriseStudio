#pragma once
// Pure C++17 geometry helpers for snapping, alignment, distribution, resizing,
// and smart alignment guides. No Qt dependencies so core logic is unit-testable
// anywhere with a standard C++17 compiler.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

namespace merise::geom {

struct PointD {
    double x = 0.0;
    double y = 0.0;

    bool operator==(const PointD& o) const {
        return std::abs(x - o.x) < 1e-6 && std::abs(y - o.y) < 1e-6;
    }
    bool operator!=(const PointD& o) const { return !(*this == o); }
};

struct SizeD {
    double w = 0.0;
    double h = 0.0;
};

struct RectD {
    double x = 0.0; // left
    double y = 0.0; // top
    double w = 0.0;
    double h = 0.0;

    double left() const { return x; }
    double top() const { return y; }
    double right() const { return x + w; }
    double bottom() const { return y + h; }
    double centerX() const { return x + w * 0.5; }
    double centerY() const { return y + h * 0.5; }

    static RectD fromCenter(double cx, double cy, double w, double h) {
        return RectD{cx - w * 0.5, cy - h * 0.5, w, h};
    }
};

enum class SnapTarget {
    TopLeft = 0, // Edges snap cleanly onto grid lines even for odd half-sizes
    Center = 1
};

inline double snapValue(double v, int grid) {
    if (grid <= 0) return v;
    return std::round(v / static_cast<double>(grid)) * static_cast<double>(grid);
}

inline PointD snapPoint(const PointD& p, int grid) {
    return PointD{snapValue(p.x, grid), snapValue(p.y, grid)};
}

// Given a proposed center position and shape size, returns the snapped center position.
inline PointD snapCenterForRect(const PointD& center, const SizeD& size, int grid, SnapTarget target) {
    if (grid <= 0) return center;
    if (target == SnapTarget::Center) {
        return snapPoint(center, grid);
    }
    const double left = center.x - size.w * 0.5;
    const double top = center.y - size.h * 0.5;
    return PointD{
        snapValue(left, grid) + size.w * 0.5,
        snapValue(top, grid) + size.h * 0.5
    };
}

enum class AlignMode {
    Left = 0,
    Right = 1,
    Top = 2,
    Bottom = 3,
    CenterH = 4, // Align horizontal centers onto one vertical axis
    CenterV = 5  // Align vertical centers onto one horizontal axis
};

// Returns new center positions matching the input order.
inline std::vector<PointD> computeAlignedCenters(const std::vector<RectD>& rects, AlignMode mode) {
    std::vector<PointD> out;
    out.reserve(rects.size());
    for (const auto& r : rects) out.push_back(PointD{r.centerX(), r.centerY()});
    if (rects.size() < 2) return out;

    double ref = 0.0;
    switch (mode) {
    case AlignMode::Left:
        ref = std::numeric_limits<double>::infinity();
        for (const auto& r : rects) ref = std::min(ref, r.left());
        for (std::size_t i = 0; i < rects.size(); ++i) out[i].x = ref + rects[i].w * 0.5;
        break;
    case AlignMode::Right:
        ref = -std::numeric_limits<double>::infinity();
        for (const auto& r : rects) ref = std::max(ref, r.right());
        for (std::size_t i = 0; i < rects.size(); ++i) out[i].x = ref - rects[i].w * 0.5;
        break;
    case AlignMode::Top:
        ref = std::numeric_limits<double>::infinity();
        for (const auto& r : rects) ref = std::min(ref, r.top());
        for (std::size_t i = 0; i < rects.size(); ++i) out[i].y = ref + rects[i].h * 0.5;
        break;
    case AlignMode::Bottom:
        ref = -std::numeric_limits<double>::infinity();
        for (const auto& r : rects) ref = std::max(ref, r.bottom());
        for (std::size_t i = 0; i < rects.size(); ++i) out[i].y = ref - rects[i].h * 0.5;
        break;
    case AlignMode::CenterH:
        for (const auto& r : rects) ref += r.centerX();
        ref /= static_cast<double>(rects.size());
        for (std::size_t i = 0; i < rects.size(); ++i) out[i].x = ref;
        break;
    case AlignMode::CenterV:
        for (const auto& r : rects) ref += r.centerY();
        ref /= static_cast<double>(rects.size());
        for (std::size_t i = 0; i < rects.size(); ++i) out[i].y = ref;
        break;
    }
    return out;
}

enum class DistributeMode {
    Horizontal = 0,
    Vertical = 1
};

// Evenly distributes gaps between shapes while keeping the first and last fixed.
// Requires at least 3 shapes. Returns new center positions matching input order.
inline std::vector<PointD> computeDistributedCenters(const std::vector<RectD>& rects, DistributeMode mode) {
    std::vector<PointD> out;
    out.reserve(rects.size());
    for (const auto& r : rects) out.push_back(PointD{r.centerX(), r.centerY()});
    if (rects.size() < 3) return out;

    std::vector<std::size_t> order(rects.size());
    for (std::size_t i = 0; i < rects.size(); ++i) order[i] = i;

    if (mode == DistributeMode::Horizontal) {
        std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
            return rects[a].centerX() < rects[b].centerX();
        });
        const double minLeft = rects[order.front()].left();
        const double maxRight = rects[order.back()].right();
        double totalWidth = 0.0;
        for (std::size_t idx : order) totalWidth += rects[idx].w;
        const double gap = (maxRight - minLeft - totalWidth) / static_cast<double>(order.size() - 1);
        double cursor = minLeft;
        for (std::size_t idx : order) {
            out[idx].x = cursor + rects[idx].w * 0.5;
            cursor += rects[idx].w + gap;
        }
    } else {
        std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
            return rects[a].centerY() < rects[b].centerY();
        });
        const double minTop = rects[order.front()].top();
        const double maxBottom = rects[order.back()].bottom();
        double totalHeight = 0.0;
        for (std::size_t idx : order) totalHeight += rects[idx].h;
        const double gap = (maxBottom - minTop - totalHeight) / static_cast<double>(order.size() - 1);
        double cursor = minTop;
        for (std::size_t idx : order) {
            out[idx].y = cursor + rects[idx].h * 0.5;
            cursor += rects[idx].h + gap;
        }
    }
    return out;
}

enum class MatchSizeMode {
    Width = 0,
    Height = 1,
    Both = 2
};

// Matches selected sizes to the maximum width/height across the selection.
inline std::vector<SizeD> computeMatchedSizes(const std::vector<RectD>& rects, MatchSizeMode mode) {
    std::vector<SizeD> out;
    out.reserve(rects.size());
    for (const auto& r : rects) out.push_back(SizeD{r.w, r.h});
    if (rects.size() < 2) return out;

    double maxW = 0.0, maxH = 0.0;
    for (const auto& r : rects) {
        maxW = std::max(maxW, r.w);
        maxH = std::max(maxH, r.h);
    }
    for (auto& s : out) {
        if (mode == MatchSizeMode::Width || mode == MatchSizeMode::Both) s.w = maxW;
        if (mode == MatchSizeMode::Height || mode == MatchSizeMode::Both) s.h = maxH;
    }
    return out;
}

struct GuideLine {
    bool vertical = false; // true = x == pos, false = y == pos
    double pos = 0.0;
    double start = 0.0;
    double end = 0.0;
};

struct GuideResult {
    PointD snappedCenter;
    std::vector<GuideLine> guides;
};

// Computes smart alignment guides (edges + centers) for a moving rect against others.
inline GuideResult computeAlignmentGuides(const RectD& moving,
                                          const std::vector<RectD>& others,
                                          double tolerance = 6.0) {
    GuideResult res;
    res.snappedCenter = PointD{moving.centerX(), moving.centerY()};
    if (others.empty() || tolerance <= 0.0) return res;

    double bestDx = tolerance + 1.0;
    double bestShiftX = 0.0;
    bool hasX = false;
    GuideLine guideX;

    double bestDy = tolerance + 1.0;
    double bestShiftY = 0.0;
    bool hasY = false;
    GuideLine guideY;

    const double mX[3] = {moving.left(), moving.centerX(), moving.right()};
    const double mY[3] = {moving.top(), moving.centerY(), moving.bottom()};

    for (const auto& o : others) {
        const double oX[3] = {o.left(), o.centerX(), o.right()};
        const double oY[3] = {o.top(), o.centerY(), o.bottom()};

        for (double mx : mX) {
            for (double ox : oX) {
                const double d = std::abs(ox - mx);
                if (d <= tolerance && d < bestDx) {
                    bestDx = d;
                    bestShiftX = ox - mx;
                    hasX = true;
                    guideX = GuideLine{true, ox, std::min(moving.top(), o.top()) - 20.0,
                                       std::max(moving.bottom(), o.bottom()) + 20.0};
                }
            }
        }
        for (double my : mY) {
            for (double oy : oY) {
                const double d = std::abs(oy - my);
                if (d <= tolerance && d < bestDy) {
                    bestDy = d;
                    bestShiftY = oy - my;
                    hasY = true;
                    guideY = GuideLine{false, oy, std::min(moving.left(), o.left()) - 20.0,
                                       std::max(moving.right(), o.right()) + 20.0};
                }
            }
        }
    }

    if (hasX) {
        res.snappedCenter.x += bestShiftX;
        res.guides.push_back(guideX);
    }
    if (hasY) {
        res.snappedCenter.y += bestShiftY;
        res.guides.push_back(guideY);
    }
    return res;
}

} // namespace merise::geom
