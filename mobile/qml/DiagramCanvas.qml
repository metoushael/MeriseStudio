import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    property QtObject theme
    signal openPaletteRequested(real sceneX, real sceneY)
    signal openInspectorRequested()

    // Viewport transform: screen = (scene - viewCenter) * zoom + width/2, height/2
    property real zoom: 0.72
    property real viewX: 0
    property real viewY: 40

    function screenToScene(sx, sy) {
        return Qt.point((sx - width / 2) / zoom + viewX,
                        (sy - height / 2) / zoom + viewY)
    }

    function sceneToScreen(wx, wy) {
        return Qt.point((wx - viewX) * zoom + width / 2,
                        (wy - viewY) * zoom + height / 2)
    }

    function centerOnContent() {
        var r = ctrl.contentRect
        if (r.width <= 0 || r.height <= 0) {
            viewX = 0; viewY = 0; zoom = 0.72; return
        }
        viewX = r.x + r.width / 2
        viewY = r.y + r.height / 2
        var sx = (width - 40) / Math.max(100, r.width)
        var sy = (height - 120) / Math.max(100, r.height)
        zoom = Math.max(0.25, Math.min(1.6, Math.min(sx, sy)))
        sceneCanvas.requestPaint()
    }

    function focusOnShape(uid) {
        var list = ctrl.shapes
        for (var i = 0; i < list.length; ++i) {
            if (list[i].uid === uid) {
                viewX = list[i].x
                viewY = list[i].y
                if (zoom < 0.7) zoom = 0.85
                ctrl.selectShape(uid)
                sceneCanvas.requestPaint()
                return
            }
        }
    }

    function hitTestShape(wx, wy) {
        var list = ctrl.shapes
        for (var i = list.length - 1; i >= 0; --i) {
            var s = list[i]
            var hw = s.w / 2 + 6
            var hh = s.h / 2 + 6
            if (wx >= s.x - hw && wx <= s.x + hw && wy >= s.y - hh && wy <= s.y + hh) {
                return s
            }
        }
        return null
    }

    function hitTestLink(wx, wy) {
        var lks = ctrl.links
        var map = {}
        var shs = ctrl.shapes
        for (var i = 0; i < shs.length; ++i) map[shs[i].uid] = shs[i]

        var bestIdx = -1
        var bestDist = 18 / zoom
        for (var j = 0; j < lks.length; ++j) {
            var l = lks[j]
            var a = map[l.aUid]
            var b = map[l.bUid]
            if (!a || !b) continue
            var dx = b.x - a.x
            var dy = b.y - a.y
            var len2 = dx * dx + dy * dy
            var t = len2 > 0 ? Math.max(0, Math.min(1, ((wx - a.x) * dx + (wy - a.y) * dy) / len2)) : 0
            var px = a.x + t * dx
            var py = a.y + t * dy
            var d = Math.hypot(wx - px, wy - py)
            if (d < bestDist) {
                bestDist = d
                bestIdx = j
            }
        }
        return bestIdx
    }

    Connections {
        target: ctrl
        function onDocumentChanged() { sceneCanvas.requestPaint() }
        function onSelectionChanged() { sceneCanvas.requestPaint() }
        function onSettingsChanged() { sceneCanvas.requestPaint() }
        function onBoundsChanged() { sceneCanvas.requestPaint() }
        function onConnectModeChanged() { sceneCanvas.requestPaint() }
        function onRequestCenterCanvas() { root.centerOnContent() }
    }

    onWidthChanged: sceneCanvas.requestPaint()
    onHeightChanged: sceneCanvas.requestPaint()
    onZoomChanged: sceneCanvas.requestPaint()
    onViewXChanged: sceneCanvas.requestPaint()
    onViewYChanged: sceneCanvas.requestPaint()
    Component.onCompleted: Qt.callLater(centerOnContent)

    Canvas {
        id: sceneCanvas
        anchors.fill: parent
        renderStrategy: Canvas.Cooperative

        function borderPoint(s, tx, ty) {
            var dx = tx - s.x
            var dy = ty - s.y
            if (Math.abs(dx) < 0.001 && Math.abs(dy) < 0.001) return Qt.point(s.x, s.y)
            var hw = Math.max(1, s.w / 2)
            var hh = Math.max(1, s.h / 2)
            if (s.kind === 1 || s.kind === 8 || s.kind === 10) {
                var te = 1.0 / Math.sqrt((dx * dx) / (hw * hw) + (dy * dy) / (hh * hh))
                return Qt.point(s.x + dx * te, s.y + dy * te)
            }
            var ttx = Math.abs(dx) > 0.001 ? hw / Math.abs(dx) : 1e9
            var tty = Math.abs(dy) > 0.001 ? hh / Math.abs(dy) : 1e9
            var t = Math.min(ttx, tty)
            return Qt.point(s.x + dx * t, s.y + dy * t)
        }

        function drawRoundedRect(ctx, x, y, w, h, r) {
            ctx.beginPath()
            ctx.moveTo(x + r, y)
            ctx.lineTo(x + w - r, y)
            ctx.quadraticCurveTo(x + w, y, x + w, y + r)
            ctx.lineTo(x + w, y + h - r)
            ctx.quadraticCurveTo(x + w, y + h, x + w - r, y + h)
            ctx.lineTo(x + r, y + h)
            ctx.quadraticCurveTo(x, y + h, x, y + h - r)
            ctx.lineTo(x, y + r)
            ctx.quadraticCurveTo(x, y, x + r, y)
            ctx.closePath()
        }

        onPaint: {
            var ctx = getContext("2d")
            ctx.save()
            ctx.setTransform(1, 0, 0, 1, 0, 0)
            ctx.fillStyle = theme.workspaceBg
            ctx.fillRect(0, 0, width, height)

            // Visible world rect
            var tl = root.screenToScene(0, 0)
            var br = root.screenToScene(width, height)

            ctx.translate(width / 2, height / 2)
            ctx.scale(root.zoom, root.zoom)
            ctx.translate(-root.viewX, -root.viewY)

            var gr = ctrl.pageGridRect
            var bp = ctrl.pageRect

            // Active page grid shadow + paper surface
            ctx.fillStyle = theme.dark ? "rgba(0,0,0,0.45)" : "rgba(15,23,42,0.12)"
            ctx.fillRect(gr.x + 6, gr.y + 6, gr.width, gr.height)
            ctx.fillStyle = theme.pageBg
            ctx.fillRect(gr.x, gr.y, gr.width, gr.height)

            // Draw.io style: full-workspace grid across ENTIRE visible screen
            if (ctrl.showGrid && ctrl.gridSize >= 10) {
                var g = ctrl.gridSize
                var startX = Math.floor(tl.x / g) * g
                var startY = Math.floor(tl.y / g) * g
                if (ctrl.gridDots) {
                    var step = root.zoom < 0.45 ? g * 2 : g
                    for (var dx = Math.floor(tl.x / step) * step; dx <= br.x; dx += step) {
                        var majX = Math.round(dx / g) % 5 === 0
                        for (var dy = Math.floor(tl.y / step) * step; dy <= br.y; dy += step) {
                            var maj = majX && (Math.round(dy / g) % 5 === 0)
                            ctx.fillStyle = maj ? theme.gridMajor : theme.gridMinor
                            ctx.fillRect(dx - 1.2, dy - 1.2, maj ? 2.8 : 1.8, maj ? 2.8 : 1.8)
                        }
                    }
                } else {
                    ctx.lineWidth = Math.max(0.6, 1.0 / root.zoom)
                    ctx.beginPath()
                    ctx.strokeStyle = theme.gridMinor
                    for (var x = startX; x <= br.x; x += g) {
                        if (Math.round(x / g) % 5 !== 0) {
                            ctx.moveTo(x, tl.y); ctx.lineTo(x, br.y)
                        }
                    }
                    for (var y = startY; y <= br.y; y += g) {
                        if (Math.round(y / g) % 5 !== 0) {
                            ctx.moveTo(tl.x, y); ctx.lineTo(br.x, y)
                        }
                    }
                    ctx.stroke()

                    ctx.beginPath()
                    ctx.strokeStyle = theme.gridMajor
                    for (var mx = startX; mx <= br.x; mx += g) {
                        if (Math.round(mx / g) % 5 === 0) {
                            ctx.moveTo(mx, tl.y); ctx.lineTo(mx, br.y)
                        }
                    }
                    for (var my = startY; my <= br.y; my += g) {
                        if (Math.round(my / g) % 5 === 0) {
                            ctx.moveTo(tl.x, my); ctx.lineTo(br.x, my)
                        }
                    }
                    ctx.stroke()
                }
            }

            // Outer page grid border
            ctx.strokeStyle = theme.pageBorder
            ctx.lineWidth = 1.4 / root.zoom
            ctx.strokeRect(gr.x, gr.y, gr.width, gr.height)

            // Visible dashed page breaks & Page N badges
            if (ctrl.pageCols > 1 || ctrl.pageRows > 1) {
                ctx.save()
                ctx.setLineDash([8 / root.zoom, 6 / root.zoom])
                ctx.strokeStyle = theme.pageBorder
                ctx.lineWidth = 1.2 / root.zoom
                ctx.beginPath()
                for (var c = 1; c < ctrl.pageCols; ++c) {
                    var px = gr.x + c * bp.width
                    ctx.moveTo(px, gr.y); ctx.lineTo(px, gr.y + gr.height)
                }
                for (var r = 1; r < ctrl.pageRows; ++r) {
                    var py = gr.y + r * bp.height
                    ctx.moveTo(gr.x, py); ctx.lineTo(gr.x + gr.width, py)
                }
                ctx.stroke()
                ctx.restore()

                ctx.font = "bold 12px sans-serif"
                ctx.fillStyle = theme.textSecondary
                var num = 1
                for (var pr = 0; pr < ctrl.pageRows; ++pr) {
                    for (var pc = 0; pc < ctrl.pageCols; ++pc) {
                        ctx.fillText("Page " + num, gr.x + pc * bp.width + 10, gr.y + pr * bp.height + 20)
                        num++
                    }
                }
            }

            // Shape map for links
            var shs = ctrl.shapes
            var sMap = {}
            for (var si = 0; si < shs.length; ++si) sMap[shs[si].uid] = shs[si]

            // Draw links with parallel/reflexive curve offset
            var lks = ctrl.links
            var pairTotals = {}
            var pairSeen = {}
            for (var li = 0; li < lks.length; ++li) {
                var pk = Math.min(lks[li].aUid, lks[li].bUid) + "_" + Math.max(lks[li].aUid, lks[li].bUid)
                pairTotals[pk] = (pairTotals[pk] || 0) + 1
            }

            for (var lj = 0; lj < lks.length; ++lj) {
                var l = lks[lj]
                var sa = sMap[l.aUid]
                var sb = sMap[l.bUid]
                if (!sa || !sb) continue
                var pk2 = Math.min(l.aUid, l.bUid) + "_" + Math.max(l.aUid, l.bUid)
                var pIdx = pairSeen[pk2] || 0
                pairSeen[pk2] = pIdx + 1
                var pTot = pairTotals[pk2]

                var dx = sb.x - sa.x
                var dy = sb.y - sa.y
                var dist = Math.hypot(dx, dy)
                var nx = dist > 0.001 ? -dy / dist : 0
                var ny = dist > 0.001 ? dx / dist : -1
                var curveOff = pTot > 1 ? (pIdx - (pTot - 1) / 2.0) * 46.0 : 0
                var cx = (sa.x + sb.x) / 2 + nx * curveOff
                var cy = (sa.y + sb.y) / 2 + ny * curveOff

                var p1 = borderPoint(sa, pTot > 1 ? cx : sb.x, pTot > 1 ? cy : sb.y)
                var p2 = borderPoint(sb, pTot > 1 ? cx : sa.x, pTot > 1 ? cy : sa.y)
                var selectedLink = (ctrl.selectedLinkIndex === lj)

                ctx.save()
                if (l.style === 2 || l.style === 5) ctx.setLineDash([6, 4])
                ctx.strokeStyle = selectedLink ? theme.accent : (l.style === 3 ? theme.accent : theme.textPrimary)
                ctx.lineWidth = selectedLink ? 3.2 : (l.relative ? 2.4 : 1.7)
                ctx.beginPath()
                ctx.moveTo(p1.x, p1.y)
                if (pTot > 1) ctx.quadraticCurveTo(cx, cy, p2.x, p2.y)
                else ctx.lineTo(p2.x, p2.y)
                ctx.stroke()
                ctx.restore()

                if (l.arrow || l.style === 1 || l.style === 3) {
                    var tx = p2.x - (pTot > 1 ? cx : p1.x)
                    var ty = p2.y - (pTot > 1 ? cy : p1.y)
                    var tl2 = Math.hypot(tx, ty)
                    if (tl2 > 0.001) {
                        tx /= tl2; ty /= tl2
                        var px2 = -ty; var py2 = tx
                        ctx.beginPath()
                        ctx.moveTo(p2.x, p2.y)
                        ctx.lineTo(p2.x - tx * 11 + px2 * 5.5, p2.y - ty * 11 + py2 * 5.5)
                        ctx.lineTo(p2.x - tx * 11 - px2 * 5.5, p2.y - ty * 11 - py2 * 5.5)
                        ctx.closePath()
                        ctx.fillStyle = l.style === 3 ? theme.pageBg : (selectedLink ? theme.accent : theme.textPrimary)
                        ctx.strokeStyle = selectedLink ? theme.accent : theme.textPrimary
                        ctx.lineWidth = 1.4
                        ctx.fill()
                        ctx.stroke()
                    }
                }

                // Cardinalities
                ctx.font = "bold 11px sans-serif"
                ctx.textAlign = "center"
                ctx.textBaseline = "middle"
                ctx.fillStyle = theme.textPrimary
                if (l.la && l.la.length > 0) {
                    var vx1 = (pTot > 1 ? cx : p2.x) - p1.x
                    var vy1 = (pTot > 1 ? cy : p2.y) - p1.y
                    var d1 = Math.hypot(vx1, vy1)
                    if (d1 > 0.001) {
                        var t1 = l.relative ? "(" + l.la + ")" : l.la
                        var lx1 = p1.x + (vx1 / d1) * 24 + nx * (curveOff >= 0 ? -11 : 11)
                        var ly1 = p1.y + (vy1 / d1) * 24 + ny * (curveOff >= 0 ? -11 : 11)
                        ctx.fillStyle = theme.pageBg
                        ctx.fillRect(lx1 - 18, ly1 - 8, 36, 16)
                        ctx.fillStyle = theme.textPrimary
                        ctx.fillText(t1, lx1, ly1)
                    }
                }
                if (l.lb && l.lb.length > 0) {
                    var vx2 = (pTot > 1 ? cx : p1.x) - p2.x
                    var vy2 = (pTot > 1 ? cy : p1.y) - p2.y
                    var d2 = Math.hypot(vx2, vy2)
                    if (d2 > 0.001) {
                        var t2 = l.relative ? "(" + l.lb + ")" : l.lb
                        var lx2 = p2.x + (vx2 / d2) * 24 + nx * (curveOff >= 0 ? -11 : 11)
                        var ly2 = p2.y + (vy2 / d2) * 24 + ny * (curveOff >= 0 ? -11 : 11)
                        ctx.fillStyle = theme.pageBg
                        ctx.fillRect(lx2 - 18, ly2 - 8, 36, 16)
                        ctx.fillStyle = theme.textPrimary
                        ctx.fillText(t2, lx2, ly2)
                    }
                }
                if (l.role && l.role.length > 0) {
                    var mx2 = pTot > 1 ? (0.25 * p1.x + 0.5 * cx + 0.25 * p2.x) : (p1.x + p2.x) / 2
                    var my2 = pTot > 1 ? (0.25 * p1.y + 0.5 * cy + 0.25 * p2.y) : (p1.y + p2.y) / 2
                    ctx.font = "italic 10px sans-serif"
                    ctx.fillStyle = theme.textSecondary
                    ctx.fillText(l.role, mx2, my2 + 12)
                }
            }

            // Draw shapes
            for (var k = 0; k < shs.length; ++k) {
                var s = shs[k]
                var sel = (s.uid === ctrl.selectedShapeUid) || (ctrl.connectMode && s.uid === ctrl.connectSourceUid)
                var sx = s.x - s.w / 2
                var sy = s.y - s.h / 2
                var lines = (s.text || "").split("\n")
                var title = lines.length > 0 ? lines[0] : ""

                if (s.kind === 0 || s.kind === 2) {
                    // Entity / Table MPD
                    var hdrCol = s.kind === 0 ? theme.accentSoft : theme.emeraldSoft
                    var bdrCol = sel ? theme.amber : (s.kind === 0 ? theme.accent : theme.emerald)
                    drawRoundedRect(ctx, sx, sy, s.w, s.h, 6)
                    ctx.fillStyle = theme.surface
                    ctx.fill()
                    ctx.lineWidth = sel ? 3.0 : 1.8
                    ctx.strokeStyle = bdrCol
                    ctx.stroke()

                    // Header band
                    ctx.save()
                    drawRoundedRect(ctx, sx, sy, s.w, 30, 6)
                    ctx.fillStyle = hdrCol
                    ctx.fill()
                    ctx.restore()
                    ctx.beginPath()
                    ctx.moveTo(sx, sy + 30)
                    ctx.lineTo(sx + s.w, sy + 30)
                    ctx.strokeStyle = bdrCol
                    ctx.lineWidth = 1.2
                    ctx.stroke()

                    ctx.font = "bold 12px sans-serif"
                    ctx.fillStyle = theme.textPrimary
                    ctx.textAlign = "center"
                    ctx.textBaseline = "middle"
                    ctx.fillText(title, s.x, sy + 15)

                    ctx.textAlign = "left"
                    var ay = sy + 42
                    for (var ai = 1; ai < lines.length; ++ai) {
                        var ln = lines[ai].trim()
                        if (!ln.length) continue
                        var isPk = ln.charAt(0) === "#"
                        ctx.font = (isPk ? "bold " : "") + "11px sans-serif"
                        ctx.fillStyle = isPk ? theme.accent : theme.textPrimary
                        ctx.fillText(ln, sx + 10, ay)
                        if (isPk) {
                            var tw = ctx.measureText(ln).width
                            ctx.beginPath()
                            ctx.moveTo(sx + 10, ay + 6)
                            ctx.lineTo(sx + 10 + tw, ay + 6)
                            ctx.strokeStyle = theme.accent
                            ctx.lineWidth = 1.0
                            ctx.stroke()
                        }
                        ay += 19
                    }
                } else if (s.kind === 1) {
                    // Association ellipse
                    ctx.beginPath()
                    ctx.ellipse(sx, sy, s.w, s.h)
                    ctx.fillStyle = theme.violetSoft
                    ctx.fill()
                    ctx.lineWidth = sel ? 3.0 : 1.8
                    ctx.strokeStyle = sel ? theme.amber : theme.violet
                    ctx.stroke()

                    ctx.textAlign = "center"
                    ctx.textBaseline = "middle"
                    var startLy = s.y - ((lines.length - 1) * 16) / 2
                    for (var li2 = 0; li2 < lines.length; ++li2) {
                        ctx.font = (li2 === 0 ? "bold 12px" : "10px") + " sans-serif"
                        ctx.fillStyle = li2 === 0 ? theme.textPrimary : theme.textSecondary
                        ctx.fillText(lines[li2].trim(), s.x, startLy + li2 * 16)
                    }
                } else if (s.kind === 11) {
                    // Inheritance triangle
                    ctx.beginPath()
                    ctx.moveTo(s.x, sy)
                    ctx.lineTo(sx + s.w, sy + s.h)
                    ctx.lineTo(sx, sy + s.h)
                    ctx.closePath()
                    ctx.fillStyle = theme.accentSoft
                    ctx.fill()
                    ctx.lineWidth = sel ? 3.0 : 1.8
                    ctx.strokeStyle = sel ? theme.amber : theme.accent
                    ctx.stroke()
                    ctx.font = "bold 11px sans-serif"
                    ctx.fillStyle = theme.textPrimary
                    ctx.textAlign = "center"
                    ctx.textBaseline = "middle"
                    ctx.fillText(title, s.x, s.y + 8)
                } else if (s.kind === 10 || s.kind === 13) {
                    // CIF / Constraint circle
                    ctx.beginPath()
                    ctx.ellipse(sx, sy, s.w, s.h)
                    ctx.fillStyle = s.kind === 10 ? theme.emeraldSoft : theme.amberSoft
                    ctx.fill()
                    ctx.lineWidth = sel ? 3.0 : 1.6
                    ctx.strokeStyle = sel ? theme.amber : (s.kind === 10 ? theme.emerald : theme.amber)
                    ctx.stroke()
                    ctx.font = "bold 11px sans-serif"
                    ctx.fillStyle = theme.textPrimary
                    ctx.textAlign = "center"
                    ctx.textBaseline = "middle"
                    ctx.fillText(s.constraintCode && s.constraintCode.length ? s.constraintCode : title, s.x, s.y)
                } else if (s.kind === 9) {
                    // Note text
                    ctx.font = "11px sans-serif"
                    ctx.fillStyle = theme.textSecondary
                    ctx.textAlign = "left"
                    ctx.textBaseline = "middle"
                    ctx.fillText(s.text, sx + 4, s.y)
                } else {
                    // Generic rounded rect / ellipse
                    if (s.kind === 8) {
                        ctx.beginPath()
                        ctx.ellipse(sx, sy, s.w, s.h)
                    } else {
                        drawRoundedRect(ctx, sx, sy, s.w, s.h, 8)
                    }
                    ctx.fillStyle = theme.surfaceAlt
                    ctx.fill()
                    ctx.lineWidth = sel ? 3.0 : 1.6
                    ctx.strokeStyle = sel ? theme.amber : theme.border
                    ctx.stroke()
                    ctx.font = "bold 12px sans-serif"
                    ctx.fillStyle = theme.textPrimary
                    ctx.textAlign = "center"
                    ctx.textBaseline = "middle"
                    ctx.fillText(title, s.x, s.y)
                }
            }

            ctx.restore()
        }
    }

    // Touch gesture controller: 1-finger pan OR drag shape, tap to select/connect, pinch-to-zoom
    property int dragShapeUid: 0
    property real dragOffsetX: 0
    property real dragOffsetY: 0
    property real panStartX: 0
    property real panStartY: 0
    property real panOrigViewX: 0
    property real panOrigViewY: 0
    property bool didDrag: false

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton
        preventStealing: false

        onPressed: function(mouse) {
            var wp = root.screenToScene(mouse.x, mouse.y)
            var hit = root.hitTestShape(wp.x, wp.y)
            root.didDrag = false
            if (ctrl.connectMode) {
                if (hit) ctrl.completeConnect(hit.uid)
                else ctrl.cancelConnect()
                return
            }
            if (hit) {
                root.dragShapeUid = hit.uid
                root.dragOffsetX = hit.x - wp.x
                root.dragOffsetY = hit.y - wp.y
                ctrl.selectShape(hit.uid)
                ctrl.beginMoveShape()
            } else {
                root.dragShapeUid = 0
                root.panStartX = mouse.x
                root.panStartY = mouse.y
                root.panOrigViewX = root.viewX
                root.panOrigViewY = root.viewY
            }
        }

        onPositionChanged: function(mouse) {
            if (ctrl.connectMode) return
            if (root.dragShapeUid > 0) {
                root.didDrag = true
                var wp = root.screenToScene(mouse.x, mouse.y)
                ctrl.moveShape(root.dragShapeUid, wp.x + root.dragOffsetX, wp.y + root.dragOffsetY)
            } else {
                var dx = mouse.x - root.panStartX
                var dy = mouse.y - root.panStartY
                if (Math.hypot(dx, dy) > 4) root.didDrag = true
                root.viewX = root.panOrigViewX - dx / root.zoom
                root.viewY = root.panOrigViewY - dy / root.zoom
            }
        }

        onReleased: function(mouse) {
            if (root.dragShapeUid > 0) {
                ctrl.endMoveShape()
                root.dragShapeUid = 0
            } else if (!root.didDrag && !ctrl.connectMode) {
                var wp = root.screenToScene(mouse.x, mouse.y)
                var lIdx = root.hitTestLink(wp.x, wp.y)
                if (lIdx >= 0) ctrl.selectLink(lIdx)
                else ctrl.clearSelection()
            }
        }

        onWheel: function(wheel) {
            var factor = wheel.angleDelta.y > 0 ? 1.12 : 0.89
            root.zoom = Math.max(0.2, Math.min(3.0, root.zoom * factor))
        }
    }

    PinchHandler {
        target: null
        property real startZoom: 1.0
        onActiveChanged: if (active) startZoom = root.zoom
        onActiveScaleChanged: {
            root.zoom = Math.max(0.2, Math.min(3.0, startZoom * activeScale))
        }
    }

    // Connect-mode banner
    Rectangle {
        visible: ctrl.connectMode
        anchors.top: parent.top
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.topMargin: 10
        width: Math.min(parent.width - 24, bannerRow.implicitWidth + 28)
        height: 44
        radius: 22
        color: theme.accent
        RowLayout {
            id: bannerRow
            anchors.centerIn: parent
            spacing: 12
            Text {
                text: "Touchez la forme cible..."
                color: "#FFFFFF"
                font.pixelSize: 13
                font.bold: true
            }
            Rectangle {
                width: 72; height: 28; radius: 14
                color: Qt.rgba(1, 1, 1, 0.22)
                Text { anchors.centerIn: parent; text: "Annuler"; color: "#FFFFFF"; font.pixelSize: 12 }
                MouseArea { anchors.fill: parent; onClicked: ctrl.cancelConnect() }
            }
        }
    }

    // Top-left floating page/zoom badge
    Rectangle {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.margins: 10
        visible: !ctrl.connectMode
        radius: 14
        color: theme.surface
        border.color: theme.border
        border.width: 1
        height: 30
        width: zoomLbl.implicitWidth + 18
        Text {
            id: zoomLbl
            anchors.centerIn: parent
            text: Math.round(root.zoom * 100) + "%  |  " + ctrl.pageCols + "x" + ctrl.pageRows + " p."
            color: theme.textSecondary
            font.pixelSize: 11
            font.bold: true
        }
    }

    // Right floating compact toolbar (thumb-friendly 44dp pills)
    Column {
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 10
        spacing: 8

        Repeater {
            model: [
                { label: "+", fn: function() { root.zoom = Math.min(3.0, root.zoom * 1.2) } },
                { label: "-", fn: function() { root.zoom = Math.max(0.2, root.zoom / 1.2) } },
                { label: "Fit", fn: function() { root.centerOnContent() } },
                { label: "G", fn: function() { ctrl.showGrid = !ctrl.showGrid } }
            ]
            delegate: Rectangle {
                required property var modelData
                width: 44; height: 44; radius: 22
                color: theme.surface
                border.color: (modelData.label === "G" && ctrl.showGrid) ? theme.accent : theme.border
                border.width: 1.2
                Text {
                    anchors.centerIn: parent
                    text: modelData.label
                    color: (modelData.label === "G" && ctrl.showGrid) ? theme.accent : theme.textPrimary
                    font.pixelSize: modelData.label.length > 1 ? 11 : 18
                    font.bold: true
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: modelData.fn()
                }
            }
        }
    }

    // Selection quick-action pill bar
    Rectangle {
        visible: ctrl.selectedShapeUid > 0 || ctrl.selectedLinkIndex >= 0
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottomMargin: 14
        height: 50
        width: Math.min(parent.width - 90, actRow.implicitWidth + 20)
        radius: 25
        color: theme.surface
        border.color: theme.border
        border.width: 1.2

        RowLayout {
            id: actRow
            anchors.centerIn: parent
            spacing: 6

            Button {
                text: "Éditer"
                flat: true
                implicitHeight: 40
                font.pixelSize: 12
                onClicked: root.openInspectorRequested()
            }
            Button {
                visible: ctrl.selectedShapeUid > 0
                text: "Relier"
                flat: true
                implicitHeight: 40
                font.pixelSize: 12
                onClicked: ctrl.startConnect(ctrl.selectedShapeUid)
            }
            Button {
                visible: ctrl.selectedShapeUid > 0
                text: "Copier"
                flat: true
                implicitHeight: 40
                font.pixelSize: 12
                onClicked: ctrl.duplicateSelected()
            }
            Button {
                text: "Suppr."
                flat: true
                implicitHeight: 40
                font.pixelSize: 12
                palette.buttonText: theme.danger
                onClicked: ctrl.deleteSelected()
            }
        }
    }

    // Primary FAB (+) to add shapes
    Rectangle {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 14
        width: 56; height: 56; radius: 28
        color: theme.accent
        Text {
            anchors.centerIn: parent
            text: "+"
            color: "#FFFFFF"
            font.pixelSize: 30
            font.bold: true
        }
        MouseArea {
            anchors.fill: parent
            onClicked: root.openPaletteRequested(root.viewX, root.viewY)
        }
    }
}
