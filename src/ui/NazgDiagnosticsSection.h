// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Rico <rico@mymakercorner.com>
//
// DiagnosticsSection - the Leyden Jar controller's own diagnostics (ui-design.md, "Plugins"), in the
// column's Tools group on every board that answers its protocol: what Rico's Leyden Jar Diagnostic
// Tool does, inside Nazg. The two mockups settle every detail: ui-design/diagnostics-section.html
// (the modes, Device, Key presses) and ui-design/key-health.html (Signal levels).
//
// Three modes in the strip, Signal levels first, opening as last left -- at first on Signal levels, the
// Leyden Jar Diagnostic Tool's Level Monitor, which is what its owners come for (Rico, 2026-11-17;
// tester-feedback.md, 24; before, Key presses, first in the strip):
//
//   - Signal levels: which keys may not be recognised, now and then or at all -- the board coloured
//     by verdict, the keys to look at as bars, the whole board as one dot per key or the controller's calibration one row per bin (the Bin map), a key's last
//     presses side by side (model/NazgKeyHealth.h); the threshold margins the verdicts are judged by,
//     and the tool's numbers on every key under its name -- max, now, min and the bin -- always: the
//     Levels button that switched them is gone (Rico, 2026-11-17; tester-feedback.md, 25). All of it
//     without Advanced tools: Diagnostics is an expert's section itself (Rico, 2026-10-17);
//   - Key presses: the keys down now, and every key seen since the mode opened, counted -- on the
//     board, QMK's matrix or the controller's, the choice on the panel's first line;
//   - Device: the controller's, Vial's and USB's information, Enter bootloader, Erase EEPROM.
//
// Key output is off for as long as the section shows, every mode: the keys pressed while testing
// send nothing to the computer. The firmware keeps it in RAM; on again is the channel's farewell
// (leydenjar::Protocol::TurnKeyOutputOffUntilClosed()), so every path that closes the board turns
// it on -- another section, Settings, another board, a reload, quitting, the transport's shutdown.
//
// The board stays open while the section shows, and a mode polling asks again as soon as its last
// reading is back -- no fixed rate: a level reading is the firmware's sweep, 136 ms, then a read
// per controller column; a scan and its rows some 20 ms. Each reading goes to the transport as one
// series (DeviceChannel::RequestSeries()), so it takes the board's time and not one frame per
// round trip. Polling holds nothing back (Section::IsPolling()): leaving stops it.
//
// A controller wired to no matrix -- every threshold at the firmware's sentinel -- is said in one
// sentence in both monitors, the board plain; Device stays as it is.
//
// ImGui only, no SDL: compiled into the application, not into nazg_core.

#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "imgui.h"

#include "adapters/leydenjar/NazgLeydenJarProtocol.h"
#include "adapters/vial/NazgVialProtocol.h"
#include "async/NazgTask.h"
#include "library/NazgDefinitionChoice.h"
#include "model/NazgKeyHealth.h"
#include "model/NazgKeyboard.h"
#include "transport/NazgDeviceChannel.h"
#include "transport/NazgHidTransport.h"
#include "ui/NazgSection.h"

namespace nazg
{
    class DiagnosticsSection : public Section
    {
    public:
        // The board at `path`, drawn by `keyboard`, which gives the legends -- layer 0's -- and
        // `identity`, its USB description; `definition`, the definition's bytes, for a recording. The
        // transport, the keyboard, the settings and the bytes outlive the section.
        DiagnosticsSection(HidTransport&               transport,
                           std::string                 path,
                           const Keyboard&             keyboard,
                           const LegendSettings&       legends,
                           SafeMargins&                safeMargins,
                           std::string&                page,
                           DeviceIdentity              identity,
                           const std::vector<uint8_t>& definition,
                           std::string_view            appVersion);

        DiagnosticsSection(const DiagnosticsSection&)            = delete;
        DiagnosticsSection& operator=(const DiagnosticsSection&) = delete;

        [[nodiscard]] std::string_view Name() const override { return "Diagnostics"; }
        [[nodiscard]] Icon             ColumnIcon() const override { return Icon::Activity; }
        [[nodiscard]] SectionGroup     Group() const override { return SectionGroup::Tools; }

        [[nodiscard]] Strip DescribeStrip() const override;
        void                OnStripChosen(size_t entry) override;

        void DescribeBoard(BoardDescription& board) override;
        void OnBoardEvents(const BoardDescription& board, const BoardEvents& events) override;

        void DrawPanel() override;

        [[nodiscard]] bool IsBusy() const override;
        [[nodiscard]] bool IsPolling() const override;

        // Stops polling once the reading in flight is back, and closes the board: key output on.
        void WhileHidden() override;

        // Sent to its bootloader, or erased and restarting.
        [[nodiscard]] std::string BoardLeft() const override { return m_Link == Link::Gone ? m_Message : std::string(); }

        // Save report...: Signal levels as one HTML file (report/NazgDiagnosticsReport.h).
        [[nodiscard]] std::optional<FileToSave> TakeFileToSave() override { return std::exchange(m_FileToSave, std::nullopt); }

    private:
        // In the strip's order: Signal levels first (Rico, 2026-11-17).
        enum class Mode
        {
            SignalLevels,
            KeyPresses,
            Device,
        };

        // What the board region draws: the definition's keys, or a plain grid of a matrix.
        enum class View
        {
            Board,
            QmkMatrix,
            Controller,
        };

        enum class Link
        {
            Closed,
            Opening,   // opened, the controller's information read, key output turned off
            Open,
            Failed,    // m_Message says why; the board is closed
            Gone,      // sent to its bootloader or erased: it is leaving
        };

        // One key of the board, as the monitors see it: its matrix cell and the controller's
        // position it is wired to, its threshold. One per cell: switches wired in parallel are one.
        struct Key
        {
            uint8_t     row              = 0;   // QMK's matrix
            uint8_t     column           = 0;
            uint8_t     controllerRow    = 0;
            uint8_t     controllerColumn = 0;
            bool        isMapped         = false;   // the controller has a position for it
            uint16_t    threshold        = 0;
            uint8_t     bin              = 0;
            std::string name;   // what it prints, or its position
        };

        // A row of the Signal levels' list: a key, or a weak controller column.
        struct ListRow
        {
            std::optional<size_t> key;   // into m_Keys
            std::optional<int>    column;
        };

        // In the strip's order: Bin map last (Rico, 2026-11-29; tester-feedback.md, 26).
        enum class ListTab
        {
            Keys,
            WholeBoard,
            BinMap,
        };

        [[nodiscard]] bool IsPollingMode() const noexcept { return m_Mode != Mode::Device; }
        [[nodiscard]] bool IsRequesting() const;
        [[nodiscard]] bool IsUnconnected() const;

        // The keys, again whenever the layout options change: from the board as the definition draws
        // it, its legends filled.
        void FindKeys(const BoardDescription& board);
        [[nodiscard]] std::optional<size_t> KeyAt(uint8_t row, uint8_t column) const;
        [[nodiscard]] std::optional<size_t> KeyAtController(uint8_t column, uint8_t row) const;

        // The board region: the definition's keys, or a matrix as a grid with its rulers.
        void DescribeGrid(BoardDescription& board, bool controller);
        void DescribeKeyPresses(BoardDescription& board);
        void DescribeLevels(BoardDescription& board);
        [[nodiscard]] std::optional<size_t> KeyOf(const BoardKey& key) const;

        // The section's work on the board.
        Task<void> Open();
        Task<void> Poll();
        Task<void> Leave(bool erase);
        void       Fail(std::string message);
        void       Close();

        void AddKeyPresses(const std::vector<uint32_t>& rows);
        void AddControllerPresses(const std::vector<uint8_t>& columns);
        void AddLevels(const std::vector<std::vector<uint16_t>>& levels);
        void Judge();
        void ClearReadings();

        // The panel, by mode.
        void DrawKeyOutputLine();
        void DrawUnconnected(const char* title, const char* what);
        void DrawKeyPressesPanel();
        void DrawLevelsPanel();
        void DrawSummary();
        void DrawKeyList();
        void DrawBarsHeader();
        void DrawBar(size_t key, ImVec2 at, float room);
        void DrawWholeBoard();
        void DrawBinMap();
        bool DrawKeyChip(size_t key, const char* id);   // clicked
        void DrawKeyLevels();
        void DrawFollowLine();
        void ClickKey(size_t key);
        void DrawDevicePanel();
        void DrawEraseQuestion();

        [[nodiscard]] std::vector<ListRow> ListRows() const;
        [[nodiscard]] std::string          TooltipOf(size_t key) const;
        [[nodiscard]] std::string          MoverOf(const JudgedKey& judged) const;   // the name of the key moving it, or empty
        [[nodiscard]] KeyTie               TieOf(const KeyCoupling& coupling) const;
        [[nodiscard]] bool                 AsksAnotherPress() const;   // the focused key, before its second press alone
        void                               DrawMovedBy(size_t key);
        [[nodiscard]] const KeyCoupling*   NamedCouplingOf(size_t key) const;
        [[nodiscard]] bool                 IsPressedNow(size_t key) const;
        [[nodiscard]] bool                 IsNotPressed(size_t key) const;   // not pressed yet: the Bin map's count

        HidTransport&         m_Transport;
        std::string           m_Path;
        const Keyboard&       m_Keyboard;
        const LegendSettings& m_Legends;
        SafeMargins&          m_SafeMargins;   // App's, for the session
        SafeMargins           m_JudgedMargins;  // those m_Health was judged by
        DeviceIdentity        m_Identity;

        // Save report...: the definition's bytes and Nazg's version ride along in it.
        const std::vector<uint8_t>& m_Definition;
        std::string                 m_AppVersion;
        std::optional<FileToSave>   m_FileToSave;
        void                        SaveReport();

        // Every key the board draws, decals left out, as found with m_Keys: for the report.
        struct Shape
        {
            via::DefinitionKey    geometry;
            std::optional<size_t> key;      // into m_Keys
            std::string           legend;
        };
        std::vector<Shape> m_Shapes;

        std::string& m_Page;                  // the setting: the mode as last left, by id
        Mode m_Mode         = Mode::SignalLevels;
        View m_View          = View::Board;   // Signal levels has no QMK matrix: it shows the board there
        bool m_HiddenThisFrame = false;       // WhileHidden() was called: nothing starts this frame

        // The board, open while the section shows.
        Link                            m_Link = Link::Closed;
        std::string                     m_Message;
        std::optional<HidDeviceChannel> m_Channel;
        Task<void>                      m_Request;
        bool                            m_StopPolling = false;
        bool                            m_Leaving     = false;   // the bootloader or the erase, being sent

        // What the controller and Vial said of themselves.
        leydenjar::ControllerInfo     m_Info;
        std::optional<vial::Identity> m_Vial;
        uint32_t                      m_DefinitionSize = 0;
        LevelScale                    m_Scale;

        std::vector<Key>     m_Keys;
        std::vector<uint8_t> m_KeysSelection;   // the layout options m_Keys were found for

        // Key presses: by QMK's matrix row, bit n column n; by controller column, bit n row n.
        std::vector<uint32_t> m_PressedNow;
        std::vector<uint32_t> m_Seen;
        std::vector<uint8_t>  m_ControllerNow;
        std::vector<uint8_t>  m_ControllerSeen;

        // Signal levels: every reading since the mode opened, by controller position
        // ([column * rows + row]), and when each came.
        std::vector<std::vector<uint16_t>> m_Traces;
        std::vector<ToolLevels>            m_Tool;
        std::vector<double>                m_ReadingTimes;
        BoardHealth                        m_Health;   // parallel to m_Keys once judged
        size_t                             m_JudgedReadings = 0;
        double                             m_JudgedAt       = 0.0;

        std::optional<size_t>     m_Selected;   // into m_Keys: the key in focus -- pressed last, or clicked
        std::vector<uint8_t>      m_WasPressed;         // parallel to m_Keys: pressed at the last look, for a new press
        std::optional<size_t>     m_HoveredKey;
        std::optional<int>        m_HoveredColumn;
        std::optional<uint8_t>    m_HoveredBin;                  // the Bin map's row under the pointer: its keys lit
        bool                      m_HoveringNotPressed = false;  // on its "not pressed" count: only those keys
        std::optional<KeyVerdict> m_Filter;
        ListTab                   m_Tab = ListTab::Keys;
        bool                      m_EraseAsked = false;

        // The board region's keys, by index into the description: which of m_Keys each is.
        std::vector<std::optional<size_t>> m_BoardKeys;
    };
}
