#pragma once
// Pure C++17 graph auto-layout engine (no Qt dependencies).
// Uses layered hierarchy placement for directed/inheritance graphs and
// repulsion + spring relaxation to avoid overlaps for MCD/MLD/MCT/MOT diagrams.

#include "geometry.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <queue>
#include <vector>

namespace merise::layout {

struct Node {
    double x = 0.0; // center x
    double y = 0.0; // center y
    double w = 140.0;
    double h = 70.0;
    int groupHint = 0; // optional: 0 = normal, 1 = inheritance parent/hub
};

struct Edge {
    std::size_t a = 0;
    std::size_t b = 0;
    bool directed = false; // true for inheritance (parent -> child) or MCT/MOT flow
};

struct Options {
    double spacingX = 70.0;
    double spacingY = 70.0;
    int iterations = 160;
    bool respectHierarchy = true;
};

inline bool rectsOverlap(const Node& a, const Node& b, double padX, double padY) {
    return std::abs(a.x - b.x) < (a.w + b.w) * 0.5 + padX
        && std::abs(a.y - b.y) < (a.h + b.h) * 0.5 + padY;
}

inline void resolveOverlaps(std::vector<Node>& nodes, double padX, double padY, int passes = 40) {
    const std::size_t n = nodes.size();
    for (int pass = 0; pass < passes; ++pass) {
        bool moved = false;
        for (std::size_t i = 0; i < n; ++i) {
            for (std::size_t j = i + 1; j < n; ++j) {
                double dx = nodes[j].x - nodes[i].x;
                double dy = nodes[j].y - nodes[i].y;
                const double minDx = (nodes[i].w + nodes[j].w) * 0.5 + padX;
                const double minDy = (nodes[i].h + nodes[j].h) * 0.5 + padY;
                if (std::abs(dx) < minDx && std::abs(dy) < minDy) {
                    moved = true;
                    const double ox = minDx - std::abs(dx);
                    const double oy = minDy - std::abs(dy);
                    if (std::abs(dx) < 1e-3 && std::abs(dy) < 1e-3) {
                        dx = 1.0;
                        dy = 0.0;
                    }
                    if (ox < oy) {
                        const double push = (dx >= 0.0 ? ox : -ox) * 0.52;
                        nodes[i].x -= push;
                        nodes[j].x += push;
                    } else {
                        const double push = (dy >= 0.0 ? oy : -oy) * 0.52;
                        nodes[i].y -= push;
                        nodes[j].y += push;
                    }
                }
            }
        }
        if (!moved) break;
    }
}

inline void centerAroundOrigin(std::vector<Node>& nodes) {
    if (nodes.empty()) return;
    double minX = nodes[0].x, maxX = nodes[0].x;
    double minY = nodes[0].y, maxY = nodes[0].y;
    for (const auto& nd : nodes) {
        minX = std::min(minX, nd.x - nd.w * 0.5);
        maxX = std::max(maxX, nd.x + nd.w * 0.5);
        minY = std::min(minY, nd.y - nd.h * 0.5);
        maxY = std::max(maxY, nd.y + nd.h * 0.5);
    }
    const double cx = (minX + maxX) * 0.5;
    const double cy = (minY + maxY) * 0.5;
    for (auto& nd : nodes) {
        nd.x -= cx;
        nd.y -= cy;
    }
}

inline std::vector<geom::PointD> computeAutoLayout(std::vector<Node> nodes,
                                                   const std::vector<Edge>& edges,
                                                   const Options& opts = Options{}) {
    const std::size_t n = nodes.size();
    std::vector<geom::PointD> result(n);
    if (n == 0) return result;
    if (n == 1) {
        result[0] = geom::PointD{0.0, 0.0};
        return result;
    }

    // Build adjacency list
    std::vector<std::vector<std::size_t>> adj(n);
    std::vector<int> indeg(n, 0);
    bool hasDirected = false;
    for (const auto& e : edges) {
        if (e.a >= n || e.b >= n || e.a == e.b) continue;
        adj[e.a].push_back(e.b);
        if (!e.directed) {
            adj[e.b].push_back(e.a);
        } else {
            hasDirected = true;
            indeg[e.b]++;
        }
    }

    // Initial placement: layered if directed edges exist, otherwise tidy grid/circle hybrid
    if (opts.respectHierarchy && hasDirected) {
        std::vector<int> layer(n, 0);
        std::queue<std::size_t> q;
        for (std::size_t i = 0; i < n; ++i) {
            if (indeg[i] == 0) q.push(i);
        }
        std::vector<int> visits(n, 0);
        while (!q.empty()) {
            const std::size_t u = q.front();
            q.pop();
            for (const auto& e : edges) {
                if (e.directed && e.a == u && e.b < n && e.b != u) {
                    if (layer[e.b] < layer[u] + 1 && visits[e.b] < static_cast<int>(n)) {
                        layer[e.b] = layer[u] + 1;
                        visits[e.b]++;
                        q.push(e.b);
                    }
                }
            }
        }
        int maxLayer = 0;
        for (int lv : layer) maxLayer = std::max(maxLayer, lv);
        std::vector<std::vector<std::size_t>> buckets(static_cast<std::size_t>(maxLayer + 1));
        for (std::size_t i = 0; i < n; ++i) buckets[static_cast<std::size_t>(layer[i])].push_back(i);

        double curY = 0.0;
        for (const auto& bkt : buckets) {
            if (bkt.empty()) continue;
            double rowH = 0.0;
            double totalW = 0.0;
            for (std::size_t idx : bkt) {
                totalW += nodes[idx].w;
                rowH = std::max(rowH, nodes[idx].h);
            }
            totalW += opts.spacingX * static_cast<double>(bkt.size() - 1);
            double curX = -totalW * 0.5;
            for (std::size_t idx : bkt) {
                nodes[idx].x = curX + nodes[idx].w * 0.5;
                nodes[idx].y = curY + rowH * 0.5;
                curX += nodes[idx].w + opts.spacingX;
            }
            curY += rowH + opts.spacingY;
        }
    } else {
        // Place connected components nicely in a balanced row/grid initial seed
        const std::size_t cols = std::max<std::size_t>(1, static_cast<std::size_t>(std::ceil(std::sqrt(static_cast<double>(n)))));
        double maxW = 140.0, maxH = 80.0;
        for (const auto& nd : nodes) {
            maxW = std::max(maxW, nd.w);
            maxH = std::max(maxH, nd.h);
        }
        const double cellW = maxW + opts.spacingX * 1.1;
        const double cellH = maxH + opts.spacingY * 1.1;
        for (std::size_t i = 0; i < n; ++i) {
            const std::size_t r = i / cols;
            const std::size_t c = i % cols;
            nodes[i].x = static_cast<double>(c) * cellW;
            nodes[i].y = static_cast<double>(r) * cellH;
        }

        // Gentle spring-repulsion iterations to pull connected shapes closer
        std::vector<double> fx(n, 0.0), fy(n, 0.0);
        for (int it = 0; it < opts.iterations; ++it) {
            std::fill(fx.begin(), fx.end(), 0.0);
            std::fill(fy.begin(), fy.end(), 0.0);
            const double temp = 1.0 - static_cast<double>(it) / static_cast<double>(opts.iterations + 1);

            // Repulsion between all pairs
            for (std::size_t i = 0; i < n; ++i) {
                for (std::size_t j = i + 1; j < n; ++j) {
                    double dx = nodes[j].x - nodes[i].x;
                    double dy = nodes[j].y - nodes[i].y;
                    double dist2 = dx * dx + dy * dy;
                    if (dist2 < 1.0) {
                        dx = 1.0 + static_cast<double>((i + j) % 3);
                        dy = 0.5;
                        dist2 = dx * dx + dy * dy;
                    }
                    const double dist = std::sqrt(dist2);
                    const double idealDist = (nodes[i].w + nodes[j].w + nodes[i].h + nodes[j].h) * 0.35 + opts.spacingX;
                    if (dist < idealDist * 1.8) {
                        const double force = ((idealDist * idealDist) / dist2) * 18.0;
                        const double ux = dx / dist;
                        const double uy = dy / dist;
                        fx[i] -= ux * force;
                        fy[i] -= uy * force;
                        fx[j] += ux * force;
                        fy[j] += uy * force;
                    }
                }
            }

            // Attraction along edges
            for (const auto& e : edges) {
                if (e.a >= n || e.b >= n || e.a == e.b) continue;
                const double dx = nodes[e.b].x - nodes[e.a].x;
                const double dy = nodes[e.b].y - nodes[e.a].y;
                const double dist = std::max(1.0, std::sqrt(dx * dx + dy * dy));
                const double target = (nodes[e.a].w + nodes[e.b].w) * 0.5 + opts.spacingX * 1.15;
                const double force = (dist - target) * 0.08;
                const double ux = dx / dist;
                const double uy = dy / dist;
                fx[e.a] += ux * force;
                fy[e.a] += uy * force;
                fx[e.b] -= ux * force;
                fy[e.b] -= uy * force;
            }

            const double maxStep = 28.0 * temp + 2.0;
            for (std::size_t i = 0; i < n; ++i) {
                const double mag = std::sqrt(fx[i] * fx[i] + fy[i] * fy[i]);
                if (mag > 0.01) {
                    const double step = std::min(mag, maxStep);
                    nodes[i].x += (fx[i] / mag) * step;
                    nodes[i].y += (fy[i] / mag) * step;
                }
            }
        }
    }

    // Guaranteed overlap removal & origin centering
    resolveOverlaps(nodes, opts.spacingX * 0.65, opts.spacingY * 0.65, 60);
    centerAroundOrigin(nodes);

    for (std::size_t i = 0; i < n; ++i) {
        result[i] = geom::PointD{nodes[i].x, nodes[i].y};
    }
    return result;
}

} // namespace merise::layout
