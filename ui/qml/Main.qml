// Worms view: GameShell (vendored, do not change its async API) plus a Canvas over shell.fr.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Logos.Theme
import Logos.Controls

GameShell {
    id: root
    width: 1100
    height: 760
    focus: true
    coreName: "worms_core"
    title: "Worms"
    blurb: "Hot-seat two-player Worms, or Practice vs a simple Blue AI. Play is newGame({}); Practice is {practice:true}. Hold fire to charge."
    help: "←→/AD walk · ↑↓ aim · Space charge/fire · Q bazooka · E grenade · P pause · Esc give up"
    panelWidth: 280
    wonText: function (f) {
        const t = (f && f.winningTeam === 1) ? "Blue" : "Red"
        return t + " wins"
    }
    whyText: function (f) { return (f && f.why) ? f.why : "Match over." }
    Component.onCompleted: root.forceActiveFocus()
    inputFn: function () {
        return {
            left: root.kLeft,
            right: root.kRight,
            up: root.kUp,
            down: root.kDown,
            fire: root.kFire,
            weapon: root.kWeapon
        }
    }
    keyFn: function (e, down) { return root.key(e, down) }
    onFrame: function (f) { scr.requestPaint() }

    property bool kLeft: false
    property bool kRight: false
    property bool kUp: false
    property bool kDown: false
    property bool kFire: false
    property var kWeapon: false
    onActiveFocusChanged: if (!activeFocus) { kLeft = kRight = kUp = kDown = kFire = false; kWeapon = false }
    function key(e, down) {
        const k = e.key
        if (k === Qt.Key_Left || k === Qt.Key_A) root.kLeft = down
        else if (k === Qt.Key_Right || k === Qt.Key_D) root.kRight = down
        else if (k === Qt.Key_Up || k === Qt.Key_W) root.kUp = down
        else if (k === Qt.Key_Down || k === Qt.Key_S) root.kDown = down
        else if (k === Qt.Key_Space) root.kFire = down
        else if (k === Qt.Key_Q) { if (down) root.kWeapon = 0; else if (root.kWeapon === 0) root.kWeapon = false }
        else if (k === Qt.Key_E) { if (down) root.kWeapon = 1; else if (root.kWeapon === 1) root.kWeapon = false }
        else if (k === Qt.Key_Tab) { root.kWeapon = down; return true }
        else return false
        return true
    }

    Canvas {
        id: scr
        anchors.fill: parent
        onPaint: {
            const ctx = getContext("2d")
            const f = root.fr || root.info
            if (!f) { ctx.fillStyle = "#121614"; ctx.fillRect(0, 0, width, height); return }
            const W = (f.width || (f.stage && f.stage.w) || 640)
            const H = (f.height || (f.stage && f.stage.h) || 360)
            ctx.fillStyle = "#6eb7e0"
            ctx.fillRect(0, 0, width, height)
            ctx.save()
            ctx.scale(width / W, height / H)

            const hs = f.heights || []
            ctx.beginPath()
            ctx.moveTo(0, H)
            if (hs.length) {
                ctx.lineTo(0, hs[0])
                for (let x = 1; x < hs.length; x++) ctx.lineTo(x, hs[x])
                ctx.lineTo(hs.length - 1, H)
            }
            ctx.closePath()
            ctx.fillStyle = "#5a8f46"
            ctx.fill()

            const craters = f.craters || []
            ctx.globalCompositeOperation = "destination-out"
            for (let i = 0; i < craters.length; i++) {
                const c = craters[i]
                ctx.beginPath()
                ctx.arc(c.x, c.y, c.r, 0, 6.2832)
                ctx.fill()
            }
            ctx.globalCompositeOperation = "destination-over"
            ctx.fillStyle = "#6eb7e0"
            ctx.fillRect(0, 0, W, H)
            ctx.globalCompositeOperation = "source-over"

            ctx.fillStyle = "#2a5f9a"
            ctx.fillRect(0, H - 12, W, 12)

            const worms = f.worms || []
            let hp0 = 0, hp1 = 0
            for (let i = 0; i < worms.length; i++) {
                const w = worms[i]
                if (w.team === 0) hp0 += Math.max(0, w.hp)
                else hp1 += Math.max(0, w.hp)
                ctx.fillStyle = w.alive ? (w.team === 0 ? "#e74c3c" : "#3498db") : "#555"
                ctx.beginPath()
                ctx.arc(w.x, w.y - 6, 6, 0, 6.2832)
                ctx.fill()
                if (w.alive && f.activeWorm === w.id) {
                    ctx.strokeStyle = "#fff"
                    ctx.lineWidth = 1.5
                    ctx.stroke()
                    const len = 22
                    const ax = w.x + w.facing * Math.cos(w.aim) * len
                    const ay = w.y - 6 - Math.sin(w.aim) * len
                    ctx.beginPath()
                    ctx.moveTo(w.x, w.y - 6)
                    ctx.lineTo(ax, ay)
                    ctx.strokeStyle = "#ffe082"
                    ctx.stroke()
                    ctx.fillStyle = "#fff"
                    ctx.fillRect(ax - 2, ay - 2, 4, 4)
                }
            }

            if (f.charging) {
                ctx.fillStyle = "#222"
                ctx.fillRect(8, 8, 80, 8)
                ctx.fillStyle = "#e8b04a"
                ctx.fillRect(8, 8, 80 * (f.chargePower || 0), 8)
            }

            if (f.proj && f.proj.active) {
                ctx.fillStyle = f.proj.weapon === 1 ? "#5fbf7f" : "#333"
                ctx.beginPath()
                ctx.arc(f.proj.x, f.proj.y, 4, 0, 6.2832)
                ctx.fill()
            }

            const wind = f.wind || 0
            ctx.fillStyle = "#123"
            ctx.fillRect(W / 2 - 40, 8, 80, 10)
            ctx.fillStyle = wind >= 0 ? "#e74c3c" : "#3498db"
            ctx.fillRect(W / 2, 8, wind * 200, 10)

            ctx.fillStyle = "#121614"
            ctx.font = "12px sans-serif"
            ctx.fillText("Red " + hp0 + "   Blue " + hp1 + "   wind " + (Math.round(wind * 100) / 100)
                + (f.practice ? "  practice" : "  2P")
                + "  turn " + (f.activeTeam === 0 ? "Red" : "Blue"), 8, 28)
            ctx.restore()
        }
    }

    // Match-over banner (GameShell also flips to screen "over" once check.state is done).
    Rectangle {
        visible: !!(root.fr && root.fr.over)
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: 36
        width: Math.min(parent.width - 40, 420)
        height: bannerCol.implicitHeight + 24
        z: 20
        color: "#e0121614"
        radius: 8
        Column {
            id: bannerCol
            anchors.centerIn: parent
            width: parent.width - 24
            spacing: 8
            Text {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                color: "#e8efe9"
                font.pixelSize: 20
                font.bold: true
                text: {
                    const t = root.fr && root.fr.winningTeam
                    if (t === 0) return "Red wins"
                    if (t === 1) return "Blue wins"
                    return (root.fr && root.fr.why) ? root.fr.why : "Match over"
                }
            }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 10
                LogosButton {
                    text: "Post score"
                    visible: !!(root.info && root.info.claimable)
                    onClicked: {
                        if (!root.info) return
                        root.call("postScore", [root.info.gameId], function () {})
                    }
                }
                LogosButton {
                    text: "New Match"
                    onClicked: root.start(false)
                }
            }
        }
    }
}
