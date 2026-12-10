// Icon.qml - the app's little pictures, drawn as lines and shapes so they stay sharp at any size
// and can be any color. Each is drawn on a 22 x 22 grid, like in the old app, except the person,
// who stands on a 94 x 220 one.
//     Icon { name: "gear"; color: Theme.dim; width: 22; height: 22 }
import QtQuick
import QtQuick.Shapes

Item {
    id: icon
    property string name
    property color color: Theme.text

    // Each part is a path in SVG style: "w" is the line width, or 0 for a filled shape
    readonly property var drawings: ({
        art: [{ w: 2, d: "M4,4 H18 Q20,4 20,6 V16 Q20,18 18,18 H4 Q2,18 2,16 V6 Q2,4 4,4 Z" },
              { w: 0, d: "M13.5,8.2 A1.7,1.7 0 1,0 16.9,8.2 A1.7,1.7 0 1,0 13.5,8.2 Z M3.5,17 L8.5,9 L12,14 L14,12 L18.5,17 Z" }],
        dex: [{ w: 2, d: "M11,6 L7,4.2 L2,4.2 L2,16.2 L7,16.2 L11,18 L15,16.2 L20,16.2 L20,4.2 L15,4.2 Z M11,6 L11,18" },
              { w: 1.4, d: "M4.6,8.4 H8 M14,8.4 H17.4 M4.6,12 H8 M14,12 H17.4" }],
        stats: [{ w: 0, d: "M2,12 h4.5 v7.5 h-4.5 Z M8.8,3 h4.5 v16.5 h-4.5 Z M15.6,8 h4.5 v11.5 h-4.5 Z" }],
        evo: [{ w: 3, d: "M4,10.5 L11,3.5 L18,10.5 M4,18 L11,11 L18,18" }],
        forms: [{ w: 2, d: "M8,5 L8,4.5 L9.5,3 L17.5,3 L19,4.5 L19,11.5 L17.5,13" },
                { w: 0, d: "M4.5,8 H12.5 Q15,8 15,10.5 V17.5 Q15,20 12.5,20 H4.5 Q2,20 2,17.5 V10.5 Q2,8 4.5,8 Z" }],
        leaf: [{ w: 2, d: "M4,18 Q4,5 18,4 Q18,16 6,17 Z" }, { w: 2, d: "M4,18 L12,10" }],
        body: [{ w: 2, d: "M8.5,5 A2.5,2.5 0 1,0 13.5,5 A2.5,2.5 0 1,0 8.5,5 Z" },
               { w: 2, d: "M6.5,20 L6.5,13 Q6.5,9.5 11,9.5 Q15.5,9.5 15.5,13 L15.5,20 M11,13 L11,20" }],
        more: [{ w: 2, d: "M2.2,11 A8.8,8.8 0 1,0 19.8,11 A8.8,8.8 0 1,0 2.2,11 Z" },
               { w: 0, d: "M9.5,6.8 A1.5,1.5 0 1,0 12.5,6.8 A1.5,1.5 0 1,0 9.5,6.8 Z M9.8,10 h2.4 v6.6 h-2.4 Z" }],
        left: [{ w: 0, d: "M15,3 L15,19 L5.5,11 Z" }],
        right: [{ w: 0, d: "M7,3 L7,19 L16.5,11 Z" }],
        down: [{ w: 0, d: "M3,7 L19,7 L11,16 Z" }],
        star: [{ w: 0, d: "M11,0 L13.8,8.2 L22,11 L13.8,13.8 L11,22 L8.2,13.8 L0,11 L8.2,8.2 Z" }],
        card: [{ w: 2, d: "M4,4 H18 Q20,4 20,6 V16 Q20,18 18,18 H4 Q2,18 2,16 V6 Q2,4 4,4 Z" },
               { w: 0, d: "M5.2,8.6 A2.3,2.3 0 1,0 9.8,8.6 A2.3,2.3 0 1,0 5.2,8.6 Z M4.6,15 Q4.6,11.6 7.5,11.6 Q10.4,11.6 10.4,15 Z" },
               { w: 1.6, d: "M12.5,8 H17.5 M12.5,11 H17.5 M12.5,14 H16" }],
        grid: [{ w: 0, d: "M3,3 h6.5 v6.5 h-6.5 Z M12.5,3 h6.5 v6.5 h-6.5 Z M3,12.5 h6.5 v6.5 h-6.5 Z M12.5,12.5 h6.5 v6.5 h-6.5 Z" }],
        gear: [{ w: 2.6, d: "M6,11 A5,5 0 1,0 16,11 A5,5 0 1,0 6,11 Z" },
               { w: 3, d: "M17.60,11.00 L19.20,11.00 M15.67,15.67 L16.80,16.80 M11.00,17.60 L11.00,19.20 M6.33,15.67 L5.20,16.80 M4.40,11.00 L2.80,11.00 M6.33,6.33 L5.20,5.20 M11.00,4.40 L11.00,2.80 M15.67,6.33 L16.80,5.20" }],
        close: [{ w: 2.6, d: "M5,5 L17,17 M17,5 L5,17" }],
        sun: [{ w: 0, d: "M6.6,11 A4.4,4.4 0 1,0 15.4,11 A4.4,4.4 0 1,0 6.6,11 Z" },
              { w: 2, d: "M18.20,11.00 L20.40,11.00 M16.09,16.09 L17.65,17.65 M11.00,18.20 L11.00,20.40 M5.91,16.09 L4.35,17.65 M3.80,11.00 L1.60,11.00 M5.91,5.91 L4.35,4.35 M11.00,3.80 L11.00,1.60 M16.09,5.91 L17.65,4.35" }],
        shuffle: [{ w: 2, d: "M2,6 L6,6 L13,16 L17,16 M2,16 L6,16 L7.8,13.4 M11.2,8.6 L13,6 L17,6" },
                  { w: 0, d: "M16,2.5 L21,6 L16,9.5 Z M16,12.5 L21,16 L16,19.5 Z" }],
        search: [{ w: 2.4, d: "M3.5,9.5 A6,6 0 1,0 15.5,9.5 A6,6 0 1,0 3.5,9.5 Z M14.2,14.2 L19,19" }],
        // each part on its own, so overlapping parts can't leave gaps
        person: [{ w: 0, d: "M35,14 A12,14 0 1,0 59,14 A12,14 0 1,0 35,14 Z" },
                 { w: 0, d: "M42,24 h10 v14 h-10 Z" },
                 { w: 0, d: "M37,34 H57 Q70,34 70,47 V99 Q70,112 57,112 H37 Q24,112 24,99 V47 Q24,34 37,34 Z" },
                 { w: 0, d: "M26,90 L68,90 L69,122 L25,122 Z" },
                 { w: 0, d: "M45.5,116 L25,116 L30,212 L42,212 Z" },
                 { w: 0, d: "M48.5,116 L69,116 L64,212 L52,212 Z" },
                 { w: 0, d: "M28,207 h11 Q43,207 43,211 v4 Q43,219 39,219 h-11 Q24,219 24,215 v-4 Q24,207 28,207 Z" },
                 { w: 0, d: "M55,207 h11 Q70,207 70,211 v4 Q70,219 66,219 h-11 Q51,219 51,215 v-4 Q51,207 55,207 Z" },
                 { w: 11, d: "M28,43 L17,76 L15,108 M66,43 L77,76 L79,108" }],
        cry: [{ w: 0, d: "M3,8 H7 L12,4 V18 L7,14 H3 Z" },
              { w: 2, d: "M15,8 Q17,11 15,14 M17.5,5.5 Q21,11 17.5,16.5" }]
    })

    readonly property size grid: name === "person" ? Qt.size(94, 220) : Qt.size(22, 22)

    Repeater {
        model: icon.drawings[icon.name] || []
        Shape {
            width: icon.grid.width
            height: icon.grid.height
            transform: Scale { xScale: icon.width / icon.grid.width; yScale: icon.height / icon.grid.height }
            ShapePath {
                strokeWidth: modelData.w > 0 ? modelData.w : -1
                strokeColor: modelData.w > 0 ? icon.color : "transparent"
                fillColor: modelData.w > 0 ? "transparent" : icon.color
                fillRule: ShapePath.WindingFill            // where parts overlap, it stays filled
                capStyle: ShapePath.RoundCap
                joinStyle: ShapePath.RoundJoin
                PathSvg { path: modelData.d }
            }
        }
    }
}
