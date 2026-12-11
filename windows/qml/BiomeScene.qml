// BiomeScene.qml - a little painted picture of a biome: its sky, then flat shapes for the land (hills,
// trees, waves, rocks, buildings...) and dots for suns, bubbles, stars and snow. Drawn for this app, on a
// 1000 x 200 canvas that's stretched to fit. Only gradients and flat shapes, so it's cheap on a Pi.
import QtQuick
import QtQuick.Shapes

Item {
    id: scene
    property string biome: "grassland"
    clip: true

    // A row of triangles along the ground: trees, spikes, peaks...
    function teeth(step, width, base, top, offset) {
        const shapes = []
        for (let x = offset || 0; x < 1000; x += step)
            shapes.push([[x, base], [x + width / 2, top], [x + width, base]])
        return shapes
    }
    // A wavy band from y down to the bottom
    function waves(y, height, count) {
        const points = [[0, 200], [0, y]]
        for (let i = 0; i <= count * 2; i++) points.push([i * 1000 / (count * 2), y + (i % 2 ? height : 0)])
        points.push([1000, 200])
        return points
    }
    function ground(points) { return [[0, 200]].concat(points).concat([[1000, 200]]) }
    // Little dots scattered the same way every time
    function scatter(count, color, size, top, bottom, seed) {
        const dots = []
        let n = seed || 7
        for (let i = 0; i < count; i++) {
            n = (n * 9301 + 49297) % 233280
            const x = n / 233280 * 1000
            n = (n * 9301 + 49297) % 233280
            dots.push({ x: x, y: top + n / 233280 * (bottom - top), r: size, color: color, opacity: 0.85 })
        }
        return dots
    }

    // Each scene: its sky (top and bottom colors), its shapes (each a color and a list of points), and dots
    readonly property var scenes: ({
        "grassland": { sky: ["#8EC9F0", "#D2EEFB"],
            dots: [{ x: 850, y: 42, r: 26, color: "#FFE38A", opacity: 1 }],
            layers: [{ color: "#8CC766", shapes: [ground([[0, 140], [200, 112], [420, 136], [650, 104], [1000, 130]])] },
                     { color: "#5DA046", shapes: [ground([[0, 172], [300, 150], [600, 170], [1000, 150]])] }] },
        "forest": { sky: ["#A7D8C4", "#E3F4E6"], dots: [],
            layers: [{ color: "#4C8C56", shapes: teeth(70, 70, 170, 88, -20) },
                     { color: "#2E6338", shapes: teeth(95, 95, 205, 108, 20) },
                     { color: "#24502B", shapes: [ground([[0, 188], [1000, 186]])] }] },
        "jungle": { sky: ["#5FA36A", "#B4DE97"], dots: [],
            layers: [{ color: "#2F7A3A", shapes: [[[0, 0], [1000, 0], [1000, 40], [900, 72], [800, 44], [700, 82], [600, 50],
                                                   [500, 86], [400, 54], [300, 92], [200, 50], [100, 80], [0, 50]]] },
                     { color: "#3E8C3C", shapes: teeth(60, 14, 92, 160, 30) },
                     { color: "#24602E", shapes: [ground([[0, 150], [80, 172], [150, 130], [240, 176], [330, 140], [420, 182],
                                                          [520, 134], [610, 176], [700, 140], [800, 178], [890, 138], [1000, 166]])] }] },
        "swamp": { sky: ["#8FA38A", "#CBD3B7"],
            dots: [{ x: 210, y: 172, r: 16, color: "#7FA85F", opacity: 1 }, { x: 560, y: 180, r: 12, color: "#7FA85F", opacity: 1 },
                   { x: 820, y: 170, r: 18, color: "#7FA85F", opacity: 1 }],
            layers: [{ color: "#6B7F5E", shapes: [ground([[0, 140], [300, 128], [700, 142], [1000, 126]])] },
                     { color: "#4A6650", shapes: [ground([[0, 156], [1000, 152]])] },
                     { color: "#3E5A33", shapes: teeth(48, 8, 160, 104, 12) }] },
        "waters-edge": { sky: ["#9FD3F5", "#E3F4FC"], dots: [],
            layers: [{ color: "#4A9BD6", shapes: [ground([[0, 128], [1000, 124]])] },
                     { color: "#7FC0EA", shapes: [ground([[0, 146], [500, 142], [1000, 148]])] },
                     { color: "#E8D3A0", shapes: [ground([[0, 160], [280, 150], [440, 172], [600, 200]])] },
                     { color: "#6DAE4F", shapes: [ground([[0, 176], [200, 166], [330, 186], [420, 200]])] }] },
        "sea": { sky: ["#6FB6E8", "#C2E4F8"],
            dots: [{ x: 160, y: 46, r: 22, color: "#FFF4C2", opacity: 1 }],
            layers: [{ color: "#2F78C4", shapes: [ground([[0, 110], [1000, 110]])] },
                     { color: "#4C90D8", shapes: [waves(130, 10, 8)] },
                     { color: "#2462A8", shapes: [waves(160, 12, 6)] }] },
        "deep-sea": { sky: ["#0B1D3A", "#173C6E"],
            dots: scatter(14, "#6FA8E8", 5, 20, 170, 3),
            layers: [{ color: "#1C4A80", shapes: [[[380, 0], [460, 0], [560, 200], [420, 200]], [[640, 0], [690, 0], [760, 200], [660, 200]]] },
                     { color: "#0A1528", shapes: [ground([[0, 184], [300, 174], [600, 190], [1000, 176]])] },
                     { color: "#2F5E3F", shapes: teeth(140, 12, 186, 140, 60) }] },
        "cave": { sky: ["#2A2430", "#4A4050"],
            dots: scatter(6, "#8FD3E8", 4, 120, 175, 11),
            layers: [{ color: "#1C1820", shapes: teeth(60, 40, 0, 46, 0) },
                     { color: "#3A3240", shapes: [ground([[0, 168], [250, 158], [500, 172], [760, 160], [1000, 170]])] },
                     { color: "#2A2430", shapes: teeth(130, 30, 172, 136, 40) }] },
        "mountain": { sky: ["#A8C8E8", "#E8EFF7"], dots: [],
            layers: [{ color: "#7A8794", shapes: [ground([[0, 150], [150, 62], [300, 140], [450, 40], [620, 140], [780, 70], [1000, 150]])] },
                     { color: "#F4F7FA", shapes: [[[127, 74], [150, 62], [173, 74]], [[418, 58], [450, 40], [482, 58]], [[757, 82], [780, 70], [803, 82]]] },
                     { color: "#5E6A55", shapes: [ground([[0, 176], [400, 150], [1000, 172]])] }] },
        "snow": { sky: ["#C9DDEF", "#F2F7FC"],
            dots: scatter(24, "#FFFFFF", 3, 10, 120, 5),
            layers: [{ color: "#B8CDE0", shapes: [ground([[0, 130], [200, 80], [380, 128], [600, 70], [820, 126], [1000, 92]])] },
                     { color: "#E3EDF6", shapes: [ground([[0, 160], [500, 140], [1000, 158]])] },
                     { color: "#FFFFFF", shapes: [ground([[0, 182], [300, 170], [700, 184], [1000, 172]])] }] },
        "desert": { sky: ["#F6C56E", "#FCE9BC"],
            dots: [{ x: 780, y: 52, r: 34, color: "#FFF4CC", opacity: 1 }],
            layers: [{ color: "#E8B46A", shapes: [ground([[0, 150], [250, 118], [500, 156], [750, 116], [1000, 146]])] },
                     { color: "#C98B3F", shapes: [ground([[0, 180], [350, 160], [700, 182], [1000, 166]])] }] },
        "volcano": { sky: ["#4A2624", "#C2603A"],
            dots: [{ x: 500, y: 74, r: 70, color: "#FF9A4A", opacity: 0.3, back: true }],
            layers: [{ color: "#3A2A28", shapes: [[[240, 200], [430, 70], [570, 70], [760, 200]]] },
                     { color: "#FF7A2E", shapes: [[[430, 70], [470, 92], [530, 92], [570, 70]], [[488, 92], [502, 92], [470, 200], [450, 200]]] },
                     { color: "#241A18", shapes: [ground([[0, 176], [240, 170], [760, 172], [1000, 168]])] }] },
        "rough-terrain": { sky: ["#E8C9A0", "#F6E8D3"], dots: [],
            layers: [{ color: "#B5764A", shapes: [ground([[0, 140], [80, 140], [100, 100], [260, 100], [280, 140], [520, 140], [540, 88],
                                                          [700, 88], [720, 140], [1000, 140]])] },
                     { color: "#8A5A3A", shapes: [ground([[0, 176], [180, 168], [400, 180], [650, 166], [1000, 178]])] },
                     { color: "#6E4630", shapes: teeth(170, 50, 182, 156, 70) }] },
        "sky": { sky: ["#5EA8F0", "#D3EAFD"],
            dots: [{ x: 160, y: 120, r: 30, color: "#FFFFFF", opacity: 0.95 }, { x: 205, y: 108, r: 38, color: "#FFFFFF", opacity: 0.95 },
                   { x: 250, y: 124, r: 28, color: "#FFFFFF", opacity: 0.95 }, { x: 640, y: 64, r: 24, color: "#FFFFFF", opacity: 0.9 },
                   { x: 680, y: 54, r: 32, color: "#FFFFFF", opacity: 0.9 }, { x: 722, y: 68, r: 22, color: "#FFFFFF", opacity: 0.9 }],
            layers: [{ color: "#FFFFFF", shapes: [ground([[0, 186], [250, 176], [520, 190], [800, 178], [1000, 186]])] },
                     { color: "#E6F2FC", shapes: [ground([[0, 194], [1000, 192]])] }] },
        "urban": { sky: ["#F0A86E", "#FCD9AC"],
            dots: scatter(16, "#FFE08A", 3, 120, 170, 9),
            layers: [{ color: "#6A5C70", shapes: [ground([[0, 120], [90, 120], [90, 90], [180, 90], [180, 110], [290, 110], [290, 70], [360, 70],
                                                          [360, 116], [480, 116], [480, 84], [600, 84], [600, 104], [720, 104], [720, 60],
                                                          [790, 60], [790, 112], [900, 112], [900, 92], [1000, 92]])] },
                     { color: "#3B3F55", shapes: [ground([[0, 150], [140, 150], [140, 124], [260, 124], [260, 140], [420, 140], [420, 112],
                                                          [520, 112], [520, 146], [680, 146], [680, 126], [830, 126], [830, 144], [1000, 144]])] }] },
        "area-zero": { sky: ["#123232", "#5FA894"],
            dots: scatter(18, "#B8FFF0", 3, 120, 186, 29).concat([{ x: 500, y: 150, r: 90, color: "#7FFFE0", opacity: 0.2, back: true }]),
            layers: [{ color: "#1D4A40", shapes: [ground([[0, 40], [120, 60], [200, 120], [300, 150], [700, 150], [800, 120], [880, 60], [1000, 40]])] },
                     { color: "#6FE3D0", shapes: [[[380, 168], [400, 110], [420, 168]], [[470, 170], [500, 88], [530, 170]],
                                                   [[580, 168], [598, 120], [616, 168]], [[230, 176], [244, 140], [258, 176]],
                                                   [[740, 176], [756, 136], [772, 176]]] },
                     { color: "#173A33", shapes: [ground([[0, 186], [300, 170], [700, 172], [1000, 186]])] }] },
        "unknown": { sky: ["#0C0A1A", "#2A1F4E"],
            dots: scatter(40, "#FFFFFF", 2, 6, 194, 13).concat([{ x: 500, y: 100, r: 60, color: "#7B5CE0", opacity: 0.25, back: true }]),
            layers: [{ color: "#1C1636", shapes: [ground([[0, 186], [1000, 182]])] },
                     { color: "#2D2458", shapes: teeth(200, 120, 200, 176, 40) }],
            mark: "?" }
    })

    readonly property bool known: scenes[biome] !== undefined
    readonly property var current: scenes[biome] || scenes["grassland"]
    readonly property color skyTop: current.sky[0]
    readonly property color skyBottom: current.sky[1]
    readonly property int layerCount: current.layers.length

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0; color: scene.skyTop }
            GradientStop { position: 1; color: scene.skyBottom }
        }
    }

    // Everything else is drawn on 1000 x 200 and stretched to the scene's size
    Item {
        width: 1000; height: 200
        transform: Scale { xScale: scene.width / 1000; yScale: scene.height / 200 }

        component Dot: Rectangle {
            property var dot
            x: dot.x - dot.r; y: dot.y - dot.r
            width: dot.r * 2; height: width; radius: dot.r
            color: dot.color; opacity: dot.opacity
        }
        Repeater {                                  // glows that sit behind the land
            model: scene.current.dots.filter(d => d.back)
            Dot { dot: modelData }
        }
        Repeater {
            model: scene.current.layers
            Repeater {
                readonly property color layerColor: modelData.color
                model: modelData.shapes
                Shape {
                    anchors.fill: parent
                    ShapePath {
                        strokeWidth: -1
                        fillColor: layerColor
                        PathPolyline { path: modelData.map(p => Qt.point(p[0], p[1])) }
                    }
                }
            }
        }
        Repeater {                                  // suns, windows, bubbles, snow and stars, in front
            model: scene.current.dots.filter(d => !d.back)
            Dot { dot: modelData }
        }
    }

    Text {
        visible: scene.current.mark !== undefined
        anchors.centerIn: parent
        text: scene.current.mark || ""
        color: "#C9B8FF"
        font { family: "JetBrains Mono"; pixelSize: scene.height * 0.55; weight: Font.ExtraBold }
    }
}
