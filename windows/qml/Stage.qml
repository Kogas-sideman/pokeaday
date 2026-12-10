// Stage.qml - everything on screen, on a 1280 x 720 stage. Main.qml scales it to fit the window.
//
//   0-56     the header, all the way across
//   left     x 0-704: the name, the big picture, RANDOM and TODAY
//   right    x 704-1280: the tabs and the page
import QtQuick
import Pokedex

FocusScope {
    id: stage
    width: 1280
    height: 720
    focus: true

    Rectangle { anchors.fill: parent; color: Theme.bg }
    Header { id: header }

    // ===================== LEFT =====================
    NameBar { id: nameBar; y: 56; width: 704; focus: true }
    ArtPanel { id: artPanel; y: 131; width: 704; height: 515 }
    Footer { id: footer; y: 646; width: 704 }
    Rectangle { x: 703; y: 56; width: 1; height: 664; color: Theme.line }

    // ===================== RIGHT =====================
    PageTabs { id: tabs; x: 704; y: 56; width: 576 }
    Item {
        id: pages
        x: 704; y: 131; width: 576; height: 589
        DexPage { id: dexPage; anchors.fill: parent; visible: tabs.current === 0 }
        StatsPage { anchors.fill: parent; visible: tabs.current === 1 }
        EvoPage { anchors.fill: parent; visible: tabs.current === 2; shiny: artPanel.shiny }
        FormsPage { anchors.fill: parent; visible: tabs.current === 3; shiny: artPanel.shiny }
        AnatomyPage { anchors.fill: parent; visible: tabs.current === 4; shiny: artPanel.shiny }
        MorePage { anchors.fill: parent; visible: tabs.current === 5; shiny: artPanel.shiny }
    }

    // ===================== THINGS THAT OPEN ON TOP =====================
    // The dex tracker covers everything, the list covers the right side, the trainer card covers those,
    // and settings cover it all.

    TrackerView {
        id: trackerView
        anchors.fill: parent
        z: 10
        onClosed: stage.restoreFocus()
    }
    SearchList {
        id: searchList
        x: 704; y: 56; width: 576; height: 664
        z: 20
        onClosed: stage.restoreFocus()
    }
    BiomePage {
        id: biomePage
        anchors.fill: parent
        z: 22
        onClosed: stage.restoreFocus()
    }
    TrainerCard {
        id: trainerCard
        anchors.fill: parent
        z: 25
        onClosed: stage.restoreFocus()
    }
    SettingsMenu {
        id: settingsMenu
        anchors.fill: parent
        z: 30
        onClosed: stage.restoreFocus()
        onTrainerCardRequested: trainerCard.open()
    }
    // The rare-day reveal, over everything, on a shiny day until you've seen it
    Reveal {
        id: reveal
        anchors.fill: parent
        z: 40
        onClosed: stage.restoreFocus()
    }
    Component.onCompleted: if (Dex.revealPending) reveal.open()
    Connections { target: Dex; function onRevealChanged() { if (Dex.revealPending) reveal.open() } }

    Connections { target: nameBar; function onListRequested() { searchList.open("") } }
    Connections { target: header; function onCardRequested() { trainerCard.open() } }
    Connections { target: header; function onBiomeRequested() { biomePage.open(Dex.livesHere[0] || "grassland") } }
    Connections { target: dexPage; function onBiomeRequested(id) { biomePage.open(id) } }
    Connections { target: header; function onTrackerRequested() { trackerView.open() } }
    Connections { target: header; function onSettingsRequested() { settingsMenu.open() } }

    // A new Pokemon (or form) on screen says its cry, if cries are on
    property int lastCry: 0
    Connections {
        target: Dex
        function onChanged() {
            const form = Dex.pokemon.forms[Dex.form]
            if (!form || form.key === stage.lastCry) return
            stage.lastCry = form.key
            if (Settings.criesOn && stage.visible) Cries.play(form.key, Dex.id)
        }
    }

    // ===================== GETTING AROUND WITH THE ARROW KEYS =====================
    // Like a TV menu: an arrow key moves the highlight to the nearest thing you can press in that
    // direction. Only things on the top screen count, so a menu that's open keeps the highlight in it.

    // What's on top right now: the reveal, the settings, the trainer card, the list, the tracker, or the main screen
    function topScreen() {
        if (reveal.shown) return reveal
        if (settingsMenu.shown) return settingsMenu
        if (trainerCard.shown) return trainerCard
        if (biomePage.shown) return biomePage
        if (searchList.shown) return searchList
        if (trackerView.shown) return trackerView
        return stage
    }

    // Everything you could move the highlight to
    function focusables() {
        const found = []
        const look = (item) => {
            for (let i = 0; i < item.children.length; i++) {
                const child = item.children[i]
                if (!child.visible) continue
                if ((child === trackerView || child === searchList || child === settingsMenu || child === reveal || child === trainerCard || child === biomePage) && child !== topScreen()) continue
                if (child.activeFocusOnTab && child.enabled) found.push(child)
                else look(child)
            }
        }
        const top = topScreen()
        if (top === stage) look(stage)
        else look(top)
        return found
    }

    function box(item) {
        const corner = item.mapToItem(stage, 0, 0)
        return { x: corner.x, y: corner.y, w: item.width, h: item.height }
    }

    // The nearest thing in that direction ("left", "right", "up" or "down"), or null
    function neighbor(from, direction) {
        const a = box(from)
        let best = null, bestScore = Infinity
        for (const item of focusables()) {
            if (item === from) continue
            const b = box(item)
            let ahead, gap
            if (direction === "right" || direction === "left") {
                ahead = direction === "right" ? b.x - (a.x + a.w) : a.x - (b.x + b.w)
                gap = Math.max(0, Math.max(a.y, b.y) - Math.min(a.y + a.h, b.y + b.h))      // 0 if they line up
            } else {
                ahead = direction === "down" ? b.y - (a.y + a.h) : a.y - (b.y + b.h)
                gap = Math.max(0, Math.max(a.x, b.x) - Math.min(a.x + a.w, b.x + b.w))
            }
            if (ahead < -4) continue                    // not in that direction
            const score = Math.max(0, ahead) + gap * 3
            if (score < bestScore) { bestScore = score; best = item }
        }
        return best
    }

    // The thing with the highlight now, or the name if nothing has it
    function currentFocusable() {
        const list = focusables()
        for (let item = stage.Window.activeFocusItem; item; item = item.parent)
            if (list.includes(item)) return item
        return topScreen() === stage ? nameBar.nameItem : (list[0] || null)
    }

    function move(direction) {
        const next = neighbor(currentFocusable(), direction)
        if (next) next.forceActiveFocus()
    }

    // After something closes: the highlight goes back to whatever's on top
    function restoreFocus() {
        if (trainerCard.shown) trainerCard.focusFirst()
        else if (biomePage.shown) biomePage.open(biomePage.biome)
        else if (searchList.shown) searchList.focusBox()
        else if (trackerView.shown) trackerView.focusGrid()
        else nameBar.nameItem.forceActiveFocus()
    }

    // Esc or Backspace: close what's on top, or go back to the tabs
    function back() {
        if (reveal.shown) reveal.close()
        else if (settingsMenu.shown) settingsMenu.close()
        else if (trainerCard.shown) trainerCard.close()
        else if (biomePage.shown) biomePage.close()
        else if (searchList.shown) searchList.close()
        else if (trackerView.shown) trackerView.close()
        else tabs.focusCurrent()
    }

    Keys.onPressed: (event) => {
        switch (event.key) {
        case Qt.Key_Left: move("left"); break
        case Qt.Key_Right: move("right"); break
        case Qt.Key_Up: move("up"); break
        case Qt.Key_Down: move("down"); break
        case Qt.Key_Escape:
        case Qt.Key_Back:
        case Qt.Key_Backspace: back(); break
        case Qt.Key_PageDown: tabs.step(1); break
        case Qt.Key_PageUp: tabs.step(-1); break
        case Qt.Key_Home: Dex.today(); break
        default:
            // Just start typing a name, number or type to search
            if (topScreen() === stage && event.text.length === 1 && /[A-Za-z0-9#\u00e9]/.test(event.text)
                    && !(event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier))) {
                searchList.open(event.text)
                break
            }
            return
        }
        event.accepted = true
    }
}
