#include "../src/core/learning.h"

#include <cassert>
#include <iostream>

using namespace merise::learn;

int main()
{
    const auto lessons = builtinLessons();
    assert(lessons.size() >= 6);
    for (const auto& l : lessons) {
        assert(!l.title.empty());
        assert(!l.body.empty());
    }

    const auto exos = builtinExercises();
    assert(exos.size() >= 3);

    // Passing evaluation for commerce exercise
    ModelStats good;
    good.entityNames = {"client", "COMMANDE", "Produit"};
    good.associationCount = 2;
    good.errorCount = 0;
    const EvaluationResult ok = evaluateExercise(exos[0], good);
    assert(ok.percent() == 100);
    assert(ok.missingItems.empty());

    // Incomplete evaluation
    ModelStats bad;
    bad.entityNames = {"CLIENT"};
    bad.associationCount = 0;
    bad.errorCount = 1;
    const EvaluationResult ko = evaluateExercise(exos[0], bad);
    assert(ko.percent() < 50);
    assert(!ko.missingItems.empty());

    // Quiz checks
    const auto quiz = builtinQuiz();
    assert(quiz.size() >= 10);
    for (const auto& q : quiz) {
        assert(!q.prompt.empty());
        assert(q.choices.size() == 4);
        assert(q.correctIndex >= 0 && q.correctIndex < int(q.choices.size()));
        assert(!q.explanation.empty());
    }

    // Glossary & Tutorial
    assert(builtinGlossary().size() >= 15);
    assert(builtinTutorial().size() == 6);

    std::cout << "test_learning: ALL PASSED\n";
    return 0;
}
