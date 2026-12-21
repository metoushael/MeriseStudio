#pragma once
// Paquet d'exercice enseignant (.mex.json) et calcul des statistiques d'un DiagramScene
// pour l'évaluation automatique dans le module Apprendre.

#include "../canvas/diagram.h"
#include "../core/learning.h"
#include "../core/merise.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSet>

namespace merise {

struct ExercisePackage {
    learn::Exercise exercise;
    QJsonObject referenceDiagram; // optional embedded .merise v3 JSON
    std::vector<learn::QuizQuestion> extraQuiz;

    QJsonObject toJson() const
    {
        QJsonObject o;
        o[QStringLiteral("format")] = QStringLiteral("MeriseStudioExercise");
        o[QStringLiteral("version")] = 1;
        o[QStringLiteral("id")] = QString::fromStdString(exercise.id);
        o[QStringLiteral("title")] = QString::fromStdString(exercise.title);
        o[QStringLiteral("difficulty")] = QString::fromStdString(exercise.difficulty);
        o[QStringLiteral("statement")] = QString::fromStdString(exercise.statement);

        QJsonArray hintsArr;
        for (const auto& h : exercise.hints) hintsArr.append(QString::fromStdString(h));
        o[QStringLiteral("hints")] = hintsArr;

        QJsonArray entArr;
        for (const auto& e : exercise.expectedEntities) entArr.append(QString::fromStdString(e));
        o[QStringLiteral("expectedEntities")] = entArr;

        o[QStringLiteral("minAssociations")] = exercise.minAssociations;
        o[QStringLiteral("requireReflexive")] = exercise.requireReflexive;
        o[QStringLiteral("requireTernary")] = exercise.requireTernary;
        o[QStringLiteral("requireInheritance")] = exercise.requireInheritance;
        o[QStringLiteral("requireRelativeId")] = exercise.requireRelativeId;
        if (!referenceDiagram.isEmpty()) o[QStringLiteral("referenceDiagram")] = referenceDiagram;

        if (!extraQuiz.empty()) {
            QJsonArray qArr;
            for (const auto& q : extraQuiz) {
                QJsonObject qo;
                qo[QStringLiteral("prompt")] = QString::fromStdString(q.prompt);
                QJsonArray ch;
                for (const auto& c : q.choices) ch.append(QString::fromStdString(c));
                qo[QStringLiteral("choices")] = ch;
                qo[QStringLiteral("correctIndex")] = q.correctIndex;
                qo[QStringLiteral("explanation")] = QString::fromStdString(q.explanation);
                qArr.append(qo);
            }
            o[QStringLiteral("extraQuiz")] = qArr;
        }
        return o;
    }

    static ExercisePackage fromJson(const QJsonObject& o, bool* ok = nullptr)
    {
        ExercisePackage pkg;
        if (ok) *ok = false;
        if (o.value(QStringLiteral("title")).toString().trimmed().isEmpty()) return pkg;

        pkg.exercise.id = o.value(QStringLiteral("id")).toString(QStringLiteral("custom")).toStdString();
        pkg.exercise.title = o.value(QStringLiteral("title")).toString().toStdString();
        pkg.exercise.difficulty = o.value(QStringLiteral("difficulty")).toString(QStringLiteral("Intermédiaire")).toStdString();
        pkg.exercise.statement = o.value(QStringLiteral("statement")).toString().toStdString();

        for (const auto& v : o.value(QStringLiteral("hints")).toArray()) {
            const QString s = v.toString().trimmed();
            if (!s.isEmpty()) pkg.exercise.hints.push_back(s.toStdString());
        }
        for (const auto& v : o.value(QStringLiteral("expectedEntities")).toArray()) {
            const QString s = v.toString().trimmed();
            if (!s.isEmpty()) pkg.exercise.expectedEntities.push_back(s.toStdString());
        }
        pkg.exercise.minAssociations = qMax(0, o.value(QStringLiteral("minAssociations")).toInt(1));
        pkg.exercise.requireReflexive = o.value(QStringLiteral("requireReflexive")).toBool(false);
        pkg.exercise.requireTernary = o.value(QStringLiteral("requireTernary")).toBool(false);
        pkg.exercise.requireInheritance = o.value(QStringLiteral("requireInheritance")).toBool(false);
        pkg.exercise.requireRelativeId = o.value(QStringLiteral("requireRelativeId")).toBool(false);
        pkg.referenceDiagram = o.value(QStringLiteral("referenceDiagram")).toObject();

        for (const auto& v : o.value(QStringLiteral("extraQuiz")).toArray()) {
            const QJsonObject qo = v.toObject();
            learn::QuizQuestion q;
            q.prompt = qo.value(QStringLiteral("prompt")).toString().toStdString();
            for (const auto& cv : qo.value(QStringLiteral("choices")).toArray()) {
                q.choices.push_back(cv.toString().toStdString());
            }
            q.correctIndex = qo.value(QStringLiteral("correctIndex")).toInt(0);
            q.explanation = qo.value(QStringLiteral("explanation")).toString().toStdString();
            if (!q.prompt.empty() && q.choices.size() >= 2) pkg.extraQuiz.push_back(q);
        }

        if (ok) *ok = true;
        return pkg;
    }

    bool saveToFile(const QString& path) const
    {
        QSaveFile f(path);
        if (!f.open(QIODevice::WriteOnly)) return false;
        f.write(QJsonDocument(toJson()).toJson(QJsonDocument::Indented));
        return f.commit();
    }

    static ExercisePackage loadFromFile(const QString& path, bool* ok = nullptr)
    {
        if (ok) *ok = false;
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly)) return {};
        QJsonParseError err{};
        const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
        if (err.error != QJsonParseError::NoError || !doc.isObject()) return {};
        return fromJson(doc.object(), ok);
    }
};

inline learn::ModelStats computeModelStats(const DiagramScene* sc)
{
    learn::ModelStats st;
    if (!sc) return st;

    for (ShapeItem* e : shapesOf(sc, Kind::Entity)) {
        st.entityNames.push_back(e->title().trimmed().toStdString());
    }
    const auto assocs = shapesOf(sc, Kind::Association);
    st.associationCount = assocs.size();

    for (ShapeItem* a : assocs) {
        int branchCount = 0;
        QSet<ShapeItem*> distinctEnts;
        for (LinkItem* l : a->links) {
            if (!l) continue;
            ShapeItem* o = other(l, a);
            if (!o || o->kind != Kind::Entity) continue;
            ++branchCount;
            distinctEnts.insert(o);
        }
        if (distinctEnts.size() == 1 && branchCount >= 2) st.hasReflexive = true;
        if (branchCount >= 3) st.hasTernary = true;
    }

    st.hasInheritance = !shapesOf(sc, Kind::Inheritance).isEmpty();
    for (LinkItem* l : sc->allLinks()) {
        if (l && (l->relative || l->style == LinkStyle::Relative)) {
            st.hasRelativeId = true;
            break;
        }
    }

    const Report rep = check(sc);
    st.errorCount = rep.errors.size();
    return st;
}

} // namespace merise
