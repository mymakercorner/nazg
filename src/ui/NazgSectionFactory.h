// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Rico <rico@mymakercorner.com>
//
// SectionFactory - a planned section (ui/NazgSectionPlan.h) made into the section that draws
// it, from what every section is made with. A kind with no section built yet gets a
// placeholder. The matrix view is not planned: App adds it last, on every board.
//
// ImGui only, no SDL: compiled into the application, not into nazg_core.

#pragma once

#include <memory>
#include <optional>
#include <string>

#include "adapters/vial/NazgVialProtocol.h"
#include "library/NazgDefinitionChoice.h"
#include "model/NazgKeyHealth.h"
#include "model/NazgKeyboard.h"
#include "transport/NazgHidTransport.h"
#include "ui/NazgKeycapLegend.h"
#include "ui/NazgSection.h"
#include "ui/NazgSectionPlan.h"

namespace nazg
{
    // The board a section belongs to, and the settings it follows. Everything referred to
    // outlives the sections: main() owns it, and a new load makes new sections.
    struct SectionContext
    {
        HidTransport&                            transport;
        std::string                              path;               // where the board was opened
        const DeviceIdentity&                    identity;           // its USB description
        const std::string&                       definitionSource;   // where its definition came from
        Keyboard&                                keyboard;
        LegendSettings&                          legends;            // Macros may set the host layout
        const std::optional<vial::UnlockStatus>& lock;               // a Vial board's
        const bool&                              advancedTools;
        SafeMargins&                             safeMargins;        // the diagnostics', for the session
        std::string&                             diagnosticsPage;    // the diagnostics' page, as last left, by id
        const bool&                              moveToNextKey;      // Keymap's, after a pick
        bool&                                    hostLayoutChosen;   // Macros asks until it is
        const std::vector<uint8_t>&              definitionBytes;    // the definition drawing it, as Nazg has it; may be empty
        std::string_view                         appVersion;         // Nazg's, for what a section saves
    };

    [[nodiscard]] std::unique_ptr<Section> MakeSection(PlannedSection planned, const SectionContext& context);
}
