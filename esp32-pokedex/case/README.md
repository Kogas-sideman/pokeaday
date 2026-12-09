# Case for the ESP32 dex

Fits the Waveshare ESP32-S3-Touch-LCD-3.5 and an LP103665 battery. The bay has room for a
battery up to about 39 x 65 x 11 mm.
Outside size: 74 x 152 x 16 mm. It's designed from Waveshare's own 3D model of the board.

Hold it with USB-C at the top and the battery at the bottom.

## Print

| File | Color | Notes |
|---|---|---|
| `front.stl` | Main | Print this first and check the glass fits |
| `back.stl` | Main | |
| `accent.stl` | Accent | Glue it into the slanted pocket on the front |
| `button_pwr.stl`, `button_reset.stl`, `button_boot.stl` | Accent | Reset is the short one |

PETG, 0.2 mm layers, 3 walls, 20% infill, no supports. The files are already turned the right
way up for printing.

## Also needed

- 4 x M2 x 6 mm countersunk screws (board to back)
- 4 x M2 x 8 mm countersunk screws (back to front)
- 4 x M2 heat-set inserts, up to 4 mm long. The holes are 3.2 mm wide; if yours need something
  else, change `INSERT_HOLE` in `case.py`
- A strip of thin foam tape for the battery

## Battery safety: check this first

1. The board's battery plug is the small 1.25 mm, 2-pin type. Many LP103665 batteries come with a
   bigger 2.0 mm plug, which needs an adapter.
2. **Check polarity before plugging it in. Older boards have no protection against a backwards
   battery.** Boards marked Rev2.0 (next to the model name) do; this one doesn't have that mark.
   - On Waveshare's Rev2.0 photo, BAT's minus pin is the one nearest RTC_BKP and USB-C, and plus is
     the one nearest the long black header.
   - Prove it on your own board: with everything unplugged, set a multimeter to continuity (beep).
     The BAT pin that beeps against the metal shell of the USB-C port is minus.
   - Then check which battery wire is plus, with the meter on DC volts. It should read about
     +3 to +4.2 V with the red probe on the plus wire.
3. Never let the two battery wires touch, and never force, bend or pierce the battery. Stop using
   it if it swells.
4. Use the BAT connector, not RTC_BKP next to it.

## Put it together

1. Melt the 4 inserts into the front's posts.
2. Put the 3 buttons in from the inside of the back, resting in the guide. PWR goes nearest USB-C,
   RESET in the middle.
3. Put the microSD card in the board.
4. Stick the battery in the bottom of the back with foam tape, wires on the side away from the
   buttons. Keep them flat and away from the screw posts.
5. Plug the battery into BAT, then lower the board in. The opening of BAT faces the middle of the
   board, so run the wires flat up the middle of the back, not over the long black header.
6. Screw the board in from behind with the M2 x 6 screws. Snug, not tight.
7. Press the front on until the two snaps near USB-C click, then add the M2 x 8 screws.

The microSD slot can be reached from outside, but it's about 9 mm deep, so use tweezers.

## If something doesn't fit

Change the numbers at the top of `case.py`, then run:

    python -m pip install cadquery
    python case.py
