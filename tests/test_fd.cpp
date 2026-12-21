#include "../src/core/fd.h"

#include <cassert>
#include <iostream>

using namespace merise::fd;

static void testClosureAndKeys()
{
    const auto fds = parseFDText("A -> B\nB -> C\nA, D -> E\n");
    assert(fds.size() == 3);
    const AttrSet cl = closure({"A"}, fds);
    assert(cl.count("A") && cl.count("B") && cl.count("C") && !cl.count("D"));

    const Analysis an = analyze({"A", "B", "C", "D", "E"}, fds);
    assert(an.candidateKeys.size() == 1);
    assert(an.candidateKeys[0] == AttrSet({"A", "D"}));
    assert(!an.is2NF); // A -> B is a partial dependency on candidate key {A, D}
    assert(!an.is3NF);
    assert(!an.isBCNF);
}

static void test3NFButNotBCNF()
{
    // Classic textbook example: {Etudiant, Matiere} -> Prof, Prof -> Matiere
    const auto fds = parseFDText("Etudiant, Matiere -> Prof\nProf -> Matiere\n");
    const Analysis an = analyze({"Etudiant", "Matiere", "Prof"}, fds);
    assert(an.candidateKeys.size() == 2);
    assert(an.is2NF);
    assert(an.is3NF);
    assert(!an.isBCNF);
}

static void testMinimalCover()
{
    std::vector<std::string> errs;
    const auto fds = parseFDText(
        "A -> B, C\n"
        "B -> C\n"
        "A, B -> C\n"
        "A -> C\n", &errs);
    assert(errs.empty());
    const auto min = computeMinimalCover(fds);
    // Should reduce to A -> B and B -> C
    assert(min.size() == 2);
}

static void testBCNFRelation()
{
    const auto fds = parseFDText("id_client -> nom, email\nemail -> id_client\n");
    const Analysis an = analyze({"id_client", "nom", "email"}, fds);
    assert(an.isBCNF);
    assert(an.is3NF);
    assert(an.is2NF);
    assert(an.violations.empty());
    assert(an.candidateKeys.size() == 2);
}

static void testParseErrors()
{
    std::vector<std::string> errs;
    const auto fds = parseFDText("bad line without arrow\nA -> \n", &errs);
    assert(fds.empty());
    assert(errs.size() == 2);
}

int main()
{
    testClosureAndKeys();
    test3NFButNotBCNF();
    testMinimalCover();
    testBCNFRelation();
    testParseErrors();
    std::cout << "test_fd: ALL PASSED\n";
    return 0;
}
