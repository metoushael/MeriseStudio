#pragma once

#include "../core/geometry.h"
#include "../core/layout.h"
#include "../core/settings.h"
#include "shapes.h"

#include <QGraphicsLineItem>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QJsonArray>
#include <QJsonObject>
#include <QPointer>
#include <QUndoCommand>
#include <QUndoStack>
#include <QWidget>

namespace merise {

inline constexpr const char* kShapeMimeType = "application/x-merisestudio-shape";
inline constexpr const char* kItemsMimeType = "application/x-merisestudio-items";

struct Layer {
    QString id;
    QString name;
    bool visible = true;
    bool locked = false;
};

class DiagramScene;

class SnapshotCommand : public QUndoCommand
{
public:
    SnapshotCommand(DiagramScene* s, const QString& label, const QJsonObject& before, const QJsonObject& after);
    void undo() override;
    void redo() override;

private:
    DiagramScene* m_scene;
    QJsonObject m_before;
    QJsonObject m_after;
    bool m_first = true;
};

class DiagramScene : public QGraphicsScene
{
    Q_OBJECT
public:
    enum Tool { Pointer = 0, Place = 1, Connect = 2 };
    enum ZOrderMode { BringToFront = 0, BringForward = 1, SendBackward = 2, SendToBack = 3 };
    enum class PdfExportMode { FitOnePage = 0, MultiPage = 1 };

    QUndoStack* undo = nullptr;
    bool exporting = false;
    Tool tool = Pointer;
    Kind placeKind = Kind::Entity;
    bool arrowLinks = false;

    QList<Layer> layers;
    QString activeLayerId = QStringLiteral("default");
    QString sqlScript; // Persisted custom SQL draft (never lost across conversions or saves!)

    explicit DiagramScene(QObject* parent = nullptr);
    ~DiagramScene() override;

    void setTool(Tool t, Kind k = Kind::Entity, bool arrow = false);
    void refreshAppearance();
    QRectF pageRect() const;
    QRectF contentBounds(qreal margin = 24.0) const;
    QPair<int, int> pageGridDimensions(QRectF* outGridRect = nullptr) const;
    void ensureSceneBounds(const QRectF& extraRect = QRectF(), qreal margin = 500.0);
    void fitPageToContent();

    // Shape / link creation helpers
    int nextUid();
    ShapeItem* addShapeAt(Kind k, const QPointF& scenePos, const QString& customText = QString());
    LinkItem* addLink(ShapeItem* a, ShapeItem* b, bool arrow = false,
                      const QString& la = QString(), const QString& lb = QString());
    QList<ShapeItem*> allShapes() const;
    QList<ShapeItem*> selectedShapes() const;
    QList<LinkItem*> selectedLinks() const;
    QList<LinkItem*> allLinks() const;

    // Serialization
    QJsonObject toJson() const;
    void fromJson(const QJsonObject& obj);
    QJsonObject selectionToJson() const;
    void pasteFromJson(const QJsonObject& obj, const QPointF& offset = QPointF(24, 24));
    void wipe();
    void commit(const QString& label, const QJsonObject& before);

    // Editing actions
    void removeSelected();
    void copySelected();
    void cutSelected();
    void paste();
    void duplicateSelected();
    void selectAllItems();
    void groupSelected();
    void ungroupSelected();
    void toggleLockSelected();
    void resetAutoSizeSelected();

    // Layout / Disposition actions
    void alignSelected(geom::AlignMode mode);
    void distributeSelected(geom::DistributeMode mode);
    void matchSizeSelected(geom::MatchSizeMode mode);
    void zOrderSelected(ZOrderMode mode);
    void autoLayout();

    // Layers
    Layer* findLayer(const QString& id);
    const Layer* findLayer(const QString& id) const;
    void ensureDefaultLayer();
    QString addLayer(const QString& name);
    bool removeLayer(const QString& id, bool deleteShapes = false);
    void renameLayer(const QString& id, const QString& newName);
    void setLayerVisible(const QString& id, bool visible);
    void setLayerLocked(const QString& id, bool locked);
    void isolateLayer(const QString& id);
    void showAllLayers();
    void moveSelectedToLayer(const QString& layerId);
    void setActiveLayer(const QString& layerId);
    void applyLayerStates();

    // Property panel helpers
    void applyShapeProperties(ShapeItem* s, const QString& text, const QString& description,
                              const QPointF& pos, const QSizeF& size, bool locked,
                              const QString& layerId, bool recordUndo = true);
    void applyShapeStructuredProperties(ShapeItem* s, const QString& title,
                                        const QList<AttributeDef>& attrs,
                                        const QString& constraintCode,
                                        const QString& description,
                                        const QPointF& pos, const QSizeF& size,
                                        bool locked, const QString& layerId,
                                        bool recordUndo = true);
    void applyLinkProperties(LinkItem* l, const QString& la, const QString& lb, bool arrow,
                             bool recordUndo = true);
    void applyLinkExtendedProperties(LinkItem* l, const QString& la, const QString& lb,
                                     const QString& role, LinkStyle style, bool relative,
                                     bool recordUndo = true);

    // Exports
    bool exportToPng(const QString& path); // Preserves original working PNG export
    bool exportToPdf(const QString& path, PdfExportMode mode = PdfExportMode::FitOnePage); // Single-page fit OR multi-page tiling
    bool exportToSvg(const QString& path); // New vector SVG export

    // Drop preview (used by DiagramView drag & drop)
    void setDropPreview(bool active, Kind kind = Kind::Entity, const QPointF& pos = QPointF());

signals:
    void toolChanged(int tool);
    void statusMessage(const QString& msg);
    void cursorMoved(const QPointF& scenePos);
    void layersChanged();
    void modelChanged();

protected:
    void mousePressEvent(QGraphicsSceneMouseEvent* e) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent* e) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent* e) override;
    void mouseDoubleClickEvent(QGraphicsSceneMouseEvent* e) override;
    void contextMenuEvent(QGraphicsSceneContextMenuEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;
    void drawBackground(QPainter* p, const QRectF& rect) override;
    void drawForeground(QPainter* p, const QRectF& rect) override;

private:
    int m_nextUid = 1;
    bool m_restoring = false;
    bool m_groupSelecting = false;

    // Undo / drag tracking (lazy capture so empty clicks don't serialize the whole graph!)
    bool m_pendingDrag = false;
    bool m_dragRecorded = false;
    QJsonObject m_beforeAction;
    ShapeItem* m_dragLead = nullptr;
    QPointF m_dragStartMouse;

    // Smart alignment guides
    std::vector<geom::GuideLine> m_activeGuides;

    // Connection drag state
    ShapeItem* m_connectFrom = nullptr;
    QGraphicsLineItem* m_rubberLine = nullptr;
    bool m_tempPortConnect = false;

    // Resize handle drag state
    ShapeItem* m_resizeTarget = nullptr;
    HandlePos m_resizeHandle = HandlePos::None;
    QRectF m_resizeStartRect;
    QPointF m_resizeStartMouse;

    // Drop preview from Palette
    bool m_dropPreviewActive = false;
    Kind m_dropPreviewKind = Kind::Entity;
    QPointF m_dropPreviewPos;

    ShapeItem* shapeAt(const QPointF& pt) const;
    QPointF snapPoint(const QPointF& p) const;
    void updateCursorForPos(const QPointF& scenePos);
    void cancelTransientStates();
    void editShapeDialog(ShapeItem* s);
    void editLinkDialog(LinkItem* l);
    void selectGroupMembers();
    QWidget* dlgParent() const;
};

class DiagramView : public QGraphicsView
{
    Q_OBJECT
public:
    explicit DiagramView(DiagramScene* scene, QWidget* parent = nullptr);

    DiagramScene* diagramScene() const { return m_scene; }
    qreal zoomFactor() const { return transform().m11(); }
    void zoomBy(qreal factor);
    void setZoom(qreal factor);
    void zoomReset();
    void fitContent();
    void centerOnContent();

signals:
    void zoomChanged(qreal factor);
    void cursorScenePosChanged(const QPointF& scenePos);
    void viewTransformChanged();

protected:
    void wheelEvent(QWheelEvent* e) override;
    void mousePressEvent(QMouseEvent* e) override;
    void mouseMoveEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;
    void keyReleaseEvent(QKeyEvent* e) override;
    void scrollContentsBy(int dx, int dy) override;
    void resizeEvent(QResizeEvent* e) override;
    void dragEnterEvent(QDragEnterEvent* e) override;
    void dragMoveEvent(QDragMoveEvent* e) override;
    void dragLeaveEvent(QDragLeaveEvent* e) override;
    void dropEvent(QDropEvent* e) override;

private:
    DiagramScene* m_scene = nullptr;
    bool m_spacePressed = false;
    bool m_panning = false;
    QPoint m_panStart;
};

class RulerWidget : public QWidget
{
    Q_OBJECT
public:
    explicit RulerWidget(Qt::Orientation orientation, DiagramView* view = nullptr, QWidget* parent = nullptr);
    void setView(DiagramView* view);
    void setCursorScenePos(const QPointF& scenePos);

protected:
    void paintEvent(QPaintEvent* e) override;

private:
    Qt::Orientation m_orientation;
    QPointer<DiagramView> m_view;
    QPointF m_cursorScene;
};

class MinimapWidget : public QWidget
{
    Q_OBJECT
public:
    explicit MinimapWidget(QWidget* parent = nullptr);
    void setView(DiagramView* view);

protected:
    void paintEvent(QPaintEvent* e) override;
    void mousePressEvent(QMouseEvent* e) override;
    void mouseMoveEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;

private:
    QPointer<DiagramView> m_view;
    bool m_dragging = false;

    QRectF overviewRect() const;
    QTransform mapTransform(const QRectF& target, const QRectF& source) const;
    void panToWidgetPos(const QPointF& pt);
};

} // namespace merise
