"""
case.py - 3D-printable case for the ESP32 dex (Waveshare ESP32-S3-Touch-LCD-3.5 + LP103665 battery)

    python -m pip install cadquery
    python case.py            writes the STL files (for Bambu Studio) and a STEP file (for CAD)

All sizes are in millimeters. The coordinates match Waveshare's own 3D model of the board:
    x = 0 is the middle of the screen. The PWR / RESET / BOOT buttons are on the +x side.
    y = 0 is the middle of the screen. USB-C is on the -y end, and the battery goes on the +y end.
    z = 0 is the back of the glass. The glass is 1.1 thick, so its front is at z = 1.1.
"""

from pathlib import Path
import cadquery as cq

# ===================== CHANGE THESE IF A PART DOESN'T FIT =====================

BATTERY_W = 65.0         # along x. Cj's measures 2.5 in (63.5)
BATTERY_H = 39.0         # along y. Cj's measures 1.5 in (38.1); the rest is for measuring error
BATTERY_T = 10.0         # thickness
WIRE_ROOM = 3.0          # space for the battery's wires at one end

GLASS_GAP = 0.40         # gap all around the glass
SLIDE_GAP = 0.25         # gap around the buttons
INLAY_GAP = 0.12         # gap around the glued-in accent
INSERT_HOLE = 3.2        # hole for the M2 heat-set inserts (check yours: often 3.0 to 3.3)

# ===================== FROM WAVESHARE'S DRAWING AND 3D MODEL =====================

GLASS_W, GLASS_H, GLASS_R, GLASS_T = 61.0, 92.44, 6.0, 1.10
STANDOFFS = [(sx * 24.25, sy * 36.0) for sx in (-1, 1) for sy in (-1, 1)]
STANDOFF_TIP = -10.4
USB_Z = -8.05
BUTTON_TIP_X, BUTTON_Z = 26.85, -7.3
BUTTONS = {"pwr": -25.0, "reset": -16.5, "boot": -8.0}     # name: y position
SD_Y, SD_Z = 24.65, -7.0
LEDS = [(-10.0, -37.85), (10.0, -37.85)]

# ===================== THE SHELL =====================

WALL = 2.4
FLOOR = 2.2
FRONT_Z = 1.5            # the frame stands 0.4 above the glass to protect it
SEAM_Z = -2.0            # where the front and back meet
FLOOR_IN = -12.2         # inside of the back
BACK_Z = FLOOR_IN - FLOOR
PLATE = 2.0              # thickness of the front over the battery

IN_W = 33.3                                            # inside half-width around the screen
IN_W2 = max(IN_W, (BATTERY_W + 1.6 + WIRE_ROOM) / 2)   # inside half-width around the battery
Y_TOP = -(GLASS_H / 2 + 0.5)                           # inside of the USB end
BOSS_Y1 = GLASS_H / 2 + 3.5                            # screws between screen and battery
BAY_Y0 = BOSS_Y1 + 3.4                                 # battery bay
BAY_Y1 = BAY_Y0 + BATTERY_H + 1.4
BOSS_Y2 = BAY_Y1 + 3.4                                 # screws at the bottom
Y_BOT = BOSS_Y2 + 3.5
BOSSES = [(-28.5, BOSS_Y1), (28.5, BOSS_Y1), (-25.0, BOSS_Y2), (25.0, BOSS_Y2)]
BOSS_D = 6.2
BOSS_SPLIT = -5.0        # where the front and back screw posts meet


def outline(grow):
    """The body's shape seen from the front. grow=0 is the inside, grow=WALL the outside."""
    w1, w2 = IN_W, IN_W2
    c1, c2 = 5.0, 6.0    # size of the cut corners: USB end, battery end
    half = [(w1 - c1, Y_TOP), (w1, Y_TOP + c1), (w1, 40.0), (w2, 56.0),
            (w2, Y_BOT - c2), (w2 - c2, Y_BOT)]
    points = half + [(-x, y) for x, y in reversed(half)]
    shape = cq.Workplane("XY").polyline(points).close()
    return shape.offset2D(grow, "intersection") if grow else shape


def prism(grow, z0, z1):
    return outline(grow).extrude(z1 - z0).translate((0, 0, z0))


def box(x0, x1, y0, y1, z0, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))


def cyl(x, y, d, z0, z1):
    return cq.Workplane("XY").circle(d / 2).extrude(z1 - z0).translate((x, y, z0))


def screw_hole(x, y, seat_z):
    """Through hole plus a wide hole for an M2 countersunk head, which sits at seat_z."""
    cone = cq.Workplane("XY").circle(2.2).workplane(offset=1.05).circle(1.15).loft().translate((x, y, seat_z))
    return cyl(x, y, 2.3, seat_z, 5).union(cyl(x, y, 4.4, BACK_Z - 1, seat_z)).union(cone)


def slanted_bar(cx, cy, length, width, z0, z1, slant=0.55):
    """A bar whose ends and position lean over: the shape used for all the details."""
    dx, dy = length / 2, width / 2
    pts = [(cx - dx - slant * dy, cy - dy), (cx + dx - slant * dy, cy - dy),
           (cx + dx + slant * dy, cy + dy), (cx - dx + slant * dy, cy + dy)]
    return cq.Workplane("XY").polyline(pts).close().extrude(z1 - z0).translate((0, 0, z0))


# ===================== PARTS =====================

ACCENT = dict(cx=0, cy=(BAY_Y0 + BAY_Y1) / 2 + 7, length=44, width=7)
ACCENT_DEPTH = 1.0
SNAPS_Y = -35.4


def make_back():
    body = prism(WALL, BACK_Z, SEAM_Z).edges("|Z").fillet(2.5).faces("<Z").edges().chamfer(1.8)
    body = body.cut(prism(0, FLOOR_IN, SEAM_Z + 1))

    # A thin rim that slots into the front so the two halves line up
    rim = prism(1.1, SEAM_Z - 0.5, SEAM_Z + 1.3).cut(prism(0, SEAM_Z - 1, SEAM_Z + 2))
    body = body.union(rim)

    # Posts: 4 for the board, 4 for the front
    for x, y in STANDOFFS:
        body = body.union(cyl(x, y, 6.0, FLOOR_IN - 0.5, STANDOFF_TIP))
    for x, y in BOSSES:
        body = body.union(cyl(x, y, BOSS_D, FLOOR_IN - 0.5, BOSS_SPLIT - 0.1))

    # Low walls that keep the battery in place, open at the sides for the wires
    body = body.union(box(-17, 17, BAY_Y0 - 1.4, BAY_Y0, FLOOR_IN - 0.5, -6.0))
    body = body.union(box(-19, 19, BAY_Y1, BAY_Y1 + 1.4, FLOOR_IN - 0.5, -6.0))

    # Guide that holds the inner ends of the three buttons
    body = body.union(box(28.8, 30.4, BUTTONS["pwr"] - 4.2, BUTTONS["boot"] + 2.9, FLOOR_IN - 0.5, -6.0))

    for x, y in STANDOFFS:
        body = body.cut(screw_hole(x, y, FLOOR_IN - 0.9))
    for x, y in BOSSES:
        body = body.cut(screw_hole(x, y, FLOOR_IN + 1.6))

    # USB-C: big enough for the plastic part of the cable to go in
    usb = (cq.Workplane("XZ").center(0, USB_Z).slot2D(13.4, 7.4).extrude(6).translate((0, Y_TOP + 2, 0)))
    body = body.cut(usb)

    # Buttons
    g = SLIDE_GAP
    for y in BUTTONS.values():
        body = body.cut(box(IN_W - 1, IN_W + WALL + 1, y - 3.2 - g, y + 3.2 + g, BUTTON_Z - 1.7 - g, BUTTON_Z + 1.7 + g))
        body = body.cut(box(28, 31, y - 1.5 - g, y + 1.5 + g, BUTTON_Z - 1.3 - g, 0))

    # microSD slot, wider on the outside
    sd = (cq.Workplane("YZ").center(SD_Y, SD_Z).rect(16.5, 4.4)
          .workplane(offset=WALL + 0.02).rect(19.5, 7.4).loft().translate((IN_W - 0.01, 0, 0)))
    body = body.cut(sd)

    # Slots for the snaps on the front
    for side in (-1, 1):
        x0, x1 = sorted((side * (IN_W - 0.1), side * (IN_W + 0.7)))
        body = body.cut(box(x0, x1, SNAPS_Y - 5.6, SNAPS_Y + 5.6, -8.4, -6.5))

    # Thin spots so the power and charging lights glow through
    for x, y in LEDS:
        body = body.cut(cyl(x, y, 4.0, BACK_Z + 0.5, FLOOR_IN + 1))

    # Air slots behind the board
    for i in range(5):
        body = body.cut(slanted_bar(0, 4 + i * 5, 26, 1.8, BACK_Z - 1, FLOOR_IN + 1))
    return body


def make_front():
    body = prism(WALL, SEAM_Z, FRONT_Z).edges("|Z").fillet(2.5).faces(">Z").edges().chamfer(1.2)

    # Hollow it out, leaving a plate over the battery and a frame around the glass
    body = body.cut(prism(0, SEAM_Z - 1, FRONT_Z - PLATE))
    body = body.cut(prism(1.25, SEAM_Z - 1, SEAM_Z + 1.45))             # room for the back's rim
    glass = (cq.Workplane("XY").rect(GLASS_W + 2 * GLASS_GAP, GLASS_H + 2 * GLASS_GAP).extrude(20)
             .edges("|Z").fillet(GLASS_R + GLASS_GAP).translate((0, 0, -10)))
    body = body.cut(glass)

    for x, y in BOSSES:
        boss = cyl(x, y, BOSS_D, BOSS_SPLIT, FRONT_Z - PLATE + 0.5)
        body = body.union(boss.cut(glass)).cut(cyl(x, y, INSERT_HOLE, BOSS_SPLIT - 1, FRONT_Z - 1.6))

    # Snaps that hold the USB end down
    for side in (-1, 1):
        a, b = side * (IN_W - 1.5), side * (IN_W - 0.15)
        x0, x1 = sorted((a, b))
        tab = box(x0, x1, SNAPS_Y - 5, SNAPS_Y + 5, -8.6, FRONT_Z - PLATE + 0.3)
        bump = (cq.Workplane("XZ").polyline([(b - side * 0.2, -6.7), (b + side * 0.45, -7.1), (b - side * 0.2, -8.4)])
                .close().extrude(10).translate((0, SNAPS_Y + 5, 0)))
        body = body.union(tab).union(bump)

    # Accent pocket and two grooves
    body = body.cut(slanted_bar(**ACCENT, z0=FRONT_Z - ACCENT_DEPTH, z1=FRONT_Z + 1))
    for i in (1, 2):
        body = body.cut(slanted_bar(ACCENT["cx"] - 3.1 * i - 0.5, ACCENT["cy"] - 4.0 - 4.2 * i, 44 - 12 * i, 1.4,
                                    FRONT_Z - 0.6, FRONT_Z + 1))
    return body


def make_accent():
    a = dict(ACCENT, length=ACCENT["length"] - 2 * INLAY_GAP, width=ACCENT["width"] - 2 * INLAY_GAP)
    return slanted_bar(**a, z0=FRONT_Z - ACCENT_DEPTH + 0.05, z1=FRONT_Z + 0.3).faces(">Z").edges().chamfer(0.4)


def make_button(name):
    """Goes in from the inside. RESET sits slightly below the surface so you can't press it by accident."""
    y = BUTTONS[name]
    outside = IN_W + WALL + (-0.5 if name == "reset" else 0.9)
    cap = box(IN_W - 0.3, outside, y - 3.2, y + 3.2, BUTTON_Z - 1.7, BUTTON_Z + 1.7)
    cap = cap.faces(">X").edges().chamfer(0.4)
    flange = box(IN_W - 1.5, IN_W - 0.25, y - 3.95, y + 3.95, BUTTON_Z - 2.6, BUTTON_Z + 2.6)
    rod = box(BUTTON_TIP_X + 0.3, IN_W - 1, y - 1.5, y + 1.5, BUTTON_Z - 1.3, BUTTON_Z + 1.3)
    return cap.union(flange).union(rod)


PARTS = {"back": make_back, "front": make_front, "accent": make_accent,
         "button_pwr": lambda: make_button("pwr"), "button_reset": lambda: make_button("reset"),
         "button_boot": lambda: make_button("boot")}


def for_printing(name, part):
    """Turn each part so it prints without supports, and sit it on the bed."""
    if name in ("front",):
        part = part.rotate((0, 0, 0), (1, 0, 0), 180)
    elif name.startswith("button"):
        part = part.rotate((0, 0, 0), (0, 1, 0), 90)       # outer face down
    b = part.val().BoundingBox()
    return part.translate((-(b.xmin + b.xmax) / 2, -(b.ymin + b.ymax) / 2, -b.zmin))


if __name__ == "__main__":
    out = Path(__file__).resolve().parent
    assembly = cq.Assembly(name="dex_case")
    for name, make in PARTS.items():
        part = make()
        assembly.add(part, name=name)
        cq.exporters.export(for_printing(name, part), str(out / f"{name}.stl"), tolerance=0.02, angularTolerance=0.1)
        b = part.val().BoundingBox()
        print(f"{name:13s} {b.xlen:6.1f} x {b.ylen:6.1f} x {b.zlen:5.1f} mm")
    assembly.export(str(out / "case_assembly.step"))
