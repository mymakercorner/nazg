// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Rico <rico@mymakercorner.com>
//
// Section - one part of an open board's screen: Keymap, Macros, a plugin such as the Leyden
// Jar diagnostics. ui-design.md, "What a section provides".
//
// The regions never move and Nazg draws every one of them -- the section column, the strip,
// the board, the panel (ui/NazgWorkspace.h). A section only fills them, with four things:
//
//   1. its strip entries, or none;
//   2. what the board shows, and what a click on it does (ui/NazgBoardDescription.h);
//   3. its panel;
//   4. which boards it appears for -- decided before it is made, from what the board reports,
//      by PlanSections() (ui/NazgSectionPlan.h), not by the section.
//
// Compiled in for now. How third-party sections will be delivered is open (ui-design.md,
// "Plugins"); two very different sections test the contract before that is chosen.
//
// A section lives exactly as long as the board it was made for is open and loaded: a new
// load makes new sections, so anything a section keeps a reference to -- the Keyboard, the
// transport -- outlives it.

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "model/NazgGameController.h"
#include "ui/NazgBoardDescription.h"
#include "ui/NazgIcons.h"

namespace nazg
{
    // The section's own row of choices, above the board: layers in Keymap, slots in Macros,
    // modes in the Leyden Jar diagnostics.
    struct Strip
    {
        std::string              label;     // "Layer"
        std::vector<std::string> entries;   // none: the strip is absent
        size_t                   chosen = 0;

        // Entries holding changes not written to the board yet: a dot on their corner, in the
        // warning's colour -- Macros' unsaved slots. Shorter than `entries`: the rest are not.
        std::vector<bool> changed;

        // Entries holding nothing -- an empty macro slot: outlined, unfilled, their words muted,
        // unless chosen -- a solid outline (Rico, 2026-10-10: dashes added little, and cost many lines). Shorter than `entries`: the rest are not.
        std::vector<bool> empty;

        // Entries kept but unused -- a key override switched off: their words struck through.
        // Shorter than `entries`: the rest are not.
        std::vector<bool> struck;

        // A second row of choices after the entries, under its own label: the layers the Matrix
        // view's live test shows (ui-design.md, "The key test"). `groupMarked`: an entry shown for
        // another reason than being picked -- the layer a key received came from -- in Behaviour's
        // violet, the colour layer keys wear (Rico, 2026-10-26). Empty: no group.
        std::string              groupLabel;
        std::vector<std::string> group;
        size_t                   groupChosen = 0;
        std::optional<size_t>    groupMarked;

        // A choice at the strip's right end, under its own label, the chosen one in green or, with
        // `choiceWarning` set for it, the warning's colour -- how the live test reads the board
        // (Rico, 2026-10-26; a tag only, from 2026-10-18). `choiceDisabled`: why an entry cannot be
        // chosen, said on hover; empty, or shorter than `choices`: it can. Empty: no choice.
        std::string              choiceLabel;
        std::vector<std::string> choices;
        size_t                   choiceChosen = 0;
        std::vector<bool>        choiceWarning;
        std::vector<std::string> choiceDisabled;

        // At the strip's right end too, where there is no choice: a line of words -- muted, or the
        // success colour when it is news (`noteIsNews`), the warning's with `noteIsWarning` -- and
        // buttons after it: the Switches section's full travel, what was written, Calibrate and Reset
        // profile (Rico, 2026-11-23: no line of the panel for them). Empty: neither.
        std::string note;
        std::string noteTip;
        bool        noteIsNews    = false;
        bool        noteIsWarning = false;
        std::vector<std::string> actions;
        bool                     actionsDisabled = false;
    };

    // The column's groups (ui-design.md, "Nazg's sections, then the board's menus"): the sections
    // Nazg provides for the protocol, headed by its name -- VIA or Vial -- then the board's own
    // menus from its definition, headed "Board", then the tools, headed "Tools": Device, the Leyden
    // Jar diagnostics, the matrix view.
    enum class SectionGroup
    {
        Protocol,
        Board,
        Tools,
    };

    class Section
    {
    public:
        virtual ~Section() = default;

        // Its row in the section column: the name, its icon -- Icon::None draws a monogram of the
        // name -- and the group it is listed in.
        [[nodiscard]] virtual std::string_view Name() const = 0;
        [[nodiscard]] virtual Icon             ColumnIcon() const { return Icon::None; }
        [[nodiscard]] virtual SectionGroup     Group() const { return SectionGroup::Protocol; }

        // 1. The strip, the entry the user picked in it, and the one under the mouse -- told
        // every frame the strip shows, before DescribeBoard(), none when the mouse is elsewhere:
        // Keymap peeks at a hovered layer.
        [[nodiscard]] virtual Strip DescribeStrip() const { return {}; }
        virtual void OnStripChosen(size_t /*entry*/) {}
        virtual void OnStripHovered(std::optional<size_t> /*entry*/) {}

        // An entry of the strip's group, or of its choice, clicked -- one not chosen already.
        virtual void OnStripGroupChosen(size_t /*entry*/) {}
        virtual void OnStripChoice(size_t /*entry*/) {}

        // A button at the strip's right end, clicked.
        virtual void OnStripAction(size_t /*action*/) {}

        // 2. The board. Every frame, `board` arrives as the board's definition draws it
        // (DescribeKeyboard()); the section fills it in -- or replaces its keys, to draw
        // something else. After drawing, it hears what the mouse did there.
        virtual void DescribeBoard(BoardDescription& board) = 0;
        virtual void OnBoardEvents(const BoardDescription& /*board*/, const BoardEvents& /*events*/) {}

        // 3. The panel: ImGui, into the region Nazg sized for it. The only colours a panel
        // may use are the named ones, ui/NazgTheme.h.
        virtual void DrawPanel() = 0;

        // Work it started that has not finished -- a write in flight, which refers to the
        // section and the board. Nothing closes or reloads the board while it is busy.
        [[nodiscard]] virtual bool IsBusy() const { return false; }

        // Busy only polling: readings asked again and again to keep the view current -- the Leyden
        // Jar diagnostics' -- which nothing waits on. It holds nothing back: whatever needs the
        // board stops it through WhileHidden() and waits for IsBusy() to end, a reading at most.
        [[nodiscard]] virtual bool IsPolling() const { return false; }

        // The user stays here until it is over -- a calibration, the board typing nothing meanwhile: the
        // header, the column and the strip wait. Quitting does not: WhileHidden() ends it.
        [[nodiscard]] virtual bool HoldsScreen() const { return false; }

        // Every frame another section is shown instead, or the board is not shown at all -- Settings,
        // the unlock -- or Nazg waits to do something else with the board: time to stop what runs
        // only while this one shows -- the matrix view's live test, the diagnostics' polling, which
        // keep the board open. Called in a frame, DescribeBoard() in that frame starts nothing.
        virtual void WhileHidden() {}

        // Every pass of the frame loop, minimized too, before the frame: whether Nazg is in the background
        // -- another window in front, or minimized. A Leyden Jar board's key output, off while the key test
        // or the diagnostics read it, must come back on then, so the keyboard types in the window in front
        // (Rico, 2026-11-30): those close the board here, and open it again in front.
        virtual void InBackground(bool /*inBackground*/) {}

        // A key of the computer's, pressed or released, as USB numbers it (model/NazgHostKeys.h):
        // every one, to every section, each acting on it only while it listens -- the matrix view's
        // live test, Keymap's Press a key.
        virtual void OnHostKey(uint32_t /*usage*/, bool /*down*/) {}

        // It reads the computer's keys: the window takes the keyboard -- Win and Alt+Tab reach Nazg,
        // Alt+F4 does not close it -- and keyboard navigation is off, so no key it reads drives the UI.
        [[nodiscard]] virtual bool WantsComputerKeys() const { return false; }

        // It shows what the computer receives from the board's own game controller -- the Switches
        // section's gamepad test: the shell reads its controllers while one section wants it, and every
        // frame tells it what it read.
        [[nodiscard]] virtual bool WantsGameController() const { return false; }
        virtual void               OnGameController(const GameControllerReading& /*reading*/) {}

        // The board was sent away by a command it never answers -- to its bootloader, or erased and
        // restarting: what the keyboard list says of it, empty while it is here. Nazg closes the
        // board then, as when it is unplugged -- a restart can be too quick for hotplug to see.
        [[nodiscard]] virtual std::string BoardLeft() const { return {}; }

        // The board was changed under the other sections -- its keymap put back, its macros emptied
        // (the Device section): true once, and Nazg loads the board again, asking first about
        // changes not written yet.
        [[nodiscard]] virtual bool TakeBoardChanged() { return false; }

        // A file the section made for the user to save -- the Diagnostics' report: once, and Nazg
        // asks where, as Export definition... does.
        struct FileToSave
        {
            std::vector<uint8_t> bytes;
            std::string          name;        // what it is, said when it is written
            std::string          suggested;   // the file name offered
            std::string          kind;        // the save dialog's filter: "Diagnostics report"
            std::string          extension;   // and its extension, without the dot: "html"
        };
        [[nodiscard]] virtual std::optional<FileToSave> TakeFileToSave() { return std::nullopt; }

        // Changes not written to the board yet -- Macros writes by Save (ui-design.md, "The Macros
        // section"). Kept while the user moves between sections; before the board is closed or
        // Nazg quits, the user is asked: Save, which starts the write -- wait for IsBusy() to end --
        // or Discard. `UnsavedSummary()` names them: "M3 and M5".
        [[nodiscard]] virtual bool        HasUnsavedChanges() const { return false; }
        [[nodiscard]] virtual std::string UnsavedSummary() const { return {}; }
        virtual void                      SaveChanges() {}
        virtual void                      DiscardChanges() {}
    };
}
