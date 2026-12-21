#pragma once
// Analyseur de dépendances fonctionnelles (DF) et formes normales (C++17 pur, sans Qt).
// Calcule : fermeture transitive X+, clés candidates minimales, couverture minimale,
// et vérifie 1FN / 2FN / 3FN / BCNF avec explications pédagogiques en français.

#include <algorithm>
#include <cctype>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace merise::fd {

using AttrSet = std::set<std::string>;

struct FD {
    AttrSet lhs;
    AttrSet rhs;
};

struct Violation {
    std::string normalForm; // "2FN", "3FN", "BCNF"
    FD fd;
    std::string explanation;
};

struct Analysis {
    AttrSet allAttrs;
    std::vector<FD> fds;
    std::vector<FD> minimalCover;
    std::vector<AttrSet> candidateKeys;
    std::set<std::string> primeAttrs;
    bool is2NF = true;
    bool is3NF = true;
    bool isBCNF = true;
    std::vector<Violation> violations;
    std::string highestForm = "BCNF";
};

inline std::string trim(const std::string& s) {
    size_t a = 0;
    while (a < s.size() && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
    size_t b = s.size();
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

inline AttrSet parseAttrList(const std::string& csv) {
    AttrSet out;
    std::stringstream ss(csv);
    std::string tok;
    while (std::getline(ss, tok, ',')) {
        const std::string t = trim(tok);
        if (!t.empty()) out.insert(t);
    }
    return out;
}

inline std::string formatSet(const AttrSet& s) {
    std::string out;
    for (const auto& a : s) {
        if (!out.empty()) out += ", ";
        out += a;
    }
    return out;
}

inline std::string formatFD(const FD& f) {
    return formatSet(f.lhs) + " -> " + formatSet(f.rhs);
}

// Parse multiline text: one FD per line, e.g. "id_client -> nom, email"
inline std::vector<FD> parseFDText(const std::string& text, std::vector<std::string>* errors = nullptr) {
    std::vector<FD> out;
    std::stringstream ss(text);
    std::string line;
    int lineNo = 0;
    while (std::getline(ss, line)) {
        ++lineNo;
        const std::string clean = trim(line);
        if (clean.empty() || clean.rfind("#", 0) == 0 || clean.rfind("//", 0) == 0) continue;

        size_t pos = clean.find("->");
        size_t sepLen = 2;
        if (pos == std::string::npos) { pos = clean.find("=>"); sepLen = 2; }
        if (pos == std::string::npos) { pos = clean.find("\xe2\x86\x92"); sepLen = 3; } // UTF-8 →

        if (pos == std::string::npos) {
            if (errors) errors->push_back("Ligne " + std::to_string(lineNo) + " : flèche « -> » manquante (« " + clean + " »).");
            continue;
        }
        AttrSet lhs = parseAttrList(clean.substr(0, pos));
        AttrSet rhs = parseAttrList(clean.substr(pos + sepLen));
        if (lhs.empty() || rhs.empty()) {
            if (errors) errors->push_back("Ligne " + std::to_string(lineNo) + " : partie gauche ou droite vide.");
            continue;
        }
        out.push_back({lhs, rhs});
    }
    return out;
}

inline bool isSubset(const AttrSet& sub, const AttrSet& sup) {
    return std::includes(sup.begin(), sup.end(), sub.begin(), sub.end());
}

inline AttrSet closure(const AttrSet& seed, const std::vector<FD>& fds) {
    AttrSet cl = seed;
    bool changed = true;
    while (changed) {
        changed = false;
        for (const auto& f : fds) {
            if (isSubset(f.lhs, cl)) {
                for (const auto& a : f.rhs) {
                    if (cl.insert(a).second) changed = true;
                }
            }
        }
    }
    return cl;
}

inline std::vector<FD> computeMinimalCover(const std::vector<FD>& input) {
    // 1. Singleton RHS
    std::vector<FD> cover;
    for (const auto& f : input) {
        for (const auto& r : f.rhs) {
            if (!f.lhs.count(r)) {
                cover.push_back({f.lhs, {r}});
            }
        }
    }
    // 2. Remove redundant attributes from LHS
    for (auto& f : cover) {
        if (f.lhs.size() <= 1) continue;
        std::vector<std::string> lhsVec(f.lhs.begin(), f.lhs.end());
        for (const auto& a : lhsVec) {
            if (f.lhs.size() <= 1) break;
            AttrSet reduced = f.lhs;
            reduced.erase(a);
            const AttrSet cl = closure(reduced, cover);
            if (isSubset(f.rhs, cl)) {
                f.lhs = reduced;
            }
        }
    }
    // 3. Deduplicate
    std::vector<FD> unique;
    for (const auto& f : cover) {
        bool dup = false;
        for (const auto& u : unique) {
            if (u.lhs == f.lhs && u.rhs == f.rhs) { dup = true; break; }
        }
        if (!dup) unique.push_back(f);
    }
    // 4. Remove redundant FDs
    std::vector<FD> result = unique;
    for (size_t i = 0; i < result.size();) {
        std::vector<FD> without;
        for (size_t j = 0; j < result.size(); ++j) {
            if (j != i) without.push_back(result[j]);
        }
        const AttrSet cl = closure(result[i].lhs, without);
        if (isSubset(result[i].rhs, cl)) {
            result.erase(result.begin() + static_cast<long>(i));
        } else {
            ++i;
        }
    }
    return result;
}

inline std::vector<AttrSet> findCandidateKeys(const AttrSet& allAttrs, const std::vector<FD>& fds) {
    if (allAttrs.empty()) return {};

    // Classify attributes: must-be-in-key (never on RHS) and middle (on both or LHS only)
    AttrSet rhsAll;
    AttrSet lhsAll;
    for (const auto& f : fds) {
        for (const auto& a : f.lhs) lhsAll.insert(a);
        for (const auto& a : f.rhs) rhsAll.insert(a);
    }
    AttrSet baseKey;
    std::vector<std::string> candidates;
    for (const auto& a : allAttrs) {
        if (!rhsAll.count(a)) baseKey.insert(a);
        else if (lhsAll.count(a)) candidates.push_back(a);
    }

    if (isSubset(allAttrs, closure(baseKey, fds))) {
        return {baseKey};
    }

    // BFS by subset size for guaranteed minimal keys (capped for safety on huge schemas)
    std::vector<AttrSet> keys;
    const size_t maxExtra = std::min<size_t>(candidates.size(), 10);
    for (size_t k = 1; k <= maxExtra; ++k) {
        std::vector<bool> mask(candidates.size(), false);
        std::fill(mask.begin(), mask.begin() + static_cast<long>(k), true);
        do {
            AttrSet test = baseKey;
            for (size_t i = 0; i < candidates.size(); ++i) {
                if (mask[i]) test.insert(candidates[i]);
            }
            bool hasSubKey = false;
            for (const auto& ex : keys) {
                if (isSubset(ex, test)) { hasSubKey = true; break; }
            }
            if (hasSubKey) continue;
            if (isSubset(allAttrs, closure(test, fds))) {
                keys.push_back(test);
            }
        } while (std::prev_permutation(mask.begin(), mask.end()));
    }
    if (keys.empty()) keys.push_back(allAttrs);
    return keys;
}

inline Analysis analyze(const AttrSet& declaredAttrs, const std::vector<FD>& fds) {
    Analysis res;
    res.allAttrs = declaredAttrs;
    for (const auto& f : fds) {
        for (const auto& a : f.lhs) res.allAttrs.insert(a);
        for (const auto& a : f.rhs) res.allAttrs.insert(a);
    }
    res.fds = fds;
    res.minimalCover = computeMinimalCover(fds);
    res.candidateKeys = findCandidateKeys(res.allAttrs, res.minimalCover);
    for (const auto& k : res.candidateKeys) {
        for (const auto& a : k) res.primeAttrs.insert(a);
    }

    auto isSuperKey = [&](const AttrSet& x) {
        for (const auto& k : res.candidateKeys) {
            if (isSubset(k, x)) return true;
        }
        return false;
    };
    auto isProperSubsetOfAnyKey = [&](const AttrSet& x) {
        for (const auto& k : res.candidateKeys) {
            if (x.size() < k.size() && isSubset(x, k)) return true;
        }
        return false;
    };

    for (const auto& f : res.minimalCover) {
        const std::string rhsAttr = *f.rhs.begin();
        const bool rhsPrime = res.primeAttrs.count(rhsAttr) > 0;
        const bool lhsSuper = isSuperKey(f.lhs);

        if (!lhsSuper) {
            res.isBCNF = false;
            if (!rhsPrime) {
                if (isProperSubsetOfAnyKey(f.lhs)) {
                    res.is2NF = false;
                    res.is3NF = false;
                    res.violations.push_back({
                        "2FN", f,
                        "Dépendance partielle : « " + rhsAttr + " » dépend d'une partie seulement de la clé candidate ("
                            + formatSet(f.lhs) + ")."
                    });
                } else {
                    res.is3NF = false;
                    res.violations.push_back({
                        "3FN", f,
                        "Dépendance transitive : « " + rhsAttr + " » dépend d'attribut(s) non-clé ("
                            + formatSet(f.lhs) + ")."
                    });
                }
            } else {
                res.violations.push_back({
                    "BCNF", f,
                    "Le déterminant (" + formatSet(f.lhs) + ") n'est pas une super-clé (violation BCNF, mais tolérée en 3FN car « "
                        + rhsAttr + " » appartient à une clé candidate)."
                });
            }
        }
    }

    if (res.isBCNF) res.highestForm = "BCNF (et 3FN/2FN/1FN)";
    else if (res.is3NF) res.highestForm = "3FN (non BCNF)";
    else if (res.is2NF) res.highestForm = "2FN (non 3FN)";
    else res.highestForm = "1FN (non 2FN)";

    return res;
}

} // namespace merise::fd
