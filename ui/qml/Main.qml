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
    blurb: "Tight classic Worms screen. 1P vs AI or 2P hot-seat on one keyboard, or an Online Match (Red vs Blue) on a Logos Delivery room. Space always fires. Hold fire to charge."
    help: "←→/AD walk · ↑↓ aim · Space or FIRE charge/fire · Tab cycle · 1 Bazooka 2 Grenade 3 Shotgun 4 Punch 5 Airstrike 6 Holy · drag pan · Z/X or wheel or Zoom +/− · P pause · Esc give up"
    panelWidth: 280
    wonText: function (f) {
        return root.teamName(f && f.winningTeam) + " wins"
    }
    whyText: function (f) { return (f && f.why) ? f.why : "Match over." }
    Component.onCompleted: root.forceActiveFocus()
    inputFn: function () {
        const o = {
            left: root.kLeft,
            right: root.kRight,
            up: root.kUp,
            down: root.kDown,
            fire: root.kFire,
            weapon: root.kWeapon
        }
        if (root.onlineTeam >= 0) o.team = root.onlineTeam
        return o
    }
    keyFn: function (e, down) { return root.key(e, down) }
    onFrame: function (f) {
        root.stepFx(f)
        scr.requestPaint()
    }
    onStarted: { root.resetFx(); root.resetCam() }

    property bool kLeft: false
    property bool kRight: false
    property bool kUp: false
    property bool kDown: false
    property bool kFire: false
    property var kWeapon: false
    property bool showOnline: false
    property int onlineTeam: -1
    property int pickMap: -1
    property real camZoom: 1.9
    property real camLookX: 640
    property real camLookY: 340
    property real wormScale: 1.35
    property bool camFollow: true
    property real panLastX: 0
    property real panLastY: 0
    property var mapNames: ["Hills", "Islands", "Cliffs", "Cavern", "Mesa"]
    property var mapLevels: [4, 4, 5, 6, 5]
    property var mapChoices: ["Random", "Hills", "Islands", "Cliffs", "Cavern", "Mesa"]
    function keepPlayFocus() { root.forceActiveFocus() }
    function zoomIn() {
        root.camZoom = Math.min(2.6, Math.round((root.camZoom + 0.25) * 100) / 100)
        root.keepPlayFocus()
        scr.requestPaint()
    }
    function zoomOut() {
        root.camZoom = Math.max(1.0, Math.round((root.camZoom - 0.25) * 100) / 100)
        root.keepPlayFocus()
        scr.requestPaint()
    }
    function resetCam() {
        root.camLookX = 640
        root.camLookY = 340
        root.camFollow = true
        root.camZoom = 1.9
    }
    function mapPayload() {
        if (root.pickMap < 0) return "random"
        return root.pickMap
    }
    function teamName(t) {
        return ["Red", "Blue", "Green", "Yellow"][t] || "Red"
    }
    function teamColor(t) {
        return ["#e74c3c", "#3498db", "#2ecc71", "#f1c40f"][t] || "#e74c3c"
    }
    function teamTint(t) {
        return ["#ffe566", "#9ad8ff", "#9dffb0", "#fff4a8"][t] || "#ffe566"
    }
    function startWith(opts) {
        root.forceActiveFocus()
        root.screen = "starting"; root.message = ""; root.fr = null; root.paused = false; root.posted = ""; root.postedNick = ""; root.claimSt = { state: "" }
        if (root.nickEdit !== root.savedNick) root.saveNick()
        root.call("newGame", [JSON.stringify(opts)], function (raw) {
            const r = root.parse(raw)
            if (!r || !r.ok) { root.screen = "start"; root.message = (r && r.error) || (root.coreName + " did not answer."); root.onlineTeam = -1; return }
            root.info = r
            root.prepareFn(r, function () {
                root.screen = "play"
                root.started()
                root.forceActiveFocus()
            }, function (why) { root.screen = "start"; root.message = why; root.onlineTeam = -1 })
        })
    }
    function startOnline(team) {
        const code = (roomCode.text || "").replace(/[^A-Za-z0-9_-]/g, "").slice(0, 32)
        if (!code) { root.message = "Need a room code."; return }
        const t = Math.max(0, Math.min(1, team | 0))
        root.onlineTeam = t
        root.showOnline = false
        root.startWith({ room: code, team: t, teams: 2, map: root.mapPayload() })
    }
    property bool firePadDown: false
    onActiveFocusChanged: if (!activeFocus) {
        kLeft = kRight = kUp = kDown = false
        kWeapon = false
        if (!root.firePadDown) kFire = false
    }
    function key(e, down) {
        const k = e.key
        if (k === Qt.Key_Left || k === Qt.Key_A) root.kLeft = down
        else if (k === Qt.Key_Right || k === Qt.Key_D) root.kRight = down
        else if (k === Qt.Key_Up || k === Qt.Key_W) root.kUp = down
        else if (k === Qt.Key_Down || k === Qt.Key_S) root.kDown = down
        else if (k === Qt.Key_Space) { root.kFire = down; return true }
        else if (k === Qt.Key_Z) { if (down) { if (e.modifiers & Qt.ShiftModifier) root.zoomOut(); else root.zoomIn() }; return true }
        else if (k === Qt.Key_X) { if (down) root.zoomOut(); return true }
        else if (k === Qt.Key_Q || k === Qt.Key_1) { if (down) root.kWeapon = 0; else if (root.kWeapon === 0) root.kWeapon = false }
        else if (k === Qt.Key_E || k === Qt.Key_2) { if (down) root.kWeapon = 1; else if (root.kWeapon === 1) root.kWeapon = false }
        else if (k === Qt.Key_3) { if (down) root.kWeapon = 2; else if (root.kWeapon === 2) root.kWeapon = false }
        else if (k === Qt.Key_4) { if (down) root.kWeapon = 3; else if (root.kWeapon === 3) root.kWeapon = false }
        else if (k === Qt.Key_5) { if (down) root.kWeapon = 4; else if (root.kWeapon === 4) root.kWeapon = false }
        else if (k === Qt.Key_6) { if (down) root.kWeapon = 5; else if (root.kWeapon === 5) root.kWeapon = false }
        else if (k === Qt.Key_Tab) { root.kWeapon = down; return true }
        else if (k === Qt.Key_Plus || k === Qt.Key_Equal) { if (down) root.zoomIn(); return true }
        else if (k === Qt.Key_Minus) { if (down) root.zoomOut(); return true }
        else return false
        return true
    }

    property var hpSeen: ({})
    property int fxCraters: 0
    property var smoke: []
    property var blasts: []
    property var debris: []
    property var floats: []
    property var lastProj: null
    property var projDir: ({ dx: 1, dy: 0 })

    function resetFx() {
        root.hpSeen = ({})
        root.fxCraters = 0
        root.smoke = []
        root.blasts = []
        root.debris = []
        root.floats = []
        root.lastProj = null
        root.projDir = ({ dx: 1, dy: 0 })
    }
    function stepFx(f) {
        const tick = f.tick || 0
        const cr = f.craters || []
        if (cr.length > root.fxCraters) {
            const extra = []
            const bits = []
            for (let i = root.fxCraters; i < cr.length; i++) {
                extra.push({ x: cr[i].x, y: cr[i].y, r: cr[i].r, t: tick })
                for (let n = 0; n < 10; n++) {
                    const a = n * 0.62 + (cr[i].x || 0) * 0.01
                    bits.push({
                        x: cr[i].x, y: cr[i].y, t: tick,
                        vx: Math.cos(a) * (1.6 + (n % 3)),
                        vy: Math.sin(a) * 1.2 - 2.4 - (n % 4) * 0.4,
                        s: 1.4 + (n % 3)
                    })
                }
            }
            root.blasts = root.blasts.concat(extra)
            root.debris = (root.debris || []).concat(bits)
        }
        root.fxCraters = cr.length
        const worms = f.worms || []
        const seen = root.hpSeen
        const dmg = []
        for (let i = 0; i < worms.length; i++) {
            const w = worms[i]
            const prev = seen[w.id]
            if (prev !== undefined && w.hp < prev)
                dmg.push({ x: w.x, y: w.y - 30, d: prev - w.hp, t: tick })
            seen[w.id] = w.hp
        }
        if (dmg.length) root.floats = root.floats.concat(dmg)
        const p = f.proj
        if (p && p.active) {
            if (p.weapon === 0) {
                root.smoke = root.smoke.concat([{ x: p.x, y: p.y, t: tick }])
                if (root.lastProj)
                    root.projDir = { dx: p.x - root.lastProj.x, dy: p.y - root.lastProj.y }
            }
            root.lastProj = { x: p.x, y: p.y }
        } else {
            root.lastProj = null
        }
        const keep = tick - 48
        root.smoke = root.smoke.filter(function (s) { return s.t > keep })
        root.blasts = root.blasts.filter(function (b) { return tick - b.t < 14 })
        root.floats = root.floats.filter(function (fl) { return tick - fl.t < 36 })
        const next = []
        const db = root.debris || []
        for (let i = 0; i < db.length; i++) {
            const d = db[i]
            if (tick - d.t > 28) continue
            d.x += d.vx
            d.y += d.vy
            d.vy += 0.22
            next.push(d)
        }
        root.debris = next
    }
    function oval(ctx, x, y, rx, ry) {
        ctx.save()
        ctx.translate(x, y)
        ctx.scale(Math.max(0.05, rx), Math.max(0.05, ry))
        ctx.beginPath()
        ctx.arc(0, 0, 1, 0, 6.2832)
        ctx.fill()
        ctx.restore()
    }
    function ovalStroke(ctx, x, y, rx, ry) {
        ctx.save()
        ctx.translate(x, y)
        ctx.scale(Math.max(0.05, rx), Math.max(0.05, ry))
        ctx.beginPath()
        ctx.arc(0, 0, 1, 0, 6.2832)
        ctx.stroke()
        ctx.restore()
    }
    function mul(s) {
        return (Math.imul(s, 1664525) + 1013904223) >>> 0
    }
    function themeFor(f) {
        const themes = [
            { sky: ["#4aa3d9", "#7ec8ee", "#c5e7f7", "#e8f4c8"], dirt: ["#8a5a32", "#4a2e16"], grass: "#48a832", grassDark: "#2c6a1c", water: ["#3aa0c8", "#0d3a6a"], hill: ["#5b8fba", "#3e6e96"], scorch: "#2a160c" },
            { sky: ["#6ec4e8", "#b5e4f4", "#e6f6ff", "#d5eed8"], dirt: ["#c2a070", "#6a4a28"], grass: "#6bb84a", grassDark: "#3d7a28", water: ["#2bb7d4", "#0a4a78"], hill: ["#7eb8c8", "#4e8898"], scorch: "#3a2410" },
            { sky: ["#f0c080", "#f6d8a0", "#f8e8c8", "#e8d0a0"], dirt: ["#a07040", "#5a3818"], grass: "#8a9a3a", grassDark: "#5a6a20", water: ["#4aa0b8", "#1a4a60"], hill: ["#c09060", "#8a6038"], scorch: "#3a1c0c" },
            { sky: ["#2a3a58", "#3a5070", "#6a88a8", "#8aa0b0"], dirt: ["#5a4030", "#2a1810"], grass: "#3a6a38", grassDark: "#204820", water: ["#1a4068", "#081828"], hill: ["#2a3848", "#1a2838"], scorch: "#1a0c08" },
            { sky: ["#87b8e0", "#c8dce8", "#e8f0e0", "#d8d0a8"], dirt: ["#c4a060", "#6a4820"], grass: "#b8a848", grassDark: "#7a7028", water: ["#5aa0c0", "#204860"], hill: ["#b09068", "#887050"], scorch: "#4a2c10" }
        ]
        const i = Math.max(0, Math.min(4, (f && f.map) || 0))
        return themes[i]
    }
    function drawSky(ctx, W, H, tick, pal) {
        const g = ctx.createLinearGradient(0, 0, 0, H)
        g.addColorStop(0, pal.sky[0])
        g.addColorStop(0.45, pal.sky[1])
        g.addColorStop(0.78, pal.sky[2])
        g.addColorStop(1, pal.sky[3])
        ctx.fillStyle = g
        ctx.fillRect(0, 0, W, H)
        const hills = [
            { y: H * 0.62, a: 18, f: 0.012, p: 0.4, c: pal.hill[0] },
            { y: H * 0.70, a: 14, f: 0.018, p: 1.7, c: pal.hill[1] },
            { y: H * 0.78, a: 10, f: 0.025, p: 0.2, c: pal.hill[1] }
        ]
        for (let h = 0; h < hills.length; h++) {
            const hill = hills[h]
            ctx.beginPath()
            ctx.moveTo(0, H)
            for (let x = 0; x <= W; x += 4)
                ctx.lineTo(x, hill.y + Math.sin(x * hill.f + hill.p) * hill.a + Math.sin(x * hill.f * 2.3 + 1) * hill.a * 0.35)
            ctx.lineTo(W, H)
            ctx.closePath()
            ctx.fillStyle = hill.c
            ctx.fill()
        }
        const layers = [
            { n: 4, sp: 0.18, y0: 28, sc: 1.0, a: 0.92 },
            { n: 5, sp: 0.11, y0: 58, sc: 0.75, a: 0.75 },
            { n: 4, sp: 0.06, y0: 88, sc: 0.55, a: 0.55 }
        ]
        for (let li = 0; li < layers.length; li++) {
            const L = layers[li]
            ctx.globalAlpha = L.a
            for (let i = 0; i < L.n; i++) {
                const span = W + 160
                const x = ((i * 170 + tick * L.sp) % span) - 80
                const y = L.y0 + ((i * 13) % 22)
                ctx.fillStyle = "#f7fbff"
                oval(ctx, x, y, 22 * L.sc, 10 * L.sc)
                oval(ctx, x + 16 * L.sc, y + 2, 16 * L.sc, 8 * L.sc)
                oval(ctx, x - 14 * L.sc, y + 3, 14 * L.sc, 7 * L.sc)
            }
        }
        ctx.globalAlpha = 1
    }
    function terrainPath(ctx, hs, W, H) {
        ctx.beginPath()
        ctx.moveTo(0, H)
        if (hs.length) {
            ctx.lineTo(0, hs[0])
            for (let x = 1; x < hs.length; x++) ctx.lineTo(x, hs[x])
            ctx.lineTo(hs.length - 1, H)
        }
        ctx.closePath()
    }
    function drawTerrain(ctx, f, W, H, pal) {
        const hs = f.heights || []
        const craters = f.craters || []
        terrainPath(ctx, hs, W, H)
        const dirt = ctx.createLinearGradient(0, 0, 0, H)
        dirt.addColorStop(0, pal.dirt[0])
        dirt.addColorStop(1, pal.dirt[1])
        ctx.fillStyle = dirt
        ctx.fill()
        ctx.save()
        terrainPath(ctx, hs, W, H)
        ctx.clip()
        for (let band = 0; band < 8; band++) {
            ctx.fillStyle = band % 2 ? pal.dirt[1] : pal.dirt[0]
            ctx.globalAlpha = 0.18
            ctx.fillRect(0, 36 + band * 38, W, 9)
        }
        ctx.globalAlpha = 1
        let s = (f.seed || 1) >>> 0
        for (let i = 0; i < 90; i++) {
            s = mul(s)
            const x = s % W
            s = mul(s)
            const y = (s % H)
            if (!hs.length || y < hs[Math.min(x, hs.length - 1)]) continue
            ctx.fillStyle = pal.dirt[i % 2]
            ctx.globalAlpha = 0.4
            oval(ctx, x, y, 1.6 + (i % 3), 1.1)
        }
        ctx.globalAlpha = 1
        for (let i = 0; i < craters.length; i++) {
            const c = craters[i]
            const g = ctx.createRadialGradient(c.x, c.y - c.r * 0.2, 2, c.x, c.y, c.r + 6)
            g.addColorStop(0, pal.scorch)
            g.addColorStop(0.55, "#4a2814")
            g.addColorStop(1, pal.dirt[1])
            ctx.fillStyle = g
            ctx.beginPath()
            ctx.arc(c.x, c.y, c.r + 5, 0, 6.2832)
            ctx.fill()
        }
        ctx.restore()
        if (hs.length) {
            ctx.beginPath()
            ctx.moveTo(0, hs[0])
            for (let x = 1; x < hs.length; x++) ctx.lineTo(x, hs[x])
            ctx.strokeStyle = pal.grassDark
            ctx.lineWidth = 7
            ctx.lineJoin = "round"
            ctx.stroke()
            ctx.strokeStyle = pal.grass
            ctx.lineWidth = 3.4
            ctx.stroke()
        }
        const ledges = f.ledges || []
        for (let i = 0; i < ledges.length; i++) {
            const L = ledges[i]
            ctx.fillStyle = pal.dirt[0]
            ctx.fillRect(L.x, L.y, L.w, L.h)
            ctx.fillStyle = pal.dirt[1]
            ctx.fillRect(L.x, L.y + L.h * 0.55, L.w, L.h * 0.45)
            ctx.fillStyle = pal.grassDark
            ctx.fillRect(L.x, L.y - 3, L.w, 5)
            ctx.fillStyle = pal.grass
            ctx.fillRect(L.x, L.y - 2, L.w, 3)
        }
        ctx.globalCompositeOperation = "destination-out"
        for (let i = 0; i < craters.length; i++) {
            const c = craters[i]
            ctx.beginPath()
            ctx.arc(c.x, c.y, c.r, 0, 6.2832)
            ctx.fill()
        }
        ctx.globalCompositeOperation = "destination-over"
        const hole = ctx.createLinearGradient(0, 0, 0, H)
        hole.addColorStop(0, pal.sky[0])
        hole.addColorStop(0.7, pal.sky[2])
        hole.addColorStop(1, pal.sky[3])
        ctx.fillStyle = hole
        ctx.fillRect(0, 0, W, H)
        ctx.globalCompositeOperation = "source-over"
        ctx.save()
        terrainPath(ctx, hs, W, H)
        ctx.clip()
        for (let i = 0; i < craters.length; i++) {
            const c = craters[i]
            ctx.beginPath()
            ctx.arc(c.x, c.y, c.r + 1.2, 0, 6.2832)
            ctx.strokeStyle = pal.scorch
            ctx.lineWidth = 5
            ctx.stroke()
            ctx.beginPath()
            ctx.arc(c.x, c.y, Math.max(2, c.r - 1), 0, 6.2832)
            ctx.strokeStyle = "#1a0c08"
            ctx.lineWidth = 2.2
            ctx.stroke()
        }
        ctx.restore()
    }
    function drawWater(ctx, W, H, tick, pal) {
        const base = H - 18
        ctx.beginPath()
        ctx.moveTo(0, H)
        for (let x = 0; x <= W; x += 2) {
            const y = base + Math.sin(x * 0.09 + tick * 0.14) * 2.4 + Math.sin(x * 0.031 + tick * 0.07) * 1.4
            ctx.lineTo(x, y)
        }
        ctx.lineTo(W, H)
        ctx.closePath()
        const wg = ctx.createLinearGradient(0, base - 6, 0, H)
        wg.addColorStop(0, pal.water[0])
        wg.addColorStop(1, pal.water[1])
        ctx.fillStyle = wg
        ctx.fill()
        ctx.beginPath()
        for (let x = 0; x <= W; x += 3) {
            const y = base + Math.sin(x * 0.09 + tick * 0.14) * 2.4 + Math.sin(x * 0.031 + tick * 0.07) * 1.4
            if (x === 0) ctx.moveTo(x, y)
            else ctx.lineTo(x, y)
        }
        ctx.strokeStyle = "#d7f3ff"
        ctx.globalAlpha = 0.85
        ctx.lineWidth = 1.6
        ctx.stroke()
        ctx.globalAlpha = 0.35
        ctx.strokeStyle = "#8fd4f0"
        ctx.beginPath()
        for (let x = 0; x <= W; x += 4) {
            const y = base + 5 + Math.sin(x * 0.07 + tick * 0.11 + 1.2) * 1.6
            if (x === 0) ctx.moveTo(x, y)
            else ctx.lineTo(x, y)
        }
        ctx.stroke()
        ctx.globalAlpha = 1
    }
    function drawBazooka(ctx) {
        ctx.fillStyle = "#4a3724"
        ctx.fillRect(-2, -3.2, 16, 6.4)
        ctx.fillStyle = "#2a2118"
        ctx.fillRect(12, -2.4, 5, 4.8)
        ctx.fillStyle = "#c45c2a"
        ctx.fillRect(-4, -2.2, 4, 4.4)
        ctx.fillStyle = "#1a140e"
        ctx.fillRect(16, -1.4, 3, 2.8)
        ctx.fillStyle = "#6a4a30"
        ctx.fillRect(2, 2.8, 3.2, 4)
    }
    function drawGrenade(ctx, spin) {
        ctx.rotate(spin)
        ctx.fillStyle = "#3d9a4a"
        oval(ctx, 0, 0, 4.4, 5.2)
        ctx.strokeStyle = "#1e5a24"
        ctx.lineWidth = 0.8
        ovalStroke(ctx, 0, 0, 4.4, 5.2)
        ctx.fillStyle = "#2a2a2a"
        ctx.fillRect(-1.4, -7.2, 2.8, 2.4)
        ctx.strokeStyle = "#c8c8c8"
        ctx.lineWidth = 1
        ctx.beginPath()
        ctx.arc(2.2, -7.6, 2.4, 0.2, 3.4)
        ctx.stroke()
    }
    function drawWorm(ctx, w, f, tick) {
        const live = !!w.alive
        const sc = root.wormScale
        const bob = live ? Math.sin(tick * 0.21 + w.id * 1.7) * 1.15 : 0
        const facing = w.facing >= 0 ? 1 : -1
        const peach = live ? "#f3b39a" : "#7a7a7a"
        const pink = live ? "#e08a78" : "#5c5c5c"
        const team = teamColor(w.team)
        ctx.save()
        ctx.translate(w.x, w.y + bob)
        ctx.scale(sc, sc)
        if (!live) ctx.rotate(facing * 1.15)
        ctx.fillStyle = pink
        oval(ctx, facing * -1.2, -5.2, 5.4, 4.2)
        ctx.fillStyle = peach
        oval(ctx, facing * 0.2, -9.6, 5.0, 4.0)
        ctx.fillStyle = pink
        oval(ctx, facing * 0.6, -14.2, 4.6, 4.4)
        ctx.fillStyle = peach
        oval(ctx, facing * 0.4, -19.2, 5.2, 5.4)
        ctx.fillStyle = team
        ctx.fillRect(-4.6, -22.4, 9.2, 2.6)
        ctx.fillStyle = "#1a1a1a"
        ctx.fillRect(-4.6, -23.2, 9.2, 1.1)
        const eyeX = facing * 1.8
        if (live) {
            ctx.fillStyle = "#fff"
            oval(ctx, eyeX, -20.2, 1.7, 1.9)
            oval(ctx, eyeX + facing * 2.6, -20.0, 1.4, 1.6)
            ctx.fillStyle = "#1a1a1a"
            oval(ctx, eyeX + facing * 0.5, -20.2, 0.7, 0.8)
            oval(ctx, eyeX + facing * 3.0, -20.0, 0.6, 0.7)
        } else {
            ctx.strokeStyle = "#2a2a2a"
            ctx.lineWidth = 0.9
            ctx.beginPath(); ctx.moveTo(eyeX - 1.4, -21.4); ctx.lineTo(eyeX + 1.4, -19); ctx.stroke()
            ctx.beginPath(); ctx.moveTo(eyeX - 1.4, -19); ctx.lineTo(eyeX + 1.4, -21.4); ctx.stroke()
        }
        const active = live && f.activeWorm === w.id
        if (active) {
            const ang = Math.atan2(-Math.sin(w.aim), facing * Math.cos(w.aim))
            ctx.save()
            ctx.translate(facing * 5.5, -11.5)
            ctx.rotate(ang)
            ctx.fillStyle = peach
            oval(ctx, -1, 0, 1.6, 1.6)
            const wep = f.weapon || 0
            if (wep === 1 || wep === 5) drawGrenade(ctx, tick * 0.02)
            else if (wep === 2) { ctx.fillStyle = "#3a3a3a"; ctx.fillRect(0, -1.4, 12, 2.8) }
            else if (wep === 3) { ctx.fillStyle = "#e74c3c"; oval(ctx, 3, 0, 3.2, 2.4) }
            else if (wep === 4) { ctx.fillStyle = "#f4e04a"; ctx.fillRect(1, -2, 8, 4) }
            else drawBazooka(ctx)
            ctx.restore()
        } else if (live) {
            ctx.fillStyle = peach
            oval(ctx, facing * 4.2, -8.5, 1.5, 1.5)
            oval(ctx, facing * -3.4, -7.8, 1.4, 1.4)
        }
        ctx.restore()
        if (live) {
            ctx.fillStyle = "#101410"
            ctx.font = "bold 11px sans-serif"
            ctx.textAlign = "center"
            ctx.fillText(String(Math.max(0, w.hp)), w.x + 1, w.y - 32 * sc + bob)
            ctx.fillStyle = team
            ctx.fillText(String(Math.max(0, w.hp)), w.x, w.y - 33 * sc + bob)
            ctx.textAlign = "start"
        }
        if (active) {
            const pulse = 2.2 + Math.sin(tick * 0.28) * 1.6
            ctx.save()
            ctx.translate(w.x, w.y - 42 * sc + bob - pulse)
            ctx.beginPath()
            ctx.moveTo(0, 8)
            ctx.lineTo(-6, 0)
            ctx.lineTo(6, 0)
            ctx.closePath()
            ctx.fillStyle = "#ffe566"
            ctx.strokeStyle = "#3a2a00"
            ctx.lineWidth = 1
            ctx.fill()
            ctx.stroke()
            ctx.restore()
        }
    }
    function drawCrosshair(ctx, x, y, col) {
        ctx.save()
        ctx.strokeStyle = col
        ctx.lineWidth = 1.5
        ctx.beginPath()
        ctx.moveTo(x - 6, y); ctx.lineTo(x - 2, y)
        ctx.moveTo(x + 2, y); ctx.lineTo(x + 6, y)
        ctx.moveTo(x, y - 6); ctx.lineTo(x, y - 2)
        ctx.moveTo(x, y + 2); ctx.lineTo(x, y + 6)
        ctx.stroke()
        ctx.beginPath()
        ctx.arc(x, y, 3.4, 0, 6.2832)
        ctx.stroke()
        ctx.restore()
    }
    function drawDotPath(ctx, pts, col, step) {
        ctx.fillStyle = col
        const n = step || 2
        for (let i = 0; i < pts.length; i += n) {
            const fade = 0.35 + 0.65 * (1 - i / Math.max(1, pts.length))
            ctx.globalAlpha = fade
            oval(ctx, pts[i].x, pts[i].y, 1.35, 1.35)
        }
        ctx.globalAlpha = 1
    }
    function trimAim(pts) {
        if (!pts || pts.length < 2) return pts || []
        const n = Math.max(2, Math.floor(pts.length * 0.6))
        return pts.slice(0, n)
    }
    function ballistic(ox, oy, vx, vy, wind, gravity, steps, hs, waterY) {
        const pts = []
        let x = ox, y = oy
        for (let i = 0; i < steps; i++) {
            vy += gravity
            vx += wind
            x += vx
            y += vy
            pts.push({ x: x, y: y })
            if (y >= waterY) break
            if (hs && hs.length) {
                const ix = Math.max(0, Math.min(hs.length - 1, Math.floor(x)))
                if (y >= hs[ix]) break
            }
        }
        return pts
    }
    function drawAim(ctx, f, w) {
        if (!w || !w.alive || f.over) return
        if (f.proj && f.proj.active) return
        const facing = w.facing >= 0 ? 1 : -1
        const ca = Math.cos(w.aim || 0)
        const sa = Math.sin(w.aim || 0)
        const dx = facing * ca
        const dy = -sa
        const ox = w.x + dx * 10
        const oy = w.y - 8 + dy * 10
        const wep = f.weapon || 0
        const team = teamTint(w.team)
        const hs = f.heights || []
        const waterY = (f.height || 640) - 16
        const power = f.charging ? Math.max(0.1, Math.min(1, f.chargePower || 0.1)) : 0.55
        const speed = 7.5 + 15 * power
        const gravity = 0.20

        if (wep === 1 || wep === 5) {
            const pts = trimAim(ballistic(ox, oy, dx * speed, dy * speed, 0, gravity, 140, hs, waterY))
            drawDotPath(ctx, pts, wep === 5 ? "#fff4a8" : team, 2)
            if (pts.length) drawCrosshair(ctx, pts[pts.length - 1].x, pts[pts.length - 1].y, wep === 5 ? "#fff4a8" : team)
            return
        }
        if (wep === 0) {
            const wind = f.wind || 0
            const pts = trimAim(ballistic(ox, oy, dx * speed, dy * speed, wind, gravity, 110, hs, waterY))
            drawDotPath(ctx, pts, team, 2)
            if (pts.length) drawCrosshair(ctx, pts[pts.length - 1].x, pts[pts.length - 1].y, team)
            return
        }
        if (wep === 2) {
            for (let s = -1; s <= 1; s += 2) {
                const spread = s * 0.14
                const c = Math.cos((w.aim || 0) + spread)
                const si = Math.sin((w.aim || 0) + spread)
                const pdx = facing * c, pdy = -si
                const pts = []
                let x = ox, y = oy
                for (let i = 0; i < 80; i++) {
                    x += pdx * 2.4
                    y += pdy * 2.4
                    pts.push({ x: x, y: y })
                    if (hs.length) {
                        const ix = Math.max(0, Math.min(hs.length - 1, Math.floor(x)))
                        if (y >= hs[ix] || y >= waterY) break
                    }
                }
                const aimPts = trimAim(pts)
                drawDotPath(ctx, aimPts, team, 3)
                if (aimPts.length) drawCrosshair(ctx, aimPts[aimPts.length - 1].x, aimPts[aimPts.length - 1].y, team)
            }
            return
        }
        if (wep === 3) {
            const px = w.x + facing * 18
            const py = w.y - 8
            ctx.strokeStyle = team
            ctx.lineWidth = 2
            ctx.beginPath()
            ctx.moveTo(ox, oy)
            ctx.lineTo(px, py)
            ctx.stroke()
            drawCrosshair(ctx, px, py, team)
            ctx.fillStyle = team
            ctx.globalAlpha = 0.35
            oval(ctx, px, py, 8, 8)
            ctx.globalAlpha = 1
            return
        }
        if (wep === 4) {
            let tx = w.x + facing * 180 * ca
            tx = Math.max(24, Math.min((f.width || 1280) - 24, tx))
            ctx.strokeStyle = team
            ctx.setLineDash([4, 4])
            ctx.lineWidth = 1.4
            const gy = (hs.length ? hs[Math.max(0, Math.min(hs.length - 1, Math.floor(tx)))] : 180) - 6
            const midY = 8 + (gy - 8) * 0.6
            ctx.beginPath()
            ctx.moveTo(tx, 8)
            ctx.lineTo(tx, midY)
            ctx.stroke()
            ctx.setLineDash([])
            drawCrosshair(ctx, tx, midY, team)
            return
        }
        ctx.strokeStyle = team
        ctx.setLineDash([3, 3])
        ctx.lineWidth = 1.4
        ctx.beginPath()
        ctx.moveTo(ox, oy)
        ctx.lineTo(ox + dx * 29, oy + dy * 29)
        ctx.stroke()
        ctx.setLineDash([])
        drawCrosshair(ctx, ox + dx * 29, oy + dy * 29, team)
    }
    function drawRocket(ctx, p, dir, tick) {
        const ang = Math.atan2(dir.dy, dir.dx)
        ctx.save()
        ctx.translate(p.x, p.y)
        ctx.rotate(ang)
        ctx.fillStyle = "#d8d8d8"
        ctx.fillRect(-6, -2.4, 12, 4.8)
        ctx.beginPath()
        ctx.moveTo(6, -2.4); ctx.lineTo(11, 0); ctx.lineTo(6, 2.4)
        ctx.closePath()
        ctx.fillStyle = "#c0392b"
        ctx.fill()
        ctx.fillStyle = "#7a2a18"
        ctx.beginPath(); ctx.moveTo(-6, -2.4); ctx.lineTo(-9, -4.2); ctx.lineTo(-6, 0); ctx.fill()
        ctx.beginPath(); ctx.moveTo(-6, 2.4); ctx.lineTo(-9, 4.2); ctx.lineTo(-6, 0); ctx.fill()
        ctx.fillStyle = "#ffb347"
        ctx.globalAlpha = 0.85
        oval(ctx, -8, 0, 3.2 + (tick % 3) * 0.4, 1.6)
        ctx.restore()
        ctx.globalAlpha = 1
    }
    function drawSpinGrenade(ctx, p, tick) {
        ctx.save()
        ctx.translate(p.x, p.y)
        drawGrenade(ctx, tick * 0.38)
        ctx.restore()
    }
    function drawHud(ctx, f, W, H, hp, n) {
        const y = H - 40
        ctx.fillStyle = "#d0101210"
        ctx.fillRect(0, y, W, 40)
        ctx.fillStyle = "#80ffffff"
        ctx.fillRect(0, y, W, 1)
        const teams = 2
        const barW = 148
        for (let t = 0; t < teams; t++) {
            const x = 8 + t * (barW + 8)
            const max = Math.max(1, (n[t] || 0) * 100)
            ctx.fillStyle = "#1a1a1a"
            ctx.fillRect(x, y + 10, barW, 14)
            ctx.fillStyle = teamColor(t)
            ctx.fillRect(x, y + 10, barW * Math.max(0, hp[t] || 0) / max, 14)
            ctx.fillStyle = "#fff"
            ctx.font = "bold 11px sans-serif"
            ctx.textAlign = "start"
            ctx.fillText(teamName(t).slice(0, 1) + " " + (hp[t] || 0), x + 4, y + 21)
        }
        const sec = Math.max(0, Math.ceil((f.turnTimer || 0) / 30))
        const team = teamName(f.activeTeam)
        ctx.fillStyle = "#f0f6f0"
        ctx.font = "bold 12px sans-serif"
        ctx.textAlign = "center"
        ctx.fillText(team + "  " + sec + "s", W / 2, y + 16)
        if (f.practice) {
            ctx.font = "10px sans-serif"
            ctx.fillStyle = "#c8d8c8"
            ctx.fillText("practice", W / 2, y + 30)
        }
        const wind = f.wind || 0
        const gx = W / 2, gy = 18
        ctx.textAlign = "start"
        ctx.fillStyle = "#d0181c18"
        ctx.fillRect(gx - 62, gy - 10, 124, 20)
        ctx.strokeStyle = "#e8efe9"
        ctx.lineWidth = 1
        ctx.strokeRect(gx - 62, gy - 10, 124, 20)
        const mag = Math.min(1, Math.abs(wind) / 0.15)
        ctx.fillStyle = wind >= 0 ? "#e74c3c" : "#3498db"
        ctx.fillRect(gx, gy - 6, (wind >= 0 ? 1 : -1) * mag * 54, 12)
        ctx.fillStyle = "#f4f8f4"
        ctx.font = "bold 11px sans-serif"
        ctx.textAlign = "center"
        ctx.fillText(wind >= 0 ? ">>> WIND" : "WIND <<<", gx, gy + 5)
        ctx.textAlign = "start"
        const wepName = f.weaponName || "Bazooka"
        ctx.fillStyle = "#e8b04a"
        ctx.fillRect(8, 8, 168, 20)
        ctx.strokeStyle = "#ffe082"
        ctx.strokeRect(8, 8, 168, 20)
        ctx.fillStyle = "#1a1408"
        ctx.font = "bold 11px sans-serif"
        ctx.textAlign = "start"
        ctx.fillText((f.weapon + 1) + "  " + wepName + "  [Tab]", 14, 22)
        if (f.mapName) {
            ctx.fillStyle = "#d0161c18"
            ctx.fillRect(182, 8, 100, 20)
            ctx.fillStyle = "#f0f6f0"
            ctx.fillText(f.mapName, 188, 22)
        }
        if (f.charging) {
            ctx.fillStyle = "#d0161c18"
            ctx.fillRect(W - 120, 8, 112, 14)
            ctx.fillStyle = "#e8b04a"
            ctx.fillRect(W - 120, 8, 112 * (f.chargePower || 0), 14)
            ctx.strokeStyle = "#ffe082"
            ctx.strokeRect(W - 120, 8, 112, 14)
        }
    }

    Canvas {
        id: scr
        anchors.fill: parent
        antialiasing: true
        onPaint: {
            const ctx = getContext("2d")
            const f = root.fr || root.info
            ctx.setTransform(1, 0, 0, 1, 0, 0)
            ctx.clearRect(0, 0, width, height)
            if (!f) {
                ctx.fillStyle = "#121614"
                ctx.fillRect(0, 0, width, height)
                return
            }
            const W = (f.width || (f.stage && f.stage.w) || 1280)
            const H = (f.height || (f.stage && f.stage.h) || 640)
            const pal = root.themeFor(f)
            ctx.fillStyle = pal.sky[0]
            ctx.fillRect(0, 0, width, height)
            const fit = Math.min(width / W, height / H)
            const s = fit * root.camZoom
            let ax = root.camLookX, ay = root.camLookY
            if (root.camFollow) {
                const ws = f.worms || []
                for (let i = 0; i < ws.length; i++) {
                    if (ws[i].id === f.activeWorm) { ax = ws[i].x; ay = ws[i].y; break }
                }
            }
            let ox = width / 2 - ax * s
            let oy = height / 2 - ay * s
            const minOx = Math.min(0, width - W * s)
            const maxOx = Math.max(0, width - W * s)
            const minOy = Math.min(0, height - H * s)
            const maxOy = Math.max(0, height - H * s)
            if (ox < minOx) ox = minOx
            if (ox > maxOx) ox = maxOx
            if (oy < minOy) oy = minOy
            if (oy > maxOy) oy = maxOy
            ctx.save()
            ctx.translate(ox, oy)
            ctx.scale(s, s)
            const tick = f.tick || 0
            root.drawSky(ctx, W, H, tick, pal)
            root.drawTerrain(ctx, f, W, H, pal)
            root.drawWater(ctx, W, H, tick, pal)
            const sm = root.smoke
            for (let i = 0; i < sm.length; i++) {
                const age = tick - sm[i].t
                ctx.globalAlpha = Math.max(0, 0.55 - age * 0.012)
                ctx.fillStyle = "#c8c8c8"
                root.oval(ctx, sm[i].x, sm[i].y, 2.2 + age * 0.18, 2.0 + age * 0.14)
            }
            ctx.globalAlpha = 1
            const worms = f.worms || []
            const hp = [0, 0, 0, 0]
            const n = [0, 0, 0, 0]
            for (let i = 0; i < worms.length; i++) {
                const w = worms[i]
                const t = Math.max(0, Math.min(3, w.team | 0))
                n[t]++; hp[t] += Math.max(0, w.hp)
            }
            for (let i = 0; i < worms.length; i++) {
                if (!worms[i].alive) root.drawWorm(ctx, worms[i], f, tick)
            }
            for (let i = 0; i < worms.length; i++) {
                if (worms[i].alive) root.drawWorm(ctx, worms[i], f, tick)
            }
            for (let i = 0; i < worms.length; i++) {
                if (worms[i].alive && worms[i].id === f.activeWorm) root.drawAim(ctx, f, worms[i])
            }
            if (f.proj && f.proj.active) {
                if (f.proj.weapon === 1 || f.proj.weapon === 5) root.drawSpinGrenade(ctx, f.proj, tick)
                else if (f.proj.weapon === 4) {
                    ctx.fillStyle = "#3a3a3a"
                    root.oval(ctx, f.proj.x, f.proj.y, 4, 5)
                    ctx.fillStyle = "#c0392b"
                    root.oval(ctx, f.proj.x, f.proj.y - 3, 2, 2)
                } else root.drawRocket(ctx, f.proj, root.projDir, tick)
            }
            const db = root.debris || []
            for (let i = 0; i < db.length; i++) {
                const d = db[i]
                const age = tick - d.t
                ctx.globalAlpha = Math.max(0, 1 - age / 28)
                ctx.fillStyle = pal.dirt[1]
                root.oval(ctx, d.x, d.y, d.s, d.s * 0.7)
            }
            const bl = root.blasts
            for (let i = 0; i < bl.length; i++) {
                const b = bl[i]
                const age = tick - b.t
                const k = age / 14
                ctx.globalAlpha = Math.max(0, 1 - k * k)
                ctx.fillStyle = "#fff8e0"
                ctx.beginPath(); ctx.arc(b.x, b.y, 5 + (1 - k) * 10, 0, 6.2832); ctx.fill()
                ctx.fillStyle = "#ff9a2a"
                ctx.globalAlpha = Math.max(0, 0.85 - k)
                ctx.beginPath(); ctx.arc(b.x, b.y, 3 + (1 - k) * 8, 0, 6.2832); ctx.fill()
                ctx.fillStyle = "#5a3a20"
                ctx.globalAlpha = Math.max(0, 0.5 - k)
                root.oval(ctx, b.x - 4, b.y - 8 - k * 10, 5 + k * 4, 3 + k * 3)
            }
            ctx.globalAlpha = 1
            const fl = root.floats
            ctx.font = "bold 10px sans-serif"
            ctx.textAlign = "center"
            for (let i = 0; i < fl.length; i++) {
                const d = fl[i]
                const age = tick - d.t
                ctx.globalAlpha = Math.max(0, 1 - age / 36)
                ctx.fillStyle = "#3a1008"
                const ty = d.y - age * 0.7
                ctx.fillText("-" + d.d, d.x + 1, ty + 1)
                ctx.fillStyle = "#ffef9a"
                ctx.fillText("-" + d.d, d.x, ty)
            }
            ctx.globalAlpha = 1
            ctx.textAlign = "start"
            ctx.restore()
            root.drawHud(ctx, f, width, height, hp, n)
        }
        MouseArea {
            anchors.fill: parent
            enabled: root.screen === "play" || root.screen === "over"
            acceptedButtons: Qt.LeftButton
            hoverEnabled: true
            cursorShape: pressed ? Qt.ClosedHandCursor : Qt.OpenHandCursor
            onPressed: {
                const f = root.fr || root.info
                if (root.camFollow && f && f.worms) {
                    const ws = f.worms
                    for (let i = 0; i < ws.length; i++) {
                        if (ws[i].id === f.activeWorm) {
                            root.camLookX = ws[i].x
                            root.camLookY = ws[i].y
                            break
                        }
                    }
                }
                root.camFollow = false
                root.panLastX = mouse.x
                root.panLastY = mouse.y
                root.keepPlayFocus()
            }
            onPositionChanged: {
                if (!pressed) return
                const f = root.fr || root.info
                const W = (f && (f.width || (f.stage && f.stage.w))) || 1280
                const H = (f && (f.height || (f.stage && f.stage.h))) || 640
                const fit = Math.min(scr.width / W, scr.height / H)
                const sc = Math.max(0.05, fit * root.camZoom)
                root.camLookX -= (mouse.x - root.panLastX) / sc
                root.camLookY -= (mouse.y - root.panLastY) / sc
                root.panLastX = mouse.x
                root.panLastY = mouse.y
                scr.requestPaint()
            }
            onDoubleClicked: {
                root.camFollow = true
                scr.requestPaint()
            }
            onWheel: function (w) {
                if (w.angleDelta.y > 0) root.zoomIn()
                else if (w.angleDelta.y < 0) root.zoomOut()
                w.accepted = true
            }
        }
    }

    // FIRE is a pad (not a Button) so Space never activates zoom. Zoom uses Z / wheel / these pads.
    Rectangle {
        visible: root.screen === "play" || root.screen === "over"
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.margins: 8
        z: 25
        width: 112
        height: 48
        radius: 8
        color: root.kFire ? "#c0392b" : "#e74c3c"
        border.color: "#ffe082"
        border.width: 2
        Text {
            anchors.centerIn: parent
            color: "#fff8e0"
            font.pixelSize: 18
            font.bold: true
            text: root.kFire ? "FIRING" : "FIRE"
        }
        MouseArea {
            anchors.fill: parent
            preventStealing: true
            onPressed: { root.firePadDown = true; root.kFire = true; root.keepPlayFocus() }
            onReleased: { root.firePadDown = false; root.kFire = false; root.keepPlayFocus() }
            onCanceled: { root.firePadDown = false; root.kFire = false }
        }
    }
    Text {
        visible: root.screen === "play"
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.leftMargin: 8
        anchors.bottomMargin: 60
        z: 25
        color: "#f0f6f0"
        font.pixelSize: 11
        font.bold: true
        text: "Space always fires"
    }
    Row {
        visible: root.screen === "play" || root.screen === "over"
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 8
        z: 25
        spacing: 6
        Rectangle {
            width: 40
            height: 36
            radius: 6
            color: "#2a332d"
            border.color: "#7ec86a"
            Text { anchors.centerIn: parent; color: "#f0f6f0"; font.pixelSize: 18; font.bold: true; text: "−" }
            MouseArea {
                anchors.fill: parent
                onClicked: root.zoomOut()
            }
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            color: "#f0f6f0"
            font.pixelSize: 12
            font.bold: true
            text: Math.round(root.camZoom * 100) + "%"
        }
        Rectangle {
            width: 40
            height: 36
            radius: 6
            color: "#2a332d"
            border.color: "#7ec86a"
            Text { anchors.centerIn: parent; color: "#f0f6f0"; font.pixelSize: 18; font.bold: true; text: "+" }
            MouseArea {
                anchors.fill: parent
                onClicked: root.zoomIn()
            }
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            color: "#c8d8c8"
            font.pixelSize: 10
            text: "Z / wheel"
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
                    if (t === 0 || t === 1) return root.teamName(t) + " wins"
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
                    onClicked: { root.onlineTeam = -1; root.startWith({ map: root.mapPayload() }) }
                }
            }
        }
    }

    // Covers GameShell's stock Play/Practice start (stage is hidden on "start").
    // 1P / 2P / Online. Online calls newGame({room,team}) without editing GameShell.qml.
    Item {
        id: modeOverlay
        parent: root
        z: 400
        anchors.fill: parent
        visible: root.screen === "start" || root.screen === "starting"
        Rectangle {
            anchors.fill: parent
            gradient: Gradient {
                GradientStop { position: 0; color: "#4aa3d9" }
                GradientStop { position: 0.55; color: "#7ec8ee" }
                GradientStop { position: 1; color: "#1a3a22" }
            }
        }
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.verticalCenter: parent.verticalCenter
            width: Math.min(parent.width - 40, 540)
            height: modeCol.implicitHeight + 40
            color: "#e0161c14"
            radius: 14
            border.color: "#48a832"
            border.width: 2
            Column {
                id: modeCol
                anchors.centerIn: parent
                width: parent.width - 40
                spacing: 14
                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    source: root.icon
                    width: 96
                    height: 96
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                }
                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    color: "#ffe566"
                    font.pixelSize: 30
                    font.bold: true
                    text: "Worms"
                }
                Text {
                    width: parent.width
                    wrapMode: Text.Wrap
                    horizontalAlignment: Text.AlignHCenter
                    color: "#e8efe9"
                    font.pixelSize: 13
                    text: root.screen === "starting" ? "Starting…" : (root.message ? root.message : "Pick a map, then a mode. 1P vs AI, 2P hot-seat, or Online Red vs Blue.")
                }
                Rectangle {
                    width: parent.width
                    height: mapInner.implicitHeight + 24
                    color: "#33101810"
                    radius: 10
                    border.color: "#7ec86a"
                    border.width: 1
                    Column {
                        id: mapInner
                        anchors.centerIn: parent
                        width: parent.width - 24
                        spacing: 8
                        Text {
                            width: parent.width
                            color: "#c8d4cc"
                            font.pixelSize: 11
                            font.bold: true
                            horizontalAlignment: Text.AlignHCenter
                            text: "MAP"
                        }
                        Grid {
                            columns: 3
                            spacing: 8
                            anchors.horizontalCenter: parent.horizontalCenter
                            Repeater {
                                model: root.mapChoices
                                LogosButton {
                                    text: index === 0 ? "Random" : (modelData + " · " + root.mapLevels[index - 1])
                                    enabled: root.screen === "start"
                                    onClicked: root.pickMap = index - 1
                                }
                            }
                        }
                        Text {
                            width: parent.width
                            color: "#ffe566"
                            font.pixelSize: 12
                            font.bold: true
                            horizontalAlignment: Text.AlignHCenter
                            text: root.pickMap < 0 ? "Random" : (root.mapNames[root.pickMap] + "  ·  " + root.mapLevels[root.pickMap] + " levels")
                        }
                    }
                }
                Rectangle {
                    width: parent.width
                    height: playInner.implicitHeight + 24
                    color: "#33101810"
                    radius: 10
                    border.color: "#7ec86a"
                    border.width: 1
                    Column {
                        id: playInner
                        anchors.centerIn: parent
                        width: parent.width - 24
                        spacing: 8
                        Text {
                            width: parent.width
                            color: "#c8d4cc"
                            font.pixelSize: 11
                            font.bold: true
                            horizontalAlignment: Text.AlignHCenter
                            text: "PLAY"
                        }
                        Grid {
                            columns: 2
                            spacing: 8
                            anchors.horizontalCenter: parent.horizontalCenter
                            LogosButton {
                                text: "1P vs AI"
                                enabled: root.screen === "start"
                                onClicked: { root.showOnline = false; root.onlineTeam = -1; root.startWith({ practice: true, map: root.mapPayload() }) }
                            }
                            LogosButton {
                                text: "2P Hot-Seat"
                                enabled: root.screen === "start"
                                onClicked: { root.showOnline = false; root.onlineTeam = -1; root.startWith({ map: root.mapPayload() }) }
                            }
                            LogosButton {
                                text: "Online Match"
                                enabled: root.screen === "start"
                                onClicked: root.showOnline = true
                            }
                        }
                        Column {
                            visible: root.showOnline
                            width: parent.width
                            spacing: 8
                            TextField {
                                id: roomCode
                                width: parent.width
                                placeholderText: "Room code"
                                color: "#e8efe9"
                                placeholderTextColor: "#6f7d72"
                                background: Rectangle { color: "#1a201c"; border.color: "#2a332d"; radius: 4 }
                            }
                            Text {
                                width: parent.width
                                wrapMode: Text.Wrap
                                color: "#c8d4cc"
                                font.pixelSize: 12
                                horizontalAlignment: Text.AlignHCenter
                                text: "Same room code, join as Red or Blue. Needs delivery_module. 1P and 2P stay local."
                            }
                            Flow {
                                width: parent.width
                                spacing: 8
                                LogosButton {
                                    text: "Join as Red"
                                    enabled: root.screen === "start" && roomCode.text.replace(/[^A-Za-z0-9_-]/g, "").length > 0
                                    onClicked: root.startOnline(0)
                                }
                                LogosButton {
                                    text: "Join as Blue"
                                    enabled: root.screen === "start" && roomCode.text.replace(/[^A-Za-z0-9_-]/g, "").length > 0
                                    onClicked: root.startOnline(1)
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
