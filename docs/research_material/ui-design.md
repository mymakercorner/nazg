# UI design — the workspace

*Decided with Rico 2026-09-26, from [ui-inventory.md](ui-inventory.md). Mostly design: only
the section contract has begun in code (see "Plugins", "Next step"). The pictures are wireframes: they fix what goes where, not the look.
They are drawn by `tools/draw_ui_wireframes.py`; change a picture there and run it again.*

The first-draft screens (three floating ImGui windows) are replaced by **one fixed window**
filling the SDL window, divided into five regions. What each region shows depends on the
board and on the section chosen; the regions themselves never move.

## The regions

![How Vial, VIA and ZMK Studio divide their window, and Nazg's division](ui-design/workspace-comparison.svg)

Nazg takes ZMK Studio's skeleton — a thin header, a column beside the board, the editor under
it — and VIA's idea of a column that switches what the bottom area edits, which is where
features beyond the keymap, custom ones included, find their place. Vial's tab per feature
was not taken: a feature-rich board shows eleven tabs before anything is done.

| Region | What it holds |
|---|---|
| **Header** | The board's name, which is a menu (see "Getting back to the keyboard list"); the protocol; the lock state on boards that have one; the **settings button** |
| **Section column** | Keymap, Layout, Macros... — 180 px wide by default, so every custom menu label in VIA's registry shows whole (Rico, 2026-10-09), an icon and a label per row, icons from **Tabler**. **Only the sections the board has**, and **hidden when there is only one**. **Resizable**: its edge drags the list between 120 and 200 px, and below 100 px it folds to icons only, 44 px; a double-click on the edge folds or unfolds it (Rico, 2026-10-09; see "Open points") |
| **Strip** | A row of choices owned by the section: layers in Keymap, slots in Macros (see below). Absent when the section has nothing to choose |
| **Board** | Drawn by Nazg; what each key shows is the section's |
| **Panel** | The section's editor — the keycode picker in Keymap (see "The keycode picker"). **Always visible**, not only while a key is selected |

Decided: **layers as a strip** (not ZMK's named column: VIA and Vial layers are numbers),
**the panel always visible**, **a settings button** rather than top-level panes like VIA's.
Top-level panes stay possible later, if a full-screen tool such as a matrix tester needs one.

## Sections, and the strip that belongs to them

The strip is only useful for layers in Keymap (and encoders later) — layout options, macros,
tap dance, combos, lighting and settings do not depend on the layer. So the strip belongs to
the section: it is the section's own row of choices.

![The same frame showing Keymap, Macros and a Leyden Jar diagnostics plugin](ui-design/sections.svg)

| Section | Strip |
|---|---|
| Keymap, encoders | layers |
| Macros | M0 … M15 |
| Tap dance, combos, key overrides | their slots |
| Leyden Jar diagnostics | its modes: key presses, signal levels, device |
| Layout options, settings-like sections | none — the strip is absent |

The macro, tap dance and combo slots are Vial's numbered tabs, moved into one fixed place.

**A strip is always one row** (Rico, 2026-10-10): it uses the width the board leaves -- as the
layers do over Keymap's board -- and never takes a second row's height. When its entries do not
fit, **it scrolls sideways**: the mouse wheel over it scrolls it, the selected entry is kept in
view, and the side with more to see says so -- a fade at that edge, and **◀ ▶ at the strip's
ends** (Rico), each scrolling a page, greyed at its end; no scrollbar. Absent while everything
fits. A thin scrollbar under the strip was the other choice, in the mockup
`ui-design/macros-section.html`. Met first with Macros: Rico's Leyden Jar boards have 64 macro slots, about 2 750 px of
strip for some 950. Wrapping into rows, and a grid of all slots behind a button, were the other
ways; VIA lists its slots in a vertical column that scrolls, which costs a column of width.

### What a section provides

Every section, built in or a plugin, supplies four things:

1. **Its strip entries**, or none.
2. **What the board shows** — each key's colour, legend or value, and what a click on a key
   does. Nazg draws the board; the section only fills it. A section that does not use the
   board (macros, settings-like ones) may fold it away and give the room to its panel.
3. **Its panel.**
4. **Its match rule** — which boards it appears for.

### How a section describes the board

The board is where the visual styling will change most, so a section says **what** each key
means and never **how** it looks — colours, fonts and sizes belong to Nazg's board renderer
and theme, and a restyle touches only those. Checked against three coming changes: the
Leyden Jar tool's keys, keycap colour themes like VIA's (Olivia, Dolch, Jamon...), and
sublegends printed on some keycap sets (Hiragana, Hangul).

1. **Legends by position.** A key has slots at KLE's twelve legend positions — top, middle,
   bottom, each left, centre and right, plus the front — each filled or empty and carrying a
   role (label, sublegend, value) the renderer styles. Keymap fills top left and middle left
   (`KeycapLegend`'s two legends today); the Leyden Jar level view fills top, middle and
   bottom left with the maximum, current and minimum levels and bottom right with the bin;
   a sublegend set fills one more slot, from a table like the host layouts. `KeycapLegend`
   grows from two fields to the slots. A sublegend's glyphs also need a font holding them —
   a font matter in `Main.cpp`, not a structural one. *Decorative sublegends were dropped
   2026-10-03 (see "Legends", "Second legends: functional only"): the sublegend role and set
   go with them.*
2. **Fill by meaning**: the keycap's colour class (alpha, modifier, accent — what VIA's
   themes colour), a value from 0 to 1 for a heat map, or neutral. Keycap themes need the
   parser to keep each key's KLE colour, which it drops today. **States** — selected,
   hovered, highlighted, dimmed, warning, pressed — are drawn as an outline or an overlay,
   never as the fill, so they read on every theme; a heat map overrides the theme while shown.
3. **Geometry from the section, when it wants its own.** By default the board's definition;
   the Leyden Jar's controller matrix is a plain grid instead.
4. **Lines drawn over the board**, from key to key — the matrix view's wiring.
5. **Labels around the board's edges** — the matrix view's row and column rulers, the
   Leyden Jar's `R0…`/`C0…` connectors.
6. **Hover shared both ways.** The section hears which key or edge label is hovered or
   clicked, and can highlight keys from its panel — not only "a key was clicked".
7. **Tags joining keys**, added 2026-10-10 for Combos: a small rounded label saying what some
   keys do together, at the mean of their centres (under a key alone), a line to each — over
   the legends, in the picker's group-title colours.

**Named colours for panels**: error, warning, success, muted — placeholder values until the
styling, and the only colours a section may use. `Main.cpp`'s hard-coded `TextColored` calls
are what this replaces. **No pixels** anywhere in the contract: the layout sizes the regions,
and a section can at most say it does not use the board.

### How the board's look is built

*Decided with Rico 2026-10-03, when implementing the look started.* Rule 1's slots were the
placement itself; with the decided legends, placement depends on what no section should know --
the legend family, the key's size in pixels, the chain from full word to short form. So a key's
legends come in **one of two forms** (a `std::variant`, as `Keycode` is):

- **Keycap legends** -- what the key *is*, with no positions: the main legend or the plain/Shift
  pair, the AltGr character and Bépo's fourth level, the placement class and its exceptions, the
  numpad's second legend, a command's header and main legend with their short forms and
  category, a tap-hold's hold, transparent or `KC_NO`, the peeked layer's legend. Keymap fills
  these; the renderer places them.
- **Slot legends** -- rule 1's twelve KLE slots with a role, placed exactly as the section says:
  the Leyden Jar's levels and bin, anything a section puts at a meaningful spot of the keycap. A
  new need there is a new role the renderer styles, never pixels.

Three layers, the first two pure and in `nazg_core`:
1. **Content** -- `KeycapLegend` grows from two strings to the keycap legends: a `Keycode` and a
   context (host layout, modifier names, the key's side of the space bar, the lighting state)
   read through the **legend set**, committed tables -- placement classes and exceptions, the
   short forms of short-forms.md, the ink offsets. Board-wide facts are computed once per load.
2. **Layout** -- one key's content, the family, the face's size in pixels and a text measurer in;
   a few primitives out, in the key's own pixels: text with a colour *role*, a drawn arrow, a
   band, a mark. Every placement rule lives here. The measurer is an interface: ImGui's font in
   the app, a fake one for rule tests, and Arimo loaded through ImGui's core (no SDL, no GPU) for
   a test that re-runs the mockup's checks -- every short form fits, no legend overlaps another or
   leaves the face -- so a new QMK keycode that does not fit fails the build.
3. **Drawing** -- `NazgBoardView`: the board's size and its 9 px floor, the keycap's contour
   (shared by fill, border, lip and state outlines), the plate, then the primitives through the
   theme; rotation by turning vertices, as before. `NazgTheme` holds the theme tables and the
   category colour solver, itself pure and tested over every theme, keycap class and category.

Settings -- theme, keycap style, legend family (a setting, Cylindrical by default), modifier
names, host layout -- reach the view as one value, saved in `settings.json`. Built in five steps,
each checked on a real board: keycap shape and themes; fonts (Arimo and its Noto fallbacks,
committed under `resources/fonts/` with their licences); standard keys in both families; command
keys; transparent, `KC_NO`, peek and the lighting policy.

**Step 3 as built** (2026-10-03, verified by Rico on the Model F). What the build had to
settle beyond the decisions below, each one constant or table entry to change:
- **Weights.** Arimo comes in Regular and Bold only, so the mockup's 500 became **Bold**: letters
  on both families, modifier text on spherical sets, headers. Cylindrical modifier text, the AltGr
  character, the fourth level and the numpad's second legends stay **Regular**.
- **Sizes are em sizes**, as the mockup's CSS: ImGui sizes a font by its line height, 1.117 em for
  Arimo, so the measurer converts. The Noto faces merged behind it are scaled to Arimo's em too --
  before, ImGui drew them by their own line height, up to 2.1 em, and Arabic letters at half size.
- **Lines are placed by a capital's height**, centred in the room a line takes, not by the font's
  ascent: the same on every font, and within a pixel of the mockup's canvas.
- **The font test caught three things the mockup's checks never drew**: spherical POWER (Bold
  capitals) is too wide for 1u -- short form PWR; a spherical lone letter met a wide AltGr
  character bottom right on the smallest board (German and Turkish Q with @, Portuguese Mac Q with
  Œ) -- it now moves left just enough, as a legend does for a header; and fifteen host-layout
  entries are QMK's names for keys, not characters (Henkan, Hanja, Neo's "layer 3") -- set in words,
  as a modifier, and cut on 1u where they must be.
- **A legend moves aside for the header only when it shares the header's row**: a lone centred
  letter in the middle of the key stays centred.
- **Holds, modified keys and layer keys already print their short headers** -- Ctrl, L1, Ctrl+,
  Hold / L2, from short-forms.md's parts -- top right, uncoloured; bands and category colours are
  step 4. Every other command prints its QMK label, centred, until then.

**Step 4 as built** (2026-10-03, checked by Rico on the Model F, "Ctl ⌘+" included). Command keys print a header over
their main legend, a band along the top of the face, both in the category's colour:
- **The command table** -- `ui/NazgCommandTable.cpp`, written from short-forms.md, 249 entries --
  with the numbered families, Space Cadet and the fallback built in code. Space Cadet is a
  tap-hold whose tap is what Shift with 9 or 0 types on the host: "(" on US, "=" for SC_RCPC on a
  German host, which is what the key does there. MIDI and steno print QMK's name, split after its
  prefix ("STN_" over "RES1"), with no category and no band. A test checks that every QMK feature
  keycode has a header and a category, so a new one cannot be forgotten.
- **Two headers, one band**: `KeycapLegend` carries a `hold` and a `header`, each words and a
  category; the band is the hold's, else the header's. A modified key's "Ctrl+" is a Host header,
  so it **gets a Host band** -- the design gave it the Host colour without saying band or not.
- **Colours** are pure code now, `ui/NazgPalette.*`: the three themes' tables, moved out of
  `NazgTheme.cpp`, and the category solver, which checks the contrast of the colour as packed in
  8 bits. `NazgTheme` remembers each solved colour per face. The **palette test** asserts the
  lightness order of face, plate and lip on every theme; every band legible on every face of
  every theme; every header on every alpha and modifier face. Only one header falls back to the
  legend colour: Firmware on Dark's lifted slate accent.
- **Colour blindness, measured** with Machado's matrices: the search's 0.086 holds where it was
  run, Light's and Dark's alphas and modifiers (0.085 here, after 8-bit rounding), and the test
  asserts 0.08 there. **Two places fall short, both Behaviour against Host under deuteranopia**:
  Dracula's alphas, 0.057, and **Dark's lifted slate accent, 0.016** -- on Dark's Esc and Enter
  caps a violet and a cyan header look the same to a deuteranope; there the headers are near
  white, to reach 4.5:1 on a mid-tone face, and little hue is left. The test prints these and
  does not assert them.
- **Settled: accepted as they are** (Rico, 2026-10-04). Colour is a second cue: every command
  key prints its header in words -- "Media", "Layer", "Boot" -- so a colour-blind user loses the
  grouping at a glance, never what a key does; colour is never the only carrier of meaning. The
  fixes measured would have changed the look for everyone: a pale slate on Dark (`#889ab1` with a
  dark legend, 0.065; `#b5cde7`, 0.080 but Esc and Enter very light on a dark board), or hues
  of Dracula's own (only 0.074 at best, one category at 15° beside Firmware's red). So the bar,
  0.08, holds on Light's and Dark's alphas and modifiers, as the test asserts; on accent caps and
  on Dracula the header's words tell the categories apart. Dracula's hues can be searched again
  with a theme palette tool, once a theme of one's own is designed.
- **The solver walked from black or white, not from the face** -- fixed 2026-10-04. Its walk
  started at pure white on a light cap and pure black on a dark one. On the extreme caps that is
  the same, but on Dark's mid-tone slate black already reaches a band's 3:1, so every band there
  but Firmware's came out black. It now skips the lightnesses on the face's own side; nothing
  else moved, and the palette test checks every solved colour lies past its face.
- **Choices the build made**, one constant or rule each:
  - **Command main legends are Regular on both families**: in Bold, Arimo's nearest to the
    mockup's 500, spherical "Unswap" no longer fitted 1u. Command keys leave the family's rules
    already.
  - **Two modifiers shorten to their shortest words, Cmd as ⌘**, where their words do not fit:
    only Mac's "Ctrl Cmd+" and "Opt Cmd+" (43.3 px against 40.8 of room, 1u at the smallest size)
    -- "Ctrl Win+" (39.7) and "Ctrl Sup+" (40.3) fit. They print **"Ctl ⌘+" and "Opt ⌘+"** there
    (Rico, 2026-10-03: initials, "C G+", read badly, and "Ctrl C+" reads as Ctrl+C). ⌘ is the one
    icon in the legends, on Mac names only, where it is a habit. The same for holds and LM / OSM.
  - **Long holds**: "Alt Gr", "Shift", "Option" or "Super" over W, @ or an accented capital on 1u
    met the tap's legend at the left. A legend the headers would reach **goes below them**, its
    ink clear of theirs by the clearance kept beside them; a pair that then runs off the key
    **drops its Shift character** -- the fallback the mockup had for Large size, hover gives it --
    and words take the room left. Bépo's fourth level keeps the same distance under a hold.
  - **The board's lighting systems** are the union of what the definition says: Vial's or VIA
    V2's `lighting` preset, and VIA V3's keycode modules and standard menus, which the parser now
    keeps (their ids only). LED Matrix comes from an LM_* key on any layer.
  - TD(n) prints "Dance" until the board's tap dances are read; then it is drawn from its slot
    ("The Tap Dance section", "On the Keymap's keys").
- **Checked in Arimo** (`legend_font`): about 520,000 draws on 1u, both families, every size --
  every named keycode with each modifier names, side and three lighting sets; layers 0 to 31,
  LM and OSM with every modifier set, modified keys, TD 0 to 255, macros 0 to 127; every basic
  command under L15, Alt Gr and Ctrl+Shift; every host layout's positions under a layer and seven
  holds. None cut but the host layouts' own words (step 3), none leaves the face, no overlap, and
  every character of every named key's words has a glyph.
- **Not in step 4**: the firmware state (old, new, unknown) behind which lighting keycodes the
  picker offers and the hover warning on a dead one -- the picker is a first draft; Vial's tap
  dances drawn as tap-holds, once their entries are read; a VIA definition's `customKeycodes`
  names for QK_KB_n.

If a need still appears later — icons on keys, say — changing the contract costs one struct
and its implementations, two while they are Keymap and the Leyden Jar. It gets expensive once
other people write plugins, which is why these six points go in from the start, and why the
styling should settle before plugins open to others.

### Plugins

The [Leyden Jar Diagnostic Tool](https://github.com/mymakercorner/Leyden_Jar_Diagnostic_Tool)
already has exactly this shape — a board drawing, a choice of mode (key press monitor, level
monitor), a panel of information and actions (thresholds, bins, bootloader, erase EEPROM) —
so it becomes a "Diagnostics" section with no change to the layout. Its own device list is
the one part it no longer needs.

A plugin section is matched to a board by one of three rules:

| Rule | For |
|---|---|
| **VID:PID** | VIA boards |
| **Vial keyboard UID** | Vial boards — 8 bytes naming a model, not a unit (via-registry.md, "Vial's keyboard UID") |
| **A protocol probe** | a controller used on many boards, such as the Leyden Jar: the plugin asks for its own protocol's version and appears if it is answered. A list of ids would have to name every board built on it |

**Next step, decided:** write the four-point section contract as a C++ interface, with Keymap
as its first implementation and the Leyden Jar diagnostics as its second, **compiled in**.
Two very different sections test the contract before any plugin format is chosen.

*Begun 2026-09-26:* `ui/NazgSection.h` holds points 1 to 3, and `ui/NazgBoardDescription.h`
the six board rules; Keymap implements them. The match rule (point 4) waits for the first
section that is not on every board. The Leyden Jar diagnostics, the planned second
implementation, are deferred far later: they bring many more design questions. Decided for
them already: the device stays open while a view polls, as VIA's and Vial's matrix testers
do; and key output is disabled while they show, as the Leyden Jar tool does. The firmware
keeps that setting in RAM only, so an unplug restores output, but a Nazg bug would not:
**every path that closes the device or exits must enable key output again.** VIA and Vial have
no command to do the same. Two things were left out until something
needs them: folding the board away (an open point below), and edges other than left and top
for labels. `KeycapLegend` keeps its two fields -- Keymap puts them in the top-left and
middle-left slots. (It was to gain a third for sublegends; decorative sublegends were dropped
2026-10-03, and placement by the legend set changes this anyway -- see "Legends".)

*Started 2026-10-17 (Rico).* The wire format is the firmware's
(`rico_forked_vial-qmk/keyboards/leyden_jar/util_protocol.c`): VIA's get and set keyboard value,
0x02 and 0x03, with value ids 0x81 to 0x91 and the magic 0x21C0 in bytes 2-3, echoed in the
reply; a board without it answers `id_unhandled`. Bootloader, reboot and erase EEPROM are not
answered. Decided with Rico before the mockup:

- **Shown on every Leyden Jar board**, Advanced tools or not: it appears only for a board that
  answers the protocol probe, and entering the bootloader, erasing the EEPROM and finding a dead
  key are an end user's needs (the tool's README) as much as a designer's.
- **Its own key press monitor**, apart from the matrix view's live test: the Leyden Jar's scan
  needs neither `VIA_INSECURE` nor an unlock, runs with key output off and has the controller's
  matrix too. The matrix view stays VIA's, behind Advanced tools.
- **The tool's features, no more**, at first: its information, Enter bootloader, Erase EEPROM,
  the key press and level monitors, the three views (the board, QMK's matrix, the controller's).
  The firmware's reboot and per-bin DAC threshold, which the tool never used, wait. The tool's
  device list and layout choices are Nazg's keyboard list and Layout section.
- Tested on a complete Model F (Rico's), beside the B104 controller.

The mockup, first round (2026-10-17): [ui-design/diagnostics-section.html](ui-design/diagnostics-section.html)
-- open it in a browser. The B104's real definition and its controller's real answers, the levels
simulated (hold a key with the mouse), two keys made weak. Its toggles hold what is still open:
which mode the section opens on; where the view choice sits; key presses now only or with those
seen; three levels and the bin on each key or the current one only; the tool's colours or a heat
map of the margin; a button clearing the extremes; the device information with Vial's and USB's
or not; the board in Device or folded away; how the bootloader and the erase ask first.

*Settled 2026-10-17 (Rico), from the mockup:*

- **Opens on Key presses** -- what an owner hunting a dead key needs first. *Replaced 2026-11-17*:
  opens as last left, at first on Signal levels, its numbers always on ("Signal levels, third round").
- **The view choice** -- the board, QMK's matrix, the controller's -- **in the panel**, on its first
  line.
- **Key presses: now and seen** -- as the matrix view's live test, every key pressed since the mode
  opened stays marked, with a count of those seen.
- **Max, now and min on each key, the bin bottom right** when there is more than one -- the slots
  decided earlier.
- **A Clear button**: the extremes in Signal levels, the keys seen in Key presses. The tool has none.
- **The board shown in Device**, as the tool draws it.
- **Enter bootloader at once**, as the tool; **Erase EEPROM asks in a dialog**, naming what is lost.
- **Device shows Vial's and USB's information** beside the controller's, as the tool: Vial's
  protocol, keyboard UID, VIA protocol and definition size; VID:PID, manufacturer, release and
  usage -- the one place Nazg shows the board's identity, which a bug report needs.

Still open: **the level colours** -- the tool's pressed and barely pressed, or the margin to the
threshold as a heat map -- to be discussed.

**The pace, measured on the B104** (2026-10-17, a scratch probe pumping without frames): one round
trip 2 ms; a level reading 172 ms -- the firmware measures every key, 136 ms, then eighteen column
reads, 37 ms -- so about six readings a second, never the matrix tester's 20 ms (Rico); a logical
scan and its eight rows 19 ms; the controller's scan and its read 5 ms. Each mode asks again as
soon as its last reading is back, as the tool does. **Inside Nazg it is slower**: `Pump()` resumes
only what has completed, and the next request completes after it returns, so the frame loop runs
one round trip per frame -- at 60 Hz the eighteen column reads alone would take some 300 ms. The
build must keep a reading off the frame's pace.

**The firmware's pace, with key output on and off** (Rico, 2026-10-17; `keyboards/leyden_jar/` in
his vial-qmk fork). With key output on, the firmware scans the matrix for QMK once per calibration
bin, and QMK runs its tasks one after the other, so every VIA, Vial or Leyden Jar command waits
longer on a board with many bins -- a whole load with them. The figures above were measured so, on
a B104 reporting one bin, the fast case. With key output off -- all the while Diagnostics shows --
`matrix_scan_custom()` skips that scan, so commands answer at USB pace whatever the bins. What stays
long is the level reading itself: a sweep of the DAC from 350 to 499, as at start-up, 150 steps of
a 100 us settle and a scan -- the 136 ms, the same for any bin count. Where a load's time goes,
firmware or frames, is to be measured, not assumed.

**The levels' window** (`leyden_jar_detect_levels()`): a key's level is the last DAC value it trips
at in that sweep, 0 below 350 and 499 above. Real keys stay inside the window, pressed or not --
unpopulated flippers too, lower on a Model F (Rico, 2026-10-17); 499 is reached only by Rico's
split test firmware, on MX switches rather than a capacitive matrix: **a level at 499 is a warning,
the true value perhaps higher, not an error.** A threshold is a bin's resting median plus its
activation offset, -30 on a Beam Spring, +7 or +10 on a Model F; a controller wired to no matrix
(its highest level at most 380, `UNCONNECTED_LEVEL`) gets 300 on a Beam Spring, 1023 on a Model F,
so nothing is ever pressed -- the bare B104 answers 300, its 376 being no switch's level.

**Levels differ from board to board** (Rico, 2026-10-17): the more columns, the lower the pressed
levels -- an F122's are lower than an F77's. So whether a key is at risk cannot be judged against
fixed numbers: only against its own board -- its bin's threshold and resting level, and the other
keys around it. **On a Beam Spring the flipper is against its pad when the key is NOT pressed**:
pressing the key takes the flipper away, so a Beam Spring at rest is a Model F held down, and an
unpopulated Beam Spring position reads like a pressed key.

**Signal levels, second round: telling the keys at risk** (Rico, 2026-10-17): the goal is to help
the user see, as simply as possible, which keys may not be recognised -- now and then, or at all --
beyond the tool's raw numbers. No repair advice: Model F Labs documents the causes; Nazg says what
it measured and what looks unstable, and asks the user to press each key slowly. The mockup,
first draft: [ui-design/key-health.html](ui-design/key-health.html) -- the F122's and the B104's
real definitions, made-up levels run through one algorithm (a trace per key, its numbers by the
tool's three-in-a-row rule, a verdict against its own board), planted faults on both. Its
variants: the board coloured by verdict, by margin or plain; the keys to look at as bars or
sentences, the weakest first, a weak controller column folded into one row -- its keys not listed,
which pushed the other problems out of sight; the selected key's **own last presses**, kept whenever
they were -- a window of the last seconds loses a key pressed a minute ago -- **side by side**,
the last four, each marked registered or missed (Rico, 2026-10-17: an overlaid view, aligned at
their start, dropped); from several presses a count
anyone reads, "registered 3 times out of 4" -- dropped after the F77 recording, below; the whole board as one dot per key -- two rows, at rest and pressed, the
threshold between them, an orange zone where a dot means at risk. **The histogram is dropped**
(Rico, 2026-10-17): its bars said neither what they counted nor which keys they held; one dot per
key reads better. Settled in the reasoning: a verdict rests on the weakest steady reading on each
side, so a Model F's vibration spikes -- high readings while held -- are marked and left out; a
press attempt is a run of readings leaving the key's usual level clearly (four times its own noise
or 30 % of the offset), as Nazg cannot know when a finger is on a key.

**Its words** (Rico, 2026-10-17): *threshold*, as in the firmware and the tool; the sentences lead
with the effect and carry no numbers -- "May type by itself: rests close
to its threshold", "Does not work: its presses never reach its threshold", "May miss presses: only
just past its threshold"; the numbers stay in the key's trace and its tooltip. The summary: good,
at risk, failing, to check (a level at 499), not pressed yet. A key that does not work says that
alone. **A press is safe at least 3 past its threshold** -- the rule of Rico's tool, which coloured
a key lighter within 3 -- where the draft had a third of the board's usual press; a weak
controller column is still said against the rest of the keyboard, in words.

**The bars** (Rico, 2026-10-17): a header on the bars' own geometry names each part where it sits --
at rest and pressed with their dots, threshold, most keys -- what each means in a tooltip on its
name; a legend of symbols, then a sentence above the header, were unclear. Both sides show a dot
and a band: at rest, the usual level and how much it wanders; pressed, the usual press and **how
much the presses vary from one to the next** -- the level each press held, the median of its steady
readings, so the way in and out of a slow press is not taken for variation. "Most keys" is where
the keyboard's keys usually get to when pressed.

**A controller with no matrix** (Rico, 2026-10-17): every threshold at the firmware's sentinel -- 300
on a Beam Spring, 1023 on a Model F, read with the controller's information -- so Signal levels and
Key presses say it in one sentence instead of their analysis, the board plain; Device stays as it is.
**No numbers on the keys** by default: the verdicts, the bars and the tooltips say it in words.
**The tool's max / now / min + bin are an Advanced tools layer** (Rico, 2026-10-17), for firmware
work -- they replace the round-one choice of numbers on every key for everyone: Advanced tools adds a
**Levels** button on the panel's first line, before Board / Controller, off by default, so the
default view stays even in advanced mode; and **the key being
pressed lights on the board**, the live feedback the numbers used to give.

**Room** (Rico, 2026-10-17: the place taken worried him, with many keys at risk and with the whole
board shown): the panel keeps **one height**, the list scrolling inside it under a header that stays;
**Keys and Whole board are tabs** sharing that place -- two answers to where the problems are; keys
not pressed yet are **one line**, not rows -- a to-do, dashed on the board; the summary's **counts
filter** the list -- "at risk" shows those keys alone; and when a quarter of the keys share one
problem, **one sentence** says it above the list -- "36 of 123 keys went past their threshold
untouched -- they may type by themselves" -- the keyboard's problem, not the keys'. The mockup's
"Problems: Many" puts a third of the keys close to their threshold to try it.

**Recorded: Rico's F77** (2026-10-17), read-only, key output off during it and on again after:
0.9.1, Model F, 3 bins, offset 10, an 8 x 16 controller, **155 ms a reading** with key output off.
Two recordings: 4 minutes with every key pressed slowly, then 2 minutes of K, F and Num Lock held on
purpose. What they showed:

- **A press lasts one or two readings unless held**: of 150 presses, 95 lasted two readings and 24
  one. The tool's three-in-a-row rule cannot judge real presses.
- **A hold is steady, but its level is the finger's.** K held 3, 10 and 11 past its threshold, F 3 to
  18, Num Lock 15 every time, and all three keys work (Rico). A buckling spring has no half press; a
  light touch before the buckle moves the level part-way without activating -- Fn read 7 short.
- **A Model F's first reading of a press overshoots** -- J 438 then 427 -- so the highest reading is
  never the key's level (Rico).
- **At rest the board is quiet**: keys 6 to 15 below their threshold, moving by 5 at most.
- 147 of 150 presses crossed, by 4 to 45; no level reached 499.

**The rules that follow** (Rico, 2026-10-17), replacing the draft's:

| | |
|---|---|
| A press | readings clearly off the key's usual level -- one is enough when well past the threshold; it registers when a reading crosses |
| A hold's level | measured only over 3 readings or more, by their median: the overshoot left out |
| A key's strength | its **strongest** measured hold -- what it can do; at risk under 3 past the threshold, Rico's tool's rule |
| Failing | reads pressed at rest; or never past its threshold in 3 presses or more |
| To do | not pressed yet; pressed without crossing -- "press it again, firmly"; registered too briefly -- "hold it a moment to measure it" |
| No verdict | from how a key's holds differ -- the finger; nor from one released reading inside a hold -- on the F77 it accused six healthy keys |

So **"Missed 1 press out of 4" is gone**: it would have counted the finger's light presses as the
key's. The instruction becomes **press each key down firmly and hold it a moment**, and the summary's
last count, **to do**. The mockup carries the F77 itself: its definition and its 4 minutes of readings
show 26 keys good, 49 to measure again with a hold -- its presses were brief -- and no false alarm.

**Key output stays off for as long as the section shows** (Rico, 2026-10-17), every mode, Device
included: the tool turns it off on connecting and on again only on leaving, so that the keys
pressed while testing send nothing to the computer -- Rico added the firmware's command for that.

*Built 2026-10-17* (`ui/NazgDiagnosticsSection.*`, `model/NazgKeyHealth.*`), from both mockups'
defaults: the board by verdict, the list as bars, a key's last four presses. How it holds the
decisions above:

- **Key output on again on every path out**: the section opens the board, sets "key output on" as
  the channel's farewell, then turns it off. The transport writes a device's farewell whenever it
  closes it -- the section hidden, Settings or the unlock shown, another board, a reload, quitting
  -- and at its shutdown, so a path nobody thought of is covered too. Only a crash of Nazg is left.
- **The pace**: a reading -- the sweep and its column reads, or a scan and its rows -- goes to the
  transport's worker as one series of requests, and the next is asked from the coroutine as soon as
  the last is back: the board's time plus at most a frame, where one round trip per frame made a
  level reading some 300 ms longer. Verdicts are judged again at most twice a second: a 4-minute
  recording takes 1.2 ms in Release, 86 ms in Debug.
- **Leaving while it polls**: a polling section no longer holds the header back. Switching board,
  All keyboards, the lock and quitting stop it first and act once its last reading is back.
- **Keys to test drawn plain** (Rico, 2026-10-17, seeing it on his F77): the dashed outline of the
  mockup's "Room" is dropped -- only problems are coloured on the board, and the list's to-do lines
  name the keys to press or hold. **A key with a press registered is ticked**, the light green of
  Key presses' keys seen, so the board answers "pressed or not"; a problem keeps its own colour
  (Rico, 2026-10-17).
- **QMK's matrix ruled R0... and C0...**, as the controller's (Rico, 2026-10-17).
- **One safe margin, 3, on both sides** (Rico, 2026-10-17): a key resting less than 3 from its
  threshold is at risk, as a hold less than 3 past it -- the draft's half the offset at rest is
  dropped. The whole board draws both rows on **one scale**, a level as wide on each, so the two
  orange zones are the same width. **An expert can change both margins**:
  "Threshold margin, rest [3], press [3]", set apart from Levels by a divider, judged again at once
  -- kept for the session only, back to 3 when Nazg starts (Rico, 2026-10-17; "Safe at rest" was
  unclear).
- **Everything without Advanced tools** (Rico, 2026-10-17, changing his mind): the margins and the
  Levels button show for everyone -- Diagnostics is an expert's section itself. This replaces
  "Levels with Advanced tools" above.
- **One reading at rest touching the threshold is enough to warn** (Rico, 2026-10-17, his F77's C,
  at rest 385-397 against a threshold of 397): "went past its threshold untouched" -- a key that once
  reached its threshold untouched may type by itself. A single reading less than 3 past is not a
  press, so it counts as rest; Clear starts over. Kept rather than asking for two readings.
- **Not in the mockups, chosen in the build** -- for Rico to check: a reading is kept until Clear or
  another load, across modes; Clear in Signal levels forgets every reading, a new pass; Key presses
  on a controller wired to no matrix says "There are no key presses to show"; a key to check is
  outlined in the second highlight's colour (the theme has no purple); the USB release is printed
  as BCD.
- **Vial's lock does not reach it**, seen on the F77 in secure mode, locked (Rico, 2026-10-18): Key
  presses read and Enter bootloader works. Both are the Leyden Jar's own commands, riding VIA's
  get and set keyboard value with ids from 0x81; vial-qmk gates only VIA's matrix state, macro
  buffer and bootloader jump.

**Signal levels, third round: the key's name beside its levels** (mockup, first draft, 2026-11-07,
for Rico to choose from; tester-feedback.md, 3 and 6):
[ui-design/levels-on-keys.html](ui-design/levels-on-keys.html). A tester adjusting his board had to
count keys -- with Levels on, the numbers replace the legend, so the key under his eyes has no
name -- and found the numbers a second click away. The F77's definition, its readings simulated from
its recording, a key pressed with the mouse or the computer's own keyboard. Its variants: the
numbers alone (as built), the name above them, the name beside them on a larger, scrolling board
(the tester's shape), or names alone with the numbers in the panel; the panel following the key
pressed, large, with its readings on one scale; the legend as a sample key always on screen, or the
button's tooltip (as built); and what Diagnostics shows when opened again -- the numbers off (as
built), as left for the session, as left and kept in settings.json, or always on, which would
reverse the 2026-10-17 choice of words before numbers -- and whether it opens on Key presses (as
built) or Signal levels.

**Rico's choices** (2026-11-07, after trying it: "a great improvement"):
- **The name above the numbers**, the board its usual size: the name on the first line, then now in
  bold with the highest at its right, then the bin with the lowest.
- **The panel follows the key pressed**: its name and now, highest, lowest, threshold and bin in
  large type, with its readings on one scale -- while it is held and after. It takes some of the
  list's height.
- **The legend a sample key** in the panel's first line, words where the numbers go -- the button's
  tooltip is dropped.
- **Levels as left, for the session**: shown again, Diagnostics keeps the numbers on or off as they
  were; Nazg starts with them off -- the 2026-10-17 default of words first stands.
- **Diagnostics still opens on Key presses.**

*Built 2026-11-07* (`ui/NazgDiagnosticsSection.*`): the name on the keys' first line, the reading
now in bold (`LegendRole::Reading`), highest and lowest muted (`LegendRole::Bound`), the bin in the
value colour; the panel's line under its first one, following the key the board reports pressed;
the sample key drawn beside Levels while it is on, the button's tooltip gone; Levels kept by App for
the session (`App::m_LevelsOnKeys`, beside the threshold margins).

**Changed by Rico** (2026-11-17, the tester asking a third time; tester-feedback.md, 24): Diagnostics
opens on **the Leyden Jar Diagnostic Tool's view** by default -- Signal levels, Levels on -- and on
**the mode and Levels as last left**, kept in `settings.json` (`tools.diagnostics.page`, by id, and
`.levels`; `AppSettings::diagnosticsPage`, `diagnosticsLevels`). An id the build does not know opens
Signal levels. The board / controller view is not kept. After trying it (Rico, the same day):
**Signal levels first in the strip**, then Key presses, then Device; then **the Levels button gone**
(tester-feedback.md, 25): the numbers always on the keys, the sample key always beside the margins,
the setting `.levels` dropped -- off only took the numbers away, the name, verdicts and ticks being the
same in both. Save report... the same: its Levels button gone, two views instead of four.

**One key in focus** (Rico, 2026-11-07, after trying it on his F77): a press selects the key, so the
panel's line and the key's last presses show the same one -- one hand on the board under test, none
free for the mouse. A click, on the board, in the list or on the whole board's dots, selects a key
too -- one that cannot or need not be pressed -- and the next new press moves the focus again. **No
pin**: a first build had a click pin the key, presses left aside until it was clicked again, as
Wiring pins; trying it, Rico found presses no longer followed and took it for a fault -- dropped the
same day. Only a **new press** moves the focus -- not pressed at the last look, pressed now -- so a
stuck key, reading pressed at rest, takes it once and not every frame; the first build followed any
key reading pressed, which a stuck key would have held.

*Seen on Rico's F77* (2026-11-07): the names over the numbers, the line and the key's presses
following each press, a click selecting, the next press moving on -- "it works perfectly".

**Signal levels, fourth round: the keys at rest while another is pressed, and a report** (Rico's
idea, 2026-11-14; mockup, first draft, the same day, for Rico to choose from):
[ui-design/diagnostics-report.html](ui-design/diagnostics-report.html). Two things: watch every key
at rest while another is pressed, to see whether pressing one disturbs the others; and save a
report as one HTML file -- the key presses as the section shows them, and the keys whose level
moves abnormally at rest.

*What the F77 says* (the 4-minute recording, `tests/data/leyden-jar/`): with no key pressed, a key
at rest moves by 0, at most 1. While one key is pressed, the keys on **the same controller column,
the next controller row** move 2 to 4 towards their threshold -- 122 such pairs, Tab moving Esc, D
moving F and C. Its keys rest 6 to 13 from their threshold, so nothing comes close: this is a
healthy board's coupling, the measure of what is normal. Nothing needs recording anew: Signal levels
already keeps every reading of every key. *Checked when built* (2026-11-15, `KeyHealthTest`): with the
steadier measure below, 56 keys moved, every one the next row on the pressed key's controller column,
by 2 to 4, none closer than 5 to its threshold. A first measure, from one press, also found 10 on the
same controller row (1 moving Keypad 7, Keypad 9 and Backspace; Caps Lock moving O, Keypad 2,
Backslash and Keypad 5): keys pressed once -- noise, gone once two presses are asked.

*Built* (2026-11-15, `model/NazgKeyHealth.*`, `JudgeBoard()`): `BoardHealth::couplings`, every key
moved by 2 or more, the closest to its threshold first; the reasons `TypesWhenPressed` and
`NearsWhenPressed`, the key pressed in `JudgedKey::movedBy`. A finger's press is one that crossed and
got half most keys' hold past its threshold; a press alone, one no other finger's press overlaps. A
key's attempts inside another's finger press that never reach its threshold are set aside -- neither
press nor rest -- or a key moved three times would "not work"; one that crossed stays a press, a weak
key pressed with others being indistinguishable from one taken past.

*Steadier* (2026-11-15; Rico, on his F77: pressing 5 dashed quite a few keys, and different ones on
the next press): a first measure took a key's furthest reading during the press from its usual level
over the session, and said a key moved after one press. Now each move is measured from where the key
rested just before that press -- a level drifting over the minutes moves nothing; a key is moved only
in two presses alone or more (`c_CoupledPresses`), by the lower middle of them -- one odd press
accuses nothing, and the first press of a key dashes nothing yet; and beyond how much it wanders
while no key is pressed -- a wandering key is not moved. Judging the 4-minute recording: 127 ms in
Debug, 106 with the first measure, 86 without either.

*A finger's press, redefined* (2026-11-15; Rico, on his F77: left Win kept "press twice" and Keypad 4
"press again" however often pressed): a press counted only when at least half most keys' hold past
its threshold, about 11 there -- and those keys press 9 and 10 past, healthy but shallow. Now a press
that crossed is a finger's unless it is an echo: inside another key's press, a reading's slack either
side, and less than half as deep. The F77 recording then finds 60 keys moved, all column neighbours.
Seen on Rico's F77 (2026-11-16): left Win and Keypad 4 lose the tag from their second press.

*The section, built* (2026-11-15, `ui/NazgDiagnosticsSection.*`): the words
("Types by itself when D is pressed: goes past its threshold"); in a listed key's bar the ring where
its mover's press takes it, "another key" in the bars' header when one shows; under the key's
presses, "While other keys are pressed" -- a sentence and the scale, a line per key moving it; on the
board the keys the focused key's press moves, a dashed outline (`KeyTie`, drawn by the board view)
muted, orange or red; the tooltip with the controller's connectors.
*Seen on Rico's F77* (2026-11-15): D pressed, F and C dashed -- as the recording said. Nothing at risk,
so the ring and its header word were not seen. 5 dashed many keys, varying from press to press: the
first measure's, made steadier above -- tried on the board, it dashed nothing on any key. Rico's session
saved (`tests/data/leyden-jar/f77-five-and-d-2026-11-15.json.xz`) told why: each key pressed once, and
what a press moves waits for its second; 5 pressed twice dashes Y and 6, as in October. **A hint**
(Rico's choice, 2026-11-15, rather than dashing after one press): on the key's name line, above its
presses, "press it again, alone: the keys its press moves are dashed from the second" -- "press it
alone twice" before any (`JudgedKey::pressesAlone`). First put at the panel's foot, below its fold:
never seen there (Rico). Seen working on the F77: 5 pressed twice, Y and 6 dashed. Still hard to notice, so said
once where the instructions are (Rico, 2026-11-15): Signal levels' first line reads "press each key
firmly twice, holding it a moment: the second press shows the keys it moves"; the user manual too. And
on the board, the focused key wears a tag until then -- "press twice", then "press again" -- where the
eyes are while pressing (Rico, 2026-11-15); the grey words on the name line are gone. Seen on the F77: "looks good" (Rico).
*Replaced 2026-11-17* (tester-feedback.md, 27: with the numbers always on, the tag covered the bin and
the lowest; mockup ui-design/press-again-hint.html): the focused key's **outline breathes** until its
second press alone, and the line following it says **"press it twice, alone"**, then **"press it again,
alone"**, in the accent colour, outlined round, after the bin (Rico's choice).

*Save readings...*, **temporary** (Rico, 2026-11-15): with Advanced tools, beside Clear, every reading
since Clear written as a recording in the tests' format (`adapters/leydenjar/NazgLeydenJarRecording.*`,
App's save dialog through `Section::TakeFileToSave()`); `KeyHealthTest` reads it plain or XZ. The
writer stays -- the report embeds what it writes -- the button goes once Save report... exists. *Gone*
the same day, Save report... built.

*Save report..., built* (2026-11-15, `report/NazgDiagnosticsReport.*`; the words shared with the
section in `ui/NazgKeyHealthWords.*`): beside Clear, for everyone, once there are readings; the save
dialog offers "Diagnostics report (*.html)" (`Section::FileToSave` carries the dialog's filter). The
page as the mockup's second draft: the keyboard; the counts; the board and the controller's grid,
plain and with Levels -- Nazg's own key placement, rotation included; the list with each key's
reasons written; the whole board's dots; every key's detail -- its numbers and place, its last
presses from its own readings, what its press moves, the keys moving it on one scale; the numbers
folded; the readings embedded, which `ReadingsOfReport()` gives back. The script shows and hides
only: a key clicked (its detail, the keys its press moves dashed), Levels, Board / Controller, Light
/ Dark, the system's theme first. Without it every drawing and every key's detail show. Tested on
Rico's session (`KeyHealthTest`: 657 KB, 296 KB of it the readings), seen in a browser. *Saved from
Rico's F77 and opened in Firefox* (2026-11-15): "Report is great!".

*The measure proposed*: the readings where one key is pressed alone; for each other key, its
furthest reading towards its threshold during each press of that key, and over that key's presses
the median -- one spring's vibration accuses nothing, as the strongest hold decides elsewhere. A new
reason in the verdicts, judged by the rest margin as the others: **at risk** when a key's press
leaves another less than the margin from its threshold ("May type by itself when D is pressed"),
**failing** when it took it past. Chords are left out: neither key moved alone.

*Its variants*: the F77 as recorded, or with two made-up pairs (D bringing F to 1 from its
threshold, J taking U past it); the finding as a reason in the verdicts only, or also a third tab,
Other keys, every key moved, the most first; on the board, with a key in focus, the keys whose press
moves it outlined -- orange when it comes close, grey when safe -- or both ways, or nothing; the
key's detail a line per key moving it on one scale, or words only; **Save report...** beside Clear
or in the board menu beside Save to file....

*The report*: plain HTML and inline SVG, no script, readable offline and printable. The keyboard and
its controller as Device shows them; Signal levels' verdicts on the board and the keys to look at,
with why; the keys moved by another key's press, with their numbers -- numbers belong in a report,
which is for whoever repairs or builds the board, as Levels is; the key presses seen, on the board
and the controller's grid (a variant: the board only); every key's numbers, folded. Variants: the
pairs that stay safe listed folded or left out; **the readings embedded** as JSON, the format of
Nazg's test recordings -- a tester's report becoming a recording to replay, about 0.9 MB for 4
minutes -- or left out, some 60 KB.

*Second draft* (2026-11-15; Rico: the first draft's section looked little like the last round): the
section page redrawn on Signal levels as built -- its first line, the key in focus, the summary, the
bars beside the key's last presses, Levels and Controller -- only the new parts outlined. A key moved
by another's press gets, in its bar, a hollow ring where that press takes it at rest, beside its
resting dot -- else a key resting far from its threshold is listed with a bar that looks healthy.

**Rico's choices** (2026-11-15):
- **The finding a reason in the verdicts only**: no third tab, Other keys -- the verdicts already name
  the keys that matter, and a tab of a healthy board's harmless coupling is clutter.
- **On the board, the keys the key in focus moves most outlined in dashes** -- press D, see what D's
  press disturbs: grey when they stay safe, orange when brought within the rest margin of their
  threshold, red when taken past it. Not the keys that move it: its reason names those.
- **The key's detail on one scale**: under its last presses, a line per key moving it, from its
  resting level to where that key's press took it, the threshold dashed and the margin before it shaded.
- **Save report... beside Clear**, on the summary line -- not in the board menu.
- **The report's variants wait**: the section is tuned first.
- **No Key presses section in the report**: its board repeats Signal levels' (every key measured was
  pressed), its controller grid says nothing on a working board. Kept in words, when there is something
  to say: the keys never seen pressed, and a key QMK's matrix and the controller disagree on.
- **The report shows what Signal levels shows, the way it shows it, and needs nothing to be read**
  (Rico: a report Nazg would be needed to read defeats its purpose) -- not a page of tables, not a
  recording for Nazg to replay.

*The report, second draft* (2026-11-15): Nazg writes every drawing as SVG, in C++, from the section's
own numbers and key placement -- a viewer in JavaScript would redo the definition's layout and drift
from the section. A short script draws nothing: it shows and hides -- the key clicked (its line of
numbers, its presses, the keys moving it; on the board the keys its press moves, dashed), Levels,
Board / Controller, Keys / Whole board. On paper nothing hovers: each key's reasons written under its
bar; a report has no "now", the level at rest takes its place, times are into the pass ("at 2:27").
Its script off -- printed, or a mail program blocking it -- every drawing shows (the board, with
Levels, the controller's grid) and every key's detail, the keys to look at first: some 20 pages for 75
keys. Every key's numbers and the pairs moved stay as folded tables.
**No green in the report** (Rico, 2026-11-15: a whole board green says little): a tested key plain, an
untested one hatched -- the exception marked, not the rule; problems keep their tint. The section keeps
its green, the test's progress while it runs.
**Rico's choices for the report** (2026-11-15): **the readings embedded**, as JSON in Nazg's recording
format -- about 0.9 MB for 4 minutes, some 1.4 MB in all; **the safe pairs folded**, with the close ones,
in the pairs' table -- the measure of what is normal. **Light / Dark** beside the report's title (Rico,
2026-11-15): it opens as the reader's system is set (`prefers-color-scheme`), the script switching it;
without the script it follows the system alone; printed, always light.
**A key's place** (Rico, 2026-11-15): its tooltip, in the section and the report, gives QMK's row and
column, as Signal levels' does, and the controller's connectors, as only Key presses' did ("F · row 2,
column 2 · connectors R3 C2 · bin 2"); the report writes it under the key's name too.

**Signal levels, fifth round: the Bin map** (Rico, 2026-11-29; tester-feedback.md, 26 -- "show the bin
details at the same time as the signal levels"). Mockup: [ui-design/bin-map.html](ui-design/bin-map.html),
levels simulated by the firmware's own binning (`common.c`: keys sorted by their level at rest at
power-up, cut into equal bins, each threshold its median plus the activation offset, then each key to
the nearest median). Built the same day, and seen working on Rico's F77 -- a round of presses, bin 0
greyed:

- **A third tab, Bin map**, after Keys and Whole board (`ListTab::BinMap`): a hover zone in the first
  line was weighed first; a tab has room.
- **A table, one row per bin**: bin, threshold, at rest (the median at power-up), keys, nearest at rest,
  weakest press, at risk, failing, not pressed (`DrawBinMap()`). Strips on one level axis were tried:
  too tall, and their dots were the Whole board's again. Each header says what it is under the pointer.
- **A key in a cell is a small keycap** (`DrawKeyChip()`), so "2" reads as the key, not a number; the
  margins in words -- "5 away", "22 past", "4 short", "touched, never past" -- orange under the
  Threshold margin, red past or short. Its tooltip and click are the board's.
- **A bin with no key greyed**, hovering it lighting nothing: seen on the F77 -- the firmware bins every
  controller position, 128 for 75 keys, so the positions without a switch, resting lowest (374), fill
  bin 0 (Rico, 2026-11-29).
- **No colour per bin**: a row hovered lights its keys and dims the rest; its "not pressed" count
  hovered, only those keys. A colour each, and one hue light to dark, read worse.
- **The whole width**: the table needs some 740 points at 16 px, which 56 % of the panel gives only in
  a window 1560 wide -- a 1920 display at 100 %; so a key's levels are set aside while it shows, unlike
  Keys and Whole board. The followed key's line stays above it.
- **Keys not pressed yet stay plain on the board**, told from a pressed key by the tick they lack.
  Chosen dashed on the mockup, built, and taken out the same day once seen on the F77, the whole board
  dashed before a first press: "ugly" (Rico).
- **Dropped**: the drift since power-up (levels move as the PCB and the flippers age, over months, not
  while a board is plugged in), keys resting at another bin's level (held at power-up, or adjusted
  since), Recalibrate (the Reboot, `0x8A`), a threshold adjustable in RAM (`0x85`, set).

**Open: how third-party plugins are delivered.**

| | For | Against |
|---|---|---|
| Compiled in | no risk | only Rico adds one |
| **Declarative** — a descriptor mapping widgets onto a board's custom commands | safe, every platform, the web build too; the same vocabulary as step 5 | bounded by the widget types defined — though a "value per key" board overlay already covers a level heat map |
| Code — native libraries | full power | a build per OS; ImGui across a library boundary; third-party code in a process that rewrites keymaps |
| Code — sandboxed WebAssembly | full power, sandboxed, portable | a new dependency and an API to maintain; authors still compile, once |
| Code — an embedded script language (Lua) | full logic, no compilation: a script is a text file; sandboxable; the web build too | an API frozen once others write against it; no debugger; a sandbox protects the computer, not the keyboard |

The survey's conclusion (README, "Declarative description vs arbitrary code") points to the
declarative route first, code only if it proves too narrow.

*Scripting, discussed 2026-10-01.* If code is needed, a script language is the route for
third parties: Lua is about 30 C files, MIT, builds under Emscripten and has no ABI to match.
Native libraries are impractical -- a plain C boundary, a build per OS, ImGui's context and
exact version shared across it, macOS library validation. A script is code that *emits
descriptions*, so the declarative-or-code choice mostly dissolves. Settled with it:

- **The panel is a small widget set** Nazg lays out and styles, not ImGui bound to Lua -- the
  "what, never how" rule above, and translatable text stays possible.
- **Async through Lua's own coroutines**: a request yields the script and resumes it when its
  `Task` completes, so script code reads straight like Nazg's.
- **Sandbox**: no `io`, `os`, `package` or `debug`; source text only, never bytecode; an
  instruction and memory budget; every call under `lua_pcall`, an error shown in its panel.
  A script can still send any HID command to its board -- keymap writes, bootloader, EEPROM
  erase -- so installing one is an act of trust, as importing a definition is.
- **Installed by the user, never served by the device**: code from a USB device stays
  disqualifying; device-served features (step 5) stay declarative.
- **Lifecycle hooks** run on every close and exit path, even after the script failed -- the
  key-output rule above.
- **Licence**: GPL-3.0 needs an explicit exception for scripts using the API before the first
  outside one, if they may be licensed freely.

**Not before Nazg's own features are solid** (Rico). The script API is the section contract
plus device access, so it binds a contract already proven by compiled-in sections -- the
Leyden Jar diagnostics come compiled in first, and porting them to a script later would be the
proof the API suffices. Keeping the contract plain values, as `NazgBoardDescription.h` is,
keeps that binding cheap.

## The board's look

*Decided with Rico 2026-10-01*, from a mockup on the Model F B104:
[ui-design/board-look.html](ui-design/board-look.html) — open it in a browser. It draws only
what ImGui's draw list can (rounded fills, outlines, polylines, text: no shadows, no
gradients), so whatever it shows can be built in `NazgBoardView` as shown. Its *Scene* choice
shows each screen's states as Nazg sets them: Keymap, Matrix view, Live test, Vial unlock.

- **Colour themes.** A theme is one table of named colours, the board's and the window's:
  keycap colours per class, legends, the plate, every state. **Light, Dark and Dracula** to
  start, with room for more; chosen in Settings.
- **Each theme chooses its own state colours**, and **no state colour may resemble one of the
  theme's keycap colours** -- the mockup's Light theme put an orange selection outline beside
  orange accent keycaps.
- **Keycap style, a setting of its own**, independent of the theme: **Outlined** -- a thin
  border around the fill, legible on dark and light alike -- or **Bottom lip** -- a darker strip
  under the key, as if the board were seen slightly from above, the most legible on light
  themes. **The default is Outlined** (Rico, 2026-10-03); Bottom lip stays a choice in Settings.
  - The lip is the key's shape drawn `lip` lower, behind it, **in the key's own bottom gap**
    (0.06 unit, no more than the gap), so the face keeps the flat key's full size and its
    legend room, and never reaches the key below. Every lip is drawn before any face, so an
    L-shaped key shows its lip only where its contour has a bottom. Raising the face by half
    the lip, to even the gaps between rows with those between columns, only moves the board:
    rejected.
  - **Flat** -- today's look -- is dropped: fine on dark themes, too little contrast on light.
    **Two-tone** -- KLE's skirt and inset top face -- is dropped: noisy on light themes, and
    its face loses about 30% of the width legends need.
- **A plate, always filled**: a rounded shape behind the whole board, 0.35 unit wider on every
  side, giving it a boundary. Not a setting. It must not swallow the lip, so a **theme rule**:
  face, plate and lip keep a fixed order of lightness, the lip clearly apart from the plate --
  on Light, face lightest, plate between, lip darkest (the mockup's first Light plate was the
  lip's grey and muted it). A plate drawn as a border only kept the lip too, but the filled one,
  coloured by that rule, looked better: the border is dropped, unless a theme some day cannot
  meet the rule. **The rule, measured** (2026-10-03, after Rico saw Light's modifier caps merge
  with the plate in Nazg, 0.923 against 0.925): on every theme, the alpha and modifier faces
  lighter than the plate and every lip darker, each **at least 0.04 apart in OKLab lightness**.
  Light's plate went to `#d3d4d8`; Dark's and Dracula's lips, lighter than their plates before,
  went darker. Accent caps stand apart by their hue. To become a test with the category colour
  solver. **One lip colour per theme**, the alphas', under every key (Rico, 2026-10-03: a darker
  shade of each cap's own colour was disturbing, on Dark most) -- on Light a little darker,
  `#acafb7`, so it stays below the slate accent face too; Dark `#12131b`, Dracula `#151725`.
- **Outlines follow the key's contour.** An L-shaped key gets one L-shaped outline: the two
  KLE rectangles traced together (at most 3×3 cells, walked around the edge), outer corners
  rounded, the inner corner rounded the other way (`PathArcTo`, then a closed `PathStroke`) --
  by 0.02 unit, a sixth of the outer corners' 0.12 (Rico, 2026-10-03: the same radius made the
  L's corner too wide, and a third still too round).
  Nested state outlines step inward along the whole contour. The same helper serves state
  outlines, the Outlined border and the lip. **A bug today**: `DrawKey()` strokes the two
  rectangles one after the other, so a selected ISO Enter shows both crossing inside it.

Settled 2026-10-03: legends (below), and the default keycap style, Outlined.

**Keycap colour classes** (Rico, 2026-10-03). KLE colours say only whether a key is an alpha, a
modifier or an accent; **Nazg never renders them** -- the theme colours each class. Most Vial
definitions carry no colours at all (some of Rico's do: VIA's colours kept in a Vial definition,
which Vial ignores but parses), so a class must also be found without them, from the keys
themselves.

**The class comes from the base layer's keycode at the key's position** (Rico, 2026-10-03), and
**classes are on by default** -- every board gets them now, colours in its definition or not:
- **Layer 0, whichever layer is shown**: a physical cap keeps its colour across layers, so the
  colours stay put while the legends change.
- **Alpha**: character keys -- whatever the host layout prints -- numpad digits and `.`, the
  space bar. **Accent**: Esc, Enter, numpad Enter. **Modifier**: everything else -- modifiers,
  Tab, Caps Lock, Backspace, F-keys, navigation, arrows, Num Lock, numpad operators, every
  command.
- **A tap-hold takes its tap's class** (`MT(Ctrl, Esc)` is an accent); **a remapped key follows
  its keycode**, as its legend does -- the board shows what a key does.
- **`KC_NO` on layer 0** has no keycode to go by: wider than 1.25u is a modifier, else an alpha.
- **With KLE colours, the colours group the keys and the keycodes name the groups**: each distinct
  cap colour takes the class most of its keys get above. More robust than "the most common colour
  is the alphas", and the designer's intent survives -- arrows drawn in the Esc colour join the
  accents. The colour values are never drawn.

**F-keys are modifiers** (Rico), as the arrows are by default, though some sets print the F-row
as alphas and many make the arrows accents: a definition's KLE colours override both.

### Legends -- the plan

*Laid out 2026-10-01 and settled with Rico by 2026-10-03: the four questions below are answered
in the parts that follow, the short forms in [short-forms.md](short-forms.md).* Legends are the weakest point of every
keycap style. Four questions, from what the key says to how it is drawn:

**1. What text goes on the key.** Today a key prints QMK's label: "Left Control", "Print
Screen", "Page Down". keycodes.md already foresaw a table of short labels. VIA has one
(`shortName`: Bksp, PgDn, LCtl, arrows as ← ↑ → ↓), used on any key 1.5u wide or less. Three
tools rather than one:
- **Short forms**, in Nazg's own table -- VIA's belongs to VIA, and the project rule is to
  rewrite rather than copy.
- **Two lines**, as printed keycaps do: "Page / Down", "Num / Lock", "Print / Screen" -- the
  full words often fit that way.
- **Symbols** where they read better: arrows at least.

The renderer chooses, not a fixed width threshold: the full label on one line, then on two
lines, then the short form, then shrunk. That keeps the contract's rule -- the section says
*what* the key means, the renderer how it fits -- and means a `Legend` gains a short form
beside its text. Tap-hold and layer keys need the same care: "MT LCTL" over "Esc" could become
"Ctrl" over "Esc".

**2. Where legends sit.** Today all left-aligned: the Shift character top left, the main legend
middle left. Alternatives: centred, or letters centred and larger with the other keys smaller,
as on many keycap sets. A matter of taste: for the mockup.

**3. How big.** Capped at the UI font size today (16 px). ImGui 1.92 rasterises text sharply at
any size, so legends could grow with the key on a large window. The ratio: for the mockup.

**4. Which font.** Measured 2026-10-01: the 69 host layouts can put **277 distinct non-ASCII
characters** on a key --
- extended Latin, Greek, Cyrillic, ten Hebrew letters, about twenty Arabic letters (the Farsi
  layout), currencies (€ ₺ ₽ ₢), maths (≠ ≤ ≥ √ ∞ ∑), typographic punctuation, ⌨;
- **no Chinese, Japanese or Korean at all** -- the Japanese and Korean layouts' legends are
  Latin-script words -- so the Yu Gothic and Malgun fallbacks loaded today are not needed for
  legends; they would have mattered only for decorative sublegends, since dropped;
- two problem cases: the Mac layouts use Apple's logo (U+F8FF), which only Apple's fonts
  contain -- **not printed** (Rico, 2026-10-03): it is a character Option+Shift+K types on nine
  Mac layouts, and a legend no bundled font holds is left off; and six dead-key accents are
  combining characters with nothing to sit on, so they need a base or a standalone form.

Arabic and Hebrew are right to left, but one letter on a key needs no shaping, so ImGui draws
them. Candidates: **one font covering everything** (DejaVu Sans), or **a family merged in
ImGui** (Noto Sans plus its Hebrew, Arabic and symbol fonts -- ImGui fills missing characters
from merged fonts). Both are free to bundle with a GPL program; the look decides, and the
mockup can load them.

**Left over from keycodes.md: the AltGr legend.** Every position already has its AltGr
character in the table (UK € on 4, French @ on à); ISO keycaps print it bottom right. Should
Nazg print it too?

**Proposed next step**: extend the mockup with a *Legends* row -- text (today / short forms /
two lines + short), placement (left / centred), size (fixed / growing with the key), font
(system / two or three candidates), AltGr legend (off / on), and a host layout switch (US, UK,
French, German, Greek, Russian) -- to see it all on the Model F and pick, as with the keycaps.
Or settle some questions first.

#### Rico's answers, 2026-10-02

- **A character is never scaled to make it fit its key.** `DrawLegends()` shrinking a legend
  to 60% goes. The chain becomes: the full label on one line, two lines, the short form or an
  icon -- never smaller -- so short forms are designed to fit a 1u key; past that, a cut with
  "…".
- **Short names for legends that do not fit**: agreed; the names themselves decided later --
  see "Short forms and command keys" below.
- **Icons, text, or both**: keycap sets print modifiers as icons, as text, or as icon and text,
  and people prefer each; all three to be tried.
- **Placement follows the keycap family**: top left on cylindrical keycaps, centred on
  spherical ones.
- **Mimicking physical keycaps**: an option worth studying, though printed legends are not
  always legible -- "Ctrl" on both left and right Control, for one. A possible answer, not
  agreed yet: labels that know their position -- "Ctrl" where the key's side matches where it
  sits on the board, "R Ctrl" only where it does not -- with hover always giving the full name.
- **Legends follow the keycap size** when the window is resized, both ways -- no 16 px cap.
  Proposed with it: a smallest legible size, below which the board stops shrinking and
  scrolls.
- Options found too many after the experiments get filtered out, to stay manageable.

#### What real keycap sets do

Looked at 2026-10-02, from the makers' own pictures:

- **GMK, Cherry legends** ([GMK CYL Classic Beige](https://www.gmk.net/shop/en/gmk-cyl-classic-beige-keycaps/fptk5035.0)):
  cylindrical, **everything top left** -- a letter alone in the corner, a number key's Shift
  character above its plain one, both left-aligned. Modifiers are **small mixed-case words**,
  left-aligned: "Control", "Alt", "Fn", "Caps Lock" -- whole words, wrapped onto two lines on a
  short key ("Caps / Lock" on 1.25u), never shrunk. **Icon and text** on some: ⇧ Shift,
  ↵ Enter, ⇤⇥ over "Tab". Arrows are icons only; the page keys abbreviated, "Pg Up", "Pg Dn".
  The GUI key says **"Code"** -- an old Cherry name, no OS logo -- and the right-hand keys print
  exactly as the left. A Helvetica-like grotesque; GMK does not name it, and Cherry's legend
  font is not to be had.
- **GMK Neue legends** ([maxvoltar, at GMK](https://www.gmk.net/en/products/keycaps-keyboards-accessories/maxvoltar)):
  GMK's modern legends, open to every designer, ship their modifiers in **three sets: icon,
  icon + text, and text** -- Rico's three scenarios, as a maker's own offer. Text in **Proxima
  Nova Soft**, a commercial typeface; icons drawn from scratch at the text's stroke weight, so
  the two look alike. Letters and number pairs centred, modifiers left-aligned.
- **Signature Plastics SA** ([SA-P Flex](https://spkeyboards.com/products/sa-p-flex-keycaps)):
  spherical, **everything centred**, letters and stacked number pairs alike. Its font is
  **Gorton Modified**, an engraving face from IBM's era
  ([SP's answer](https://pimpmykeyboard.zendesk.com/hc/en-us/articles/204416325-What-Font-is-used-on-Signature-Plastics-standard-keycaps)).
  Text modifiers are **capitals, abbreviated**: ESC, TAB, CAPS LOCK, CTRL, ALT, PRINT, SCRLK,
  PGUP, PGDN, INS, DEL; the GUI key is **"SUPER"**, OS-neutral; left and right alike. Its icon
  kit uses the **ISO 9995-7** keyboard symbols -- ↖ Home, ↘ End, ⇞ ⇟ the page keys, ⌦ Delete, a
  pause sign, a printer for Print Screen -- most of which Unicode has, in Miscellaneous
  Technical: ⎋ ⌫ ⌦ ⇥ ⇪ ⏎ ⎙ ⎀.
- **Keyreative KAT Operator**, designed by Biip ([its page](https://keyreative.store/products/kat-operator-thickened-double-shot-pbt-keycaps)):
  spherical, centred letters in a bold geometric face, **every modifier an icon** (⇥, ⇪, ⇧,
  ⌃, ⌥). And **second legends in another colour** -- a choice of this set, not of KAT keycaps
  in general: the function layer printed on the same
  caps -- F13 to F20 under F1 to F8, symbols beside the Q row's letters -- and the Mac ⌘ beside
  the GUI icon. Nazg's counterpart would be another layer's keycode as a coloured sublegend;
  the legend slots already have room for it.

What follows for Nazg:

1. **Two families, two coherent styles**: *cylindrical* -- top left, mixed-case words, icon and
   text on some keys -- and *spherical* -- centred, capitals, short words or icons. Placement,
   case and wording go together on real sets, so rather than independent switches, **legend
   presets named after the family**, each with text / icons / text + icons for the modifiers.
2. **A font chosen for its look, Noto behind it for coverage.** None of the real faces can be
   bundled; free look-alikes exist -- a Helvetica-like grotesque for Cherry (Arimo, Inter), a
   soft rounded face for Neue (Nunito), a geometric one for KAT (Montserrat) -- but none covers
   Hebrew, Arabic or the maths symbols, so Noto fonts merge behind the legend font and ImGui
   fills the gaps. This replaces "DejaVu Sans or Noto" above.
3. **Icons from ISO 9995-7**, the standard real sets use, most of it in Unicode: from a symbol
   font (Noto Sans Symbols, DejaVu), or drawn with ImGui shapes at the legend's stroke weight,
   as Neue drew its own.
4. **Real sets never shrink a legend to fit**: they wrap or abbreviate it -- Rico's rule.

Next: the mockup's *Legends* row -- preset (cylindrical / spherical), modifiers (text / icons /
text + icons), font (look-alikes from Google Fonts), size following the key down to the
smallest legible size. Host layouts and font coverage in a second pass.

#### Special cases are data: placement classes

On cylindrical sets (Rico, 2026-10-02, from his GMK Dolch R5) a 1u modifier is centred both
ways (GMK's Delete, End, Pg Dn); a wider one sits at the left, centred vertically; so does the
function row, Esc and the F-keys -- so Esc, a 1u modifier, breaks its class's rule. Such cases go in the **legend set**, a table like the host layouts: per keycode,
its name, short form, icon and a **placement class** -- letter, character pair, function row,
modifier, arrow, numpad, blank -- plus an explicit placement where a key breaks its class's
rule, as Esc does. Each preset has a few rules per class, applied by the renderer, so the rules
that depend on a key's width live in one place and nothing in the drawing code names a key.
Placement follows the keycode, not the position: Esc mapped where Caps Lock sits still prints as
an Esc cap would -- the board shows what a key does.

**The numpad** is the largest group of such cases on cylindrical sets (Rico, from GMK):
- Num Lock, /, * and − at the left, centred vertically; the tall + and Enter centred both ways.
  The operators print as mathematics, not as the characters they type: **÷** for divide, **×**
  for multiply, the true minus sign **−** for minus (Rico, 2026-10-02 and 2026-10-03).
- The digits and . top left, each with a **second legend** for what it does with Num Lock off:
  text at the bottom left -- Ins on 0, Del on ., End on 1, Pg Dn on 3, Home on 7, Pg Up on 9 --
  and arrows at the bottom right -- ↓ on 2, ← on 4, → on 6, ↑ on 8, at letter size and heavier
  than the text. 5 has none.
- The arrow keys keep the top left too, like letters -- the arrow class's cylindrical rule.
- The keycode does both, so printing both still shows what the key does. Each is one entry in
  the legend set: a placement, and a sublegend with its corner. Spherical sets print none (see
  "Spherical text rules").

**Spherical text rules**, from Signature Plastics' SA kits (2026-10-03,
[SA-P Flex](https://spkeyboards.com/products/sa-p-flex-keycaps): base, modifier, TKL and numpad
kits):
- **Everything centred**, both ways: letters, stacked pairs, modifiers, F-keys, arrows, the
  numpad. No placement exceptions, so no `place` is read on this preset.
- **Capitals, in SA's own words**, not the cylindrical ones uppercased: ESC, TAB, CAPS LOCK,
  SHIFT, CTRL, ALT, MENU, BACKSPACE, ENTER, PRINT, SCRLK, PAUSE, INS, HOME, PGUP, DEL, END,
  PGDN; WIN and ALT GR as decided above. **NUM LOCK**, wrapped on two lines, rather than SA's
  NMLK: other spherical profiles, URSA for one, print it whole, and Rico prefers it.
- **Modifier text at the letters' weight**, as SA's single stroke -- lighter modifiers looked
  thin there (Rico). Cylindrical keeps them lighter than the letters, as GMK prints them.
- **The numpad has no second legends** -- the digits alone, centred -- and its operators are
  **/ and *** with a true minus **−**, where GMK prints ÷ and ×. So the operators are family
  data too.

**Icon modifiers: dropped** (Rico, 2026-10-03), and text + icons with them. Modifiers print in
words on every preset; the arrows alone are icons, as on text sets too, and are drawn. Why:
- Nazg's board says what each key *does*, and icons read worse for that: ⎀ Insert, ⇭ Num Lock,
  ⇳ Scroll Lock, ⎉ Pause are known to few, ⌃ and ⌥ are Mac habits -- on a physical board one
  knows one's keys, on a configurator's screen one reads them.
- Only about 25 keycodes have a standard icon. Layers, macros, tap dance, media, lighting and
  QMK's feature keys have none, so on a customised keymap most special keys would stay text.
- Font icons do not match one another (the arrows showed it), so an icon mode meant drawing an
  icon set -- design work for a mode that reads worse.
- One more setting, against first-glance simplicity.

This supersedes "Icons, text, or both" and point 3 of "What follows for Nazg" above.

**Second legends: functional only** (Rico, 2026-10-03). A second legend Nazg prints says
something the key *does*: the numpad's Num-Lock-off functions, and the AltGr character, always
printed (see "Host layouts in the mockup"). **Decorative sublegends -- Arabic, Hiragana, Hangul on caps bought for
their looks -- are dropped**: a US host types nothing of them, so on a configurator's screen
they would be noise beside the legends that matter. With them go:
- the contract's `LegendRole::Sublegend` and the planned sublegend set: the slots carry label
  and value only;
- any CJK font for the legends -- the host layouts need none -- so the Yu Gothic and Malgun
  fallbacks in `Main.cpp` can go when the fonts are done. A translated interface may need such
  fonts for its own text: added then, nothing structural (see "The interface's language").

Kana typists, who do use kana legends, are not covered -- but QMK's Japanese host layout holds
no kana either; to revisit only if one asks.

**Host layouts in the mockup** (2026-10-03): its *Host layout* switch -- US, UK, French
(AZERTY), German, Greek, Russian -- takes every character key's legends from Nazg's own table,
`NazgHostLayoutTable.cpp`, so French prints "1 over &", "2 over é", A and Z where US has Q and
W, as AZERTY caps do (Rico). A position is one legend or a pair by what the layout gives it --
on Greek the Q position is "; :". Nothing changes in the placement rules. Two findings:
- **The AltGr character is printed, always** (Rico, 2026-10-03): bottom right, as ISO caps print
  it -- French ~ # { [ | ` \ @, the € on E, UK's € on 4 -- wherever the host layout has one. It
  says what the key types, so it is a functional second legend, with nothing to switch off; plain
  US has no AltGr level, so a US board is unchanged. This settles the question keycodes.md left
  to the visual design. (Rico's note: an AZERTY extension kit brings new number-row and letter
  caps but no new right Alt -- which is also why base kits print "Alt Gr" for everyone.)
- **Font coverage**: Arimo, Inter and Noto Sans hold Greek, Cyrillic and the accented Latin
  themselves; **Montserrat and Nunito have no Greek**, so a Greek board would mix in Noto's
  letters. A point against them in the font choice.

**The fourth level, Bépo, and spherical AltGr** (Rico, 2026-10-03):
- **Shift+AltGr is printed on the layouts that need it, as data per host layout**: Bépo, where 31
  of 50 positions have one and the level is part of the layout. **Top right**, where ISO 9995
  places it, at the AltGr character's size. Every other layout prints three levels -- most
  national caps do -- and hover can list all four. **French AFNOR** (NF Z71-300, the 2019
  "AZERTY amélioré", rarely used) gets no special case.
- **Never on spherical sets**: no room for it, and KAT Napoleonic's spherical Bépo kit
  (NoPunIn10Did) leaves it off too.
- **A combining character is printed on a dotted circle**, ◌ (U+25CC), as Unicode's charts and
  OS keyboard viewers show one alone -- else it floats over nothing. Six exist in the host
  layouts (hook above, horn, dot below, comma below, double grave, inverted breve), nearly all on
  the fourth level: Bépo's three are the ones Nazg prints.
- **AltGr on spherical sets follows KAT Napoleonic's AZERTY and Bépo kits**: a key with an AltGr
  character moves its pair left of centre and prints the AltGr character to its right, level
  with the lower legend and smaller; a lone legend keeps the centre, its AltGr character bottom
  right. KAT prints it in a second colour; hue now belongs to the command categories, so Nazg
  sets it apart by **lightness** -- a muted shade of the legend colour (the mockup's *Spherical
  AltGr: Muted*, against *Same*).

**The legend font is Arimo** (Rico, 2026-10-03), of the look-alikes tried: a Helvetica-like
grotesque like GMK's Cherry legends, free to bundle (Apache 2.0, compatible with GPL-3.0). Of the
host layouts' 277 non-ASCII characters it holds Latin, Greek, Cyrillic, Hebrew and every currency
itself -- checked on its Google Fonts version. Merged behind it, for the rest: **Noto Sans
Arabic** (the Farsi layout), **Noto Sans Math** (∂ ∆ ∏ ∑ √ ∞ ∫ ≈ ≠ ≤ ≥) and a symbols face (⌨ ◊
‡ ‰, the ﬁ ﬂ ligatures). Whether the interface's own text uses Arimo too belongs to the
styling of the rest of the window.

**As shipped** (2026-10-03, [resources/fonts/README.md](../../resources/fonts/README.md)): the
files come from Arimo's own repository, which licenses them under the **SIL OFL 1.1**, not Apache
2.0 -- just as free to bundle with a GPL program, each licence beside its font. Upstream Arimo
holds more than the Google Fonts copy checked above: ◊ ‡ ‰ ﬁ ﬂ and ◌ too, and the maths symbols
but ≃ -- 309 of 386 characters: every non-ASCII character in the host-layout table's source,
its comments included, a superset of the 277 above, plus ◌ and …. So three Noto faces are merged behind each Arimo
weight, Regular and Bold: **Noto Sans Arabic** for 74 characters, **Noto Sans Math** for ≃ and
**Noto Sans Symbols 2** for ⌨. Nothing is left out but the Apple logo. 2.8 MB in all. The
interface keeps a system font for now; the Yu Gothic, Malgun and Noto CJK fallbacks it carried
for legends are gone.

**Modifier text is 3/5 of the letter size** by default (Rico, 2026-10-03), near GMK's
proportions: at that size nothing on the Model F needs a short form or a cut, in either family.
Its cost: with the smallest text held at 9 px -- the header, below -- the Model F needs about
1420 px of width before the board scrolls.

**Names of the modifiers** (Rico, 2026-10-03):
- **The GUI key prints "Win"**, after QMK's own name (`KC_LWIN`, `KC_RWIN`) -- "WIN" on
  spherical sets -- on Windows names; see **Modifier names** below for Mac and Linux.
- **Right Alt prints "Alt Gr"** -- with a space, as on Rico's caps; "ALT GR" on spherical sets
  -- on every host layout, as keycaps do, his US ANSI ones too; and never names its side: Alt Gr
  already says which Alt it is.
- **Left and right, as the physical keycap**: Ctrl, Shift, Alt and Win print plain, the same on
  both sides, and **name their side only where the keycode's side is not where the key sits** --
  a Right Ctrl keycode on the left half prints "Right Control" ("R CTRL" on spherical sets).
  Caps Lock and Left Ctrl swapped keeps a plain "Ctrl" at the Caps Lock position, as the caps
  sold for that swap do. Not "is it at its usual position": nothing tells Nazg where a board's
  modifiers usually sit -- the definition gives geometry, not a stock keymap -- while a side is
  computed for any board.
- **The side is measured from the space bar's centre**, or from the board's where there is no
  space bar (splits, orthos). A full-size board's own centre falls near Backspace, because of
  the numpad, and would put right Alt on the left. A key straddling the line is on neither
  side, so it names its side. The mockup's *Keymap* switch shows it: Caps ↔ Ctrl, and both
  Ctrls swapped.

**Modifier names follow a setting, defaulting to the computer's OS** (Rico, 2026-10-03). The
host layout cannot tell a Mac: only 11 of the 69 say Mac, and most Mac users pick US, UK or
another layout shared with PCs. The computer Nazg runs on can -- a keyboard is configured on the
computer it is used with. So a setting, *Modifier names: Windows / Mac / Linux*, beside the host
layout in Settings and saved in `settings.json` with it, set **at first launch** from
`SDL_GetPlatform()` -- read in `Main.cpp`, where SDL stays, and passed down as a value -- and the
user's choice after that. One place decides, so a Mac host layout does not override it.

| | Windows | Mac | Linux |
|---|---|---|---|
| GUI | Win | Cmd | Super |
| Alt | Alt | Option | Alt |
| Right Alt | Alt Gr | Option | Alt Gr |

Mac keyboards print "option" on both Alt keys, and on Mac layouts the right one plays AltGr's
role, so "Alt Gr" would be wrong there. Ctrl stays "Ctrl"; Mac caps print "control", the full
name, with "Ctrl" its short form. Spherical sets print them in capitals. The side rule above
applies unchanged.

**Some glyphs are placed by their ink** (Rico, 2026-10-03), against a capital's, not where
the font puts them -- from the glyph's bounds (`ImFontGlyph`'s Y0 and Y1), in a short table,
data as VIA's app keeps a table of offsets for the same reason:
- **centred** on the capital height: "-" (at mid x-height in a font) and "_" (below the
  baseline), which made the "_ over -" key look low beside "! over 1"; and "`", which sat high;
- **low**, resting on the baseline level with the bottom of "!": "~".

Others may join it as more legends are looked at.

**Arrows are drawn, not taken from a font** (2026-10-02). From fonts their weights did not
match: Arimo, Inter and Montserrat have ↑ and ↓ but not ← and →, which then come from another
face, and no font draws arrows at a legend's weight. A shaft and a filled head -- `AddLine` and
`AddTriangleFilled` -- with the stroke a share of the legend size, so all arrows match each other
and the text, whatever the font. The same will likely hold for every icon: the case for drawing
them, as GMK Neue drew its own.

**A change to the section contract when this is built**: today a section chooses the legend
*slots* (Keymap fills top left and middle left), so the slot is the placement. With presets the
placement depends on a global setting no section should know, so a key carries its legend with
its class and the renderer places it by the preset. The twelve explicit slots stay for sections
whose positions mean something themselves, as the Leyden Jar's level view.

#### Short forms and command keys

Settled 2026-10-03 with Rico, shown in the mockup's *Layer: Features*. Beyond the standard keys,
some 600 named keycodes remain once steno and MIDI are left out -- too many to write by hand,
and most of QMK's labels are *system + action* ("RGB Matrix Saturation Down").

**Short forms are generated, with overrides** -- formalised in
[short-forms.md](short-forms.md): the rules, the vocabulary and the complete table, every entry
checked to fit 1u at the smallest size.
- A **word table** of a few dozen entries, applied word by word to QMK's label: Brightness Bri,
  Saturation Sat, Speed Spd, Previous Prev, Volume Vol, Button Btn, Wheel Wh, Acceleration Acc,
  Bluetooth BT... New QMK keycodes get a short form with no new entry.
- **Overrides** per keycode where the rule reads badly -- data, as the placement exceptions are.
- **+ and − for a quantity, Up and Dn for a direction**: Vol +, Hue +, Dwell −, but Pg Dn, Wh Dn.
- **A toggle prints On/Off under the feature's header**: HF_TOGG is "Haptic / On/Off"; the
  explicit forms keep their word.
- **The last resort is QMK's own short name** (SQ_TMPU) -- seven characters at most by QMK's
  convention, so it always fits 1u -- for what nobody types on a configurator board: joystick,
  programmable buttons, the sequencer, the AS/400 keys.
- Spherical sets: the same forms in capitals, plus overrides where capitals need other words.
- Hover always gives QMK's name and what the key does, so short forms may be terse.

**Command keys look different from character keys.** A command is anything QMK adds that a
stock keyboard does not have; Enter, F-keys and the navigation keys are on real caps and keep
the modifier style. Like ZMK Studio's keys, a command has a **header** -- what it acts on --
over the **main legend**, the action: "Media / Vol +", "Mouse / Btn 1", "Light / Hue +". The
header is one line, its own short form or cut; the main legend has what room is left.

**Command keys leave the family's rules** (Rico, 2026-10-03): following GMK's or SA's size, case
and placement constrained them too much, SA's capitals most. So, on both families alike:
- **the header at 1/2 the letter size** -- every tested header fits 1u that way, "Firmware" and
  "Toggle" included; only "Caps Word" still needs its short form;
- **mixed case**, GMK's wording, on spherical sets too;
- **Header corner**: the header in the **top right** under the band, as a tap-hold key's hold
  (Rico, 2026-10-03: one rule for every command); the main legend centred both ways **on the
  whole key**, as any key's, pushed below the header only where a wide legend would run into it.
  A key with both a hold and a command tap **always stacks** its two headers, each in its own
  colour, both right-aligned: the hold top right, the tap's header right under it, the main legend
  centred -- "L1 / Media / Play", "Boot / Media / Play" (Rico, 2026-10-03: side by side, "Media"
  and "Boot" collided on 1u, and two commands read better one above the other). Checked in the
  mockup over 600 draws -- every font, both families, every size, keys 50 to 110 px: no two
  legends overlap and none leaves the face. Before it, *Header top* centred the header above and the main legend in the room under
  it, which set command legends 6.8 px lower than their neighbours' at a 90 px key. The mockup
  keeps Header top, Top left, Middle left and Centred to compare.

**The floor is on the header** (Rico, 2026-10-03, judged in the mockup at 100% zoom on his QHD
screen): **no text on the board below 9 px**, and the header is the smallest. The board first
stopped shrinking at 9 px of modifier text, which left headers at 7.5 px -- too small to read; 3/5
of the letter size, 9 px there, was his limit. Two ways out were weighed:
- **Headers at 3/5, the floor unchanged** -- rejected: at 9 px on a 50 px key, 11 headers no
  longer fit even shortened (Firmware, One shot, Set base, Combos, Tap term, Caps Wd, the Magic
  swaps' Ctl/Caps, Esc/Caps, Ctl/Super, Alt/Super, Opt/Cmd), and each would have needed a terser
  form -- worst for Firmware, the category that must read best.
- **Headers at 1/2, the floor moved to them** -- chosen: at the smallest size every legend is 20%
  larger (keys 60 px, letters 18, modifier text 10.8, headers 9), proportions unchanged, so every
  check in short-forms.md still holds. The cost: the board scrolls sooner -- the Model F (22.5
  units) below about 1420 px of width, against 1190 before. Above the floor nothing changes.

The width below which a board scrolls, plate included, and with the section column (180 px, its default) a
board with several sections shows:

| Board | Units | Scrolls below | With the column |
|---|---|---|---|
| 60% | 15 | 970 px | 1150 px |
| 65%, 75% -- the most popular (Rico) | 16 | 1030 px | 1210 px |
| TKL | 18.25 | 1170 px | 1350 px |
| Full size, Model F B104 | 22.5 | 1420 px | 1600 px |
| Model F F122 / B122, two more columns on the left (estimated) | about 25 | 1570 px | 1750 px |

A window half a QHD screen wide (1280 px, Rico's) holds a 65% or 75% with the column shown and a
TKL without it; the big boards scroll there, and fit a 1920 px window without the column.

Nazg scales its UI by the display's content scale (`SDL_GetDisplayContentScale`), so these are the
browser's CSS pixels: the mockup at 100% zoom shows the sizes Nazg will draw. Nazg's text is softer
than Firefox's, though -- ImGui without FreeType does not hint -- so the floor is to confirm in
Nazg once the board is drawn; it is one constant.

- **Layers: the layer large, the operation as the header** -- "Hold / L2" for MO(2), "Toggle",
  "To", "Once", "Base", "Tap tog". Ready for layer names: "Hold / Nav" once a layer has one.
  QMK's notation (MO 2) was the alternative: what VIA and Vial users already read, and VIA's app
  writes MO(1) on its keys (`via-app/src/utils/key.ts`).
- **Tap-hold keys: the hold is the header**, under the band like every command's, and the tap
  keeps its own legends below: "Ctrl" over "Esc" for MT(LCTL, Esc), "L1" on the space bar for
  LT(1, Space), "L1" over "! 1" for LT(1, KC_1). The hold prints plain -- "Ctrl", not "Hold Ctrl"
  (Rico, 2026-10-03): short, and a pair still fits under it. The bottom of the key stays free for
  the AltGr character and the numpad's second legends, so French "2" as LT(2, KC_2) carries four
  legends: L2, 2 over é, ~. A pair fits on 1u because the header is small and the pair packs to
  line height 1.0 with the top padding gone -- the glyphs never shrink; where even that fails
  (Large size) the Shift character goes, and hover gives it. Today's "MT LCTL" goes.
- **The hold takes the top right corner, on both families** (Rico, 2026-10-03): above, it
  pushed a pair down from where its neighbours' sit. Cylindrical legends keep the left column and
  the bottom right; spherical ones the centre, a pair moving left for an AltGr character on the
  lower line -- so the top right is free either way, and the tap's legends stay exactly as on any
  key: no packing, no dropped Shift character. **Every hold goes there**, for uniformity (Rico,
  2026-10-03) -- the space bar's too. On Bépo the fourth level moves just below the hold, so the
  right column reads hold, fourth level, AltGr. A centred spherical legend that would reach the
  hold -- a wide "@" under "L2" at Large size -- moves left just enough to clear it, as a pair
  does for an AltGr character. Checked over 5,400 draws -- US, French and Bépo, every font, both
  families, every size, keys 50 to 110 px: no two legends overlap and none leaves the face.
- **The hold's header is coloured by what the hold does**, and the band with it. MT and LT can
  only hold a modifier or a layer -- a behaviour, magenta -- but a **Vial tap dance** holds any
  keycode (`on_hold`, via-vial-commands.md), and one with a tap and a hold is drawn as a tap-hold:
  "Boot" held shows red. A command hold collapses to one line, its main legend. A tap that is a
  command -- `LT(1, KC_MPLY)`, or the tap dance's tap -- keeps its own small header in its own
  colour below: "L1" over "Media / Play". So a key can show two categories, and the dangerous
  case -- Boot behind a harmless tap -- is the most visible. One band per key, the hold's. A tap
  dance's double tap and tap + hold stay off the board: hover and the tap dance panel.
- **Lighting** names no system when the board has one -- the header is "Light". With two, it
  names them: UGlow (underglow), Matrix, LEDs, Backlit. **The definition says which a board has,
  never the keycode** -- checked in QMK's source 2026-10-03, below. The mockup's *Lighting*
  control shows the words on F9-F12 of the feature layer.

**What a lighting keycode drives** (QMK's source and history, 2026-10-03: a 2020 tree, `d029c1c`,
and Rico's 2026 fork, `1b02212`; vial-qmk, `db24cf2`, as 2026's). Dates are QMK releases.
`RGB_*` and `UG_*` are **the same values** (`0x7820..0x782A`); only the names and the firmware
around them changed, in four periods:
1. **Until 2020-06**: `process_rgb.c` calls `rgblight_*()`. On a board with RGB Matrix and no
   underglow, `rgb_matrix.h` `#define`s each `rgblight_*` to its `rgb_matrix_*` twin, so `RGB_TOG`
   toggles the matrix. With both systems, the underglow only; the matrix has no keycodes.
2. **2020-06 to 2024-11** (#7677): `process_rgb.c` calls **both** systems, each unless the board
   defines `RGBLIGHT_DISABLE_KEYCODES` or `RGB_MATRIX_DISABLE_KEYCODES` (25 board files did). Four
   mode keys reach the matrix too -- `RGB_M_P` solid colour, `_B` breathing, `_R` cycle left-right,
   `_SW` pinwheel; the other `RGB_M_*` the underglow only. Keycode version 0.0.4 renamed `RGB_*`
   to `UG_*` (2024-05, #23656) and added `RM_*` -- but **`RM_*` did nothing yet**: their handler
   was written (#23896) and not built until period 3. So firmware reporting 0.0.4 or 0.0.5 has
   dead `RM_*` keys.
3. **From 2024-11** ("RGB Keycode Overhaul", #23679, #24490; keycode version 0.0.6 on, for
   mainline): `process_underglow.c` and `process_rgb_matrix.c` replace `process_rgb.c`. `RM_*`
   drive the matrix only. `UG_*` drive underglow **and** RGB Matrix, unless the board defines
   `RGB_MATRIX_DISABLE_SHARED_KEYCODES`, the old two defines gone. The sharing is for backward
   compatibility, marked "TODO: Remove this" and deprecated in `docs/features/rgblight.md`, still
   there in 2026. Of the 22 boards in QMK's tree that enable both systems, 14 define it -- added
   for them by #24490 -- and 8 still share (among them crkbd rev1, Noah LD, Adelais RGB rev3). Any
   user keymap can change it either way; a client cannot see the define.
4. **Later, announced**: QMK will drop the `RGB_*` names and the sharing.

Smaller differences in period 3: **`RGB_M_*` mode keys are handled nowhere in QMK's core** -- dead
keys, "deprecated" in the docs, still in the keycode table; `UG_*` act on **press**, `RM_*` on
**release** unless `RGB_TRIGGER_ON_KEYDOWN` (period 2: release by default for all); underglow has
no On and Off, only Toggle; `VK_TOGG` (Velocikey) moved into the underglow handler.
`BL_*` drives the backlight only, `LM_*` the LED Matrix only, in every period.

**Where the definition says it.** VIA V3: the `keycodes` modules -- `qmk_backlight_keycodes`,
`qmk_rgblight_keycodes`, `qmk_rgb_matrix_keycodes`, `qmk_backlight_rgblight_keycodes` -- and,
behind the fallback module `qmk_lighting`, the standard `menus` (`via-app/src/utils/key.ts`,
`getQMKLightingKeycodes()`). VIA V2: `lighting`. Vial: `lighting` -- `qmk_backlight`,
`qmk_rgblight`, `qmk_backlight_rgblight`, `vialrgb` (RGB Matrix), or none -- and the VialRGB flag
in `vial_get_keyboard_id`. **Neither knows LED Matrix**: no VIA module or menu, no Vial value, so
"LEDs" can only come from an `LM_*` keycode on a board that declares something else.

**How often.** VIA's 2029 V3 definitions: 825 no lighting, 1,165 one system, **291 two or more**
-- backlight + underglow 243, underglow + RGB Matrix 38, backlight + RGB Matrix 4, all three 6.
None uses the `qmk_lighting` fallback.

**What VIA and Vial do about it** (via-app `935106a`, 2026-09-17; vial-gui `aef8222`, 2026-05-25):
- **VIA keys everything on its protocol version.** Up to 12 it offers one set, `RGB_*` with the
  `RGB_M_*` modes, whatever the board declares beyond "has lighting" -- including on VIA 12
  firmware built after 2024-11, where the `RGB_M_*` are dead and `RM_*` would work. From 13 it
  offers `UG_*` and/or `RM_*` from the definition's `keycodes` modules (menus behind
  `qmk_lighting`, both sets when nothing is known), drops `RGB_M_*` from its dictionary, and
  its designer tab warns about a `qmk_lighting` definition without standard menus. Legends name
  the keycode family -- "RGB Toggle", "UG Toggle", "RM Toggle" -- not what lights up.
- **vial-gui does not sort it out.** One *Backlight* tab holds `BL_*`, `RGB_*` with every mode and
  `RM_*`, on every board, whatever its `lighting` says: on Vial 6 firmware from before vial-qmk's
  2025-02 merge, `RM_*` are offered and do nothing. On Vial 5 the `RM_*` entries carry fake values
  (`0x9990..`, a TODO in `keycodes_v5.py` says so). Legends "RGB Toggle", "RGBM Togg".
- **Vial has a better signal than either uses.** Since vial-qmk `15a3bb1` (2025-06-28, after its
  2025-02 merge of the overhaul) the last byte of `get_number_of_entries` carries feature bits --
  bit 0 Caps Word, bit 1 Layer Lock -- and both features default to on. A Vial 6 board with
  either bit set is new firmware. Bits clear: built before 2025-06, or both disabled.

**The rule** (Rico, 2026-10-03): **Light** on a board with one system, or none declared; with
several, the header names the system the key acts on -- Backlit, UGlow, Matrix. Backlight +
underglow, the common pair, is then exact in every period. `RGB_*` / `UG_*` on a board with
backlight + RGB Matrix drive the matrix, in every period: Matrix. **On a board with underglow, they
are UGlow, in every state** -- even where they drive the matrix too: always on *old* firmware, on
*unknown* perhaps, and on *new* firmware unless it opts out (14 of the 22 such boards in QMK's tree
do). Light, beside Matrix, did not say clearly enough what the key acts on; UGlow says what the
keycode is named for, what most of QMK's both-system boards do and what QMK is moving to. Hover
gives the rest ("and RGB Matrix, unless the firmware opts out"; on old firmware, "and RGB
Matrix"). **UGlow, not Glow**, wherever underglow is named: the U ties it to underglow and to QMK's
`UG_` prefix, where Glow alone read as any light.

**Which lighting keycodes a board gets** (decided with Rico, 2026-10-03). Nazg sorts the board's
firmware into one of three states, *old* (one set of keycodes drives every system: QMK before
2024-11, vial-qmk before 2025-02), *new* (`UG_*` and `RM_*` apart) or *unknown*, by the first of
these that answers. A Vial board is judged by its Vial protocol only: vial-qmk always reports
VIA 9 (keycodes.md).

1. **VIA protocol 13 or later**: new -- protocol 13 came in 2026-04, long after the overhaul.
2. **VIA protocol 9 to 11, Vial protocol 5**: old. (VIA 9 from before 2020-06 drives only the
   underglow on a board with both systems: rare, and drawn as old.)
3. **Vial protocol 6 with a feature bit set** -- Caps Word or Layer Lock, in the last byte of
   `get_number_of_entries`, which Nazg reads already for the entry counts: new.
4. **VIA protocol 12 with an `RM_*` key in the keymap**, any layer or encoder: new. On old firmware
   `RM_*` did nothing, and the VIA app never offered them to a protocol 12 board (it offered
   `RM_*` from 2026-07, to protocol 13 only), so one in the keymap came from a keymap compiled for
   new firmware -- QMK's default keymaps took `RM_*` in the overhaul. **Not for Vial**: vial-gui
   offers `RM_*` on every Vial 6 board, old firmware included, so there they prove nothing.
5. Otherwise **unknown** -- VIA 12, and Vial 6 built before 2025-06 or with both features off.

**Unknown is the common state, and a normal one, not a failure.** Rule 4 only ever proves *new*,
and it rarely fires: many keymaps have no lighting keys at all -- the firmware never put any
there, or the user removed them in VIA or Vial -- and the absence of `RM_*` says nothing. The
definition cannot date the firmware either: a registry definition serves every build of its
board, and Vial's embedded one carries no version. It says only which systems the board has.
The state is found again at every load, never stored: a board can be reflashed. It is a pure
function of what the board reports, tested with literals.

**Seen 2026-10-11 on the Phoenix** (VIA 12, underglow; Rico): judged unknown, the picker offers the
one set alone; with *Advanced tools*, the Modes group comes faint, each tile saying it does nothing
on firmware after the overhaul -- faint reads well, no corner mark needed. `RGB_M_B` written to the
board says the same on hover and, pressed, turns on Breathing: this firmware is older than the
overhaul, and unknown, worded "after", stays true.

What each state offers in the picker, for the systems the definition declares, legends by the header rule above:

| | Backlight | Underglow | RGB Matrix | `RGB_M_*` modes |
|---|---|---|---|---|
| **Old** | `BL_*` | the one set (`UG_*` values) -- it also drives the matrix | the same set | offered where they reach: P, B, R and SW the matrix too, the others the underglow only |
| **New** | `BL_*` | `UG_*` | `RM_*` | not offered: dead since 2024-11 |
| **Unknown** | `BL_*` | the one set | the same set -- the matrix through the alias (old) or the sharing (new); no matrix-only board in QMK's tree opts out | not offered |

- **Unknown is what works on both sides**: the one set does in every period. Its cost is on a board
  with underglow and RGB Matrix, which gets no separate matrix control -- as in VIA up to protocol
  12. `RM_*` and `RGB_M_*` are left out because each does nothing in one of the periods.
- **Nazg never makes evidence**: since it offers `RM_*` only on new firmware, nothing Nazg writes
  can turn rule 4 on later.
- **Keys already on the keymap are always drawn**, legends by the rule above. One that may do
  nothing on this firmware -- `RM_*` on unknown, `RGB_M_*` on unknown or new -- says so on hover
  ("does nothing on firmware built before November 2024"); no mark on the board.
- **LED Matrix** cannot be declared (neither VIA nor Vial knows it), so `LM_*` are never offered;
  one on the keymap is drawn, "LEDs".
- **With *Advanced tools* on** (Rico, 2026-10-09; provisional until then), the picker lists every
  lighting keycode for the systems declared -- both sets and every `RGB_M_*` mode -- whatever the
  state, for a board whose firmware the user knows better than Nazg. Those that may do nothing
  are **faint**, as a transparent key's legends are, and hover says why.
- **As built** (2026-10-09): `LightingNoteOf()` (`ui/NazgBoardDescription.*`, tested) gives what
  hover adds, on the board and on a tile -- "does nothing on firmware from before QMK's November
  2024 RGB overhaul" for `RM_*` on unknown firmware (vial-qmk's February 2025 merge on a Vial
  board), the mirror for `RGB_M_*`, a mode only an underglow has on a board with an RGB Matrix
  alone, and for `UG_*` on a board with both systems "drives the underglow, and the RGB Matrix
  unless the firmware opts out" ("and the RGB Matrix" on old firmware).

**Four categories, each a colour** -- Rico chose **D′** of the variants sketched: a **band**
along the top of the face and the **header** in the category's colour, the **main legend in the
legend colour**, so the text read most keeps the best contrast. (D, the main legend coloured too,
stays in the mockup to compare; a coloured main legend went muddy on accent caps.)

| Category | Hue (OKLCH) | Covers |
|---|---|---|
| Behaviour | violet, 300 | layers, tap-hold holds, one-shot, tap dance, Caps Word |
| Host | cyan, 200 | media, mouse, system keys, macros, MIDI, the sequencer, steno, joystick -- what goes to the computer |
| Board | amber, 80 | lighting, haptic, audio, Magic, combos -- the keyboard's own settings -- and the custom and user keys, which code on the keyboard decides |
| Firmware | red, 30 | Boot, Reboot, Clear EEPROM, Debug -- the keys that can hurt |

Four because the state colours already take much of the wheel -- orange selected, blue
highlighted, magenta second, green checked, red warning; red for firmware shares "careful" with
the warning, a fitting overlap. More categories would mean revisiting the state colours.

**The palette is chosen for colour-blind users** (Rico, 2026-10-03). The hues first picked by
eye -- magenta 345, cyan 195, amber 75, red 27 -- fell apart under deuteranopia: solving every
category to the same contrast gives them the same lightness, hue is left as the only cue, and
magenta and cyan came within 0.038 of each other in OKLab, about two just-noticeable steps. The
hues above come from a search that simulates protanopia, deuteranopia and tritanopia (Machado's
matrices) on light and dark caps and maximises the smallest distance between categories while
keeping clear of the selection and highlight colours: **at least 0.086 under every deficiency**,
0.152 with normal vision. Behaviour moved from magenta to violet; the rest barely changed. And
**Firmware is solved to a higher contrast** -- 7:1 on text, 4.5:1 on its band, against 4.5:1 and
3:1 -- so it differs in **lightness** too, the one cue no colour deficiency removes, for the
category that matters most.

**Hues are theme tokens; Light and Dark share one palette** (Rico, 2026-10-03), the standard
choices, states included: Dark's selection moved from amber to Light's orange, its highlight,
second highlight and warning to Light's hues, lighter. The second highlight moved from violet to
**magenta** on both, clear of Behaviour's violet -- it is the matrix view's column colour. Dracula,
Rico's own theme, takes the shared state colours too: its full palette had a state on every
category's hue. Its purple accent caps still share Behaviour's hue; the band's solved lightness
keeps it legible there.

**The selection is neutral, the accent caps slate** (Rico, 2026-10-03), both on Light and Dark:
- **Selection**: the theme's text colour -- near black on Light, near white on Dark -- not the
  orange of before, too loud. With no hue it meets no category, highlight or warning colour,
  never merges with a command's band, and survives colour blindness: it differs in lightness.
  The UI accent blue was the alternative, but it merges with the blue highlight during a Vial
  unlock.
- **Accent caps** (Esc, Enter, when KLE colours are kept): a **slate** grey-blue at low chroma,
  about a third of the command colours', so it competes with no band or selection -- the orange
  was loud and sat on Board's amber. Light `#afbfd5`, lip `#8a9aae`, legend `#18222f`. On Dark,
  the same slate was only 0.09 lighter than the main caps, against 0.20 darker on Light --
  lightness, not hue, was the gap (neutral dark caps barely helped) -- so Dark takes a **lifted**
  slate: `#5a6a80`, lip `#415166`, legend `#e8eff9` at 4.8:1, 0.16 from the main caps. A middle
  lightness is a trap there: no legend reads well on it. Sage, graphite, a pale dark slate with a
  dark legend and the orange stay in the mockup to compare. Dracula keeps its own purple.

**Legible on any theme and keycap colour, by computation.** A theme gives a category only its
hue. Its lightness is solved per keycap face: from the face's own lightness, darker on a light
cap and lighter on a dark one, to the first that reaches **4.5:1 for text and 3:1 for the band**
(WCAG's figures for text and for graphics), so the colour stays as vivid as legibility allows;
chroma is clamped to sRGB. Where no lightness reaches it -- a mid-tone cap -- the text falls back
to the legend colour and the band alone carries the category. It is a pure function of (face,
hue, target), so **a test asserts every theme × keycap class × category**: a new theme, or KLE
keycap colours once the parser keeps them, cannot make a command illegible without failing the
build.

Seen in the mockup, to settle:
- **Hues against each theme's states**: Dark's amber selection sat on Board's hue and Dracula
  had a state on every category's hue -- settled above by a shared palette. The test should check
  distance under the simulated deficiencies as well as contrast, so a new theme cannot undo it.
- **Header words at the smallest size**: at the modifier text's size, "Firmware", "Caps Word",
  "Tap tog" and spherical "TOGGLE" were cut on 1u -- the reason for the smaller, mixed-case
  header above. "Caps Word" still uses its short form, "Caps Wd", as "Tap dance" uses "Dance".
- **The band goes under the marks** (Rico, 2026-10-03): drawn with the face, before the
  selection and highlight outlines, so a selected or highlighted command key keeps its whole
  outline. The mockup first drew it with the legends, over the outlines' top edge; fixed there.
- **The ▽ is always bottom right** (Rico, 2026-10-03). At legend size it landed on the faint
  AltGr of French 6, 7, 8; small and in the face's corner padding, it meets no glyph. Since
  2026-10-11 it sits on a badge that covers that corner instead (see "The marks on a badge").

**Transparent keys** (Rico, 2026-10-03). `KC_TRNS` makes a layer partial: QMK looks for a key's
keycode from the highest active layer down, and a transparent key says "keep looking"; `KC_NO`
says "stop, do nothing". The search is made at press time and kept for the release; it falls to
the next *active* layer, so what a transparent key does depends on the board's state; and on the
default layer it falls to nothing. VIA and Vial print ▽, ZMK Studio "Transprnt": *that* a key is
transparent, not what it does. Nazg shows both:
- **the keycode it falls through to, faint** -- command keys and tap-hold keys with their bands
  and headers -- **with a ▽ on a badge** in the face's bottom right corner (see "The marks on a
  badge" below), drawn as the arrows are. The board stays whole
  on a partial layer, the layer's own keys stand out, and the ▽ tells "transparent, shows A"
  from "this layer says A", which differ when the base changes;
- **resolved by walking down the layer numbers** to the first keycode -- exact while one layer
  is on at a time, the common case; hover says which layer it fell to;
- **`KC_NO` shows the key it disables, faint, with a ✕** on the ▽'s badge (Rico,
  2026-10-03): working on a layer, one must see *what* one is disabling, and an empty key hid
  it. The marks are a pair -- ▽ "shows the key below", ✕ "disables the key below". Hover says
  which. First drawn empty and dimmed, dropped: dimmed is already a state (the matrix view, the
  Vial unlock). **Struck through, dropped** (Rico, 2026-10-04, seen in the app): a thin line
  across the face, corner to corner, was to make a disabled key stand out from a distance, but
  it ran through the legends, and its angle changed with the key's shape -- steep on 1u, flat
  on the space bar. A transparent key on the default layer falls to nothing: drawn as `KC_NO`
  with nothing below.

**The marks on a badge** (Rico, 2026-10-11, chosen in board-look.html's Marks control, then
built). The ▽ and ✕ were first drawn alone in the face's very corner, small and at half strength,
clear of every legend (Rico, 2026-10-03: a mark, not a legend). Seen in the app they were **hard to
see**, and the **✕ read as a legend**: US International's `=+` prints its AltGr ×, bottom right, at a
similar size (Rico, 2026-10-04). × is printed at 17 positions across Nazg's 69 host layouts, Ø at
16; ▽ at none. Now each mark sits on a **rounded square, solid, inside the face's bottom right
corner** -- 0.24 u, 0.035 u from the corner -- in the face's colour mixed 62% towards the legend's,
with the ▽ or ✕ drawn in the face's colour. It **covers whatever legend is in that corner**: the key
is faint anyway and hover names it. A cross on a filled square reads as a mark, not as a printed ×,
and a transparent or disabled key now shows from across the board. The picker's `KC_TRNS` and
`KC_NO` tiles carry the same badge. Compared in the mockup and dropped:
- **the marks larger and at full strength**, `KC_NO`'s as ⊘ -- they ran into the bottom right
  legends (Þ, Ø, ×, ¥);
- **a corner tab**, the face's corner folded -- outlined for transparent, filled for `KC_NO`: no
  glyph, but the two hard to tell apart and too quiet (Rico: a good idea, to be improved -- the badge
  is that improvement);
- **a badge overhanging the key's corner** into the gaps, a circle or a square: it left the key's own
  corner legend half visible, and where four keys meet it could belong to any of them;
- **hollow and hatched faces** -- a transparent key a hole with a dashed outline, a `KC_NO` key
  hatched -- and **▽ with hatching** for `KC_NO` only: clear from afar, but they changed the board's
  look the most.

**The other direction: peek** (Rico, 2026-10-03; replaced 2026-10-04, below). From a lower layer, what the layers
above put on each key -- what laptop Fn legends, side-printed caps and Biip's Operator set show.
Hovering a layer in the strip lays that layer's own keys over the board until the mouse leaves,
as **second legends**: the main legend, or the hold, bottom right at the header's size, in the
key's category colour, with no fill. While a key is peeked its own bottom legends -- AltGr, the
numpad's second ones -- step aside. Keys the peeked layer leaves transparent get none, so what it
reprograms stands out. Chosen over a permanent front legend (one layer only, a taller lip, one
keycap style) and markers (silent on what is there). **Tried first and dropped: a filled strip**
along the bottom of each key -- too much at once, and it ran over the glyphs (Rico); the mockup
keeps it as a switch.

**Second legends, dropped; peek is the layer itself** (Rico, 2026-10-04, seen in the app). Built
as described above, the second legends collided with the key's own, spherical ones most: a
centred pair or a command pushed below its headers reaches the bottom right, and a peek there has
no room left. Hovering a layer in the strip now **shows that layer, as choosing it would**, until
the mouse leaves -- any layer, below the one chosen too. Nothing is added to a key, so nothing can
collide, and the code is the layer view's own. What the second legends gave is mostly still there:
on the hovered layer its own keys are at full strength and the ones it leaves transparent faint,
so what it reprograms stands out. Lost: the two layers at once on one key. A click or a keycode
written still goes to the chosen layer -- the mouse is on the strip meanwhile. The strip tells its
section which entry is hovered: `Section::OnStripHovered()`, every frame, before the board is
described.

**Stuck-layer warnings: deferred** (Rico, 2026-10-03) -- too complicated for results that cannot
be sure. A keymap traps you when a sticky layer key -- TG, tapped TT, TO, DF, layer lock, and
PDF, which persists the default layer in EEPROM so unplugging does not help -- leads to a state
with no way back. The same-position rule ("TG(1) on layer 0 needs TG(1) or a transparent key there
on layer 1") gives false alarms and misses traps; the exact answer is a reachability search over
layer states, momentary holds included -- small pure code, but it needs QMK's layer semantics
pinned down from its source, and it cannot see custom keycodes (`QK_KB_*`, `QK_USER_*`), Vial's
tap dance and combos until their entries are read, nor the board's current default layer.
**If it comes back: an explicit "Check keymap" button** that roughly checks the keymap on
demand and words what it finds as possibilities, not a live warning on the board.
- **Modified keys** (Ctrl+C) are Host: "Ctrl+ / C", the header in Host's colour (short-forms.md,
  rule 7).

## The keycode picker

*Designed with Rico 2026-10-04, through the mockup
[ui-design/picker-look.html](ui-design/picker-look.html) -- open it in a browser; it draws the
picker under a 60% board, every keycode with the app's own words. It replaces the first draft
(`ui/NazgKeycodePicker.*`), which lists QMK's whole table grouped. The alternatives weighed --
Vial's Basic tab drawn as a keyboard, ZMK Studio's kind then parameters, keycaps or text buttons
as items, the key's line beside the layers or as a card at the side, plain group titles -- are
in the mockup's history before commit 5bbebb1.*

The picker is the Keymap section's panel: **a key line on top, then the tabs and their search
box, then the keycodes as tiles.** Click a key on the board, then a tile: it is written at once
and read back, as today.

### Its size

- **The whole width**, the board centred over it with the room it leaves on both sides (Rico,
  2026-10-05: the picker gets the surface the board does not need, and the board can be smaller
  than the window). It replaces "as wide as the board", which read as one column but tied the
  panel to the board. At least 980 px, so a small board's tabs still fit on one line.
- **A splitter between board and panel**, dragged to share the height and remembered in
  `settings.json`. It stops where the board would fall below its legibility floor, 60 px a unit
  ("The floor is on the header") -- the board is never squeezed to give the picker room; the
  panel keeps at least the key line, the tabs and three rows of tiles, about 275 px. A window
  too small for both gives the panel its minimum first.
- **The splitter sizes the board, the window first the room around it** (Rico, 2026-10-05:
  shrinking the window shrank the board). The splitter remembers the board's height in pixels,
  not a share; dragged down, it stops where the board fills the window's width. A shorter
  window takes from the panel, and stops at its minimum. A narrower window takes the room
  beside the board, then the board, down to its legibility floor, and stops there or at the
  panel's 980 px (Rico: blocked as soon as the board filled the width, the window could not be
  narrowed at all). Both stops are `SDL_SetWindowMinimumSize`, each frame from what the view
  could spare. Nazg never grows the window: a board wider than it, just opened, fits its width,
  down to its floor, and scrolls beyond. The first time, the board may take 60% of the height.

### The key line

One line over the tabs, next to the keycodes it shapes (Rico: it sat beside the layer buttons
for a while, at no height of its own; with the tiles compact the height became affordable).

- **Where the key is**: row and column.
- **The keycode in QMK's words, editable** -- the Any entry, as Vial's "Any" dialog (Rico,
  2026-10-03): type `LT(1,KC_SPC)`, `MT(MOD_LCTL,KC_A)`, `C(S(KC_T))`, `OSM(MOD_LSFT)`, `MO(2)`
  or a hex value and press Enter, and it is written. What does not parse is outlined red, "not a keycode Nazg
  knows". It is `FormatKeycode()` in reverse.
- **The composer**: **When held** -- Nothing, Modifiers ▾, Layer ▾ -- and **Sent with ▾**. Their
  choices open in small popups that stay open while toggled, so the line never wraps; each change
  is written at once. Sent with lists **None first** -- back to the plain key in one click --
  then Ctrl, Shift, Alt, Win, and Left / Right, greyed while no modifier is on. They show only
  where they apply: on a plain key, or one already holding (MT, LT) or modified; Sent with goes
  while a hold is set, a tap-hold's tap being a plain key.
- **A tile picked keeps the key's hold or modifiers.** With "When held: Layer 1" on a key,
  picking Space writes `LT(1,KC_SPC)` -- one step, where Vial takes two (its placeholder, then
  the key). With Ctrl sent, every pick is sent with Ctrl -- but **not Shift alone** (Rico,
  2026-10-27): Shift and a key is a symbol, "!", which Extra offers and Press a key writes, so
  picking 2 on `LSFT(KC_1)` writes `KC_2`, not "@"; Shift with another modifier is kept. A tile's
  tooltip says what the click writes when that is not the tile's own keycode.
- **The message**: what the board stored, read back; a write the board changed or refused is a
  warning, as today.

### The tabs

**Category tabs and one search box through all of them** -- the search takes a name, QMK's name
or its label. The box takes what the tabs leave, up to 220 px; where that is too little for its
hint, the hint is just "Search". Each tab carries its category's colour as a dot; its keys are of
that category, Macros' tap dances aside.

| Tab | Dot | Holds |
|---|---|---|
| **Basic** | -- | a full-size keyboard in the host layout's shape, drawn as one (below, "The Keys tab as a keyboard"; 2026-10-26) |
| **Extra** | -- | the rest of the old Keys tab, as keycaps: Transparent and None first, **Shifted** -- Shift and a key in one click, VIA's symbols for a symbol layer -- F13 to F24, the numpad's = and comma, international (INT 1-9, Lang 1-9, less what the keyboard draws), the rarer HID keys (Undo, Copy, SysRq, the locking keys...), the other shapes' punctuation |
| **Layers** | Behaviour | the seven operations -- Hold, Toggle, To, Tap tog, Once, Base, Set base -- for each layer the board has; one-shot modifiers (eight, Meh, Hyper); layer lock and tri layer |
| **Media & mouse** | Host | media, volume, screen, system, apps, web; then the mouse -- move, buttons, wheel, speed (Rico: one tab, as Vial's "App, Media and Mouse") |
| **Lighting** | Board | by the lighting policy ("Which lighting keycodes a board gets", above); **absent** when the definition declares no lighting |
| **Features** | Behaviour | Caps Word, Repeat, Grave Esc, Leader, Key Lock; Space Cadet; Auto Shift, Autocorrect, Combos, Key overrides, One shot, Tap term, Swap hands; Secure |
| **Macros** | Host | keys that play what is set elsewhere, as many as the board has: macros, **tap dances** (Rico: here, by the macros, though drawn in Behaviour's violet), dynamic macros |
| **Special** | Board | the settings kept on the board (Rico: VIA's word): QMK's Magic keycodes, a group per swap so each reads Swap, Unswap, On/Off; Win key, NKRO, EE Hands; audio, clicky, music mode, Velocikey, haptic; the Unicode input mode; output and Bluetooth |
| **Custom** | Board | on every board (Rico): the keys the firmware's own code handles -- the board's, `QK_KB_n`, by the names its definition gives them (`customKeycodes`: 416 of VIA's 3513 definitions name some, Keychron's macOS keys the commonest) or else numbered -- VIA's "Custom", what Vial calls "User" -- then the keymap's, QMK's user range `QK_USER_n`, which neither app offers |
| **Devices** | Host | the board acting as another device: MIDI, the sequencer, steno, joystick, programmable buttons |
| **Firmware** | Firmware | last and apart: Boot, Reboot, Clear EEPROM, Debug, Make |

**Every keycode of the board's keycode version is in a tab, and search finds it** -- but MIDI past
its basic set and steno's extra chord keys, which take the expression box. There is no
catch-all: the rare keys went where they are looked for -- the HID ones to Extra -- and
the rest made Special, Custom and Devices.

**A group is left out only when the board says it cannot work**: the lighting the definition
declares, the macro count (VIA and Vial), the tap dance count (Vial), Vial's feature bits --
Caps Word, Layer Lock -- and its alt repeat count, which the Repeat keys need; `PDF` exists from
keycode version 0.0.6. What nothing tells -- audio, haptic, Unicode, steno -- is offered, as Vial
and VIA do, hover saying what it needs. A tab left with no group is not shown.

### The Keys tab as a keyboard (proposed and settled 2026-10-26, built the same day)

A tester (0.1.0-test.5) found the letters in alphabetical order odd after VIA and Vial. Alphabetical
holds only on US: the tiles carry the host layout's legends, so on French the Letters row reads
Q B C D E... A... Z X Y W. VIA lists its Basic keys alphabetically too (`via-app/src/utils/key.ts`);
Vial draws a full-size ANSI keyboard, falling back to 80% and 70% when narrow, with ISO and JIS a
second tab (`vial-gui/.../tabbed_keycodes.py`). Rico asked for a proposal; mockup:
[ui-design/picker-look.html](ui-design/picker-look.html), its third row of controls.

- **A full-size keyboard**, the board's own keycaps, in the host layout -- legends and shape: ISO for
  French, ANSI for US, JIS for Japanese; ISO's Enter an L, as `KeyContour()` traces it on a board.
  Only the keys a real keyboard has: ▽ and ✕, first drawn in the empty corner over the numpad, went
  to Extra (Rico, 2026-10-26). The key the selected
  key sends is outlined. Search unchanged. Weighed on 2026-10-04 and set aside for its height; the
  panel has since become the window's width, and the splitter gives it the height.
- **Two tabs** (Rico, 2026-10-26, after seeing Vial's, more compact): **Basic**, the 104 or 105 keys
  of a standard keyboard drawn as one and nothing else -- six rows, no gap under the F-row, as Vial;
  **Extra**, the rest of the old Keys tab: ▽ and ✕ first, picked often on layers, then Shifted, F13 to F24, the rarer numpad keys,
  international, the rarer HID keys, the other shape's punctuation -- drawn as Basic draws its keys,
  keycaps at the keyboard's unit (Rico), in groups with their titles as the tiles have. The other
  tabs keep the tiles. Names Rico's ("Basic keys",
  "Extra keys") shortened: every tab holds keys. Vial's own keyboard is no smaller -- about 45 px a
  key against the tiles' 44 -- its compactness was having nothing under it. The tab bar keeps one
  line at the panel's 980 px.
- **Its height** (Rico, 2026-10-26): it takes more than the tiles did. Drawing its keys smaller than
  the tiles may come later, if the height proves a problem -- the mockup's *Drawn key size* shows it.
- **Press a key**, a separate variant: on the key line, the next key pressed on the computer's
  keyboard is written, with the modifiers held with it. Neither VIA nor Vial has it; Nazg reads the
  computer's keys already for the key test (`model/NazgHostKeys.*`, the window taking the keyboard).

**Built 2026-10-26**, from the mockup's chosen variants (Two tabs, As tiles, Press a key on); tried by
Rico on 2026-10-27 -- the shape in his host layout, the legends at the panel's narrowest, the tab
bar, Press a key -- and adjusted as below. What the building settled:

- **The shape is the host layout's own**, a column of the host layout table read from the drawing
  in each of QMK's keymap extras: 47 layouts ISO, 21 ANSI (US and its variants, Colemak, Dvorak,
  Workman, the Mac ANSI ones, Korean, Polish, the two Russian, Ukrainian, Lithuanian Qwerty,
  EurKEY, Norman), Japanese JIS. Brazilian ABNT2 is drawn ISO; its extra key (INT1) and the numpad comma
  are in Extra.
- **JIS**, which the mockup did not draw, as QMK's Japanese drawing has it: Yen (INT3) before a 1u
  Backspace, ] (NUHS) in the L's corner, \ (INT1) before a 1.75u right Shift, Muhenkan (INT5),
  Henkan (INT4) and Kana (INT2) round a 2.5u space bar, the bottom row's other keys 1.25u -- 109
  keys. Extra's last group is then "ANSI and ISO keys".
- **The unit**: 44 px before the tiles' zoom (55 px at 100 %), smaller to fit the panel, down to
  30 px; room kept for the vertical scrollbar, so the keys do not change size when it comes. The
  board's 60 px legibility floor does not apply -- the mockup has none either; at the panel's
  980 px the keys are about 42 px.
- **Drawn by the board's renderer** (`DrawKeycaps()` in `ui/NazgBoardView.*`: every pass, style
  and mark, no plate), legends as the board prints them -- each key's side, the space bar blank.
  Extra's keys take the tiles' legends -- "Trans" and "None" for ▽ and ✕, faint with their badge
  as on a board -- but every level of a key, as Basic prints it: Shift and 1 is "! 1", not the
  tiles' "!" alone (Rico, 2026-10-27, after trying it: the Shifted keys lacked symbols Basic shows). A key the board may not act on or the section refuses
  is dimmed rather than faded.
- **Press a key** is a toggle on the key line, after the expression box: "Press a key", then "Press
  a key now..." while it listens; clicked again, it stops. A key with no keycode leaves it
  listening, saying so; so does the keycode the key holds already. Press a key reads what the
  computer receives: typed on the board being changed, a key sends what it holds now -- Rico changed
  W to C, then could not type W back (2026-10-27) -- so Nazg says "already KC_C -- typing on this
  board?" rather than writing the same again. Right-hand modifiers are sent only with no left one held -- a keycode holds
  one side. The window keeps the keyboard, and keyboard navigation stays off, until the key written
  is let go, so its press never reaches the UI. Listening ends with the key line -- no key
  selected, or another section shown. Not tried: AltGr, which Windows sends as left Ctrl and right
  Alt together, would be written with left Ctrl and Alt.

Code: `ui/NazgKeycodeCatalogue.*` (`FullSizeKeyboard()`, `CatalogueLook`, `IsSentBy()`),
`ui/NazgKeycodePicker.cpp` (`DrawKeyboard()`, `DrawGroups()` drawing keycaps),
`ui/NazgKeymapSection.*` (`OnHostKey()`, `WriteHostKey()`), `Section::OnHostKey()` and
`WantsComputerKeys()`, which App now asks of every section.

### The tiles

- **Every tile 1u, 58 x 50 px.** Its text area is a 1u keycap's legend box at the board's
  smallest unit -- 60 px, padded to about 40 px wide, words at 11 px -- so every name fits as
  `legend_font` checks it does on the board: one line, two, the short form, then cut. The tile
  is then drawn 1.25 times that, text and gaps with it (`c_TileZoom`; Rico, 2026-10-05: 46 x 40
  was small) -- the fit does not change with scale. The words
  are the board's own (`NazgKeycapLegend`), with the keycap's face, band and colours.
- **A header the group's title says is left out**: "Media" over Play in the Media group,
  "Ctrl↔Caps" over Swap in its group, "MIDI" over CHND. The Shifted group's tiles show the Shift
  character alone ("!") -- on the board `S(KC_1)` is "Shift+" over "!" (short-forms.md, rule 7).
- **One grid**: cells 62 px; groups packed side by side where they fit, no empty cell between
  them; a group longer than the row wraps under its first tile. The group's title sits in a box
  two cells wide spanning all its rows -- its first words; the rest on hover. The box is a
  recessed neutral, darker than the panel on Light, lighter on Dark, never a key's or a text
  field's: Light `#d1d4da`, text `#2f3238`; Dark `#1d1e25`, text `#9a9daa`.
- **The selected key's keycode is outlined** among the tiles.

### Hover, and after a pick

- **Tooltips** give QMK's name and label, with ImGui's tooltip timing
  (`ImGuiHoveredFlags_ForTooltip`): the mouse resting about 0.15 s, then no wait while moving on
  to the next tile.
- **Hover preview** (Rico: with the tooltip): once a tile's tooltip shows, the selected key on
  the board shows what the click would write, outlined in blue -- composer included, which the
  tile alone does not show. Sweeping across the panel to reach a tile leaves the board still.
  After a pick, the tile under the mouse previews nothing until the mouse leaves it.
- **After a pick the selection stays on the key** (Rico), as ZMK Studio's. Moving to the next
  key -- what Vial always does, VIA by default (its Fast Key Mapping) -- is **only a preference in
  Settings, off by default**: the writes are live and there is no undo, so a second click meant to
  correct a pick would land, written, on the key after. With it on: the next key in board order,
  top to bottom then left to right; past the last key the selection clears, as VIA's, rather
  than wrapping to the first, as Vial's; only a pick or Enter in the expression box advances, never
  the composer's buttons, which shape the key in place.
- **The key just written flashes** briefly, and once the selection has moved the message names
  it -- a write is seen where it landed.

### What the app needs for it

- **The definition parser keeps `customKeycodes`** (name, title, short name) for Custom's names,
  and Vial's `midi` field, should MIDI come to be gated on it (see "Open points").
- **What the board reports reaches the picker**: Vial's entry counts and feature bits
  (`vial::EntryCounts`, already read), the macro count (`GetMacroCount()`), the layer count, the
  keycode version, the lighting state.
- **The splitter** in `NazgWorkspace`, in place of `c_BoardMaxShare`, its board height in `settings.json`.
- **The Settings screen** gains the after-a-pick preference.
- **Found by the mockup**: `KC_SPC` always prints blank (`PlacementClass::Blank`), so
  `LT(1,KC_SPC)` on a 1u key shows only "L1"; Space should be blank only on keys 3u and wider.

## Knobs

Mockup: `ui-design/encoders.html` (2026-10-13), on Keychron's Q1 V2 ANSI Knob in both protocols.
A knob -- a rotary encoder -- does three things per layer: turned counter-clockwise, turned
clockwise, pressed. The turns are an **encoder map**: VIA's `0x14` / `0x15` from protocol 10, one
direction per call; Vial's `0xFE 0x03` / `0x04`, both directions in one reply; either only with
`ENCODER_MAP_ENABLE` built in (via-vial-commands.md). The press is a switch of the matrix, a key.

The two protocols draw a knob differently, and the parser reads both (`DefinitionKey::encoderIndex`,
`encoderDirection`, `encoderPush`):

| | VIA | Vial |
|---|---|---|
| Keys per knob | one: `e0` in the centre label | one per direction: a bare `e` centre, `index,direction` top-left |
| The press | the knob's own cell, top-left -- 341 of the registry's 348 knobs have one | a key of its own, not tied to the knob |
| Size, place | 1u for 333; in a layout option (knob or key) for 186 | 1u; the pair side by side 166 times, counter-clockwise left 161; stacked 37 |

**Settled 2026-10-13 (Rico):**

- **Knobs are edited in Keymap**, on its board and with its layer strip -- no section of their own.
- **A VIA knob is a round key**: the keycap's face, outline and selection, round; no grip marks.
  Its legends stacked, as they do not fit side by side in 1u: the press on top, then a line per
  turn, the ↺ and ↻ arrows in one column and the keycodes starting at one x, the block centred as
  one. One click selects the knob. Drawing only the press, and the knob split into three clickable
  zones, were the other choices -- the zones too cramped in 1u.
- **A Vial knob is drawn as its definition draws it**: a keycap per direction where the file puts
  it, with a ↺ / ↻ corner badge as ▽ / ✕ have, clicked like a key. Merging the pair into one round
  knob was the other choice; it could not show the press anyway.
- **The panel shows the knob's actions side by side** -- Turn left, Turn right and, on VIA, Press --
  each with a small drawing, as Tap Dance's actions; the picker assigns to the one selected, on the
  strip's layer, **written at once** as Keymap writes. One line per action was the other choice.
- **No encoder map in the firmware**: the turns show "?" and cannot be edited -- they are the
  firmware's own code; the press, a key, still can be. As the mockup has it; not discussed further.

**Built 2026-10-13**, seen by Rico on his Phoenix and Concordia with forged definitions (a knob
with a push switch, one without) -- "works perfect": the round key, its stacked legends, the
selection, the action cards and the "no encoder map" message; a press written. The definition
preview and the Layout section's option drawing draw a knob round too. On a real board with an
encoder map, a tester's Keychron Q6 with 0.1.0-test.2 (2026-10-15): fully working, turns read and
written. Never seen: Vial's direction keys on a board. Code: `ui/NazgBoardView.cpp` (`DrawTurnArrow`, the
round key, `DrawTurnBadge`), `ui/NazgBoardDescription.*` (`KnobLegend`, `ResolveTurn`),
`ui/NazgKeymapSection.*` (`DrawKnobPanel`, `WriteTurn`).

## The Layout section

The board's layout options -- split backspace, ISO Enter, bottom rows -- chosen in the panel.
Decided with Rico 2026-10-09 on the mockup `ui-design/layout-section.html`, real definitions in
it: ZX60 (a 10-option and a 9-option choice), the Model F B104, Cypher, and Promenade RP24S, the
worst case of VIA's registry with 11 groups. **1168 of VIA's 2029 V3 definitions have layout
options**, most of them 1 to 6 groups; a choice runs to 13 options.

- **In the column** when the definition has layout options (`layouts.labels`); no strip.
- **The board** is drawn with the stored choice and layer 0's legends, so its keys are known.
- **The panel: one line per group** -- a **checkbox** for a toggle (a plain label), a **combo**
  for a choice (a label that is an array: the group's name, then its options), as VIA and Vial
  do and ImGui draws. In columns, as many as the panel's width holds. A choice's **combo follows
  its name directly**, as a checkbox's label follows its box; the name is shown whole up to **20
  characters**, longer ones cut with "…" and given whole on hover (Rico, 2026-10-09). The combo
  is **as wide as its longest option**, not the rest of the line -- capped at what the line has
  left (Rico, the same day).
- **On hover**, an option -- a combo's item, or a checkbox for the state a click gives -- shows
  **its drawing** in a tooltip: the group's keys in that option, moved to where option 0 sits,
  every option of the group at one scale so they compare; **always inside the window** (Rico).
  **The board does not preview it**: it changes only once a choice is written and read back
  (Rico, 2026-10-09, after trying it in Nazg -- chosen in the mockup first, then dropped).
- **Written at once**, as Keymap writes a key: `id_set_keyboard_value` with `id_layout_options`,
  the whole packed value (via-vial-commands.md, "How `id_layout_options` packs its value"), then
  read back; the board then draws what was stored. A line under the groups says so. **The
  keymap is untouched**: a key hidden by an option keeps its keycode.

Tried and set aside in the same mockup: **buttons**, every option of a choice in a row -- they
wrap on ZX60's ten; **pictures**, each option drawn small all the time -- too much room overall
(Rico), hence the drawing on hover; and **lighting the group's keys** on the board, with a key
of a group lighting its line in the panel.

## The Macros section

The board's macros -- keys that type a sequence -- edited in the panel. What a macro can hold,
and how each firmware stores it, is in via-vial-commands.md, "Macros — the buffer and its byte
format". Decided with Rico 2026-10-10 on the mockup `ui-design/macros-section.html`, after
comparing Vial's and VIA's editors, redrawn from their source with the same macros, in
`ui-design/macro-editors-vial-via.html`. Real definitions in it: the Model F B104 (Vial 6, and
locked) and ZX60 (VIA 12, and VIA 10, which has no waits).

- **In the column** when the board reports macros (`GetMacroCount()` above zero); **the strip
  holds the slots**, M0 to the count, an empty one outlined and unfilled -- one row, scrolling sideways when
  the count is large (64 on Rico's Leyden Jar boards; see "Sections, and the strip"). **No names** (Rico): the board stores
  none, and Nazg keeps none -- nor does hovering a macro key in Keymap show its contents.
- **The board stays drawn** (Rico) and says where the macros are: the keys that play one are
  marked with it, the selected macro's lit, "L1" when the key is on another layer.
- **The panel: the macro as a chain, left to right** -- VIA's way, not Vial's rows (Rico: more
  visual; Vial's rows take the height and leave the width empty, where Nazg's panel is wide and
  short). Unlike VIA's chain, which only records, **it is edited in place**: a click selects a
  step, a click between two steps places a + where the next one goes. **A chain longer than the
  panel wraps, never clipped, and each row's end is linked to the next row's start** (Rico): the
  line leaves the last step to the right, turns down into the gap between the rows, runs back
  left and drops into the first step -- a carriage return, so the chain reads as one line. The
  rows are spaced for that line to pass between a press's ▼ and the next row's ▲. Its steps:
  - **a key**, drawn as a keycap. **Sent with** -- Keymap's own control, its popup of None, the four
    modifiers and the side (Rico, 2026-10-10, over the four toggles built first) -- makes Win+R one step, whatever the board stores: one 16-bit action on Vial 5 and later,
    four presses and releases on VIA;
  - **text**, typed in place;
  - **a wait**, in milliseconds, typed in place;
  - **a press** and **a release**, drawn as **VIA's two marks** (Rico): the key with ▼ under it
    where it is pressed, with ▲ over it where it is released. They are **steps of their own**, as
    the board stores them -- not a pair the model enforces: the firmware takes any order and any
    number, so they may cross (Ctrl and Shift released in the order pressed) or stand alone. They
    are **paired for reading**: a release goes with the last unreleased press of its key, hovering
    one lights the other, a key picked for one changes both, Remove takes both. **One left alone
    is said** and outlined in the warning's colour: a press never released leaves the key held after the macro ends;
    a release never pressed releases the user's own key. A bracket around the held steps was the
    other choice, and modelled the pair as one nested step -- set aside with it.
- **Keymap's picker under the chain** gives the keys: a tile replaces the selected key or is
  added at the +, so several picks add several keys. Between chain and picker, a line of tools
  for the selected step -- Sent with, move before / after, Remove -- and **Add: Text, Wait, Held
  key**, the last a press and a release with the + between them.
- **Text is typed the way the computer types it** (Rico, 2026-10-10): every character the host
  layout can type, on every layout Nazg supports. The firmware's "characters" are keys of a US
  layout in disguise -- byte `q` is the key where US QWERTY has Q, which types `a` on French --
  so Vial's and VIA's text is right on US computers only ("cmd" comes out "c,d" on French) and
  can hold nothing outside ASCII. One rule replaces it: **a text step shows what it types with
  the host layout, and is stored as whatever makes that layout type it.**
  - **Each character becomes keystrokes**: on a key directly, at one of its four levels (`é` is
    AltGr+E on US International); else its accent's dead key, then its base letter, Unicode's
    decomposition saying which (`ê` = `e` + ◌̂: `^` then E); else a dead key's own character,
    the dead key then Space (`'` on US International). Otherwise it cannot be typed on this
    layout, and the panel says so. **Hovering a text shows how each character is typed.**
  - **Stored compactly**: a keystroke the firmware's US table reaches -- a key plain or with
    Shift -- is one byte, the US character on that key (`q` for `a` on French); AltGr keys and
    keys outside the table (ISO's `<`) are actions -- one 16-bit tap on Vial, presses and
    releases on VIA. "Best regards," is 13 bytes on every layout; "Café crème, l'été même" 23 to
    34 bytes on Vial, depending on the layout.
  - **Read back the same way**: stored bytes are read through the host layout, dead keys
    composing, so **text another app wrote shows what it really types here** -- "l'eau" from VIA
    reads "léau" on US International, whose `'` is a dead key, "lùequ" on French. Nothing is
    converted; retyping it stores it Nazg's way.
  - **The host layout is asked for** the first time a macro holds text, until the user has
    chosen one -- the setting Keymap's legends use, in Settings too; afterwards a text's tools
    say which layout it is typed for ("Typed for US International ▾"). Whether Nazg can guess
    it -- SDL3 reports what each key types under the current layout -- is to be tried.
  - **Limits, said**: the macro is right on computers with that layout only (any text macro
    is; Vial and VIA assume US); a wrong host layout setting shows and writes wrong text, as it
    shows wrong legends in Keymap; a firmware built with QMK's `sendstring_<lang>.h` table reads
    the bytes differently, and no client can tell.
  - **What the layout table needs**: Nazg's strips QMK's "(dead)" marks and draws letters as
    capitals (a keycap's legend); typing needs the dead keys -- 49 of QMK's 70 layouts have
    some, Bépo 19 -- and each level's real case, which a rule gives (a lone capital is the lower
    case, its capital one level up), to be checked on all 69. **What a dead key types alone is
    not in QMK's data**, which names a dead key by its accent: US International's `'` key adds
    `´` but types `'` before Space -- written by hand where it differs. Compositions are mostly
    the same on Windows, macOS and Linux, not always (Windows' US International makes `ç` of
    `'` then C), hence the direct key first. A test can type every character of every layout
    and read it back.
- **Written by Save, undone by Revert** (Rico), as Vial: a dot on each changed slot, "Not
  written yet" on the macro's line. Unlike Keymap and Layout, which write at once -- a macro is
  typed and arranged step by step, and every write rewrites the whole buffer. **Unsaved changes
  are kept** while the user moves between sections; Nazg asks **Save / Discard** only when the
  board changes or Nazg closes (Rico, 2026-10-10).
- **Read only as far as the macros go, written only from the first change.** A board's buffer
  can be large: Rico's Leyden Jar boards (B104, B122, beamspring) have 64 macros and 16 KiB of
  emulated EEPROM, about 15 KB of it macros -- some 540 reads of 28 bytes, 7 s at the Model F's
  ~14 ms a round trip, which is what the VIA app costs, reading the whole buffer. Nazg reads
  until it has seen as many terminators as there are macros, as vial-gui does (64 empty macros
  are 64 bytes, three reads), and only when the section first opens: nothing else needs the
  buffer. Save writes from the first changed byte to the end of the macros, inside VIA's guard
  (the buffer's last byte `0xFF` first, `0` last).
- **The macro's line** says which slot, the room it takes in the board's memory, shared by all
  macros (a gauge, the other macros in grey: "26 bytes · 815 of 896 free"), and what was written.
  **Hovering the macro's name gives it in VIA's script syntax**, `{KC_LGUI,KC_R}{300}cmd{KC_ENT}`,
  read-only: the chain edits everything the board can store, so an editable script would only
  be a second way to do the same (Rico). **Clear**, right after the name, removes every step of
  the macro at once (Rico, 2026-10-10, after trying the built section) -- written by Save, undone
  by Revert, as any edit; greyed on an empty macro.
- **What the board cannot do is said where it matters**: no waits before VIA protocol 11 and
  Vial protocol 2 (Wait greyed, a wait already there in red); basic keys only on VIA (the
  picker's other tabs greyed); a locked Vial board shows its macros but writes none, its unlock
  keys outlined on the board (screen 5 below).

Set aside: **writing at once**, as Keymap and Layout; **text as characters**, VIA's and Vial's
way -- and with it a choice between characters and host keys, the first being the second on a
US computer; **the board folded away**, the panel saying where the macro is in words; **an editable
script line** over the chain.

**Recording is left out** (Rico, 2026-10-10) -- typing the computer's keyboard into a macro, as
both apps offer. Little sign that users want it: Vial's recorder has never existed on macOS (a
user asked in 2022, vial-gui#130: "not supported", nothing since), needs `pkexec` on Linux and a
system-wide hook on Windows, and its one open issue is the US-layout bug the rule above solves
(vial-gui#218); VIA's records only in full screen on Chromium, and the-via/app has no issue about
it at all. For Nazg it would be cheap -- SDL's key events while its window has focus, no hook,
positions as a macro stores them, the host-layout rule for free; Win and Alt+Tab need SDL's
keyboard grab -- so it could have come later as one Record button on the macro's line. **Dropped**
(Rico, 2026-10-18), after a second look found no more sign of use.

Not to be confused with QMK's **Dynamic Macros**, recorded on the keyboard into RAM, which no
client sees: used little -- 71 of 7660 keymaps in QMK's tree of April 2023, the last with users'
keymaps, and 6 of vial-qmk's 573 Vial keymaps enable it -- so Nazg only offers its keys, in the
picker's Macros tab.

## The Tap Dance section

A tap dance is one key doing up to four things, told apart by how it is pressed -- **tap**,
**hold**, **double tap**, **tap then hold** -- with a **tapping term** in milliseconds separating
them: a press shorter than it is a tap, a second press inside it makes a double. Vial only (VIA
has none); 4 to 32 slots by the board's EEPROM size, 10 bytes each, read and written one slot per
round trip (via-vial-commands.md, `vial_dynamic_entry_op`). Decided with Rico 2026-10-10 on the
mockup `ui-design/tap-dance-section.html`, the Model F B104 (Vial 6, 32 slots).

What the firmware does, from vial-qmk's `quantum/vial.c` (`dance_step`, `on_dance_finished`,
`process_record_vial`, read 2026-10-10):

- **An empty action falls back on the others**: no hold -> the tap, held; no double tap -> the
  tap twice; no tap then hold -> the tap, then the hold held (the tap held when there is no hold);
  no tap -> a quick press sends nothing. Three taps send the tap three times.
- **When the tap is sent**: at release, only when the dance has a tap and a hold and nothing
  else; with a double tap or a tap then hold, it waits out the term, counted from the press, for
  a second tap. A dance with only a tap waits for nothing.
- Each slot keeps its own term (`TAPPING_TERM_PER_KEY`, forced by `build_vial.mk`); a reset slot
  has the firmware's `TAPPING_TERM`. The keycodes pass Vial's firewall: a locked board stores
  Boot as nothing, and nothing else changes.

The section:

- **In the column** when the board reports tap dances (`vial::EntryCounts::tapDance` above zero);
  **the strip holds the slots**, TD 0 to the count, an empty one -- four actions empty -- outlined and unfilled. **Solid outlines, not dashes** (Rico, 2026-10-10, after seeing both sections built: dashes added little to see and many lines to draw) -- the same for Macros' empty slots.
- **The board stays drawn**, the keys holding a tap dance marked, the selected one's lit, "L1"
  when on another layer -- as in Macros.
- **The slot's line**: its name (hover: `TD(n)` and where it is), **Clear**, where it is on the
  board, what was written, and Save / Revert on the right.
- **The four actions side by side**, then the tapping term -- a row, where Vial has a grid: the
  panel is wide and short. Each action is its name, **a small timing drawing of the gesture**,
  centred (the key held as bars on a time line: short for a tap, long for a hold; schematic, the
  term not drawn -- a dashed mark for it was tried and dropped, Rico), and its key. A click
  selects an action; the picker's key sets it. **An empty action shows its fallback, faint, with
  words under it** ("Esc, held", "Esc twice") -- set aside: a dash alone.
- **A line says when the tap is sent**, since that delay is what surprises users: "Space is sent
  as soon as the key is released; held past 200 ms, it is L1", or "A tap waits 200 ms before Esc
  is sent"; a dance with only a tap, with no tap, or a term under 100 ms is warned about.
- **The tools** for the selected action: Sent with (Ctrl+C), Keymap's own popup, Empty it; then **Keymap's picker**. TD keys are greyed (a tap dance cannot
  play another), and Boot on a locked board, said in a line over the picker with the unlock keys
  outlined.
- **Written by Save, undone by Revert** (Rico), as Macros: a dot on each changed slot, "Not
  written yet" on the line, and Save / Discard asked when the board changes or Nazg closes.
  Writing at once -- cheap here, one 10-byte write per slot, and Vial's way for keys (its term is
  written by Save) -- was the other choice.
- **Read with the board**, every slot, one round trip each -- some 0.45 s more on the Model F's
  32 -- so Keymap can draw them; the section reads them itself only if that failed.

### On the Keymap's keys

Decided with Rico 2026-10-10 on the mockup `ui-design/tap-dance-keys.html`, the six example dances
drawn today and once read. A TD(n) key is drawn from its slot:

- **A tap and a hold: as a tap-hold** (decided 2026-10-03, "Short forms and command keys") -- tap
  Space, hold L1 is drawn exactly as LT(1, KC_SPC); the hold one line, in the colour of what it does,
  so Boot held behind Esc shows red, Ctrl+C held is Host's. A Shift chord held reads the same way:
  tap A, hold Shift+A -- "Shift+A" over A (open point below).
- **A tap without a hold: the tap under a "Dance" header** (Rico) -- what a press types, the violet
  header and band saying the key waits for a second tap. A tap that is a command keeps its own
  header; "Dance" then takes the hold's place, top right. Set aside: "Dance / TD n" unchanged, and
  the tap with a small TD mark in the corner.
- **No tap, or not read**: "Dance / TD n".
- **The double tap and tap then hold stay off the key**, with no mark that there is more (Rico: a
  ·· in the corner was the other choice) -- hover lists all four actions and the term.
- The picker's TD tiles stay "Dance / TD n": they are chosen by slot.

## The Combos section

A combo is a chord: up to four keys pressed together send another key instead of themselves --
J+K for Esc. Vial only (VIA has none); `COMBO_ENABLE ?= yes` in vial-qmk's `build_vial.mk`, so
on by default -- 121 of vial-qmk's 623 Vial keymaps turn it off (2026-02 tree). Slots by EEPROM
size, 4 to 32, but 39 keymaps set their own count, up to 69. 10 bytes a slot, one round trip
each (via-vial-commands.md, `vial_dynamic_entry_op`). Research 2026-10-10.

What the firmware does, from QMK's `quantum/process_keycode/process_combo.c` (the same in
Rico's fork and vial-qmk's 2026-02 tree) and vial-qmk's `reload_combo()`, read 2026-10-10:

- **The inputs are keycodes, matched against what a key sends on the active layer** -- not key
  positions. A combo of `KC_J`+`KC_K` fires from whichever keys send them, from either of two
  keys sending the same one, and not on a layer where those keys send something else. A key
  sending `LCTL_T(KC_A)` is not `KC_A`: a home-row-mod key takes its whole keycode as input.
  (`COMBO_ONLY_FROM_LAYER` would change this; a board can set it in `config.h`, no client can
  tell.)
- **The inputs end at the first empty one** (`COMBO_END` is 0): `A, -, B` is a one-key combo
  of A. A slot whose first input is empty is unused.
- **Order does not matter**, nor do the keys need to be pressed at once: each needs to come
  within the **combo term** of the one before (the timer restarts on every combo key; no
  `COMBO_STRICT_TIMER`). Pressed complete but too late, the keys are sent as themselves.
- **A combo key is held back** from the press until its combo is decided -- so every key in a
  combo is late, by up to the term, even when typed alone. That, and fast rolls of two letters
  firing a combo by mistake, are what users complain about.
- **A complete combo fires at the first release, another key's press, or when the term runs
  out**, whichever comes first: tapped, its output comes at the release; held, after the term. **The output is held
  while the keys are**, released with the last of them -- so Ctrl, a layer key, a held anything
  works as an output.
- **Overlapping combos: the one with more keys wins** when both are complete (J+K and J+K+L);
  equal sizes sharing a key (J+K, K+L, the three pressed), the one completed last.
- **An empty output swallows the keys**: the chord sends nothing.
- **The term is one for all combos**: QMK Settings' qsid 2, "Time out period for combos", when
  the board has QMK Settings (`build_vial.mk` adds `COMBO_TERM_PER_COMBO` only then, and its
  `get_combo_term()` returns the one setting); otherwise the build's `COMBO_TERM`, 50 ms by
  default, which no client can read. 260 of the 623 keymaps turn QMK Settings off.
- **Only the output passes Vial's firewall**: a locked board stores Boot as nothing there; the
  inputs are stored as sent (they are only compared). `CM_ON`, `CM_OFF`, `CM_TOGG` switch all
  combos at once, in RAM.

What Vial's editor does (vial-gui `editor/combos.py`): one tab per slot numbered from 1, four
"Key" boxes and an "Output key" box, each the generic key widget -- **written at once**, every
change; nothing shows which keys of the board carry the inputs, nothing says what is wrong.

**No keycode names a combo slot** -- unlike `M(n)` and `TD(n)`, no key plays "combo 3". The
slot number means nothing to the user; the inputs and the output are the combo.

Decided with Rico 2026-10-10 on the mockup `ui-design/combos-section.html` -- the Model F B104
(Vial 6, 32 slots) and the Corne (crkbd's Vial definition, rotated thumbs, as an RP2040 build
with combos on and no QMK Settings):

- **In the column** when the board reports combos (`vial::EntryCounts::combo` above zero); **the
  strip holds the slots, numbered** -- C 0 to the count, an empty one outlined, as Tap Dance
  (Rico). Set aside: the strip named by each combo's keys ("J+K", the empty slots folded into
  one "+ New"), and a list of the combos in the panel with no strip.
- **The board shows the selected combo**: the keys sending its inputs lit, linked to a small key
  between them saying what it sends; a key on layer 1 only is lit with its layer-1 legend and
  "L1"; an input no key sends but a mod-tap holds (`LGUI_T(KC_A)` for A) outlines that key in the
  warning's colour, dashed. Nothing else is marked (Rico: a small amber dot on every other key in
  a combo read as red, a warning, and was dropped). Set aside: every combo drawn at once as such
  a small key (keymap-drawer's way) -- crowded on a full-size board.
- **Inputs from the board and the picker** (Rico): a click on a board key adds what it sends on
  layer 0 to the inputs, a second click takes it out; the picker sets the selected input or the
  output, for anything the board does not carry. Set aside: the picker only, Vial's way.
- **The panel**: the slot's line (name, Clear, what was written, Save / Revert); then **the
  chord**, left to right -- the inputs as keycaps joined by +, each with where it is under it
  ("layer 1", "sent by no key"), an outlined + offering the next one, a stored gap shown as an
  empty input -- then → and **Sends**, the output. A click selects an input or the output; the
  tools under it: Remove for an input, Sent with and Empty it for the output.
- **The combo term in the panel**, right of the chord (Rico): one for every combo, written to QMK
  Settings' qsid 2, which QMK Settings shows too. A board without QMK Settings says its term is
  fixed by the firmware, with no number: no client can read it. Set aside: the term in QMK
  Settings only.
- **What it does, said** under the chord: "Press J and K together -- in any order, each within
  50 ms of the last -- and Esc is sent instead. Held, Esc stays held until both are released.",
  and, muted, the cost: "Typed alone, J and K wait up to 50 ms before being sent."
- **What is wrong, said** after it, each with a fix where one exists: an input no key sends (and
  the mod-tap that does: "Use LGUI_T(KC_A)"); an input after an empty one, never reached ("Close
  the gap" -- Nazg never writes a gap itself); the first input empty (the slot reads as unused);
  one key alone; no output; two combos with the same keys (the later slot wins, the other never
  fires); one inside another (the longer wins). **No typing-roll warning** (Rico) -- two letters
  often typed one after the other ("er") fire a combo on fast typing, but which language's pairs
  is an open question.
- **Written by Save, undone by Revert**, as Macros and Tap Dance; a dot on each changed slot.
  Locked: the output passes Vial's firewall, so Boot is greyed when picking the output only.
- **Read when the section first opens**, every slot: Keymap draws nothing from combos -- no key
  plays one -- so the board's load does not pay for them.

## The Key Overrides section

A key override sends another key when a key is pressed with some modifiers held -- Shift +
Backspace for Delete, Shift + Esc for `~` on a 60 %. Vial only (VIA and ZMK Studio have none);
`KEY_OVERRIDE_ENABLE ?= yes` in vial-qmk's `build_vial.mk`. Slots by EEPROM size, 4 to 32
(`VIAL_KEY_OVERRIDE_ENTRIES`), 10 bytes each, one round trip each (via-vial-commands.md,
`vial_dynamic_entry_op`). Research 2026-10-10.

What the firmware does, from QMK's `quantum/process_keycode/process_key_override.c` and
vial-qmk's `vial_get_key_override()` (2026-02 tree), read 2026-10-10:

- **The key (trigger) is a keycode matched against what the pressed key sends** -- the whole
  keycode, as in Combos: a key sending `LGUI_T(KC_A)` is not `KC_A`. **The layer checked is the
  one the key was pressed on** (`read_source_layers_cache`), which must be among the override's
  16 layer bits. An empty key means the modifiers alone.
- **Three modifier masks**, eight bits each (Ctrl, Shift, Alt, Gui left, then right): **held**
  -- all of them, or any one with `ko_option_one_mod`; both sides of a modifier set means either
  side, one side means that side only; **negative** -- any of them held stops it; **suppressed**
  -- hidden from the computer while the override is active. Forget to hide Shift and Shift +
  Backspace sends Shift + Delete -- a permanent delete in Windows Explorer. QMK's own
  `ko_make_basic()` hides the held modifiers; Vial leaves that to the user.
- **The replacement is sent with `register_code(uint8_t)`**, its modifiers as weak mods: **a
  plain key, a media key included, with modifiers** -- a layer key, Boot, a macro or a tap dance
  sends nothing. Empty, it blocks the combination. So Vial's keycode firewall, which stores Boot
  as nothing there, never changes what the board does.
- **The slots are tried in order; the first that matches wins** -- the other way round from
  Combos.
- **It ends** when the key is released, a held modifier released, a negative one pressed, or
  another key pressed (unless `ko_option_no_unregister_on_other_key_down`). The key still held
  is then sent again (unless `ko_option_no_reregister_trigger`) -- 50 ms later, or 500 ms after
  its own press (`KEY_OVERRIDE_REPEAT_DELAY`), as a key repeat would.
- **Three options say what may start it**: the key pressed, a held modifier pressed after the
  key, a negative modifier released. None set is read as all three.
- **The enable flag is bit 7 of the options byte** (Vial's own, `vial_ko_enabled`): an override
  off is kept, unused. A reset slot is all zeros -- off, no layer, no option -- so in Vial
  ticking *Enable* alone gives an override that never fires. `KO_TOGG`, `KO_ON`, `KO_OFF`
  switch them all, in RAM.

What Vial's editor does (vial-gui `editor/key_override.py`, aef8222, redrawn in
`ui-design/key-override-editor-vial.html`): a tab per slot numbered from 1, eight labelled rows
-- Enable, sixteen layer boxes, the key, three grids of eight modifier boxes, the replacement,
six option boxes -- **written at once**. **The labels of options 4 and 5 are swapped**: the box
saying "Don't deactivate when another key is pressed down" sets `no_reregister_trigger`. Nothing
says what a slot does, nothing marks a used slot, and any keycode is offered as the replacement.

Decided with Rico 2026-10-10 on the mockup `ui-design/key-overrides-section.html` -- the Model F
B104 (Vial 6, 32 slots) and the Corne:

- **In the column** when the board reports key overrides (`vial::EntryCounts::keyOverride` above
  zero); **the strip holds the slots, numbered** -- KO 0 to the count, an empty one outlined, an
  override off struck through. Set aside: the strip named by each override's keys.
- **The board shows the selected override** (Rico): the keys sending its key on its layers lit
  -- its legend there and "L1" when only another layer has it -- and a tag under the key saying
  what is held and what is sent, "Shift → Del". A click on a key sets the key, to what it sends
  on the first chosen layer. Set aside: every override's tag at once.
- **The panel**: the slot's line (name, **On / Off**, Clear, what was written, Save / Revert);
  then **the rule, left to right -- Held + Key → Sends** -- with the layers on the right, one
  button per layer the board has and *All* (*All* writes the sixteen bits). Under it **Not while
  held** and **Hidden from the computer**, as chips naming their modifiers.
- **The modifiers are edited in the rule** (Rico): a click on Held or a chip selects it, and the
  tool line edits it -- Ctrl, Shift, Alt, Win, then **Either side / Left / Right** for the whole
  set, and for two held or more **All of them / Any one**; Hidden adds *Same as held*. **Hidden
  follows held** while the two are the same, so a new override hides what it holds. **One side
  per set**: a mixed set (Left Ctrl + Right Shift) cannot be built -- the firmware honours it,
  nobody seems to need it -- but one read from the board is shown as it is and kept while edited,
  until a side button is clicked. Set aside: a table of the three masks, L and R per modifier,
  which can build anything.
- **What it does, said** under the rule: "Hold Shift and press Bksp: Del is sent instead, Shift
  hidden from the computer. On every layer.", and, muted, how it starts and ends: "Pressing Shift
  with Bksp already held switches it too. Released first, Shift gives Bksp back."
- **What is wrong, said** after it, each with a fix where one exists: no layer ("Every layer"),
  a key no key sends on its layers (the layer that has it, or the mod-tap that holds it), a
  modifier both held and not, no key and no modifier (it would fire on every press), a
  replacement the firmware cannot send, two slots with the same key and modifiers (the first
  wins). **Worth knowing**, not warnings: a held modifier not hidden, and what the computer then
  gets ("Shift+` -- ~ on a US layout", with "Hide Shift"), a blocked combination, an override
  off ("Turn it on").
- **The start and stop options, in words, folded by default** (Rico): one line, "▸ When it starts
  and stops -- as QMK sets it", or "changed from QMK's usual"; a click opens it -- Starts when
  (three boxes), Ends when another key is pressed, After it the key still held is sent again: the
  two `no_` bits turned round, so every box ticked is the usual way. **It stays as left** -- open
  or folded, for every slot -- until folded again or Nazg closes. Set aside: always shown.
- **The picker greys what cannot be sent** when the replacement is selected -- layers, features,
  firmware keys -- its tooltip saying why. Sent with gives the replacement its modifiers.
- **A new override starts usable**: on, every layer, QMK's usual options, hidden following held
  -- where Vial's reset slot is off, on no layer.
- **Written by Save, undone by Revert**, as the other slot sections; a dot on each changed slot.
  **Read when the section first opens**, every slot: Keymap draws nothing from them.

## The Alt Repeat Key section

Alt Repeat (`QK_AREP`) sends a key that goes with the last one typed -- after Ctrl+Z, Ctrl+Y.
QMK pairs a few itself when nothing else answers: ← and →, ↑ and ↓, Home and End, Page Up and
Down, Backspace and Delete, [ and ], and with `EXTRAKEY_ENABLE` or `MOUSEKEY_ENABLE` media,
volume, brightness and mouse keys. Vial adds **entries**: a last key, the modifiers that may be
held with it, and what Alt Repeat then sends. Vial only, since vial-qmk 2025-06 (Pascal
Getreuer's #906, with no protocol bump); `REPEAT_KEY_ENABLE ?= yes` in `build_vial.mk`. Slots by
EEPROM size, 4 to 32 (`VIAL_ALT_REPEAT_KEY_ENTRIES`), 6 bytes each, one round trip each
(via-vial-commands.md, `vial_dynamic_entry_op`). Research 2026-10-10.

What the firmware does, from vial-qmk's `get_alt_repeat_key_keycode_user()` (`quantum/vial.c`)
and QMK's `quantum/repeat_key.c` and `process_repeat_key.c`, 2026-02 tree, read 2026-10-10:

- **The last key is the last one QMK remembers** -- never a modifier (`KC_LCTL`..`KC_RGUI`,
  Hyper, Meh), a layer key (`MO`, `TO`, `TG`, `TT`, `OSL`), a one-shot modifier, Tri Layer's
  keys, Layer Lock or a Repeat key; a mod-tap or layer-tap counts when tapped, as its tap key.
  The layer does not matter.
- **An entry's last key is matched as the firmware normalises it**: a key with modifiers
  (Ctrl+Z) is the key, its modifiers **required**; a mod-tap or layer-tap is its tap key. The
  modifiers held with the last key must be the required ones plus only the entry's **allowed**
  ones (8 bits, `MOD_BIT` order). **Ignore mod handedness** folds right onto left for all three
  masks.
- **Several entries match: the one with the most required modifiers wins, then the first slot.**
- **Bidirectional** also matches the alt key, sending the last key back.
- **Default to this alt key**: after a last key no entry matches, this entry's alt key is sent
  if the modifiers held are allowed -- **whatever its own last key**; the first such entry wins.
  QMK's own pairs are then never reached: they answer only when nothing does.
- **What is sent is built wrong for right-hand modifiers**: `(mods << 8) | key` with the 8-bit
  mask where a keycode holds 5 bits. Left modifiers come out right; Right Ctrl+Y sends Y, Right
  Shift a tap-hold of Y, Right Alt a layer-tap, Right Win a Unicode character. The same goes for
  the last key sent back by a bidirectional entry. A vial-qmk bug, not reported yet.
- **The alt key is processed as if pressed** -- any keycode: a macro, a layer key; a mod-tap or
  layer-tap as its tap key. Both keycodes pass Vial's keycode firewall: a locked board stores Boot
  as nothing.
- **The enable flag is bit 3 of the options** (`vial_arep_enabled`); a reset slot is all zeros:
  off.

What Vial's editor does (vial-gui `editor/alt_repeat_key.py`, aef8222): a tab per slot numbered
from 1, five rows -- Enable, Last key, Alt key, eight boxes of allowed modifiers, three option
boxes -- **written at once**. Nothing says what an entry does, that Alt Repeat is on no key, nor
that a default stops QMK's pairs.

Decided with Rico 2026-10-10 on the mockup `ui-design/alt-repeat-key-section.html` -- the Corne
with Repeat and Alt Repeat on its thumbs, and the Model F B104 with no Alt Repeat key (32 slots,
as it would report rebuilt on today's vial-qmk):

- **In the column** when the board reports alt repeat slots (`vial::EntryCounts::altRepeatKey`
  above zero) -- **kept there though few use it** (Rico, 2026-10-10: not hidden until an Alt
  Repeat key or an entry is in use); **the strip holds the slots, numbered** -- AR 0 to the count, an empty one
  outlined, an entry off struck through, as Key Overrides. Set aside: named by their keys.
- **The board shows the selected entry**: the keys typing its last key lit, a tag under the
  first -- the modifiers held with it and what Alt Repeat sends, "Ctrl → Ctrl+Y" -- and, both
  ways, the alt key's the same way back. A click on a key sets the selected key to what it sends,
  a tap-hold key's tap for the last key. Set aside: every entry's tags at once.
- **The panel**: the slot's line (name, **On / Off**, Clear, what was written, Save / Revert);
  **the rule -- Last key → Alt Repeat sends** -- **the arrow setting both ways** (Rico): a click
  turns → into ⇄, "one way" or "both ways" under it. Set aside: a box beside the other options.
  Under it **May also be held**, a chip naming the allowed modifiers, and two boxes in words:
  **Left or right alike** (ignore mod handedness) and **After any other key too** (default).
- **The modifiers**: the last key's required ones are its own, "Held with it" in the tool line
  as Keymap's Sent with; the allowed ones edited as Key Overrides' sets -- Ctrl, Shift, Alt, Win,
  then the side while left and right are told apart. What Alt Repeat sends has Sent with.
- **What it does, said**: "After Ctrl+Z, Alt Repeat sends Ctrl+Y; after Ctrl+Y, Ctrl+Z.", and,
  muted, which modifiers may be held, whether the side matters, the default.
- **What is wrong, said**, each with a fix where one exists: nothing sent, no last key, a last
  key QMK never remembers, one no key types, a right-hand modifier sent ("Use the left one"),
  two entries with the same last key (the first wins), a later default. **Worth knowing**: an
  entry off ("Turn it on"), an alt key sent as its tap key, QMK pairing the two keys already
  while no default is set, a default stopping QMK's pairs. **No key on the board sends Alt
  Repeat**: said once, under the rule.
- **The picker greys** what is never the last key, and the Repeat keys as what is sent; on a
  locked board, Boot in both.
- **A new entry starts on, left and right alike** -- where Vial's reset slot is off.
- **Written by Save, undone by Revert**, as the other slot sections; a dot on each changed slot.
  **Read when the section first opens**, every slot.

## The QMK Settings section

QMK Settings are options QMK fixes when a firmware is built -- the tapping term, Auto Shift,
one-shot keys, mouse key speeds -- which vial-qmk makes changeable on the board: each a numbered
setting (a qsid) the firmware lists, read and written one per round trip (via-vial-commands.md,
`0x09`-`0x0C`). Vial only; `QMK_SETTINGS ?= yes` in `build_vial.mk`, and 260 of vial-qmk's 623
Vial keymaps turn it off. The client must know what each qsid is: vial-gui keeps them in
`qmk_settings.json`, seven tabs of boxes and spin boxes under QMK's names, Save, Undo and Reset.
Research 2026-10-11.

What the firmware does, from vial-qmk's `quantum/qmk_settings.c/.h`, `vial.c` and QMK's
`action_tapping.c`, `action.c`, `action_util.c`, `process_auto_shift.c`, `process_grave_esc.c`,
`keycode_config.c` (2026-02 tree), and Rico's fork (2026-08, the settings as of 2023), read
2026-10-11:

- **Two generations.** Until vial-qmk 2025-06-21, qsid 8 is one byte of four tap-hold bits:
  Permissive Hold; bit 1, vial-gui's "Ignore Mod Tap Interrupt" -- the firmware returns
  `!(bit 1)` for Hold On Other Key Press, so **cleared, the default, it holds at once**;
  "Tapping Force Hold", a quick tap term of 0; Retro Tapping. From then on qsid 8 is gone and
  22-27 take over: Permissive Hold, Hold On Other Key Press, Retro Tapping, Quick Tap Term,
  Chordal Hold, Flow Tap -- each its own setting. A board lists one generation or the other.
- **Seen on the Model F** (2026-10-11, read only): qsids 1-21, 8 among them -- the old
  generation -- 8 holding 0, so it holds at once; mouse keys built in; the list came as 16 ids,
  then 5.
- **Each setting has its width**: one byte for a bit setting and the small counts, two for terms
  and delays, four for Magic. The firmware writes only that many bytes of its reply; the next
  ones are the request's own -- qsid 1 read as four bytes comes back `0x0100`.
- **Hold On Other Key Press decides at the other key's press**, before Permissive Hold could at
  its release: both on, Permissive Hold changes nothing. So the two are one choice of three.
- **The tapping term setting is read only with `TAPPING_TERM_PER_KEY`**, which `build_vial.mk`
  defines only with tap dance on: without tap dance, it changes nothing. A Vial tap dance uses its
  own term.
- **The quick tap term counts only inside the tapping term**; **Flow Tap stops at 500 ms**, and
  applies after a letter, space or `, . ; /` (QMK's `is_flow_tap_key()`), not with Ctrl, Alt or
  GUI held; a one-shot timeout of 0 is never; a one-shot tap toggle of 0 or 1 is never.
- **Chordal Hold uses QMK's guess of each key's hand**, made at build time from the board's first
  layout (`keyboard_c.py`): split at the middle when the key centres mirror, else along a line
  through a single key 6u or wider, leaning with the stagger, else at the widest gap -- unless the
  board says a key's hand outright.
- **The tap code delay holds every tap the board sends by itself**: a tap-hold key's tap, tap
  dances, macros; Caps Lock gets the caps delay instead.
- **Magic (qsid 21) is QMK's `keymap_config`**, ten bits: the swaps `keycode_config()` makes on
  every layer, the GUI keys off, N-key rollover. **Magic keycodes change it too** (`NK_TOGG`,
  `CL_SWAP`, `AG_TOGG`...), stored in EEPROM: what a client read can go stale. The Model F has
  `NK_TOGG` on a layer.
- **Reset** sets every setting to the build's defaults, Magic included -- which no client can read
  before. Nothing here is behind Vial's lock.

Decided with Rico 2026-10-11 on the mockup `ui-design/qmk-settings-section.html` -- the Corne
with home-row mods, a one-shot Shift, Grave Escape and mouse keys, on today's vial-qmk, and the
Model F B104 on its 2023 firmware:

- **In the column** when the board lists any setting (`BoardReport::hasQmkSettings`); **the strip
  holds the groups** -- Tap-Hold, Auto Shift, One Shot Keys, Combos, Grave Escape, Magic, Mouse
  keys, Tap delays -- those the firmware has, **all alike**. A group no key uses -- Auto Shift off, Grave Escape
  with no `QK_GESC` -- says so in its panel only: muting it in the strip was built, then dropped
  (Rico, 2026-10-11) -- it changed look as keys were edited, and wore the slot sections' look for
  an empty slot, which means something else. Set aside: every group on one page, in two columns.
- **The board lights what the group concerns** -- Tap-Hold the tap-hold keys, One Shot the
  one-shot keys, Auto Shift what it shifts, Mouse keys the mouse keys, a key on another layer
  only with that layer's legend -- and under the pointer **what one line concerns**: Chordal
  Hold every key by QMK's guess of its hand, left and right lit apart; a Magic swap the keys it
  changes, a tag under each saying what it then sends. Set aside: the board folded away.
- **The tap-hold decision is one choice of three** -- *Hold decided by*: Tapping Term only,
  Permissive Hold, Hold On Other Key Press -- whichever generation stores it. Set aside: QMK's two
  boxes, with a warning when both are on.
- **QMK's names** (Rico), as Vial shows them, with **what each does beside it**, muted. Set
  aside: plain words, QMK's name on hover. The old generation keeps its own name, Tapping Force
  Hold, as it stores it.
- **Written at once**, each change read back, as Layout -- a number when it is left or Enter
  pressed; the mouse keys' starting delays rounded to tens of ms, as the firmware keeps them.
  Set aside: Save / Revert. **Reset all...** asks first, then reads everything back.
- **What is wrong or worth knowing, said** under the group: no key using it; Tapping Term with no
  tap dance; a Quick Tap Term above the Tapping Term; Flow Tap past 500 ms; the old generation
  lacking Chordal Hold and Flow Tap; a tap dance's own term; Shift and GUI both overriding Grave
  Escape (` never sent); Magic keys on the board; N-key rollover needing a firmware built with it.
- **The combo term is one value** for this section and Combos (`Keyboard::comboTerm`): whichever
  writes last, both show it.
- **Read when the section first opens**, every setting at its width.

## The Lighting section

QMK's own lighting -- backlight, underglow (QMK's rgblight) and RGB Matrix -- as VIA's built-in
menus (`qmk_backlight`, `qmk_rgblight`, `qmk_backlight_rgblight`, `qmk_rgb_matrix`) and Vial's and
VIA V2's `lighting` presets (the same, and `vialrgb`) declare it. **A board's own lighting menu is a
custom menu**, under *Board* in the column, not this section. Research 2026-10-11, from QMK's
`quantum/via.c` and `quantum/rgblight/` (Rico's fork, 2026-09), vial-qmk's `quantum/via.c` and
`vialrgb.c` (2026-02), the VIA app (`935106a`) with `@the-via/reader` 1.14.4's common menus, and
vial-gui (2026-05). The wire formats are in via-vial-commands.md, "Lighting".

**How often.** 972 of VIA's 2029 V3 definitions declare one standard menu -- underglow 477,
backlight + underglow 220, RGB Matrix 179, backlight 96 -- never two. On Vial, of vial-qmk's
keymaps: VialRGB 173, underglow 112, backlight + underglow 43, backlight 22. 182 VIA definitions
carry their own lighting menu instead (163 of them on the RGB Matrix channel), mostly to give their
true effect list.

What the firmware does:

- **A value is set in RAM and stored apart.** Every set is QMK's `_noeeprom` function; a separate
  save stores the system's values. The keyboard shows a change at once. The VIA app saves after
  every change; vial-gui on its Save button.
- **QMK numbers the effects among those built in.** Underglow's modes and RGB Matrix's are enums
  whose entries exist only when their effect is compiled (`rgblight_modes.h`,
  `rgb_matrix_effects.inc`): an effect left out moves every later number. VIA's lists assume every
  effect is built -- true of 872 of the 1170 QMK boards with underglow (206 build some, 92 none),
  and of few RGB Matrix boards (566 of 608 build a subset). The board cannot say which it has; a
  mode past its last is clamped to the last. **VialRGB has fixed ids** (`vialrgb_effects.inc`,
  never renumbered) and lists those the board has. The Phoenix builds every underglow effect.
- **Underglow's speed does nothing.** The firmware stores it and no underglow effect reads it
  (only Velocikey): **the speed is the effect's variant** -- Breathing 1 to 4 are four speeds (30,
  20, 10, 5 ms steps), Rainbow Mood and Knight three, Rainbow Swirl and Snake three speeds each way,
  Twinkle three speeds of one colour or random, Gradient 1 to 10 five spreads of the hue circle
  each way. VIA shows a speed slider anyway; `UG_SPDU` / `UG_SPDD` do nothing on a board with
  underglow alone. RGB Matrix's speed is real.
- **Vial speaks the format before VIA V3** -- no channel byte, other value ids, underglow
  brightness unscaled -- whatever VIA protocol it reports, as does mainline before protocol 11.
  In that format **whether the underglow is on cannot be read** (its effect reads the same on and
  off), and **an effect written while off is ignored**: vial-qmk sets the mode before turning the
  light on, and QMK skips a mode change while off -- the light comes on with its old effect.
- **The backlight has a few steps**, `BACKLIGHT_LEVELS` (3 by default): a brightness settles on the
  nearest. Breathing exists only in a firmware built with it; the board reads 0 otherwise. Whether
  it is on cannot be read either: off is brightness 0.
- **The lighting keys change it all from the keyboard** -- what a client read goes stale. VIA's app
  has a firmware-sent "UI sync" message for this (`0x16`); QMK's mainline does not send it (2026-09).

Decided with Rico 2026-10-11 on the mockup `ui-design/lighting-section.html` -- the Phoenix
Project No 1 (underglow), the 1up60rgb (backlight + underglow) and the GMMK Pro (VialRGB):

- **In the column** when the definition declares a system (ui/NazgSectionPlan.h). **Several systems
  are the strip's entries, one at a time** -- Backlight, Underglow -- as QMK Settings' groups;
  absent with one. Set aside: every system stacked in the panel.
- **The board lights the keys that change the system from the keyboard**, on any layer, a key on
  another layer with that layer's legend -- **the keyboard itself is the preview**, every write
  going out at once. **Under the pointer, one line narrows them** to the keys that change it --
  Brightness: Bri + and Bri −; Effect: Next, Prev, the mode keys, the backlight's Breathe; Colour:
  Hue ± and Sat ±; On: On/Off -- as QMK Settings lights what a line concerns. A keymap with none
  says so, and where the picker has them. UG_* count for an RGB Matrix on a board without
  underglow (they drive it, "What a lighting keycode drives"). Set aside: a glow of the colour
  around the board -- it repeats the real LEDs, less truly: no effect drawn, wrong where the
  numbering is -- and the board folded away, a large empty area for a panel of four lines.
- **The panel, per system**: On; Effect; Speed, RGB Matrix only; Brightness, a percentage; Colour.
  The backlight: Brightness (0 is off) and Breathing.
- **Underglow's effect is an effect and its own variant buttons** -- Speed (Slow, Medium, Fast,
  Fastest), Spread (Full, 2/3, 1/2, 1/3, 1/4), Direction (Forward, Backward), Colours (One,
  Random) -- whichever the effect has; no Speed slider. Set aside: VIA's 42 names in one list.
  Changing effect keeps the speed where the new one has it.
- **The colour is two sliders**, hue over the hue circle and saturation from white, and a swatch;
  brightness its own line, as QMK stores them. Only saturation where the effect makes its own hues
  (rainbows, cycles, Christmas, random twinkles, the typing heatmap); no Colour line where it uses
  neither (RGB Test, Digital Rain, Jellybean Raindrops, Pixel Rain and Flow). Set aside: a hue x
  saturation field; QMK's named colours as swatches.
- **Written at once**: a slider writes while it moves -- one write at a time, its latest value --
  and the value is stored when let go, then read back; anything else is written, stored and read
  back at once. What the board kept is said when it differs: another effect ("it numbers its
  effects otherwise, built with fewer"), the backlight's nearest step, no breathing. Set aside:
  Save / Revert.
- **Effect names on VIA's wires as VIA's, with a (?) saying how QMK numbers them**; the board's
  answer is what is shown. A probe -- writing modes to find the last -- was set aside: it writes to
  the board. VialRGB lists only the board's effects, and never its direct mode.
- **On, where it cannot be read** (Vial's and old VIA's underglow): neither ticked nor unticked
  until set, a tooltip saying why; once set, what was written. An effect written turns it on --
  written twice, past vial-qmk's order.
- **Read when shown**, every time the section is shown again: the lighting keys may have changed it.

Not done: LED Matrix (no VIA menu or Vial preset declares it); per-key colours (VIA's per-key RGB,
VialRGB's direct mode); a VIA V3 definition's own lighting menu, with the custom menus; the hover
note for `UG_SPDU` / `UG_SPDD` on underglow alone.

## The Audio section

QMK's audio as VIA's built-in menu `qmk_audio` declares it -- "Audio" > "General" > "Audio
Enable", "Audio Clicky Enable" in `@the-via/reader` 1.14.4, two toggles on custom channel 4. The
wire is in via-vial-commands.md, "Audio". Research 2026-10-11, from QMK's `quantum/via.c`,
`quantum/audio/` and `process_clicky.c` (Rico's fork, 2026-09), vial-qmk (2026-02), vial-gui
(2026-05) and the VIA app (`935106a`).

**How often.** 7 of VIA's 2029 V3 definitions declare `qmk_audio` -- the boardsource Unicorne,
custommk's CMK11, Ergostrafer, Ergostrafer RGB and Evo70 R2, the Pearl, wilba.tech's WT60-XT -- five
of them beside a lighting menu. No board in the registry or the vendor collection carries its own
audio menu. **Vial has no audio setting** (no channel 4 in vial-qmk, no audio line in its QMK
Settings): its boards with audio get the keys only.

What the firmware does:

- **Two bits, stored together**: audio on, clicky on. A write sets the bit **silently** -- the
  `AU_ON` key plays a song, the wire does not -- and is stored by the channel's save.
- **Clicks sound only while audio is on**: QMK checks both bits.
- **The rest only the keyboard reaches**, in RAM and forgotten when unplugged: the clicks' pitch
  (`CK_UP`, `CK_DOWN`, `CK_RST`), the voice (`AU_NEXT`, `AU_PREV`), music mode (`MU_*` -- the keys
  play notes instead of typing until it is turned off).
- **Nothing plays a sound on request**, but VIA's device indication -- the board's song when VIA
  picks it (WT60-XT: its own), the lighting blinking once.
- **A firmware built without audio answers `0xFF`**; one before VIA protocol 11 has no channel.

Decided with Rico 2026-10-11 on the mockup `ui-design/audio-section.html` -- the Unicorne (RGB
Matrix and audio, `CK_TOGG` on layer 2 of QMK's default keymap) and the WT60-XT (audio alone, no
audio key in its keymap):

- **Its own section**, in the protocol's sections where `PlanSections()` puts it -- Nazg's words,
  "heard with Audio on" said. Set aside: VIA's menu drawn by the custom-menu renderer under
  *Board*, VIA's labels and nothing said.
- **The board lights the audio keys**, on any layer, a line under the pointer narrowing them --
  Audio: `AU_TOGG`/`ON`/`OFF`; Clicky: `CK_TOGG`/`ON`/`OFF`; a keymap with none says so and where
  the picker has them (its Special tab). Set aside: the board folded away.
- **Clicky greyed while audio is off**, as Lighting greys a system's lines while it is off. Set
  aside: editable, said.
- **What only the keyboard reaches is not shown.** Set aside: said as lines without a control,
  each lighting its keys.
- **A Play a sound button** (Rico, once told the sound comes from the keyboard's speaker): device
  indication sent 0 then 1 -- the board plays its indication song, its lighting blinking once;
  greyed while audio is off. Set aside: no button.
- **Written at once**, set then saved, read back; **read when shown**, every time -- the keys
  change it. A firmware without audio said in the panel; a VIA protocol before 11 leaves the
  section out of the column, as a custom menu the firmware is too old for.

**Built 2026-10-11** (`ui/NazgAudioSection.*`, `adapters/via/NazgViaAudio.*`, test `audio`). Seen by
Rico the same day on the Concordia Type C with its definition plus `qmk_audio`: the section appears,
and its firmware, built without audio, is said. No board at hand has audio built in, so the lines,
the writes and Play a sound are unseen. The board lights only the keys of the two lines; Play a
sound narrows nothing.

## A board's own menus

A VIA V3 definition's custom menus -- the `{label, content}` entries of `menus` -- each a section
under *Board* in the column, in the definition's order ("Nazg's sections, then the board's menus"
in "Open points"; icons by the label table there). Nazg draws them from the definition alone, as
VIA does: no knowledge of the board. The wire is in via-vial-commands.md, "A board's own menus on
the wire". Research 2026-10-11, from the VIA app (`935106a`), `@the-via/reader` 1.14.4 and
`@the-via/pelpi` 0.0.3, counted on VIA's registry and the vendor collection
(`../vendor_definitions`).

**How often.** 289 of the registry's 2029 V3 definitions carry 719 custom menus; with the vendors'
own files, 942 boards and 1373 menus. **872 boards have one menu, nearly always their own
lighting** -- 208 registry boards a single "Lighting" menu, mostly RGB Matrix on QMK's channel 3
with the board's true effect list, one submenu ("Backlight", 154). **cipulot's Hall effect and
EC boards** (about 63) carry 8-10 menus each -- Switch Configuration, Tap Dance, Combos, SOCD,
DKS, Controller, QMK Settings, System -- and most of the controls: their DKS menu alone is 17
submenus and 386 values. In the registry: dropdowns 13964, keycodes 10937 (66 boards), ranges
7222 (3598 tied to another by a constraint), toggles 2436, buttons 707, colours 464, labels 179;
VIA's `color-palette` never.

What VIA does:

- **A menu is submenus, a submenu is lines**: label and control. Seven controls -- range,
  dropdown, toggle, keycode, colour, button, label (a fixed note, or a text the board sends: its
  firmware version). Slices without a label only group lines under one condition.
- **`showIf`** hides a menu (334, always on the firmware version: `{id_firmware_version} >= 6`),
  a submenu (1097, an "Enable" toggle: the 16 DKS slots need *Enable Dynamic Keystrokes*) or a
  line (14845: a DKS output's actions once its keycode is chosen). VIA greys a hidden submenu
  ("not available for this firmware version", even when a box is all it needs), hides a line, and
  lists a menu whatever the firmware, saying "No features available" inside.
- **Range constraints** keep cipulot's thresholds apart (release 50 below actuation): moving one
  pushes the other along.
- **Written at once**: every change set and saved. **Buttons** send a value -- "Apply & save
  changes", "Reset all DKS slots", "Enter bootloader", "Factory reset (erases all settings and
  restarts)" -- with nothing asked; VIA shows each as its label and a "Click" button.
- **Every value of every menu is read when the board connects** -- about 700 round trips on the
  EC Theca.

**To decide with Rico** on the mockup `ui-design/custom-menus.html` -- the FAve65S (one lighting
menu), the Mode M65V2 (VIA's underglow and its own Indicators), cipulot's EC Theca (eight menus).
Proposed, as the sections before it: **submenus in the strip** (absent with one, its name heading
the panel), the lines as QMK Settings' and Lighting's -- a slider with its value, a combo, a box,
a key tile with Keymap's picker, a colour as Lighting's two sliders -- **written at once**, a
slider while it moves; a pushed slider said in the panel.

Decided by Rico 2026-10-11:

- **A submenu its condition hides is left out of the strip.** Set aside: greyed, saying what it
  depends on.
- **A line its condition hides is hidden**, as VIA does. Set aside: greyed.
- **A menu the firmware is too old for is left out of the column**: the board does not have it.
  Set aside: shown, saying which version it needs.
- **The board lights the keys the submenu concerns**: its own key by name ("DKS 0 - DKS(0)"
  lights DKS(0)), the keys sending what its lines choose (SOCD pairs, combo inputs), the lighting
  keys on QMK's channels; a line under the pointer narrows them; with a key line selected, a click
  on a key of the board sets it, as Combos' inputs. Set aside: the board plain, or folded away.

- **A button is labelled with its line's text and never asks**, as VIA runs it: the label is the
  board maker's own warning ("Factory reset (erases all settings and restarts)"). Set aside for
  now (Rico, "we may change this in the future"): asking first for risky ones. Found by keywords
  (reset, erase, clear, factory, bootloader, flash), it is right for 18 of the corpus's 20 button
  labels and misses "Restore Haptic Defaults" -- a guess that promises a safety it cannot keep.
  If it comes back, the way is a table of every known label, each marked "asks" or "does not",
  kept beside the icon table, with `via_bundle_contents` failing on a label it lacks; boards
  outside the shipped bundle would still run unknown labels without asking. Also set aside:
  VIA's "Click" button beside the label.
- **Keymap's picker goes under the lines**, shown while a key line is selected, **and the lines
  take two columns** to give the height back (Rico): the first half down the left, the rest down
  the right -- SOCD's pair 1 (Mode, First Key, Second Key) beside the Mode of pairs 2 to 4, a DKS
  slot's 16 lines as two of 8. A line a condition shows or hides moves the split. Set aside: the
  picker beside the lines, the lines in one column.

**Built 2026-10-11** (`ui/NazgCustomMenuSection.*`); Rico tried a few EC features on his Concordia Type C: it works. **Reading**: a submenu's values when it is shown, with those its conditions name (the
strip's need the DKS switch, the column's the firmware version, read once with the board), and
again each time the section is shown -- the board's keys may change them.

## The Device section

What is done to the board as a whole, on every VIA and Vial board: enter its bootloader, put back
the keymap its firmware was built with, empty its macros. VIA has them in its Debug pane, Vial its
bootloader in the Security menu; Nazg had them only on Leyden Jar boards, in Diagnostics. Mockup:
[ui-design/board-actions.html](ui-design/board-actions.html).

**What the firmware allows** (via-vial-commands.md; vial-qmk's `via.c` and QMK's
`dynamic_keymap.c`, read 2026-10-18):

| | VIA | Vial, secure | Vial, `VIAL_INSECURE` |
|---|---|---|---|
| Enter bootloader (`0x0B`) | no command: `0xFF` | once unlocked | no command: `0xFF` |
| Reset keymap (`0x06`) -- every layer's keys **and knobs**, as built | yes | yes, no unlock | yes |
| Empty macros (`0x10`) | yes | yes, even locked | yes |

VIA's *Reset EEPROM* (`0x0A`) is not offered: it needs `VIA_EEPROM_ALLOW_RESET`, which most
firmware lacks, and does only the two resets and the layout options.

Chosen on the mockup (Rico, 2026-10-18):

- **A Device section in Tools, on every board** -- the board menu and each action in its own
  section were the alternatives. A keymap-only board shows the section column with it, Keymap and
  Device.
- **A board without the command says how** rather than hiding it: the key holding `QK_BOOT`, lit
  on the board, and its layer; or the reset button, or `QK_BOOT` to put on a key in Keymap.
  *Added 2026-11-17* (Rico; tester-feedback.md, 28 -- the lit R read as a key stuck): the key tagged
  "QK_BOOT"; on another layer, the way there lit -- the layer keys, held (MO, TT, LT, LM) or tapped
  (TG, TO, OSL), each bringing in the next layer, read as the firmware does (the highest layer on
  first, transparent keys falling through), the shortest way, at most four -- then the `QK_BOOT` key,
  all pressed in turn, 0.6 s apart, the holds kept until the last is let go, a key down shown pressed
  without its highlight; no tags then, the presses say it (Rico). A layer key past layer 0 wears its
  legend on the layer it is pressed on (L2 on the F77's space bar); the `QK_BOOT` key keeps its name.
  A layer no layer key reaches (a tri-layer the firmware computes): "QK_BOOT, layer N" alone.
- **The resets ask, Cancel or the action**, the line still saying Save to file... keeps what the
  board holds; the dialog offering Save to file... itself was declined.
- **A Leyden Jar board keeps both**: the Device section, and Diagnostics' Device view with the
  Leyden Jar's own bootloader and erase -- which work on an insecure build too, so the Device
  section's line points there. *Replaced 2026-11-29*: Device in one place, below.

As built (2026-10-18), where it differs from the mockup or adds to it:

- **A locked board's bootloader button is greyed**, the line saying to click Locked in the header --
  not "Unlock and enter" running the unlock first, as the mockup drew. The bootloader asks too,
  Cancel or Enter bootloader.
- **After a reset Nazg loads the board again** (`Section::TakeBoardChanged()`), asking first about
  changes not written in other sections; **after the bootloader** the list says where it went, as
  Diagnostics does.

**Device in one place** (Rico, 2026-11-29; tester-feedback.md, 26 -- a Leyden Jar board had a second
Device page in Diagnostics, and the tester found Tools > Device nearly empty). Mockup:
[ui-design/device-in-one-place.html](ui-design/device-in-one-place.html). Built the same day, seen working
by Rico:

- **Tools > Device holds it all**, Diagnostics' strip keeping Signal levels and Key presses; a page
  saved as "device" in `settings.json` opens Signal levels.
- **The information first, on every board**, read once when the section is first shown, key output
  left on: the Leyden Jar controller's on its boards (protocol, switches, wiring, both matrices, the
  half), then Vial's (UID, VIA protocol, the definition's size) or VIA's (which definition draws it),
  then USB's. The calibration is left to Signal levels' Bin map; the protocol to the header.
- **The buttons in one row** under it, **what each does in its tooltip**, not beside it -- height. A
  board without a bootloader command says how under them: no button to carry it.
- **A Leyden Jar board enters its bootloader and erases its EEPROM through its controller's
  commands**, locked or insecure, so nothing is lit for `QK_BOOT` there. **Every action asks first**,
  the bootloader too -- Diagnostics entered it at once, as the Leyden Jar tool.

## The Switches section

*Keychron's Hall-effect boards, begun 2026-11-08 on the K10 HE ANSI Rico borrowed. The wire is
keychron-commands.md, `0xA9`. Found by probing (implication 1 there), so it shows on any board
that answers `0xA9`, Advanced tools or not: setting the switches is an owner's job.*

**Round one, chosen by Rico (2026-11-08): actuation, Rapid Trigger and the three profiles.** These
are the fields proven on the board. DKS, toggle and gamepad keys, SOCD, the gamepad curve and
calibration are round two. The mockup shows them only as faint entries, to judge where they would
go.

What the mockup builds on, from keychron-commands.md:

- **Keys are compared by what they do, never by whether their word is 0.** A board the Launcher
  has touched has all 104 keys written explicitly. Untouched and "Rapid Trigger off again" behave
  alike, so they must read alike: every key 1.7, and the editor saying "All 104 keys". **No list of
  the keys' settings** (Rico, 2026-11-08): the first draft had one, "What the keys do", a line per
  distinct setting. It grew with every key tuned on its own, and it repeated what the keys already
  show.
- **Every travel control runs to the board's full travel**: 3.5 mm on the K10 HE, estimated from the
  gamepad curve's last x and measured by the first key read at the bottom. It is one value per
  firmware even with mixed switches, because calibration scales each key to it ("How travel is
  computed"). The tooltip says that "1.7 mm" on a longer switch is the same share of its travel.
- **Written at once**, a slider once let go, each write followed by `AMC_SAVE_PROFILE`.
- **The names are exactly the Launcher's** (Rico, 2026-11-08), capitals included: **Actuation
  Distance**, **(Press) Trigger Distance**, **(Release) Reset Distance**. An owner coming from
  Keychron's app finds the same words, as QMK Settings keeps QMK's names.
- **Selecting is Keychron's** (Rico, 2026-11-08): many keys selected at once and tuned together, with
  the mouse and the keyboard. A click selects or unselects a key, with no Ctrl, so a selection is
  built up click by click. A box drawn over the board selects the keys in it, or unselects them when
  all were selected. A key pressed on the board selects or unselects it too; Nazg reads it from VIA's
  matrix state, which every Keychron answers. **Select All** and **Clear**, the Launcher's words,
  sit on the editor's first line. **A key pressed selects or unselects it** (Rico, 2026-11-08,
  chosen over "only shows it in Live"), except while testing (next).
- **Testing is asked for** (Rico, 2026-11-08): the panel's right column shows only a **Test keys**
  button until clicked. While testing, a key pressed on the board is followed there, with its travel
  and the points where it is pressed and released, and the selection is left alone. Stop ends the
  test. The first draft followed every press at all times, which fought with selecting by pressing.
  Only while testing does Nazg poll a key's travel (`0xA9 0x30`, the key the matrix state reports
  pressed), so the board is not polled for nothing.
- **Raw values in the test, for everyone** (Rico, 2026-11-08): a checkbox beside Stop adds what the
  firmware reads for the key: the sensor now, the calibrated rest and bottom, and the scale factor
  (`0xA9 0x30`, `0x42`). A tooltip on each says what it is. **The travel in the firmware's 1/60 mm
  is left out** (Rico, 2026-11-08): it repeats the travel already shown, and its cap at the bottom
  (215, 3.58 mm on a 3.5 mm board) would read as a key going past full travel.
  Not behind Advanced tools: they are a test's numbers, as Diagnostics' Levels are, and the test is
  already asked for.

The mockup, first round (2026-11-08):
[ui-design/switches-section.html](ui-design/switches-section.html). It uses the board's corrected
0EA7 definition and the three states of profile 1 read on the board: as it came, Rapid Trigger
ticked in the Launcher, unticked again. A made-up fourth state has WASD and the space bar apart.
Keys on the computer's own keyboard are the K10's keys: they select, or with Test keys on they
play the switches.

**Rico's choices** (2026-11-08), the mockup's variants removed:
- **The profiles in the strip**, as Keymap's layers: the whole set of settings, which round two's
  Hall-effect sections (advanced keys, SOCD) will share, the column listing them. Gamepad's curve and
  calibration are not per profile, so there the strip is absent. Profiles on the panel's first line,
  with modes in the strip, was the other way.
- **Picking a profile makes the board use it** (`AMC_SELECT_PROFILE`), as Fn + P + Z/X/C and the
  Launcher do: what is shown is always what is in use. "Only shows it", with a "Use on the board"
  button, was the other way.
- **The profiles carry the Launcher's names**, Default, Gaming and Gamepad, wherever the board's
  name field is empty, as on every profile read so far. A name written on the board wins.
- **The Actuation Distance on every key**, with RT on Rapid Trigger keys, as the Launcher shows
  them. Colour by actuation, and only the keys that differ, were the others.
- **The selection is edited, or every key when nothing is selected**: Nazg's usual way. Two tabs,
  Whole profile and Selected keys, was the other.
- **(Press) Trigger Distance and (Release) Reset Distance set apart**, always. A single Sensitivity,
  or the Launcher's Basic / Advanced switch, were the others.

*Built 2026-11-08* (`ui/NazgSwitchesSection.*`; the writes in `adapters/keychron`, planned by
`PlanTravelWrites()`). **Seen working on Rico's borrowed K10 HE V3** the same day, and **alongside
Keychron's Launcher**: changes made back and forth in both, each shown right by the other (Rico):
- **Found by probing** at every load: `0xA0`, then `0xA9 0x01` (`BoardReport::hasKeychronAnalogMatrix`),
  the section in the Board group after the definition's menus.
- **Every key written explicitly**, as the Launcher does: a change applies on top of each key's
  settings as it behaves (`EffectiveConfig()`), and keys ending alike go in one `AMC_SET_TRAVAL`. Then
  `AMC_SAVE_PROFILE`, then the profile read back and compared.
- **The board stays open while the section shows**, one request at a time from the frame: the
  switches every 20 ms (VIA's matrix state) for selecting by pressing, the profile in use every
  second, the key followed while testing (`0xA9 0x30`), its scale factor once (`0xA9 0x42`). A write
  waits for the reading in flight; a write asked just before leaving is still made.
- **The keys' names on the board's default layer** (`0xA3`: 2, Windows', on the K10 HE).
- **Full travel measured** once a followed key reads the firmware's clamp three times in a row --
  (F + 1) x 6 - 1 in 1/60 mm, **with the sensor past the key's calibrated bottom** -- else the
  curve's last x; for the session only. The first build took the 1/60 field alone, and a key held
  still at 2.58 mm (155 = 25 x 6 + 5) measured the K10 HE at 2.5 mm (Rico, 2026-11-08).
- **The keys' colours are the mockup's** (Rico, 2026-11-08, after the first build drew both values in
  the green of a reading): the name in the legend's ink, the Actuation Distance muted, RT in
  Behaviour's violet, solved for the face as a header is -- a slot legend may now carry a category
  (`Legend::category`).
- **Rapid Trigger said step by step** (Rico, 2026-11-08: the first wording, naming the settings in
  the sentence, was unclear): "Pressed at 1.7 mm. From there, at any depth: released as soon as it
  comes up 0.4 mm, pressed again as soon as it goes down 0.4 mm. Back above 1.4 mm, it starts over."
  -- what starting over means goes without saying (Rico). The mockup says the same.
- **Keys differing are said by what differs** (Rico, 2026-11-08): "All 104 keys differ in their
  Actuation Distance. Setting it sets it on all of them." -- where the first build said "The keys do
  not all do the same", unclear, and said it on Gaming, whose keys all looked alike: they differed
  only in the Trigger and Reset Distances of Regular keys, which do nothing. Those count only on
  Rapid Trigger keys.
- **The keys apart are named and selected in one click** (Rico, 2026-11-08: Gaming's Caps Lock, the
  one key at another distance, was hard to find among 104): "Most are Regular, 1.7 mm; Caps Lock is
  not. [Select it]" -- up to five names, else a count; the button selects them. **Each key's
  settings in a tooltip**, all of them, where the key holds one. Offered and not chosen: drawing the
  values that differ from most in bold on the board.
- **The Test column is as wide as what it holds** (Rico, 2026-11-08: its words collided): the bar
  and its widest words, the raw values' table beside them when shown; the words at "pressed" and
  "released above", 0.3 mm apart -- less than a line -- pushed apart, the lines left true.
- **The test shows the travel to 0.01 mm**, from the 1/60 mm field, capped at full travel: in
  0.1 mm a Regular key at 1.7 seemed to release at 1.3, a 0.4 gap, where the firmware releases just
  below 1.4 (Rico, 2026-11-08; keychron-commands.md, "Actuation and rapid trigger").
- **The sensitivities run 0.1 to 2.0 mm**, as the mockup had them; the Launcher's range is to check.
- **Not built from the mockup**: selecting by drawing a box (the board reports clicks, not drags);
  renaming a profile.

### Round two: advanced keys

*Begun 2026-11-23, scope chosen by Rico: One Key Multiple Commands (DKS), Long-Press Switch (the
firmware's toggle) and Gamepad Analog. SOCD followed ("SOCD", below), then the gamepad curve and
calibration. Rico still has the K10 HE V3 for a while.* The mockup:
[ui-design/switches-advanced-keys.html](ui-design/switches-advanced-keys.html). **The
design is complete, and built.**

What it builds on, from keychron-commands.md, "Advanced modes" and "Keychron's guides":

- **A key has one mode**, an advanced one replacing Regular or Rapid Trigger. Today the Switches
  section shows Gamepad's keys as Rapid Trigger 1.7, which they are not.
- **The Launcher's words**: One Key Multiple Commands, its points Starting Trigger, Bottom In, Bottom
  Out and Bounce Back, Long-Press Switch, Gamepad Analog, XBox.
- **A mode Nazg does not know** -- Turbocharged and PDO may be some -- is said, and left alone unless
  another mode is chosen.
- **With nothing selected, "every key" leaves the advanced keys out**: one click on Regular would
  otherwise wipe a whole gamepad.
- **A key newly set to One Key Multiple Commands sends what it sent**, held from the first point to
  the last, the three other commands empty (Rico, 2026-11-23: the key itself, not the Launcher's four
  empty commands, which leave a key dead until filled, as Nazg writes at once). At the Launcher's 1.1,
  2.2, 2.2 and 1.1 mm, not the key's Actuation Distance: it is pressed sooner than its usual 1.7. A key
  that is neither an ordinary key nor a modifier (Fn) starts empty. One set to Gamepad Analog is
  written only once its control is chosen.
- **Starting Trigger is never under 0.2 mm** (keychron-commands.md, "Advanced modes"): at 0.1 the
  source never lets the key go.

**Rico's choice** (2026-11-23): **the advanced modes are modes of the key, in Switches**, five in one
line: what the firmware does, and no section added. Advanced keys as a section of its own, round one's
faint entry, was the other.

**Rico's choice** (2026-11-23): **One Key Multiple Commands on its travel, with bars below**. The key is
drawn going down and up, its four points dragged on the line, a row of bars per command under them.
A point's depth can be typed beside it too, or stepped by 0.1 mm with the wheel, up being shallower
(Rico, 2026-11-23: dragging alone is not exact; the fields show that they can be).
Click a point to tap, drag from one to another to hold, drag a bar's end to move it, click to remove.
Rico asked how tap and held are told apart, so a legend under the bars says it, and each point shows a
dashed dot and a tooltip with what a click or a drag does. The bars read from any of a key's 4096
action combinations play as those do, and only a release without a press cannot be drawn. A list by
moment was talked about and not drawn. The same bars with sliders, and the firmware's table of an
action per point, were the others.

**The gamepad's test, better than the Launcher's** (asked by Rico, 2026-11-23: its Joystick Effect Demo
stood still on a PC with two virtual controllers ahead of the K10, while Windows received everything).
Drawn in the mockup and **played there on the K10** by Rico the same day, in a browser, as a Standard
Controller:
- **What the computer receives, from this board's own controller**, picked by the board's VID:PID among
  whatever controllers there are -- the key test's "computer's keys", for the gamepad. Not the board's
  travel worked out by Nazg: that would look right while games get nothing.
- **It is Test keys, no new button**: with it on, a profile that has gamepad keys shows both sticks with the
  path they took -- fading in half a second (Rico: lines that stayed were not wanted) -- and their percent, both triggers, the buttons; the controller drawing and the board's keys
  fill as they go. **Always on was tried and dropped** (Rico, the same day): the profile mixes gamepad keys
  and ordinary ones, and a press playing one and selecting the other is confusing. One rule for every key:
  a press selects, with Test keys on it plays. **Gamepad Analog opens with no key selected, on any
  profile** (Rico, 2026-11-24; at first only where the profile had gamepad keys), to see the controller and its
  settings: a key clicked then is given a control. With none selected a mode button goes back and changes
  nothing, as from SOCD and the curve -- it would change every key.
- **It says when the computer does not see the board as a controller**, and why: Controller Recognition
  off, or set and not plugged in again.
- **It says what Standard Controller costs**: the two triggers share one axis (`joystick_action()`), the
  deeper counting; as an Xbox Controller each has its own.
- The build: SDL's joysticks, in the shell (`Main.cpp`), reaching the section through
  `PlatformServices` as plain values; opened only while testing. To check there: that starting SDL's
  joysticks does not disturb the board's HID traffic, that SDL gives an XInput device's VID:PID, and the
  browser's Gamepad API for the web build. The Standard Controller's axes, X Y Z Rx Ry Rz, are HID's order.

**RT means one thing** (Rico, 2026-11-23). It was Rapid Trigger's mark and a gamepad's right trigger, both
violet, both on the Gamepad profile. **Rapid Trigger is drawn ⇅**, replacing round one's RT on the keys of
the built section too, with a tooltip naming it, and **the gamepad's controls sit in a filled violet
badge**, so that its 25 keys stand out and RT is what every controller prints. **The same badge
everywhere** (Rico): on the keys, on the controller drawing with the key that plays it under it in the
legend's ink, outlined where no key does, and in the test, at the triggers and the buttons down. ⇅ is in Noto Sans Math,
already bundled. Only one of the two, or neither, were the others.

**The lower part as short as it can be** (Rico, 2026-11-23), heights at the mockup's size, the board 278 px:

| | Before | After |
|---|---|---|
| Regular, Rapid Trigger, Long-Press Switch | 284 | 218 |
| One Key Multiple Commands, two commands / four | 442 | 225 / 275 |
| Gamepad Analog, flat | 433 | 219 |
| ... testing | 479 | 226 |
| One Key Multiple Commands, picking a key | 684 | as unpicked |

- **One header line**: the keys edited, the five modes, Select All, Clear. The profile's name and "the
  board uses it" go: the strip's dot says both. Full travel and Reset profile sit at the strip's end.
- **One Key Multiple Commands**: the travel 50 px, rows of 24, the commands in use and one row to add a
  key, the legend on that row; what is always true behind a **?**, warnings only when there is one.
- **A command's key is chosen on the board** (Rico, 2026-11-23, after trying the popup: its keyboard was
  too small, and the board is there): its row outlined and waiting, a key clicked above or pressed. *More
  keys...* opens the picker's Basic tab in a popup, large, for keys the board lacks.
- **The Test column is wider** where the editor leaves room: what a key sent on one line (Rico).
- **The gamepad's settings on one line**, and the test's sticks small, its remarks behind a **?**.
- **Every control is a tile**, the stick presses L3 and R3 too: round, they had no reason and less room.

**Rico's choice** (2026-11-23): **the gamepad flat**, the shoulder and middle buttons on a row, then the left
stick, the D-pad, the right stick and A B X Y side by side, every control clickable and filling in the
test. **In Nazg it grows with the room** (Rico, 2026-11-23: at the mockup's size the controls were very
small), 1.3 times to twice, no wider than its column, and so do the test's sticks and triggers; and the line before the Test column reaches the
panel's bottom. A controller's outline (126 px taller) and the Launcher's tiles were the others.

Read on the K10 HE (2026-11-23): a DKS slot the Launcher wrote, W V U T tapped at one point each,
whose layout is as documented -- a node is a tap, `0b110` (keychron-commands.md, "A DKS slot read").
A key in DKS mode is read too, as documented; dots on one of the Launcher's rows, neighbours or not,
write taps, not a hold, and the board plays them as the source says (`wWWw` typed, Rico).
**The Launcher's screen puzzled Rico** (2026-11-23), worth keeping out of Nazg's: its four boxes, the
keys sent, were taken for the four moments, beside a diagram of the moments as four squares.

Nazg's bars offer what the Launcher's dots, clicked, do not. A hold written to the board (a script,
unsaved) plays as drawn: W held, Left Shift held at the bottom only (Rico). Long-Press Switch is
the firmware's toggle, read on the board. **Its Launcher words misled Rico too**: "trigger a key in
quick succession with one press" for a key that one press holds down and the next lets go. Nazg says
that. **The gamepad's settings are three on the K10 HE V3**: keyboard keys enabled, the
Launcher's Controller Recognition Feature (bit 2 of the mode, set when off) and Standard or Xbox
Controller. The published firmware has no bit 2: show the second only where the board knows it, Keychron
protocol 4 so far (to settle in the build). Still to read before building: whether Turbocharged and
PDO are new `adv_mode` values; how the Launcher shows a hold that Nazg wrote.

*Built 2026-11-23*, tests passing on Windows and Linux, tried by Rico on the K10 HE V3 as it went:
- the writes (`adapters/keychron/NazgKeychronAdvanced.*`, `SetKeyAdvanced()`, the gamepad mode), tested on
  the bytes read that day; a slot played as the firmware plays it (`DksPlayer`), wWWw and walk and run;
- in the section the five modes on one line, Long-Press Switch set -- **seen working on the K10 by Rico** --
  the marks on the keys, full travel and Reset at the strip's end (`Strip::note`, `Strip::action`);
- the One Key Multiple Commands editor (`ui/NazgDksEditor.*`), a command's key chosen on the board, its
  steps in Test keys -- **seen working on the K10 by Rico**.
- Gamepad Analog (`ui/NazgGamepadView.*`), its controls assigned, its settings on one line -- each writing
  its own bit of the mode, read again first -- and its test, what the computer receives
  (`model/NazgGameController.h`, read by `GameControllers` in `Main.cpp` through
  `PlatformServices::readGameController`, SDL's joysticks started only while testing; `Section::
  WantsGameController()`): **seen working on the K10 by Rico**, as a Standard Controller.

Not seen: Xbox mode, how the Launcher shows a hold Nazg wrote, the gamepad test in the web build and on
Linux. Turbocharged and PDO stay unread.

### SOCD

*Begun 2026-11-23, round three, on the K10 HE V3.* Two keys, and what is sent while both are down. The
wire, the four choices and how they play are keychron-commands.md, "SOCD": read and played on the board
that day. The mockup: [ui-design/switches-socd.html](ui-design/switches-socd.html).

**Rico's choices** (2026-11-23):
- **Beside the modes**: in the Launcher SOCD is a tab on the row of the modes Nazg already has. It ends the
  line of modes, a little apart, since it is not one key's mode -- a pair leaves its keys' modes and
  distances untouched. It carries no number of pairs: "SOCD 4" read as a name once built, and the keys' marks
  say there are some. A view picked in the
  strip, a tab of two selected keys and a section of its own were the others.
- **From the pairs a mode button goes back to the keys, and changes nothing**, the pair's two keys selected:
  going back must not set a mode.
- **The pairs on a line of their own**, their names in keycaps with the arrows between them, each with a **×** to remove it at once, then **+ Add pair**: first
  key, other key, clicked or pressed. Two keys clicked without it add one too; a key of another pair shows
  that pair. "4 pairs of 20", the board's, its tooltip saying the Launcher makes 5 at most.
- **Nothing said twice**: no choice's name beside a pair (its tooltip and its keys' say it), no line
  repeating the chosen pair. One key of a pair is changed by removing the pair and adding another.
- **Each choice drawn**, the Launcher's screen being hard to read (Rico): a card with its name, the two keys
  going down and up -- the height is the depth -- and what is sent, first with the first key held and the
  other pressed meanwhile, then the other way round. The Launcher's names. Under Absolute Priority which key
  wins is two named buttons, leading the words. Rappy Snappy's words say what happens at the bottom.
- **A new pair is Last Key Priority**, written at once.
- **On the keys**: the other key's name under this one, in Behaviour's violet, **a wire on the right joining
  them, an arrow at each end** (Rico, after trying ⇄ between them on a row, where "< ," and "> ." had no room): the
  same for every pair. Pointing at a key lights its partner. The wire on the left, and a straight one between the
  two, were the others.

**The test** is Test keys, on the pair: each key's travel over the last four seconds, hanging from a line,
how far it is, *sent* or *held back*, and what was sent under them. **Sent is what the computer receives**,
since no command answers what is left after SOCD, by the key each sends on the board's default layer; where
the computer cannot tell the two apart -- a macro, Fn, both sending the same -- the pair is played from the
travels as the firmware plays it (`SocdPlayer`, tested on presses recorded that day). Nazg takes the
computer's keys meanwhile, so that an arrow or Space drives nothing.

A type the Launcher has no choice for (1) is said and left, as one Nazg does not know. A pair the firmware
leaves out says why: a One Key Multiple Commands key, a Gamepad Analog one with keyboard keys off.

*Built 2026-11-23*: `adapters/keychron/NazgKeychronSocd.*`, `ui/NazgSocdEditor.*`, the rest in the section.
**Seen working on the K10 HE V3 by Rico** the same day, the Launcher reading the values Nazg wrote, six pairs
included, which it lists under "6/5".

### The gamepad curve

*2026-11-24, on the K10 HE V3.* How far a stick goes for how far its key is pressed: four points, the whole
board's. The wire, the Launcher's Linear and Smooth and how the board plays a curve are keychron-commands.md,
"Game controller" and "Keychron's guides", read and played on the board that day. The mockup:
[ui-design/switches-curve.html](ui-design/switches-curve.html).

**Rico's choices** (2026-11-24):
- **Beside the modes**, *Curve* after *SOCD*, as the Launcher's tabs have it, **on every profile**, as there
  (Rico, once built; the mockup had it where the profile has gamepad keys): it is the whole board's, and stays
  shown when the profile changes. The panel keeps its height (218 px in the mockup). A button of Gamepad Analog turning the controller
  into the curve (237 px), and the curve under the controller (381 px), were the others.
- **The values beside the curve**, always, typed or turned with the wheel; the Launcher shows none. Only on the
  point pointed at was the other.

And, in the mockup he chose from:
- **Linear and Smooth**, the Launcher's two, drawn; lit when the board holds that curve.
- **The output in percent**, as the gamepad's test says it, not the Launcher's 0 to 127.
- **Written when a point is let go**; the Launcher has Save Curvature for what is dragged, not for its presets.
- **A point stops 0.1 mm short of its neighbours and never goes below the one before**: a curve whose travels do
  not ascend could never be replaced (keychron-commands.md). **The last point stays at the bottom**: its travel is
  how Nazg knows the board's, and the third point at 100 % does what moving it would. The first point's travel
  is the dead zone.
- **From the curve a mode button goes back to the keys and changes nothing**, as from SOCD; clicks and presses
  select nothing there. **The keys the curve plays are lit**: the sticks', and a Standard Controller's triggers --
  an Xbox Controller's do not use it, as the **?** says. Nazg used to say that no trigger goes through the
  curve.
- **That it is the whole board's comes first** in its tooltip, as in the gamepad's settings' (Rico, after trying it: "The
  whole board, every profile" at their end was not clear): "This setting is global for the whole board: the same
  in every profile."
- **In Test keys the key followed is a dot on the curve.** It follows the line, read in 1/60 mm and at every
  frame: drawn at the 0.1 mm steps the board plays it jumped (Rico). `CurveOutput()` is tested on the 36 outputs
  recorded that day; what the computer receives is the test's.

*Built 2026-11-24*: `adapters/keychron/NazgKeychronCurve.*`, `ui/NazgCurveEditor.*`, the rest in the section.
The drawing, drags, typing and presets checked off screen, **then seen working on the K10 HE V3 by Rico** the same
day.

### Calibration

*2026-11-24, on the K10 HE V3.* The board learns again where each key rests and where it bottoms out. The wire, its traps
and what Keychron's Launcher does are keychron-commands.md, "Calibration", a whole one and one left early run there by
Rico that day. The mockup: [ui-design/switches-calibration.html](ui-design/switches-calibration.html).

**Rico's choices** (2026-11-24):
- **As Keychron's Launcher does it**: hands off, every key pressed all the way down, green once done, saved by itself.
  Marking the keys pressed less deep than the others -- the source takes a key as done half way down -- was drawn and
  removed: the board corrects itself on full presses.
- **Calibrate... at the strip's end**, before Reset profile...; the panel becomes the calibration. Beside the modes, after
  Curve, was the other: that line has no room left.
- **The result stays until Close**, its only button, the board green. Calibrate again beside it was not needed; no button
  at all, the strip saying the result, was tried and the result gone too soon.

And, in the mockup he chose from:
- **The board is the progress**: the keys done ticked green, distances and marks hidden. The panel counts them and names
  the last twelve -- by row and column where the board has a key the drawing lacks, since it waits for that one too.
- **Nothing else is there while it runs** (`Section::HoldsScreen()`): the header, the column and the strip wait, the keyboard
  typing nothing. The ways out are **Stop** -- the keys done are kept, the others stay as they were -- and unplugging, which
  keeps nothing. Quitting Nazg ends it as Stop does, through the channel's farewell.
- **Stop waits** while the keys are measured at rest and once every key is done, the source being wrong to end it there;
  what is running is asked of the board again first.
- **No old values shown**: no command puts them back.

*Built 2026-11-24*: `adapters/keychron/NazgKeychronCalibration.*`, the sequence and its traps tested on scripted bytes, the
rest in the section. The panel checked off screen, **then run by Nazg on the K10 HE V3 by Rico** the same day: it works.
Not tried: quitting Nazg or unplugging the board during one.

### Left from round one

Left for the build, not the mockup: whether "every key" writes each key, as the Launcher does, or
the profile's global and 0 into the keys (untested: nothing has been written to a board yet); the
sensitivity's range (0.1-2.0 mm in the mockup; the firmware takes up to 3.9); and how Nazg notices
a profile switched from the keyboard. Fn + P + Z/X/C does switch it on the K10 HE V3, and
Keychron's Launcher follows at once (Rico, 2026-11-08), so Nazg must too: by a report the firmware
sends, if it sends one, or else by reading `0xA9 0x10` again while the section shows.

## The common screens

**1. No board open.** The keyboards found, each with its protocol and *Open*. No section
column, no strip. **With exactly one board plugged in, Nazg opens it directly**, so most
people never see this screen.

![No board open](ui-design/screen-no-board.svg)

**2. A board with a keymap only** — the most common case and the simplest screen: header,
layer strip, board, keycode picker, and the column with Keymap and Device -- every board has the
Device section (2026-10-18; until then a keymap-only board had no column). Click a key, it is
outlined; click a keycode, it is written.

![Keymap, board with a keymap only](ui-design/screen-keymap-only.svg)

**3. A board with several sections.** Screen 2 plus the column, listing only what this board
has. The header shows the lock state, Vial only.

![Keymap, board with several sections](ui-design/screen-keymap-sections.svg)

**4. Choosing a definition** — only when more than one definition matches a VIA board. With
two or three candidates, each is drawn small beside its name and where it came from; more are
handled as in the next section. The answer is remembered per board, as it is today.

![Choosing between two definitions](ui-design/screen-choose-definition.svg)

**5. Macros on a locked board.** The strip lists the macro slots; the panel, the selected
macro's actions. Vial refuses a macro write while locked (via-vial-commands.md, "What the
lock gates"), so the panel says so, and the board highlights the keys to hold — the firmware
reports them in `vial_get_unlock_status`. Once unlocked, the message goes and the actions
become editable. The keymap needs no such screen: Vial accepts keymap writes while locked,
`QK_BOOT` aside, which the read-back already reports.

![Macros, board locked](ui-design/screen-macros-locked.svg)

**6. Settings**, from the settings button. It replaces the main area; the header stays, so
the open board is still named. The host layout and the user definitions library (Re-import,
Remove, Import) move here from today's HID Devices window, and the keycode picker's one
preference, moving to the next key after a pick, off by default (see "The keycode picker").
"Back to the board" returns where you were.

**The host layout in the header too** (Rico, 2026-11-16, after a macOS tester missed it -- he
looked for it in the menu bar, as in Vial; tester-feedback.md, 18). Mockup:
[ui-design/host-layout-header.html](ui-design/host-layout-header.html). Settled: a menu **after
the protocol**, "Layout: German", the **same look** chosen or not, its list of 69 **with a filter**
on top, opening on the layout in use; **with a board open only** -- the keyboard list draws no
legends. Picking there is choosing (`hostLayoutChosen`), as in Settings, which keeps its combo.

![Settings](ui-design/screen-settings.svg)

Settings also holds **Advanced tools**, a switch **off by default** (Rico, 2026-09-29).
Designer and debugging tools stay out of an ordinary user's way: turned on, the board menu
gains an *Advanced* submenu (see "Getting back to the keyboard list"). VIA does the same with
its Design pane, hidden until enabled in its settings.

**The Vial unlock**, from the header's *Locked*: it takes the board screen's place, the keys to
hold outlined on the board and a bar filling while they are held (`ui/NazgVialUnlock.*`) -- in
the theme's accent, as every progress bar now is: a frame's height in ImGui's yellow was too
heavy (Rico, 2026-10-18). **The text's height** (Rico, 2026-11-16, from
[ui-design/unlock-bar.html](ui-design/unlock-bar.html)), thicker than the other bars' 0.4 of it:
a tester found the thin one hard to see (tester-feedback.md, 16). Once
started the firmware cannot be told to stop -- the board answers nothing else until it is
unlocked or restarted, `vial_lock` included (via-vial-commands.md, "What the lock gates") -- so
(Rico, 2026-10-18, on the F77):
- **Cancel closes the board**, back to the list, which says it "is still waiting for its unlock
  keys -- unplug it, and it answers again"; opened before then, it is refused. Going back to the
  board, locked, was what Rico asked first; a two-step screen that would allow it -- the keys
  shown, then *Unlock* starting the firmware's countdown -- was declined as too complicated.
- **Quitting waits for the unlock**, the screen saying "Nazg closes once the board is unlocked
  -- or unplug it"; Cancel or unplugging closes Nazg at once.

Seen working on the F77 in secure mode (2026-10-18): Locked after a plug-in, the combo outlined,
the bar restarting when a key is let go, Unlocked, locked again; Cancel, the refusal, a quit
waiting then closing on unlock or on unplug.

## Choosing among many definitions

VIA's registry allows one official definition per VID:PID, so many candidates are always the
user's own: hobbyists on QMK's placeholder id (`0xFEED:0x0000` alone is on 175 QMK keyboards,
via-registry.md, "VID:PID collisions in QMK"), designers whose prototypes and revisions keep
one id, "Keep both" adding an entry each time.

![A ranked list and one large preview](ui-design/screen-many-candidates.svg)

1. **A ranked list and one large preview**, past three candidates. The ranking is the one
   already decided (via-registry.md, "Choosing a definition on connect"): user, community,
   official, then how closely the name matches the product string. The names that match form
   "Best matches"; the top one is preselected, so the usual answer is one click. The filter
   box appears only for a long list, about eight or more. Two or three candidates keep the
   side-by-side cards of screen 4, which compare better directly.
2. **The preview shows the board's real keymap, not blank keys.** Layer 0 starts at offset 0
   of the keymap buffer whatever the matrix, so Nazg reads it once — sized for the largest
   candidate, a few hundred bytes, some 10–20 round trips against the 890 ms of a full load —
   and draws it through each candidate. The right definition shows the user's own keymap in
   sensible places; a wrong matrix scatters the legends. People recognise their own keymap at
   once, even when two drawings have the same shape.

   ![The same layer 0 read through the right and a wrong definition](ui-design/preview-right-vs-wrong.svg)
3. **The preview uses the board's stored layout options**, read from the board, instead of
   the first choice of each option — what the user would get by picking it.

**Untested:** point 2 has not been tried; the first test is the Phoenix Project No 1 with the
forged ortho definition. A layer 0 that is mostly `KC_TRNS` or blank would show little.

**Provisional:** a "not chosen by any board" hint in Settings, to help remove stale
definitions — an extra whose value is unproven.

## Getting back to the keyboard list

![The board's name as a menu](ui-design/board-menu.svg)

The board's name in the header is a menu, as in ZMK Studio and VIA:

- **Switch to** — the other keyboards plugged in, one click each: the usual reason to go back.
- **Change definition… / Forget choice** — VIA boards only; they leave the board screen.
  Each candidate there says its file and version as well as its source.

Hovering the name, or the protocol beside it, says which definition draws the board, a line
each: its name; where it comes from; its file and that file's version -- a bundle's path with
the-via/keyboards commit or the community release tag, a user definition's stored file and the
day it was imported; why this one -- chosen and remembered, or the only one for the VID:PID; and
how many other definitions match (2026-11-07, a user's report: tester-feedback.md, second round).
- **Advanced** — only with *Advanced tools* on in Settings: **Export definition…** (the
  definition drawing the board, byte for byte, for investigation and debugging). The picture
  shows it open, with **Show matrix…**, which left it for the column's Tools group (2026-10-09,
  see "The matrix view").
- **All keyboards** — closes the board and shows the list.

It adds nothing to the first glance — the name is already there — and it is the only way to
the list when Nazg opened a lone board directly. The list also comes back by itself when the
open board is unplugged, saying which one went.

![The keyboard list with every HID interface shown](ui-design/keyboard-list-all.svg)

**Show all HID devices** is a toggle on the list itself, **off at every start** — today's
checkbox already behaves so. Turned on, keyboards stay on top with *Open*, and every other
HID interface is listed under them, dimmed, with VID:PID, usage page and interface number,
and cannot be opened. The technical columns exist only in that view. (The ids in the picture
are illustrative.) **No Refresh** (removed 2026-10-16): the list follows the devices as they
come and go -- see "Hotplug" below.

**Each list is framed** (Rico, 2026-10-09: with no visible limit the list was confusing): a
rounded, outlined frame with a header row, its count in its heading -- "Keyboards: 2", "Other HID
interfaces: 37" -- and at most 900 px wide, the column centred in the window. Each frame is as
tall as its rows; the other interfaces' up to 24 of them and never past the window's bottom,
then it scrolls inside, its header row staying, so the checkbox never scrolls away.

### Hotplug

Built 2026-10-16, when Refresh was removed; **tried against a real plug and unplug by Rico the
same day, and it works**.
Nazg notices a board plugged in or unplugged, on the list and with a board open alike -- the board
menu's *Switch to* follows too.

- **hidapi has no hotplug API**, pinned or released (checked 2026-09-26): 0.15.0 has none, nor
  does upstream `master` (2026-08-14). It is being built on branches (`connection-callback`, the
  `hotplug-*` ones) as `hid_hotplug_register_callback()` for **0.16.0**, unreleased, its callbacks
  on hidapi's own thread.
- **SDL3's change counter instead**, since Nazg links SDL anyway: `SDL_hid_device_change_count()`
  (since 3.2.0) grows when a device may have come or gone -- not which one, and SDL opens none.
  It is fed by the OS: `RegisterDeviceNotification` on a message-only window on Windows (any
  device interface, so several ticks per board; SDL reads its messages itself when the counter
  is read), IOKit notifications on macOS, udev or inotify on `/dev` on Linux; with none of them it
  ticks every 3 s instead. The first call starts SDL's own copy of hidapi, compiled in under
  other names, so it does not clash with Nazg's; `SDL_hid_exit()` ends it before `SDL_Quit()`. An
  SDL call, so `Main.cpp` polls it every frame and tells `App` (`OnDevicesChanged()`).
- **Listed again half a second after the last change**: one board brings several notifications
  and its HID interfaces appear one by one. A change heard while a listing runs gets another
  listing after it.
- **Only paths not seen before are asked their protocol** (`board/NazgDeviceList.*`): every
  other device keeps its answer, "no answer" included -- asked again once unplugged and back.
  So the open board is never probed under a write, and a board not asked yet is not offered by
  *Switch to* until it has answered.
- **The open board's path gone**: the board is closed once no reply from it is awaited -- a
  request in flight fails soon enough -- whatever was being asked, Save or Discard included,
  since nothing can be written to it any more. The list comes back saying "*name* was
  unplugged.", and "The changes not written to it are lost." when there were some; the line goes
  when that board is listed again or another board opens. The same path gone and back within
  one listing is not noticed: the board stays, and its next request says it failed.
- **Nothing opens by itself** (Rico, 2026-10-16: kept as built): a board that comes back --
  replugged, or a reflash done -- is only listed, not reopened; and a first board plugged in
  while the empty list shows is not opened either -- the lone board is opened at start only.

### A board Linux does not allow

**Built** 2026-10-18 from the mockup [linux-permission.html](ui-design/linux-permission.html)
(`ui/NazgPermissionDialog.*`, `permission/NazgBoardPermission.*`). **Tried in WSL on the F77 by
Rico** the same day, the way without a password window -- WSL has no pkexec: "not allowed",
Allow..., the commands pasted, the rule file written; Allowed and Stop allowing, the file deleted,
with a hand-written group rule standing in for uaccess, which a WSL session has no seat for. The
password window and uaccess wait for a real Linux desktop. Linux gives a keyboard's
`/dev/hidraw*` to root only: Nazg lists the board but
cannot open it, and today says "no answer" (seen on the F77 in WSL, build-and-release.md,
"First build, in WSL"). What Nazg does underneath -- pkexec, the udev rule, the polkit
action -- is in build-and-release.md, "Nazg allowing the boards itself". Only on Linux, only
for a board refused for that reason. Rico's choices, from his take as a Linux newcomer:

- **On the board's own row**: "not allowed", and **Allow...** in place of *Open*. A notice above
  the list for every refused board, and a dialog only once Open is clicked, were the first
  round's variants, dropped.
- **Allow...** opens a dialog for that board alone: what Linux does, that Linux remembers it,
  and that **Allowed**, next to its *Open*, stops it later -- named with its icon, because "here
  on its row" pointed at a button not yet there and was not understood. The computer's
  password, once.
- **Show the commands**, a button in both dialogs: exactly what *Allow* or *Stop allowing*
  runs, as administrator, with Copy for a terminal (Rico) -- folded under "Or in a terminal, if
  you prefer", they read as another way, not as what the button does.
- **A board Nazg allowed shows Allowed, word and shield icon**, quiet, beside *Open* (the icon
  alone with a tooltip rejected); it opens **Stop allowing**, for that board alone: Nazg can no
  longer configure it, it still types. Boards sharing its VID:PID go with it, and it says so.
- **One rule file per board**, so allowing creates a file and stopping deletes it: a shared
  file and "delete its two lines" left Rico asking "what lines?". The every-HID-device rule was
  dropped with it.
- **"Allow" and "Stop allowing", never "lock"**: the header's *Locked* is Vial's.
- **The password window is the desktop's**, never Nazg's. With none (no polkit agent: a bare
  window manager, a Flatpak, WSL), the dialog shows the commands and *Try again*.
- **Still refused though Nazg allowed it** -- its rule not applied yet, or no seat to give the
  board to: an orange line over the list, "unplug it and plug it back in".
- **Not opened by itself**: the lone board opened at start is not one Linux refuses, and *Switch
  to* leaves those out.

### The list in a browser

Settled 2026-10-24 from the mockup [web-keyboards.html](ui-design/web-keyboards.html) (the web
build, build-and-release.md, "The web build", step 2). A page sees only the keyboards the user
lets it use, each chosen once in the browser's own device chooser -- WebHID's `requestDevice()`,
which only a click opens, filtered to VIA and Vial's raw HID (0xFF60 / 0x61). A board chosen
once is there at every later visit, no prompt, while plugged in. Rico's choices:

- **The first visit says what to do**: no list -- "Add your keyboard", what the browser will
  ask, one button. "No keyboard found." would be wrong: the boards are there, not yet allowed.
- **Add a keyboard...** sits under the list once one is there, where Show all HID devices sits
  natively (beside the count and as the list's last row were the variants).
- **A board chosen is opened at once**, as a lone board is at start -- the user just picked it.
- **No Forget in Nazg**: the hint under the list names the browser's site settings, the icon
  left of the address. A Forget on each row (`HIDDevice.forget()`) was the variant.
- **Show all HID devices is hidden**: it could list nothing but the chosen boards' interfaces.
- **A browser without WebHID** -- Firefox, Safari, any phone -- is told so, with Chrome, Edge or
  Opera named and the desktop app's download, instead of an empty list.

On Linux Chrome still needs the board allowed by a udev rule: Chrome lists it, the open fails.
For now the row says "no answer"; pointing to the manual is left for later -- a page cannot write
the rule.

## Saved layouts

**Built** 2026-10-18 from the mockup [saved-layouts.html](ui-design/saved-layouts.html). **Tried by
Rico on the Model F the same day, and it works**: Save; the file loaded back says "the same"; a key
changed in Keymap found and written back by Apply; a .vil saved by Vial loaded; Nazg's file loaded
in Vial; the Concordia's file asked about as another keyboard's, its keymap left out. Save on the
Concordia Type C (VIA) seen through a probe. **On the F77 in secure mode** (Rico, 2026-10-18): a
file changing an ordinary key applied while locked, plain Apply; one adding a macro and Boot read
"Unlock and apply" under the locked warning, unlocked first, then written and read back, Boot
kept. Not yet seen: Load on a VIA board.
Saving a board to a Vial `.vil` file and loading one back, to be feature complete with Vial: the
file's format, and how vial-gui restores one, are in [vil-files.md](vil-files.md).

Settled before the mockup (Rico, 2026-10-18):

- **Loading shows what would change first, then one Apply** -- not written at once, as Vial does.
  Only what differs is written, each value read back.
- **A file from another keyboard** (another Vial UID) **is asked about**, as Vial does, and loaded if
  the user says so; what does not fit the board -- another matrix size, slots or layers past its
  own -- is still left out, and said.
- **VIA and Vial boards alike.** A VIA board's file holds the keymap, knobs, layout options and
  macros, with `uid: -1`, as vial-gui writes one.

Chosen on the mockup (Rico, 2026-10-18):

- **Save to file… / Load from file…**, in the board menu under *Switch to*. Vial's "layout" is
  Nazg's Layout section, so not Vial's words; Export / Import and Back up / Restore declined.
- **The review in place of the board screen**, as Settings is: the board draws what it would hold,
  the changed keys lit, the strip counting them per layer; a panel line under the pointer lights
  the keys it concerns. The popup saying the keys in words was declined.
- **Once written, said, then Back to the board**: the review stays, saying "Written and read back"
  with the count, and what failed if anything did.
- **Nazg adds the board's VID:PID to the files it writes** -- a key Vial ignores -- so a VIA board's
  file (`uid: -1`) says where it came from, and another board's is asked about as a Vial one is.

With them, as the mockup proposed: Nazg writes Vial's own spellings (`M0`, `LT1(KC_A)`, `USER00`)
so Vial loads its files, and reads a file's raw values with the keycodes of the firmware that saved
it. A locked Vial board asks for its unlock keys before Apply.

As built (2026-10-18), where it differs from the mockup or adds to it:

- **Vial's names, from its own table.** vial-gui writes and reads its own names -- `KC_ENTER`,
  `RGB_TOG` -- not QMK's: a file spelled in QMK's would load in Vial as nothing. Nazg carries
  vial-gui's v5 and v6 names (`adapters/vial/NazgVialKeycodeNameTable.cpp`, vil-files.md). **A VIA
  board's keys are written as raw values**: vial-gui reads a VIA board's names with its v5 table,
  from before the renumbering -- right for the VIA 9 boards it opens, wrong for any later one.
- **The strip marks a layer the file changes with a dot**, the strip's own mark for changes, not
  a count.
- **The other-keyboard question comes once the board is read** -- a Vial board's UID is read then --
  over the review screen, before anything is shown as changing.
- **Unlock**: only what a locked board refuses needs it -- the macros, and Boot anywhere, which it
  stores as nothing (via-vial-commands.md, "What the lock gates"); then Apply reads "Unlock and
  apply" and the unlock screen comes first. The mockup also named Tap Dance and QMK Settings: wrong.
- **Back to the board loads the board again**, so every section reads what it now holds.
- **Once written, only what still differs is marked** (Rico, 2026-10-18: the strip's dots stayed
  after Apply): the dots and the lit keys go as each change is written and read back, so a board
  that kept everything shows none; a change not kept, or not reached when a write stopped, stays
  marked. The panel's lines still say what the file changed.
- **"Saved to B104.vil" goes after 4 seconds** (Rico, 2026-10-18: it stayed in the header);
  "Not saved: ..." stays until the next Save or Load.
- **VIA's own files load too** (Rico, 2026-10-18; via-layout-files.md): the same *Load from
  file…*, which offers `.vil` and `.json` and tells them apart by their content; the same review.
  A VIA file holds the keymap, knobs and macros only, and the review says so. Another keyboard's is
  asked about by its `vendorProductId`, on a Vial board too -- VIA's files have no UID. Loading
  only: Nazg saves `.vil`.
- **Left out and said**: a keymap of another matrix size (and the knobs and layout options with
  it), layers and slots past the board's, macros longer than its buffer, settings its firmware
  lacks, knobs on a firmware with no encoder map; a value Nazg cannot read stays as the board
  has it, its key outlined.

## The matrix view

How the board is wired: which row and which column of the switch matrix each key sits on, and
whether every key works. **A section in the column's Tools group, last, on every board** (Rico,
2026-10-18): its live test -- below, "The key test" -- and its wiring are anyone's. From
2026-10-09 it showed only with *Advanced tools* on, so as not to bring the column to keymap-only
boards; the Device section brings it to every board now anyway. Before that it was opened from
the board menu's Advanced submenu ("Show matrix…") and took the sections' place until closed. Its live test keeps the board open, so it stops as soon as another section is
shown (`Section::WhileHidden()`). Seen on a Vial board, the F77 in secure mode (2026-10-18):
refused while locked, as the firmware means it to be; the keys pressed once unlocked.

### What VIA and Vial do

- **VIA** draws the structure with "Show Matrix", in its Design pane — hidden until enabled in
  Settings — and in its Debug pane (`components/three-fiber/matrix-lines.tsx`,
  `components/n-links/matrix-lines.ts` in `the-via/app`). Every row is a pink line and every
  column a grey one, **all at once, unlabelled**; points are joined in screen order — rows by
  x, columns by y — not in column or row number order, so a line zigzags wherever the wiring
  does not follow the key positions; and the keys of **every** layout option are included
  (only encoders and decals are left out), so alternative keys stack and lines run through
  them. Its Key Tester also has a live "Test Matrix" mode.
- **Vial** draws no structure. Its **Matrix tester** tab lights keys on the board as they are
  pressed, polled every 20 ms, and asks for an unlock first.

### What it needs

- **The structure is definition data only**: each key's row and column (its KLE `"r,c"`
  legend) and the matrix size. No protocol, every VIA and Vial board, even with no board
  plugged in — and Nazg already has it.
- **The live test needs the firmware's consent**, deliberately: `id_switch_matrix_state`
  (via-vial-commands.md). Mainline VIA answers **all zeroes** unless built with
  `VIA_INSECURE`, or with `SECURE_ENABLE` and unlocked — QMK calls the alternative a "wannabe
  keylogger" — and all zeroes cannot be told from "nothing pressed", so the screen must say
  that if nothing lights, the firmware turns the test off. Vial needs protocol 3 or later
  and an unlocked board. It is cheap: `28 / ceil(cols/8)` rows per reply, the whole matrix in
  one request on most boards.

### One view, with rulers

One view, the board, with a **row ruler on the left and a column ruler on top**. (A first
draft had a second view, the matrix as a grid in the panel; one view proved far more legible.)

No selection:

![The matrix view with nothing selected](ui-design/matrix-view.svg)

A key selected and pinned — V, on row 3 and column 5:

![The matrix view with V selected](ui-design/matrix-view-selected.svg)

**Interactive version:** [ui-design/matrix-view.html](ui-design/matrix-view.html) — open it
in a browser; GitHub and Markdown previews show only its source.

- **Hover a key**: its row and its column light, on the board and in both rulers — the row
  in one colour, the column in another — with their keys **joined by the shortest links**
  (a minimum spanning tree over the key centres). Everything else dims. A row is a *set* of
  keys: its column numbers say which pin reads each key, not where the trace runs, so no
  order is drawn. A first build joined keys in number order, and on the Model F B104 — rows
  numbered out of screen order — a column became a zigzag from F2 down to Left Alt and back
  up (2026-09-29); VIA's screen order zigzags too, wherever a row is staggered. On a regular
  board the links are the straight line through the row.
- **Hover a ruler label**: that whole row or column.
- **Between two keys the focus stays** (2026-11-07, a tester's report: every key brightened
  as the pointer crossed a gap): it changes on another key or label, and goes when the pointer
  leaves the board.
- **The space bar says Space** here and in Diagnostics, where keys are found by name, not by
  shape -- blank everywhere else (2026-11-07, agreed 2026-10-27; tester-feedback.md, 4), unless it
  is narrower than 2u: a split's thumb space looks like its neighbours, so it is named on every view
  (Rico, 2026-11-16; tester-feedback.md, 15).
- **Click** pins the selection, to move the mouse away.
- **Positions with no key** — what the grid showed and the board alone cannot: with a row
  selected, the columns with no key in it are **struck through** in the column ruler, and
  the other way round. In the picture, C1 (the ISO key's position) and C12 on row 3, R4 on
  column 5.
- A ruler label is **centred on its key nearest the edge** — a column's on its top key, a
  row's on its leftmost — nudged apart so none overlap, counting one key per position, the
  first in the definition, so a key wired in parallel far away does not take the label. (The
  first build placed it at the average of its keys: a column's keys differ in width, so on the
  Concordia C3 sat right of Esc, above nothing — Rico, 2026-09-29.) On a regular board they
  line up with the keys; on a board whose wiring does not follow its
  layout — split halves numbered 5 to 9, a Model F's matrix — they cannot, the ruler is then
  an ordered list, and the drawn line shows where the row really runs.
- **Live test** (the strip: *Live test | Wiring* -- first, and what the view opens on, starting by
  itself whenever the view shows; Rico, 2026-10-18): keys turn green as they are seen, with a
  count — a checklist for a freshly soldered board. A ruler label turns green when its whole
  row or column was seen; one that stays grey points at that trace, and a key lighting
  unpressed points at ghosting from a missing diode. **A view of its own** (2026-09-29): no
  hover, no wiring lines, no dimming -- a first build kept the wiring under the test, and the
  two could not be told apart. The board under test types into Nazg meanwhile, so keyboard
  navigation is off while it runs.
- **The panel**: the status line, the seen count, what the definition says about its matrix
  (below), and *Close*, back to the keymap.

### The key test

The live test reads the switch matrix, which most VIA firmware refuses -- all released unless built
with `VIA_INSECURE` (Keychron builds every board so) or `SECURE_ENABLE` and unlocked, and the VIA
app has no unlock for QMK's secure mode. VIA's own Key Tester falls back on the browser's key events,
and draws a generic 108-key keyboard (`test-keyboard-definition.json`), not the board. Rico's idea
(2026-10-18): test with the keys the computer receives on a VIA board. Mockup:
[ui-design/key-test.html](ui-design/key-test.html).

Settled with Rico (2026-10-18):

- **Both ways, Nazg choosing.** Until a key is pressed, a firmware refusing its matrix cannot be
  told from a board at rest. The first press decides: shown by the matrix, the **switches** are
  tested; heard by the computer while two readings sent during the press show nothing, the firmware
  refuses its matrix and the **computer's keys** are tested. Replacing the matrix test outright was
  weighed and declined: on a board that answers it -- every Keychron -- the matrix is the better
  test, by position, whatever the keymap, ghosting and rollover included.
- **Which way, always said** (Rico): the panel's first line -- "Testing the switches", or "Testing
  what the computer receives" with why and what it cannot see -- and a tag at the strip's end,
  *Switches* in green or *Computer's keys* in the warning's colour.
- **The computer's keys test the keymap and the system as much as the switches**: a key sending
  nothing the computer reports -- a layer key, `KC_NO`, Boot, a macro, a mouse or system key -- cannot
  be tested, and is **hatched**; keys sending the same thing light together, **amber with a ?**. A
  mod-tap or a layer-tap is tested by its tap, a shifted key by its key (`model/NazgHostKeys.h`). A
  knob, which has no switch, can be tested only this way.

As built (2026-10-18):

- **Hatched from the start** (Rico, 2026-10-18, seeing it in the app): before the first press the
  keys the computer could not hear are hatched already, the line saying so; a board that turns out
  to report its switches loses the hatching at that press.
- **A board known not to report starts on the computer's keys**, the reason said: a locked Vial
  board ("click Locked in the header to test them"), a Vial protocol older than its matrix test, a
  matrix too wide for the one reply a firmware gives. Before, each was a failure message.
- **The window takes the keyboard** while the computer's keys are read, or awaited: Win and Alt+Tab
  reach Nazg as keys to test, Alt+F4 no longer closes it (`PlatformServices::takeKeyboard`, SDL's
  keyboard grab).
- **What arrives**: SDL's scancodes are the keyboard page's usages; the volume arrives on the
  keyboard page whichever page QMK sent it on, Play, Next, Previous and Stop on the consumer page.

Built (2026-10-26; seen working on Rico's boards, the F77 among them, the same day), after a tester's report on 0.1.0-test.5: he checks his layers at the end of
programming -- Fn and 1 sending F1, the navigation keys -- with VIA's Key Tester or SwitchHitter, both
reading what the computer receives. Nazg offered no such test on a board reporting its switches, and on
one that does not it matched the base layer only (`NazgMatrixView.cpp`): Fn and 1 lit nothing. Rico
answered him that a choice of test would come. Mockup: [ui-design/key-test.html](ui-design/key-test.html),
its second round.

- **The tag becomes a choice**: *Switches* or *Computer's keys* at the strip's end. Switches greyed
  once the board is known not to report them; chosen before that, the first press falls back and says
  why. Each test keeps what it has seen.
- **Computer's keys by default** (Rico, 2026-10-26), changing "Both ways, Nazg choosing" above: selected
  from the start on every board -- what most open the test for, after programming, layers included,
  and the same test whatever the firmware. Switches stay one click away, for a board just soldered:
  by position, ghosting and rollover, keys that send nothing -- why replacing them was declined, and
  still is. Nazg no longer works out a test before the first press.
- **Switches by default, the choice remembered** (Rico, 2026-11-16, changing the line above), after
  a tester's report: the computer's keys confused him -- two keys sending a comma lit together with a
  ? -- and he tests switches (tester-feedback.md, 17). The test picked at the strip's end is kept in
  `settings.json`, per user (`tools.keyTest`: `"switches"` or `"computer"`), and a fresh start takes
  it; a board that cannot report its switches still falls back, saying why, without changing it.
- **The computer's keys test the layer shown**: the layers in the strip, as Keymap's, while that test
  runs; the board draws the layer chosen, its transparent keys faint with ▽ and not counted. The
  computer cannot tell which layer is on, so a key received counts on every layer whose key sends it:
  the layer shown is a view, the count is per layer.
- **What arrived, said**: "Received F1: 1 on layer 1", or, when the layer shown lacks it, the layer that
  has it with a *Show layer n* button. **Not as built** (noticed 2026-10-27, writing the manual for
  `0.1.0-test.6`): the line names the lowest layer that has the key (`owners.front()`), and there is no
  button -- while the key is held the board shows that layer by itself. To build or to drop: Rico's. The switches test positions: no layers in the strip there.
- **The layer shown follows the key received** (Rico, 2026-10-26, the mockup's *Layer shown*): while
  a key received is down, the layer whose own key sends it -- not one passing it through a transparent
  key; released, back to the strip's layer at once (Rico: F1 released stayed on layer 1). A delay so a
  tap is seen was tried -- 0.5 s looked long, 0.25 s and 0.1 s offered -- and dropped (Rico): the
  violet tab and the line say the rest. The line keeps where the last key came from. A keycode several layers send keeps
  the layer shown if it is one of them, else the lowest. Nazg infers it: VIA and Vial do not report the
  active layer, but the computer reports releases as well as presses.
- **A layer followed is marked** (Rico, 2026-10-26): while the board shows a key's layer rather than
  the strip's, its tab is violet -- Behaviour's colour, which layer keys wear -- not the accent blue of
  a layer picked. The tab only (Rico): the plate tinted and outlined as well was offered and declined.
- **Declined: the layer shown as soon as Fn is held** (Rico, 2026-10-26). Fn sends nothing the computer
  hears, so on a board refusing its matrix -- the boards this test is for -- Nazg cannot know it is
  held. Where the switches are reported, reading them alongside would be exact only for `MO`: an `LT`
  key's hold depends on the firmware's tap-hold decision, and `TG`, `TO`, `DF` on a state Nazg did not
  see set. The layer already shows at the first key received under Fn, and the strip shows it before.

**Proposed** (Rico, 2026-11-30; tester-feedback.md, 25 and 31), mockup
[ui-design/key-test-switches.html](ui-design/key-test-switches.html), nothing built: on a Leyden Jar
board *Switches* read QMK's matrix through the Leyden Jar's own scan (`ReadLogicalMatrix`) -- answered
locked, so the F77 locked tests its switches -- with key output off while the board is open for them,
on again by the channel's farewell as in Diagnostics; **Key presses leaves Diagnostics**, which keeps
Signal levels alone. Settled before the mockup: a **tooltip** on a hovered key in the live test, every
board -- its name and QMK's row and column only, the controller's connectors left to Signal levels;
the test **stops while Nazg is in the background**, the keyboard typing again, and Diagnostics does the
same. Lost: QMK's matrix and the controller's read side by side for one press (item 7). Chosen in the
mockup (Rico, 2026-11-30): key output off said on its own line, in the warning's colour, under the
method's two; the tooltip "D · row 2, column 3"; Diagnostics with no strip. **Only a Leyden Jar board
turns key output off** (Rico): on every other board the switches test leaves the keys typing, as before,
and does not pause in the background. **Built** 2026-11-30 (`NazgMatrixView.*`,
`NazgDiagnosticsSection.*`; the background, minimized too, told by the shell through
`Section::InBackground()`) -- seen working on the F77 (Rico, 2026-11-30): the switches tested
locked, key output off, the keyboard typing in another window and while Nazg is minimized. The pause
failed at first: ImGui's `io.AppFocusLost` lasts one frame, and minimized no frame runs.
Diagnostics' page setting (`tools.diagnostics.page`) went with its strip, an older file's key kept
unread.

### What the definition says about its matrix

Nothing here prevents anything: every definition loads and draws as before. The matrix view
only says what it finds, in its panel, and nothing is checked on import — an ordinary user
could do nothing about it. Decided with Rico 2026-09-29, after a scan of all 3513 of VIA's
official definitions (2029 V3, 1484 V2) with Nazg's parser:

| Situation | In the official definitions | Shown as |
|---|---|---|
| **Keys at different spots on one position** | 88 definitions (49 V3), 126 pairs | **A fact.** Two switches wired in parallel to one position are a legitimate design, unusual as it is (Rico): pressing either closes the same switch. Hovering one lights both, and the panel says "2 keys at row 5, column 11" rather than naming one. |
| **Two keys drawn exactly on top of each other** | 10 of those pairs (AEKISO60, TIDBIT…) | **A note.** Invisible on the board, so almost certainly a leftover copy in the definition. |
| **A key outside the matrix size** | none — VIA's registry rejects it (`validateKeyBounds()`, `the-via/reader`) | **A warning.** The firmware has no such position: that key can never be read, remapped or tested. Only an imported file or a Vial board can bring one. |
| **Positions no key uses** | 3015 definitions (86%), 12% of all cells | **Nothing.** Normal on most boards; the rulers already strike them through for the row or column in focus. |

QMK checks the same things at build time — keys inside the matrix, no position twice in one
`LAYOUT` (`lib/python/qmk/info.py`) — but in `keyboard.json`, not in the VIA definition, which
it never reads. Nothing ties the two files together, so a firmware that builds cleanly can ship
a definition with a mistyped `"r,c"`.

## The console

**Deferred, very low priority** (Rico, 2026-10-18): it is QMK Toolbox's job, and Nazg need not take
it over. The design below stays for if that changes.

The text a QMK firmware prints — `print`, `uprintf`, `dprintf` — shown in Nazg, so debugging
a firmware needs no second app. Today that app is QMK Toolbox, whose output cannot be selected
or copied, or PJRC's `hid_listen`.

**Off by default, three ways.** The *Console* button exists only on a board that has a
console interface; the drawer is **closed at every start**, like "Show all HID devices"; and
Nazg **does not open the console interface at all** until the drawer is opened — nothing is
read, nothing is kept, until the user asks.

![The console button in the header, drawer closed: the default](ui-design/console-closed.svg)

![The console drawer open under the keymap](ui-design/console-open.svg)

### What QMK sends

`CONSOLE_ENABLE` adds a **second HID interface** to the board, next to VIA's raw HID one
(`0xFF60`/`0x61`): usage page **`0xFF31`**, usage **`0x74`** — PJRC's Teensy convention,
the one QMK Toolbox and `hid_listen` listen on. It goes **one way**, board to host: the text
in 32-byte input reports, buffered by `sendchar()` and flushed by `console_task()`. There
are no commands — the board cannot be asked anything through it, and `dprintf` prints only
while the firmware's `debug_enable` is set, which the firmware sets itself (in code, or with
the `DB_TOGG` key). Vial is QMK underneath and sends the same. (QMK:
`tmk_core/protocol/usb_descriptor.c`, `tmk_core/protocol/chibios/usb_main.c`,
`docs/faq_debug.md`.)

### What it takes

- **Transport**: a second open handle on the same board, and a reader for reports that
  arrive unasked. Today's transport does request and response only; the architecture
  already puts "async request/response + unsolicited messages" in the transport, and this is
  its first use. **No protocol code** — plain text, no VIA or Vial involved.
- **Pairing the interface with the board**: hidapi lists it as a separate entry. It is
  attached to the open board by VID:PID, HID strings and serial number. Two identical boards
  without a serial number are ambiguous; Nazg then asks which.
- **Boards without VIA**: a board with only `CONSOLE_ENABLE` can be listened to as well — a
  *Console* button on its row of the keyboard list, among the interfaces "Show all HID
  devices" reveals.
- **Surviving a reflash**: the console is for firmware work, so the board goes and comes
  back often. The log is kept, marked where the board left and returned, and the console is
  reattached to the same board by itself — which the hotplug built 2026-10-16 provides
  (see "Hotplug").
- **Text that can be selected and copied** — what QMK Toolbox lacks. ImGui has no selectable
  text for free: lines are selected with its multi-select (click, shift-click, Ctrl+A),
  **Copy** takes the selection, **Save…** writes the log to a file. Also **Pause**, **Clear**,
  a filter, timestamps, and a cap on the number of lines kept, so a chatty board cannot use
  up memory.
- **Privacy**: with the firmware's `debug_keyboard` on, QMK prints every keyboard report it
  sends to the host (`tmk_core/protocol/host.c`) — the log can hold all that was typed. It lives **in memory only**, is written to disk only by
  *Save…*, and is gone when Nazg closes.

### Where it sits

**A drawer at the bottom of the window**, like an IDE's terminal: the regions above shrink
and stay usable. Not a section, and not a view replacing the main area like the matrix view —
the point is watching the output *while* using the keymap or the matrix live test. It opens
from the *Console* button in the header.

The same drawer could later show logs from other sources: XAP's log broadcasts, ZMK's USB
logging — which is a serial port, not HID, so it needs a serial transport, the one a ZMK
Studio backend needs anyway. Flashing, QMK Toolbox's other job, is not part of this.

## The application icon

Settled by Rico, 2026-10-16, in [app-icon.html](ui-design/app-icon.html) -- eight drawings
compared, then the chosen one refined; the defaults of its "H, refined" card are the icon.

**A ring holding a rune, on a keycap.** A spherical keycap seen from above, the rim of its dish
the ring -- *nazg* means "ring" -- and inside it **ᚾ**, *naudiz*, the Elder Futhark *n*: Nazg's
initial. Elder Futhark is public domain, in Unicode's Runic block, and the source Tolkien drew his
own runes from; Tolkien's scripts (Tengwar, Cirth) and anything like the Ring's inscription are
left alone -- the name, one word of Black Speech, is as far as Nazg goes.

- **Shapes**: two strokes and a circle, no lettering -- why it reads at 16 px. The rune stands
  inside the ring with round ends, regular weight.
- **Colour**: the ring and the rune **Nazg blue** (the accent, `#4296fa` in the middle of its
  gradient), on a **light keycap** -- one icon for light and dark desktops.
- **Light from the top left**, everywhere: the ring's gradient, the walls, the face, the concave
  dish (dark where its rim hides the light), the rune's shadow in the dish. Gradients
  **dramatic** -- their light ends pushed towards white, their dark ends towards black.
- **Small sizes drawn for their grid**: below 64 px the rune's stave is an even number of whole
  pixels, centred, so it is a sharp column -- the .ico holds a drawing per size (16, 24, 32, 48)
  rather than the 256 px one scaled. The dish's shading starts at 64 px.
- **Tried and dropped**: gold (weighed against blue), silver (illegible), an outline round the
  keycap (blurrier small), walls in perspective, a shadow under the keycap (seen only on light
  desktops), the rune through the ring, carved ends, bold.

## Open points

**The points about the board's look -- which sections fold the board away, folding the section
column, row labels on rows that share a line, the matrix view's layout options -- wait until the
look is built** (Rico, 2026-10-03): they are judged on the real thing, not on a mockup.

- **A tap dance holding a Shift chord** (Rico, 2026-10-10, on the Model F: tap A, hold Shift+A) --
  drawn "Shift+A" over A, as any shortcut held. Kept for now, Rico not sure it is right. The other
  choice: a Shift-only hold shows the character it types ("!" for Shift+1), letters staying
  "Shift+A".
- **Plugin delivery** — see "Plugins".
- **The display's scale follows the window's display** (built 2026-11-07, after a tester's report
  on two monitors of 300 % and 150 %: tester-feedback.md, 2). Two scales:
  - **The UI scale** -- the OS's content scale, Windows' 125% or 150%, GNOME's and KDE's scaling:
    `Main.cpp` reads `SDL_GetDisplayContentScale()`, App applies it, `ApplyWindowSizes()`
    (`ui/NazgTheme.cpp`) -- `ScaleAllSizes()` for every padding, spacing and rounding, and
    `FontScaleDpi`, which ImGui 1.92 multiplies every font size by. Nazg's own drawing multiplies
    its pixel constants by `FontScaleDpi`, about 45 places; keep it so.
  - **The pixel density** -- macOS Retina, a browser's `devicePixelRatio`: the window asks for
    `SDL_WINDOW_HIGH_PIXEL_DENSITY`, ImGui's SDL3 backend reads the framebuffer scale every frame
    and ImGui 1.92 draws its glyphs at it, so text is sharp with nothing of Nazg's. macOS: content
    scale 1, density 2; Windows: the other way round.

  **How it follows**: every frame, before ImGui's, `Main.cpp` asks the content scale of the display
  the window is on (`WindowContentScale()`: `SDL_GetDisplayForWindow()`, never
  `SDL_GetWindowDisplayScale()`, which multiplies in the pixel density) and hands it to
  `App::OnDisplayScaleChanged()`, which does nothing for the same scale. Asked rather than taken
  from SDL's scale events: those wait in the queue while Windows runs its own loop during a drag,
  and the window opening on its saved display needs no event of its own. A new scale starts from a
  fresh `ImGuiStyle` -- `ScaleAllSizes()` multiplies every size the style holds, those
  `ApplyWindowSizes()` does not set too, so applying it twice would compound -- and the theme's
  colours are put back the next frame. Everything else already followed: the column's width and the
  board's height are kept unscaled, the window's minimum size is worked out every frame, ImGui 1.92
  draws fonts at the new size on demand, and SDL keeps the window's saved size when it places it on
  another display. Settings' About says the scale in use.
  **Seen** (Rico, 2026-11-07): Windows' scaling changed while Nazg ran, back and forth -- the sizes
  follow at once, the theme kept. Two monitors of different scales need the tester. **Unseen too**: the
  web build on a high-DPI display, a browser's zoom (which should scale Nazg as any page), and
  scaling on Linux at all -- the KDE tester's run said nothing of it.
- **Dragging the window jitters on a 60 Hz display** (Rico, 2026-10-06, on Windows; smooth at
  144 Hz, and Visual Studio or the Claude app stay smooth on the same screen). Found by bisecting:
  - **Not Nazg's code.** A bare SDL3 window with an SDL_GPU swapchain, presenting every frame,
    does it too; the same window without a swapchain, or with one that has not presented for a
    while, drags smoothly. D3D12 or Vulkan, VSYNC or MAILBOX, two or three swapchain buffers
    (`SDL_SetGPUAllowedFramesInFlight`): no difference.
  - **It is the presenting *before* the drag.** Drawing nothing during the drag still jitters;
    a window idle for a few seconds does not, and a drag turns smooth after 2-3 s without
    presents. Nazg itself keeps up: every move -- one a millisecond, with a 1000 Hz mouse --
    was handled on time, and nothing in SDL's move handling is slow.
  - **Likely, not confirmed:** Windows moves a window that presents steadily onto a hardware
    overlay (independent flip, MPO), whose movement stutters with some drivers, and takes it off
    after a few idle seconds. PresentMon's "Present Mode" column would confirm it.
  - **Not done:** drawing only on demand would avoid it while idle, but goes against ImGui's
    immediate mode and every poll, flash and coroutine that relies on a steady frame (Rico,
    2026-10-06). What remains is outside Nazg: the GPU driver, or the system's MPO setting.
  - **Kept from it:** a frame drawn from inside Windows' move-and-resize loop no longer waits for
    VSYNC (`Main.cpp`, `drawFrame`): it is skipped when no swapchain texture is ready. Windows'
    timer ticks there every ~16 ms, though SDL asks for 10 -- hard-coded, no hint changes it.
- **Which sections fold the board away**, and whether folding it confuses more than it helps.
- **MIDI in the picker's Devices tab**: the basic set is offered on every board. A Vial definition
  says `"midi": "basic"` or `"advanced"` (vial-gui shows MIDI keys only then); whether Nazg
  hides MIDI without it, and offers the advanced set with it, is to decide when it is built.
- **Folding the section column to icons in a narrow window** (Rico, 2026-10-03). The column is
  150 px, shown on every board with more than one section -- most Vial boards, once Macros, Tap
  Dance and Combos are sections -- and with the 9 px floor it is what pushes a TKL past a 1280 px
  window ("The floor is on the header"). Icons only, about 40 px, would give that back.
  **Settled 2026-10-06: the list stays.** The mockup `ui-design/section-column.html` set the 150 px
  list beside a navigation rail (icon over a two-line label, 76 px) and icons only (44 px, the
  label on hover), on real section lists up to NEVEREST 60's eleven; Rico, who had pushed for
  icons only: the list looks better. **Icons: Tabler** (MIT), chosen over Lucide and Phosphor in
  the same mockup.
  **Then made resizable** (Rico, 2026-10-09, tried in the same mockup): the list stays the
  default, **180 px** wide so "Switch Configuration" (170 px) and every other label show whole, and each user folds it if they want the room. A bar on the column's edge drags the
  list between **120 and 200 px** -- 200 fits every custom menu label in VIA's registry, the
  longest ("PMK Custom Settings") 174 px -- and dragged below **100 px** the column snaps to
  **icons only, 44 px**: the group headers go, the lines between groups stay, every label shows
  on hover. **No width in between**: labels cut to a few letters would be the worst of both, so
  between 100 and 120 px the edge holds at 120. Dragging back past 100 px unfolds it; a
  **double-click on the edge** folds or unfolds it at once. One width for every board, kept in
  `settings.json`. Manual only: the column never folds by itself when the window narrows.
- **Nazg's sections, then the board's menus** (Rico, 2026-10-06, in the same mockup): the
  sections Nazg provides -- Keymap, Layout, Macros, Lighting as VIA or Vial build it in, Vial's
  features -- come first; a VIA V3 definition's custom menus (`{label, content}` entries of
  `menus`) follow after a separator, in the definition's order, even when one is named like a
  Nazg section: NEVEREST 60's Tap Dance, Combos and QMK Settings are cipulot's own, on value
  channels 7-12 that VIA does not define. **Tools** -- sections that are neither, such as the
  Leyden Jar diagnostics (see "Plugins"), compiled in or a plugin later -- form a third group,
  **last** (Rico, 2026-10-06). **Each group opens with a text header** -- **the protocol's name,
  *VIA* or *Vial*, for Nazg's sections**, ***Board*** for the definition's menus, *Tools* -- with
  a line before every group but the first; **a group the board lacks takes no room**, no line
  and no header, and a board with only
  Nazg's sections shows no header at all. The headers also settle two entries sharing a name or
  an icon -- Vial's Tap Dance and a board's own, Lighting and Indicators: their group tells them
  apart. **The matrix view joins the Tools group** while *Advanced tools* is on (Rico,
  2026-10-09), last, with Tabler's `chart-grid-dots`; the board menu's "Show matrix…" is gone.
- **A custom menu's icon** (Rico, 2026-10-06), first match wins:
  1. later, an `icon` field on the menu in the definition (step 5) -- the author's choice;
  2. **a table keyed on the label**, kept by us: labels repeat across a family (cipulot's
     "Switch Configuration" is one menu on about 55 boards), and VIA's registry has only 22;
  3. **then VID:PID + label**, for labels the table does not know -- "Advanced Features" or
     "Custom Features" on one board;
  4. the keyword rule of the mockup's table;
  5. a monogram.
  Tables 2 and 3 are data, so they could live with the definitions in the community
  repository (via-registry.md, "Sharing") rather than in a Nazg release. "Switch Configuration"
  (actuation points, Rapid Trigger, calibration) wants a travel icon, not the magnet:
  `arrow-bar-to-down`, a key pressed to a point (below).
- **The icon of every section: settled** (Rico, 2026-10-09), in the review mockup
  `ui-design/section-icons.html` -- every kind of section with Tabler candidates, the column
  previewed at 18 px; the names are Tabler 3.47.0's outline set. A board's own Tap Dance, Combos,
  QMK Settings and Lighting take the icon of Nazg's section of that name; the group header tells
  them apart.

  | Group | Section or label | Tabler icon |
  |---|---|---|
  | Nazg's | Keymap | `keyboard` |
  | | Layout | `layout` |
  | | Macros | `player-play` |
  | | Lighting (VIA's built-in menus, Vial's; a board's "Lighting") | `bulb` |
  | | Audio (VIA's `qmk_audio`) | `volume` |
  | | Tap Dance | `hand-click` |
  | | Combos | `arrows-join` |
  | | Key Overrides | `replace` |
  | | Alt Repeat Key | `repeat` |
  | | QMK Settings | `adjustments-horizontal` |
  | Board | Switch Configuration (55 definitions) | `arrow-bar-to-down` |
  | | DKS (51) | `gauge` |
  | | Controller (51) | `device-gamepad-2` |
  | | System (51), Board System (13) | `settings` -- shared: the same meaning, never on one board |
  | | SOCD (50) | `arrows-left-right` |
  | | Indicators (22) | `circle-dot` -- not Lighting's bulb, which a board with both would show twice |
  | | Advanced Features (12) | `sparkles` |
  | | Custom Features (3) | `components` |
  | | PMK Custom Settings (2) | `adjustments-horizontal` |
  | | Haptic Feedback (2) | `device-mobile-vibration` |
  | | Knob (1); the keywords encoder, dial | `rotate-clockwise` |
  | | Display (no label yet; the keywords display, OLED, LCD, screen) | `device-desktop` |
  | Tools | Device (every board's; 2026-10-18, proposed with the section, not reviewed) | `cpu` |
  | | Diagnostics (the Leyden Jar's) | `activity` |
  | | Matrix -- if the matrix view joins Tools, still open | `chart-grid-dots` |
  | | A plugin bringing no icon of its own | `puzzle` |

  Every custom label in VIA's V3 definitions is in the table, which is the label table of the
  lookup above; a label it lacks still falls to VID:PID + label, the keywords, then a monogram.
- **Row labels on a board whose rows share a line** (Rico, 2026-10-01, from the mockup): on
  the Model F, R3 and R4 both have their leftmost key on the Caps Lock row, so spreading them
  apart puts R4 between two rows and nudges R2 off its own. To revisit when the board's look
  is built -- one idea: rows sharing a line sit side by side on it, "R3 R4".
- **The matrix view's layout options**: it draws the board's stored choice, as the
  many-candidates preview does, and the keys of the other choices are not shown — the first
  build's default, which the panel states. How those keys could show is still open.
- **"Export definition…"**, for investigation and debugging only: put in the board menu,
  under the definition items, with the workspace frame. Moves to the Advanced submenu with
  *Advanced tools* (2026-09-29), built the same day.
- The three suggestions Rico accepted with the screens, worth confirming in use: opening a
  lone board directly; listing only the sections a board has; Settings replacing the main
  area rather than opening a dialog.
- **The interface's language** (Rico, 2026-09-29): a future feature -- the text of Nazg itself
  in another language, chosen in Settings. Not built, but it shapes the design as a whole, so
  the screens should not rule it out. What it asks of them, as far as seen today:
  - **No fixed text widths.** A translation runs longer -- German often by a third -- so a
    button, a strip entry or a panel line is sized by its text, and long lines wrap (the matrix
    panel already does).
  - **Whole sentences, not pieces.** "Seen 3 of 20 keys" built from fragments cannot be
    translated: word order and plurals differ. A message is one format with its numbers in
    it, and the numbers can move.
  - **An ImGui label is also its ID.** Translated, the ID would change with the language; a
    widget whose label is shown text needs a fixed `##id`.
  - **The font must cover the script.** The system font loaded in `Main.cpp` is a first draft;
    ImGui 1.92 loads glyphs as they are needed, but only from fonts it was given. A Chinese,
    Japanese or Korean interface needs CJK fonts for its own text -- the legends need none
    (2026-10-03) -- added with that translation: a font-loading change in `Main.cpp`, nothing
    structural. How they are delivered -- bundled, fetched on first use, or the system's --
    weighs their size and is decided then.
  - **Right-to-left scripts are out of reach**: ImGui has no bidirectional text or shaping.
  - **What is not translated**: keycode names (`KC_ESC`), and legends, which already follow
    the host layout -- a separate setting from the interface's language. What a board or a
    definition names -- a keyboard, a layout option, a VIA menu -- comes as its author wrote it.
