// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Rico <rico@mymakercorner.com>
//
// DeviceSection - the board as a whole, on every VIA and Vial board (ui-design.md, "The Device
// section", after the mockups ui-design/board-actions.html and ui-design/device-in-one-place.html):
// what it is -- its Vial or VIA and USB information, a Leyden Jar controller's beside them -- then
// what can be done to it: enter its bootloader, put back the keymap its firmware was built with,
// empty its macros, and on a Leyden Jar board erase its EEPROM. In the column's Tools group.
//
// One place for all of it (Rico, 2026-11-29; tester-feedback.md, 26): a Leyden Jar board had a second
// Device page in Diagnostics. The information first, read when the section is first shown; the
// buttons in one row under it, what each does in its tooltip, not beside it, for height.
//
// The firmware decides what can be done (via-vial-commands.md). A Leyden Jar board enters its
// bootloader and erases its EEPROM through the controller's own commands, which answer locked and on
// an insecure build. Elsewhere only a secure Vial build enters its bootloader on command, and only
// unlocked; elsewhere still the section says how instead -- the key holding QK_BOOT, lit on the
// board, or the reset button. The two resets work everywhere. Every action asks first. After a reset
// Nazg loads the board again (TakeBoardChanged()); after the bootloader or the erase the board is
// gone, and the list says where (BoardLeft()).
//
// ImGui only, no SDL: compiled into the application, not into nazg_core.

#pragma once

#include <optional>
#include <string>
#include <vector>

#include "adapters/leydenjar/NazgLeydenJarProtocol.h"
#include "adapters/vial/NazgVialProtocol.h"
#include "async/NazgTask.h"
#include "library/NazgDefinitionChoice.h"
#include "model/NazgKeyboard.h"
#include "transport/NazgHidTransport.h"
#include "ui/NazgKeycapLegend.h"
#include "ui/NazgSection.h"

namespace nazg
{
    class DeviceSection : public Section
    {
    public:
        // The board at `path`, loaded into `keyboard`; `lock` its Vial lock, none without one;
        // `identity` its USB description; `definitionSource` where its definition came from. All but
        // the identity outlive the section -- ui/NazgSection.h.
        DeviceSection(HidTransport& transport, std::string path, const Keyboard& keyboard, const LegendSettings& legends,
                      const std::optional<vial::UnlockStatus>& lock, DeviceIdentity identity,
                      const std::string& definitionSource);

        [[nodiscard]] std::string_view Name() const override { return "Device"; }
        [[nodiscard]] Icon             ColumnIcon() const override { return Icon::Cpu; }
        [[nodiscard]] SectionGroup     Group() const override { return SectionGroup::Tools; }

        void DescribeBoard(BoardDescription& board) override;
        void DrawPanel() override;

        [[nodiscard]] bool        IsBusy() const override;
        [[nodiscard]] std::string BoardLeft() const override { return m_Left; }
        [[nodiscard]] bool        TakeBoardChanged() override;

    private:
        enum class Action
        {
            None,
            Bootloader,
            ResetKeymap,
            EmptyMacros,
            EraseEeprom,   // a Leyden Jar board's
        };

        // The firmware enters its bootloader on command: a secure Vial build. Locked, it must be
        // unlocked first.
        [[nodiscard]] bool CanJump() const;
        [[nodiscard]] bool IsLocked() const;

        // A Leyden Jar controller: its own bootloader and erase, locked or not.
        [[nodiscard]] bool IsLeydenJar() const { return m_Keyboard.report.isLeydenJar; }

        // Where QK_BOOT sits, for a board that cannot jump: the first layer holding it, -1 for none.
        [[nodiscard]] int BootLayer() const;

        // How a key brings in a layer, on the way to QK_BOOT (tester-feedback.md, 28): held -- MO,
        // TT, LT, LM -- or tapped -- TG, TO, OSL; None for any other key.
        enum class Reach
        {
            None,
            Hold,
            Tap,
        };
        struct LayerChange
        {
            Reach how   = Reach::None;
            int   layer = 0;
        };
        [[nodiscard]] static LayerChange LayerChangeOf(const Keycode& keycode);

        // The keys to press, in order, to reach QK_BOOT from layer 0: layer keys, each bringing in
        // the next layer -- read as the firmware reads them, the highest layer on first, transparent
        // keys falling through -- then the QK_BOOT key (its `how` None). The shortest, at most four
        // layer keys; empty when none reaches it -- a tri-layer the firmware computes, which Nazg
        // cannot see.
        struct PathStep
        {
            uint8_t row    = 0;
            uint8_t column = 0;
            Reach   how    = Reach::None;
            int     layer  = 0;   // the highest layer on when it is pressed: what it is read on
        };
        [[nodiscard]] std::vector<PathStep> BootPath() const;

        // A board with no bootloader command: how to get there instead, in words.
        [[nodiscard]] std::string HowToBoot() const;

        void DrawInformation();
        void DrawActions();
        void DrawQuestion();

        Task<void> ReadInformation();
        Task<void> Run(Action action);

        HidTransport&                            m_Transport;
        std::string                              m_Path;
        const Keyboard&                          m_Keyboard;
        const LegendSettings&                    m_Legends;
        const std::optional<vial::UnlockStatus>& m_Lock;
        DeviceIdentity                           m_Identity;
        const std::string&                       m_DefinitionSource;

        // What the board said of itself, read once, when the section is first shown.
        Task<void>                               m_Reading;
        std::optional<leydenjar::ControllerInfo> m_Controller;   // a Leyden Jar board's
        std::optional<vial::Identity>            m_Vial;         // a Vial board's
        uint32_t                                 m_DefinitionSize = 0;
        std::string                              m_ReadFailure;

        Action      m_Asked = Action::None;   // the question shown
        Task<void>  m_Request;
        std::string m_Message;                // what failed
        bool        m_Changed = false;        // a reset done: the board is loaded again
        std::string m_Left;                   // the bootloader entered, or the EEPROM erased: what the list says
    };
}
