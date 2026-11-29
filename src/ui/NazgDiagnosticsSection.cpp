// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Rico <rico@mymakercorner.com>

#include "NazgDiagnosticsSection.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <exception>
#include <utility>

#include "imgui.h"

#include "adapters/leydenjar/NazgLeydenJarRecording.h"
#include "report/NazgDiagnosticsReport.h"
#include "model/NazgKeycode.h"
#include "ui/NazgKeyHealthWords.h"
#include "ui/NazgKeyLine.h"
#include "ui/NazgKeycapLegend.h"
#include "ui/NazgTheme.h"

namespace nazg
{
    namespace
    {
        // A level reading's verdicts are judged again at most this often: on a long recording a
        // judgment costs, most of all in a Debug build (KeyHealthTest prints what).
        constexpr double c_JudgeInterval = 0.5;   // seconds

        // The panel's two halves -- the keys, a key's levels -- never lower than this, scrolling
        // inside (ui-design.md, "Plugins", "Room": the panel keeps one height).
        constexpr float c_ListMinHeight = 150.0f;

        // In Mode's order, the strip's.
        const char* const c_ModeNames[] = { "Signal levels", "Key presses", "Device" };

        // The modes as settings.json keeps them; an id not among them is Signal levels.
        const char* const c_ModeIds[] = { "signalLevels", "keyPresses", "device" };

        // The mockups' sizes are at a 13 px font: everything drawn scales with the interface's.
        float Unit()
        {
            return ImGui::GetFontSize() / 13.0f;
        }

        ImU32 U32(PanelColour colour)
        {
            return ImGui::ColorConvertFloat4ToU32(ColourOf(colour));
        }

        ImU32 Faded(ImU32 colour, float strength)
        {
            const auto alpha = static_cast<float>((colour >> IM_COL32_A_SHIFT) & 0xFF);
            return (colour & ~IM_COL32_A_MASK) | (static_cast<ImU32>(std::lround(alpha * strength)) << IM_COL32_A_SHIFT);
        }

        // The legend of Levels on the keys, always on screen -- a tooltip cannot be read while looking
        // at another key (tester-feedback.md, 3): one key, words where the numbers go, as the keys
        // place them (Rico, 2026-11-07).
        ImVec2 SampleKeySize()
        {
            const float line = ImGui::GetFontSize() * 0.85f * 1.2f;
            return ImVec2(120.0f * ImGui::GetFontSize() / 13.0f, 3 * line + 8.0f * ImGui::GetFontSize() / 13.0f);
        }

        void DrawSampleKey(bool bins)
        {
            const ImVec2 size = SampleKeySize();
            const ImVec2 at   = ImGui::GetCursorScreenPos();
            const float  u    = ImGui::GetFontSize() / 13.0f;
            const float  fs   = ImGui::GetFontSize() * 0.85f;
            const float  line = fs * 1.2f;
            const float  pad  = 4.0f * u;

            ImDrawList* const          drawList = ImGui::GetWindowDrawList();
            const BoardColours::Keycap cap      = BoardColours::Fill(KeyFill::Alpha, 0.0f);
            drawList->AddRectFilled(at, ImVec2(at.x + size.x, at.y + size.y), cap.face, 4.0f * u);
            drawList->AddRect(at, ImVec2(at.x + size.x, at.y + size.y), BoardColours::Outline(), 4.0f * u);

            ImFont* const regular = ImGui::GetFont();
            PushHeaderFont();
            ImFont* const bold = ImGui::GetFont();
            ImGui::PopFont();

            const auto put = [&](const char* text, int row, bool right, ImU32 colour, ImFont* font)
            {
                const float width = font->CalcTextSizeA(fs, FLT_MAX, 0.0f, text).x;
                const float x     = right ? at.x + size.x - pad - width : at.x + pad;
                drawList->AddText(font, fs, ImVec2(x, at.y + pad + row * line), colour, text);
            };
            put("key", 0, false, cap.legend, regular);
            put("now", 1, false, cap.legend, bold);
            put("highest", 1, true, BoardColours::Legend(LegendInk::Muted, KeyFill::Alpha), regular);
            if (bins)
                put("bin", 2, false, BoardColours::Legend(LegendInk::Value, KeyFill::Alpha), regular);
            put("lowest", 2, true, BoardColours::Legend(LegendInk::Muted, KeyFill::Alpha), regular);

            ImGui::Dummy(size);
        }

        ImU32 RestColour() { return ImGui::GetColorU32(ImGuiCol_TextDisabled); }
        ImU32 PressColour() { return BoardColours::Highlighted(); }
        ImU32 TextColour() { return ImGui::GetColorU32(ImGuiCol_Text); }
        ImU32 GridColour() { return ImGui::GetColorU32(ImGuiCol_Border); }

        // Its colour on the panel, by verdict: the board's for the problems, muted for the rest.
        ImU32 VerdictColour(KeyVerdict verdict)
        {
            switch (verdict)
            {
            case KeyVerdict::Failing: return BoardColours::Condition(KeyCondition::Failing);
            case KeyVerdict::AtRisk:  return BoardColours::Condition(KeyCondition::AtRisk);
            case KeyVerdict::ToCheck: return BoardColours::Condition(KeyCondition::ToCheck);
            case KeyVerdict::ToDo:    return RestColour();
            case KeyVerdict::Good:    break;
            }
            return RestColour();
        }

        KeyCondition ConditionOf(KeyVerdict verdict)
        {
            switch (verdict)
            {
            case KeyVerdict::Failing: return KeyCondition::Failing;
            case KeyVerdict::AtRisk:  return KeyCondition::AtRisk;
            case KeyVerdict::ToCheck: return KeyCondition::ToCheck;
            case KeyVerdict::ToDo:    break;   // plain: the list's to-do lines name them
            case KeyVerdict::Good:    break;
            }
            return KeyCondition::None;
        }

        int OrderOf(KeyVerdict verdict)
        {
            return static_cast<int>(verdict);   // failing first, good last
        }

        float ButtonWidth(const char* label)
        {
            return ImGui::CalcTextSize(label, nullptr, true).x + 2 * ImGui::GetStyle().FramePadding.x;
        }

        // Toggles side by side, the one at `on` pressed, as the other panels draw a choice: the
        // index clicked, or -1.
        int Segments(std::initializer_list<const char*> labels, int on)
        {
            int clicked = -1;
            int index   = 0;
            for (const char* label : labels)
            {
                if (index > 0)
                    ImGui::SameLine(0.0f, 0.0f);
                ImGui::PushID(index);
                if (ToggleButton(label, index == on))
                    clicked = index;
                ImGui::PopID();
                ++index;
            }
            return clicked;
        }

        float SegmentsWidth(std::initializer_list<const char*> labels)
        {
            float width = 0.0f;
            for (const char* label : labels)
                width += ButtonWidth(label);
            return width;
        }

        // On the line of the item before, so that `width` ends at the right edge -- never back over
        // that item.
        void RightAlign(float width)
        {
            ImGui::SameLine();
            const float room = ImGui::GetContentRegionAvail().x;
            if (room > width)
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + room - width);
        }

        // A word on the drawing, with its tooltip when the pointer is over it.
        void TippedText(ImDrawList* drawList, ImVec2 at, ImU32 colour, const char* text, const char* tip)
        {
            drawList->AddText(at, colour, text);
            const ImVec2 size = ImGui::CalcTextSize(text);
            if (ImGui::IsMouseHoveringRect(at, ImVec2(at.x + size.x, at.y + size.y)) && ImGui::IsWindowHovered())
                ImGui::SetTooltip("%s", tip);
        }

        void DashedLine(ImDrawList* drawList, ImVec2 a, ImVec2 b, ImU32 colour, float dash, float gap, float thickness)
        {
            const float length = std::hypot(b.x - a.x, b.y - a.y);
            for (float done = 0.0f; done < length; done += dash + gap)
            {
                const float t0 = done / length;
                const float t1 = std::min(length, done + dash) / length;
                drawList->AddLine(ImVec2(a.x + (b.x - a.x) * t0, a.y + (b.y - a.y) * t0),
                                  ImVec2(a.x + (b.x - a.x) * t1, a.y + (b.y - a.y) * t1), colour, thickness);
            }
        }

        std::string Seconds(double seconds)
        {
            const long whole = std::lround(seconds);
            return whole < 2 ? "just now" : std::to_string(whole) + " s ago";
        }
    }

    DiagnosticsSection::DiagnosticsSection(HidTransport& transport, std::string path, const Keyboard& keyboard,
                                           const LegendSettings& legends, SafeMargins& safeMargins,
                                           std::string& page, DeviceIdentity identity,
                                           const std::vector<uint8_t>& definition, std::string_view appVersion)
        : m_Transport(transport), m_Path(std::move(path)), m_Keyboard(keyboard), m_Legends(legends),
          m_SafeMargins(safeMargins), m_Identity(std::move(identity)), m_Definition(definition), m_AppVersion(appVersion),
          m_Page(page)
    {
        // Opened as last left (tester-feedback.md, 24).
        for (size_t mode = 0; mode < std::size(c_ModeIds); ++mode)
            if (m_Page == c_ModeIds[mode])
                m_Mode = static_cast<Mode>(mode);
    }

    // Save report...: Signal levels as one HTML file (report/NazgDiagnosticsReport.h), every reading
    // since Clear inside it as a recording -- with what the tests need to judge them again: the
    // controller's information, the definition, layer 0.
    void DiagnosticsSection::SaveReport()
    {
        if (m_ReadingTimes.empty())
            return;
        if (m_JudgedReadings < m_ReadingTimes.size() || m_JudgedMargins != m_SafeMargins)
            Judge();   // every reading, by the margins shown

        leydenjar::Recording recording;
        recording.board      = m_Identity.manufacturer.empty() ? m_Identity.product : m_Identity.product + " by " + m_Identity.manufacturer;
        recording.info       = m_Info;
        recording.definition = m_Definition;
        for (const Key& key : m_Keys)
            if (m_Keyboard.keymap.Contains(0, key.row, key.column))
                recording.keymap.emplace_back(std::to_string(key.row) + "," + std::to_string(key.column),
                                              FormatKeycode(m_Keyboard.keymap.At(0, key.row, key.column)));
        for (const double time : m_ReadingTimes)
            recording.times.push_back(time - m_ReadingTimes.front());
        recording.traces = m_Traces;

        DiagnosticsReport report;
        report.title   = m_Keyboard.Name();
        report.savedBy = "Nazg " + m_AppVersion;
        char usb[160];
        std::snprintf(usb, sizeof(usb), "%s%s%s · %04X:%04X · release %X.%02X", m_Identity.product.c_str(),
                      m_Identity.manufacturer.empty() ? "" : " by ", m_Identity.manufacturer.c_str(), m_Identity.vendorId,
                      m_Identity.productId, m_Identity.release >> 8, m_Identity.release & 0xFFu);
        report.usb = usb;

        // When, as people write it, the computer's own time; and for the file's name.
        const std::time_t now   = std::time(nullptr);
        const std::tm     local = *std::localtime(&now);
        char              when[64], day[16];
        std::strftime(when, sizeof(when), "%d %B %Y at %H:%M", &local);
        std::strftime(day, sizeof(day), "%Y-%m-%d", &local);
        report.savedAt = when[0] == '0' ? when + 1 : when;

        report.info    = m_Info;
        report.scale   = m_Scale;
        report.margins = m_JudgedMargins;
        for (const Key& key : m_Keys)
            report.keys.push_back({ key.name, key.row, key.column, key.controllerRow, key.controllerColumn, key.isMapped,
                                    key.threshold, key.bin });
        for (const Shape& shape : m_Shapes)
            report.shapes.push_back({ shape.geometry, shape.key, shape.legend });
        report.health   = m_Health;
        report.traces   = m_Traces;
        report.times    = recording.times;
        report.readings = leydenjar::RecordingJson(recording);

        const std::string html = DiagnosticsReportHtml(report);
        m_FileToSave = FileToSave{ std::vector<uint8_t>(html.begin(), html.end()), "the report",
                                   std::string("leyden-jar-report-") + day + ".html", "Diagnostics report", "html" };
    }

    // --- The strip --------------------------------------------------------------------------------

    Strip DiagnosticsSection::DescribeStrip() const
    {
        Strip strip;
        strip.label   = "Diagnostics";
        strip.entries = { c_ModeNames[0], c_ModeNames[1], c_ModeNames[2] };
        strip.chosen  = static_cast<size_t>(m_Mode);
        return strip;
    }

    void DiagnosticsSection::OnStripChosen(size_t entry)
    {
        m_Mode       = static_cast<Mode>(std::min<size_t>(entry, 2));
        m_Page       = c_ModeIds[static_cast<size_t>(m_Mode)];
        m_EraseAsked = false;

        // Chosen again after a failure: tried again.
        if (m_Link == Link::Failed)
            m_Link = Link::Closed;
    }

    // --- The board's link -----------------------------------------------------------------------

    bool DiagnosticsSection::IsRequesting() const
    {
        return m_Request.IsValid() && !m_Request.IsDone();
    }

    bool DiagnosticsSection::IsBusy() const
    {
        return IsRequesting();
    }

    bool DiagnosticsSection::IsPolling() const
    {
        return IsRequesting() && !m_Leaving;
    }

    bool DiagnosticsSection::IsUnconnected() const
    {
        return !m_Info.thresholds.empty() && leydenjar::IsWiredToNoMatrix(m_Info);
    }

    void DiagnosticsSection::WhileHidden()
    {
        m_HiddenThisFrame = true;
        m_EraseAsked      = false;

        if (m_Link == Link::Failed)
            m_Link = Link::Closed;   // tried again when shown
        if (m_Link == Link::Open || m_Link == Link::Opening)
        {
            m_StopPolling = true;
            if (!IsRequesting())
                Close();
        }
    }

    // Closing the board turns key output on: the channel's farewell.
    void DiagnosticsSection::Close()
    {
        m_Channel.reset();
        m_Link = Link::Closed;
    }

    void DiagnosticsSection::Fail(std::string message)
    {
        m_Channel.reset();
        m_Link    = Link::Failed;
        m_Message = std::move(message);
    }

    // Opens the board and keeps it open: key output off first, then -- once -- what the controller
    // and Vial say of themselves.
    Task<void> DiagnosticsSection::Open()
    {
        m_Link = Link::Opening;
        m_Message.clear();

        try
        {
            m_Channel.emplace(co_await HidDeviceChannel::Open(m_Transport, m_Path));
            leydenjar::Protocol protocol(*m_Channel);
            co_await protocol.TurnKeyOutputOffUntilClosed();

            if (m_Info.thresholds.empty())
            {
                m_Info = co_await leydenjar::ReadControllerInfo(protocol);
                if (m_Keyboard.report.isVial)
                {
                    vial::Protocol vial(*m_Channel);
                    m_Vial           = co_await vial.Detect();
                    m_DefinitionSize = co_await vial.GetDefinitionSize();
                }

                const leydenjar::Details& details = m_Info.details;
                const bool beamSpring = details.technology == leydenjar::SwitchTechnology::BeamSpring;
                m_Scale.direction     = beamSpring ? -1 : 1;

                // The activation offset: a bin's threshold from its resting level. A firmware before
                // the bins reports no resting level: its defaults then, -30 and +10 (ui-design.md,
                // "The levels' window").
                std::vector<int> offsets;
                for (size_t bin = 0; bin < m_Info.referenceLevels.size() && bin < m_Info.thresholds.size(); ++bin)
                    offsets.push_back(std::abs(m_Info.thresholds[bin] - m_Info.referenceLevels[bin]));
                std::sort(offsets.begin(), offsets.end());
                m_Scale.offset = offsets.empty() ? (beamSpring ? 30 : 10) : std::max(1, offsets[offsets.size() / 2]);

                const size_t positions = size_t{ details.controllerColumns } * details.controllerRows;
                m_Traces.assign(positions, {});
                m_Tool.assign(positions, {});
                m_PressedNow.assign(details.logicalRows, 0);
                m_Seen.assign(details.logicalRows, 0);
                m_ControllerNow.assign(details.controllerColumns, 0);
                m_ControllerSeen.assign(details.controllerColumns, 0);
                m_Keys.clear();   // found again, wired
            }

            m_Link = Link::Open;
        }
        catch (const std::exception& failure)
        {
            Fail(std::string("The diagnostics could not start: ") + failure.what());
            co_return;
        }

        if (m_StopPolling)
            Close();
    }

    // Each reading asked as soon as the last one is back, as the Leyden Jar tool does -- no fixed
    // rate -- until the section is hidden or the mode no longer polls.
    Task<void> DiagnosticsSection::Poll()
    {
        try
        {
            leydenjar::Protocol       protocol(*m_Channel);
            const leydenjar::Details& details = m_Info.details;

            while (!m_StopPolling && IsPollingMode())
            {
                if (m_Mode == Mode::SignalLevels)
                    AddLevels(co_await protocol.ReadLevels(details.controllerColumns, details.controllerRows));
                else if (m_View == View::Controller)
                    AddControllerPresses(co_await protocol.ReadControllerMatrix(details.controllerColumns));
                else
                    AddKeyPresses(co_await protocol.ReadLogicalMatrix(details.logicalRows));
            }
        }
        catch (const std::exception& failure)
        {
            Fail(std::string("The board stopped answering: ") + failure.what());
            co_return;
        }

        if (m_StopPolling)
            Close();
    }

    // Not answered: the board leaves. Hotplug sees it go, and the list says so.
    Task<void> DiagnosticsSection::Leave(bool erase)
    {
        m_Leaving = true;
        try
        {
            leydenjar::Protocol protocol(*m_Channel);
            if (erase)
                co_await protocol.EraseEeprom();
            else
                co_await protocol.EnterBootloader();

            m_Link    = Link::Gone;
            m_Message = erase ? "The " + m_Keyboard.Name() + " was erased and is restarting -- it comes back in the list."
                              : "The " + m_Keyboard.Name() + " left for its bootloader -- it shows as a drive, RPI-RP2. "
                                "Flash it, and it comes back in the list.";
        }
        catch (const std::exception& failure)
        {
            Fail(std::string(erase ? "The EEPROM could not be erased: " : "The bootloader could not be entered: ") +
                 failure.what());
        }
        m_Leaving = false;
    }

    // --- The readings -----------------------------------------------------------------------------

    void DiagnosticsSection::AddKeyPresses(const std::vector<uint32_t>& rows)
    {
        const leydenjar::MatrixMapping& mapping = m_Info.mapping;
        std::fill(m_ControllerNow.begin(), m_ControllerNow.end(), uint8_t{ 0 });

        for (size_t row = 0; row < rows.size() && row < m_PressedNow.size(); ++row)
        {
            m_PressedNow[row] = rows[row];
            m_Seen[row] |= rows[row];

            // The same keys on the controller's grid.
            for (size_t column = 0; column < 32 && column < mapping.columns.size(); ++column)
                if ((rows[row] >> column & 1u) != 0 && row < mapping.rows.size() &&
                    mapping.columns[column] < m_ControllerNow.size() && mapping.rows[row] < 8)
                {
                    m_ControllerNow[mapping.columns[column]] |= static_cast<uint8_t>(1u << mapping.rows[row]);
                    m_ControllerSeen[mapping.columns[column]] |= static_cast<uint8_t>(1u << mapping.rows[row]);
                }
        }
    }

    // The comparators' bits as they come: set for a level above the threshold -- pressed on a Model
    // F, released on a Beam Spring.
    void DiagnosticsSection::AddControllerPresses(const std::vector<uint8_t>& columns)
    {
        const bool                      beamSpring = m_Scale.direction < 0;
        const uint8_t                   rowsMask   = static_cast<uint8_t>((1u << m_Info.details.controllerRows) - 1u);
        const leydenjar::MatrixMapping& mapping    = m_Info.mapping;

        for (size_t column = 0; column < columns.size() && column < m_ControllerNow.size(); ++column)
        {
            m_ControllerNow[column] = static_cast<uint8_t>((beamSpring ? ~columns[column] : columns[column]) & rowsMask);
            m_ControllerSeen[column] |= m_ControllerNow[column];
        }

        // The same keys in QMK's matrix.
        std::fill(m_PressedNow.begin(), m_PressedNow.end(), 0u);
        for (size_t row = 0; row < m_PressedNow.size() && row < mapping.rows.size(); ++row)
            for (size_t column = 0; column < mapping.columns.size() && column < 32; ++column)
            {
                const uint8_t controllerColumn = mapping.columns[column];
                const uint8_t controllerRow    = mapping.rows[row];
                if (controllerColumn < m_ControllerNow.size() && controllerRow < 8 &&
                    (m_ControllerNow[controllerColumn] >> controllerRow & 1u) != 0)
                {
                    m_PressedNow[row] |= 1u << column;
                    m_Seen[row] |= 1u << column;
                }
            }
    }

    void DiagnosticsSection::AddLevels(const std::vector<std::vector<uint16_t>>& levels)
    {
        const leydenjar::Details& details = m_Info.details;
        for (size_t column = 0; column < levels.size() && column < details.controllerColumns; ++column)
            for (size_t row = 0; row < levels[column].size() && row < details.controllerRows; ++row)
            {
                const size_t   position = column * details.controllerRows + row;
                const uint16_t level    = levels[column][row];
                m_Traces[position].push_back(level);

                const uint8_t bin = column < m_Info.bins.size() && row < m_Info.bins[column].size() ? m_Info.bins[column][row] : 0;
                if (bin < m_Info.thresholds.size())
                    m_Tool[position].Add(level, m_Info.thresholds[bin]);
            }
        m_ReadingTimes.push_back(ImGui::GetTime());
    }

    void DiagnosticsSection::Judge()
    {
        std::vector<KeyLevels> levels;
        levels.reserve(m_Keys.size());
        const size_t rows = m_Info.details.controllerRows;
        for (const Key& key : m_Keys)
        {
            KeyLevels one;
            if (key.isMapped)
            {
                one.trace     = m_Traces[size_t{ key.controllerColumn } * rows + key.controllerRow];
                one.threshold = key.threshold;
                one.column    = key.controllerColumn;
            }
            levels.push_back(one);
        }
        m_Health         = JudgeBoard(levels, m_Scale, m_Info.details.controllerColumns, m_SafeMargins);
        m_JudgedMargins  = m_SafeMargins;
        m_JudgedReadings = m_ReadingTimes.size();
        m_JudgedAt       = ImGui::GetTime();
    }

    void DiagnosticsSection::ClearReadings()
    {
        for (std::vector<uint16_t>& trace : m_Traces)
            trace.clear();
        for (ToolLevels& tool : m_Tool)
            tool.Clear();
        m_ReadingTimes.clear();
        m_Health         = {};
        m_JudgedReadings = 0;
        m_Selected.reset();
        std::fill(m_WasPressed.begin(), m_WasPressed.end(), uint8_t{ 0 });
        m_Filter.reset();
    }

    // A click puts a key in focus, one that cannot or need not be pressed; the next new press moves it
    // again. A click pinning it, presses left aside, surprised Rico (2026-11-07): dropped.
    void DiagnosticsSection::ClickKey(size_t key)
    {
        m_Selected = key;
    }

    // Before the first judgement no key has been pressed.
    bool DiagnosticsSection::IsNotPressed(size_t key) const
    {
        if (m_Health.keys.empty())
            return true;
        return key < m_Health.keys.size() && m_Health.keys[key].verdict == KeyVerdict::ToDo &&
               m_Health.keys[key].toDo == KeyToDo::Press;
    }

    bool DiagnosticsSection::IsPressedNow(size_t key) const
    {
        const Key& k = m_Keys[key];
        if (!k.isMapped)
            return false;
        const std::vector<uint16_t>& trace = m_Traces[size_t{ k.controllerColumn } * m_Info.details.controllerRows + k.controllerRow];
        if (trace.empty())
            return false;
        return m_Scale.direction > 0 ? trace.back() >= k.threshold : trace.back() <= k.threshold;
    }

    // --- The keys ---------------------------------------------------------------------------------

    // Each switch once, by its cell -- switches wired in parallel are one -- named by what it
    // prints, and wired: its controller position, its bin's threshold.
    void DiagnosticsSection::FindKeys(const BoardDescription& board)
    {
        m_Keys.clear();
        m_KeysSelection = m_Keyboard.layoutSelection;
        m_Health        = {};
        m_JudgedReadings = 0;
        m_Selected.reset();

        const leydenjar::MatrixMapping& mapping = m_Info.mapping;
        const leydenjar::Details&       details = m_Info.details;
        m_Shapes.clear();
        for (const BoardKey& described : board.keys)
        {
            const via::DefinitionKey& geometry = described.geometry;

            // Its shape, for the report; the key judged there joined below.
            Shape* shape = nullptr;
            if (!geometry.decal)
            {
                m_Shapes.push_back({ geometry, std::nullopt, {} });
                shape = &m_Shapes.back();
                if (const auto* legend = std::get_if<KeycapLegend>(&described.legends))
                    shape->legend = CaptionOf(*legend);
            }

            if (!geometry.IsSwitch() || geometry.row >= m_Keyboard.definition.matrixRows ||
                geometry.column >= m_Keyboard.definition.matrixColumns)
                continue;
            if (const std::optional<size_t> known = KeyAt(geometry.row, geometry.column))
            {
                if (shape)
                    shape->key = known;
                continue;
            }
            if (shape)
                shape->key = m_Keys.size();

            Key key;
            key.row    = geometry.row;
            key.column = geometry.column;
            if (const auto* legend = std::get_if<KeycapLegend>(&described.legends))
                key.name = CaptionOf(*legend);
            if (key.name.empty())
                key.name = "R" + std::to_string(key.row) + " C" + std::to_string(key.column);

            if (key.column < mapping.columns.size() && key.row < mapping.rows.size() &&
                mapping.columns[key.column] < details.controllerColumns && mapping.rows[key.row] < details.controllerRows)
            {
                key.isMapped         = true;
                key.controllerColumn = mapping.columns[key.column];
                key.controllerRow    = mapping.rows[key.row];

                const uint8_t bin = m_Info.bins[key.controllerColumn][key.controllerRow];
                key.bin           = bin < m_Info.thresholds.size() ? bin : 0;
                key.threshold     = m_Info.thresholds.empty() ? 0 : m_Info.thresholds[key.bin];
            }
            m_Keys.push_back(std::move(key));
        }
        m_WasPressed.assign(m_Keys.size(), 0);
    }

    std::optional<size_t> DiagnosticsSection::KeyAt(uint8_t row, uint8_t column) const
    {
        for (size_t index = 0; index < m_Keys.size(); ++index)
            if (m_Keys[index].row == row && m_Keys[index].column == column)
                return index;
        return std::nullopt;
    }

    std::optional<size_t> DiagnosticsSection::KeyAtController(uint8_t column, uint8_t row) const
    {
        for (size_t index = 0; index < m_Keys.size(); ++index)
            if (m_Keys[index].isMapped && m_Keys[index].controllerColumn == column && m_Keys[index].controllerRow == row)
                return index;
        return std::nullopt;
    }

    std::optional<size_t> DiagnosticsSection::KeyOf(const BoardKey& described) const
    {
        const via::DefinitionKey& geometry = described.geometry;
        return geometry.IsSwitch() ? KeyAt(geometry.row, geometry.column) : std::nullopt;
    }

    // --- The board --------------------------------------------------------------------------------

    void DiagnosticsSection::DescribeBoard(BoardDescription& board)
    {
        // Nothing starts in a frame Nazg told the section to stop in.
        if (!std::exchange(m_HiddenThisFrame, false))
        {
            if (m_Link == Link::Closed)
            {
                m_StopPolling = false;
                m_Request     = Open();
            }
            else if (m_Link == Link::Open && !IsRequesting() && IsPollingMode() && !IsUnconnected())
            {
                m_StopPolling = false;
                m_Request     = Poll();
            }
        }

        DescribeLegends(board, m_Keyboard, 0, m_Legends, SpaceBar::Named);
        if (m_Keys.empty() || m_KeysSelection != m_Keyboard.layoutSelection)
            FindKeys(board);

        // Judged again with new readings, at most twice a second, and at once with new margins.
        if (m_Mode == Mode::SignalLevels && !m_ReadingTimes.empty() &&
            ((m_ReadingTimes.size() > m_JudgedReadings &&
              (m_JudgedReadings == 0 || ImGui::GetTime() - m_JudgedAt >= c_JudgeInterval)) ||
             m_JudgedMargins != m_SafeMargins))
            Judge();

        // Device draws the board, as the tool does; Signal levels has the board and the controller.
        View view = m_View;
        if (m_Mode == Mode::Device || (m_Mode == Mode::SignalLevels && view == View::QmkMatrix))
            view = View::Board;

        if (view == View::Board)
        {
            m_BoardKeys.clear();
            for (const BoardKey& key : board.keys)
                m_BoardKeys.push_back(KeyOf(key));
        }
        else
        {
            DescribeGrid(board, view == View::Controller);
        }

        if (m_Mode == Mode::Device || m_Link == Link::Gone || IsUnconnected())
            return;
        if (m_Mode == Mode::KeyPresses)
            DescribeKeyPresses(board);
        else
            DescribeLevels(board);
    }

    // A matrix as a plain grid: QMK's, by the definition's rows and columns, or the controller's
    // connectors -- both ruled R0... and C0... (Rico, 2026-10-17). Each cell wears its key's legends;
    // a cell with none is faint.
    void DiagnosticsSection::DescribeGrid(BoardDescription& board, bool controller)
    {
        const leydenjar::Details& details = m_Info.details;
        const uint8_t rows    = controller ? details.controllerRows : m_Keyboard.definition.matrixRows;
        const uint8_t columns = controller ? details.controllerColumns : m_Keyboard.definition.matrixColumns;

        // Each key's legends and class, by its cell, from the board as the definition draws it.
        std::vector<const BoardKey*> keyAt(m_Keys.size(), nullptr);
        for (const BoardKey& described : board.keys)
            if (const std::optional<size_t> key = KeyOf(described); key && keyAt[*key] == nullptr)
                keyAt[*key] = &described;

        BoardDescription grid;
        m_BoardKeys.clear();
        for (uint8_t row = 0; row < rows; ++row)
            for (uint8_t column = 0; column < columns; ++column)
            {
                BoardKey cell;
                cell.geometry.x      = column;
                cell.geometry.y      = row;
                cell.geometry.row    = row;
                cell.geometry.column = column;

                const std::optional<size_t> key = controller ? KeyAtController(column, row) : KeyAt(row, column);
                if (key && keyAt[*key] != nullptr)
                {
                    cell.legends = keyAt[*key]->legends;
                    cell.fill    = keyAt[*key]->fill;
                }
                else
                {
                    cell.marks |= Mark::Dimmed;
                }
                grid.keys.push_back(std::move(cell));
                m_BoardKeys.push_back(key);
            }

        std::vector<int> weak;
        for (const WeakColumn& column : m_Health.columns)
            weak.push_back(column.column);

        for (uint8_t column = 0; column < columns; ++column)
        {
            EdgeLabel label;
            label.edge = BoardEdge::Top;
            label.text = "C" + std::to_string(column);
            label.keys.push_back(column);
            if (controller && m_Mode == Mode::SignalLevels && std::find(weak.begin(), weak.end(), column) != weak.end())
                label.marks |= Mark::Highlighted;
            grid.labels.push_back(std::move(label));
        }
        for (uint8_t row = 0; row < rows; ++row)
        {
            EdgeLabel label;
            label.edge = BoardEdge::Left;
            label.text = "R" + std::to_string(row);
            label.keys.push_back(size_t{ row } * columns);
            grid.labels.push_back(std::move(label));
        }

        board = std::move(grid);
    }

    // Down now, and seen since: as the matrix view's live test.
    void DiagnosticsSection::DescribeKeyPresses(BoardDescription& board)
    {
        const bool controller = m_View == View::Controller;
        for (BoardKey& described : board.keys)
        {
            const via::DefinitionKey& geometry = described.geometry;
            bool pressed = false;
            bool seen    = false;
            if (controller)
            {
                if (geometry.column < m_ControllerNow.size())
                {
                    pressed = (m_ControllerNow[geometry.column] >> geometry.row & 1u) != 0;
                    seen    = (m_ControllerSeen[geometry.column] >> geometry.row & 1u) != 0;
                }
            }
            else if (geometry.IsSwitch() && geometry.row < m_PressedNow.size() && geometry.column < 32)
            {
                pressed = (m_PressedNow[geometry.row] >> geometry.column & 1u) != 0;
                seen    = (m_Seen[geometry.row] >> geometry.column & 1u) != 0;
            }
            if (pressed)
                described.marks |= Mark::Pressed;
            else if (seen)
                described.marks |= Mark::Checked;
        }
    }

    // Coloured by verdict -- only the problems, the keys to test plain (Rico, 2026-10-17: the dashed
    // keys to test were dropped), those pressed ticked -- a key down lit, the
    // selected one outlined; the tool's numbers instead of legends.
    void DiagnosticsSection::DescribeLevels(BoardDescription& board)
    {
        const bool controller = m_View == View::Controller;
        const size_t rows     = m_Info.details.controllerRows;

        for (size_t index = 0; index < board.keys.size() && index < m_BoardKeys.size(); ++index)
        {
            BoardKey&                   described = board.keys[index];
            const std::optional<size_t> key       = m_BoardKeys[index];

            if (key && *key < m_Health.keys.size())
            {
                described.condition = ConditionOf(m_Health.keys[*key].verdict);

                // A key with a press registered is ticked, as in Key presses -- the board answers
                // "pressed or not" (Rico, 2026-10-17); a problem keeps its own colour.
                if (described.condition == KeyCondition::None && m_Health.keys[*key].stats.seen)
                    described.marks |= Mark::Checked;
                // A new press puts the key in focus -- the panel's line and its levels; a key reading
                // pressed at rest, stuck, takes it once, not every frame (Rico, 2026-11-07).
                const bool pressed = IsPressedNow(*key);
                if (pressed)
                    described.marks |= Mark::Pressed;
                if (pressed && !m_WasPressed[*key])
                    m_Selected = key;
                m_WasPressed[*key] = pressed;
                if (m_Selected == key)
                    described.marks |= Mark::Selected;
                if (m_HoveredKey == key ||
                    (m_HoveredColumn && m_Keys[*key].controllerColumn == *m_HoveredColumn &&
                     m_Health.keys[*key].stats.pressMargin))
                    described.marks |= Mark::Highlighted;
            }

            // The Bin map's row under the pointer: its keys lit, the others dimmed -- on its "not pressed"
            // count, only those keys.
            if (key && *key < m_Keys.size() && m_HoveredBin)
            {
                const bool lit = m_Keys[*key].bin == *m_HoveredBin && (!m_HoveringNotPressed || IsNotPressed(*key));
                described.marks |= lit ? Mark::Highlighted : Mark::Dimmed;
            }

            // The key's name first, so the key under the eyes is named (tester-feedback.md, 3); then
            // the reading now in bold, its highest at the right; the bin, with several, and its lowest
            // (Rico, 2026-11-07, levels-on-keys.html).
            std::optional<size_t> position;
            if (controller)
                position = size_t{ described.geometry.column } * rows + described.geometry.row;
            else if (key && m_Keys[*key].isMapped)
                position = size_t{ m_Keys[*key].controllerColumn } * rows + m_Keys[*key].controllerRow;

            described.legends = SlotLegends{};
            if (key)
                described[LegendSlot::TopLeft] = { m_Keys[*key].name, LegendRole::Label };
            if (!position || *position >= m_Tool.size())
                continue;
            const ToolLevels& tool = m_Tool[*position];
            const auto        put  = [&described](LegendSlot slot, std::optional<uint16_t> value, LegendRole role)
            {
                if (value)
                    described[slot] = { std::to_string(*value), role };
            };
            put(LegendSlot::MiddleLeft, tool.Now(), LegendRole::Reading);
            put(LegendSlot::MiddleRight, tool.Max(), LegendRole::Bound);
            put(LegendSlot::BottomRight, tool.Min(), LegendRole::Bound);
            if (m_Info.thresholds.size() > 1)
            {
                const size_t column = *position / rows;
                const size_t row    = *position % rows;
                put(LegendSlot::BottomLeft, m_Info.bins[column][row], LegendRole::Value);
            }
        }

        // The keys the focused key's press moves, dashed -- what it disturbs (Rico, 2026-11-15):
        // after the loop above, which may move the focus.
        if (m_Selected)
            for (const KeyCoupling& coupling : m_Health.couplings)
                if (coupling.pressed == *m_Selected)
                    for (size_t index = 0; index < board.keys.size() && index < m_BoardKeys.size(); ++index)
                        if (m_BoardKeys[index] == coupling.moved)
                            board.keys[index].tie = TieOf(coupling);

        // Until its second press alone, the focused key's outline breathes, where the eyes are while
        // pressing, and the line following it says why (Rico, 2026-11-15: grey words in the panel
        // went unnoticed; 2026-11-17: a tag on the key covered its numbers -- tester-feedback.md, 27).
        if (AsksAnotherPress())
            for (size_t index = 0; index < board.keys.size() && index < m_BoardKeys.size(); ++index)
                if (m_BoardKeys[index] == *m_Selected)
                    board.keys[index].pulsing = true;
    }

    bool DiagnosticsSection::AsksAnotherPress() const
    {
        return m_Selected && *m_Selected < m_Health.keys.size() && m_Health.keys[*m_Selected].pressesAlone < c_CoupledPresses;
    }

    KeyTie DiagnosticsSection::TieOf(const KeyCoupling& coupling) const
    {
        return coupling.left <= 0                   ? KeyTie::Failing
               : coupling.left < m_JudgedMargins.rest ? KeyTie::AtRisk
                                                      : KeyTie::Safe;
    }

    // The coupling a key's reason names: its mover's press, the closest it comes to its threshold.
    const KeyCoupling* DiagnosticsSection::NamedCouplingOf(size_t key) const
    {
        if (key >= m_Health.keys.size() || !m_Health.keys[key].movedBy)
            return nullptr;
        for (const KeyCoupling& coupling : m_Health.couplings)
            if (coupling.moved == key && coupling.pressed == *m_Health.keys[key].movedBy)
                return &coupling;
        return nullptr;
    }

    void DiagnosticsSection::OnBoardEvents(const BoardDescription& board, const BoardEvents& events)
    {
        if (m_Mode == Mode::Device || m_Link == Link::Gone || !events.hoveredKey || *events.hoveredKey >= m_BoardKeys.size())
            return;

        const std::optional<size_t> key = m_BoardKeys[*events.hoveredKey];
        const via::DefinitionKey&   geometry = board.keys[*events.hoveredKey].geometry;

        if (m_Mode == Mode::SignalLevels && key && *key < m_Health.keys.size())
            ImGui::SetTooltip("%s", TooltipOf(*key).c_str());
        else if (key)
        {
            const Key& k = m_Keys[*key];
            if (k.isMapped)
                ImGui::SetTooltip("%s  ·  row %d, column %d  ·  connectors R%d C%d", k.name.c_str(), k.row, k.column,
                                  k.controllerRow, k.controllerColumn);
            else
                ImGui::SetTooltip("%s  ·  row %d, column %d", k.name.c_str(), k.row, k.column);
        }
        else if (m_View != View::Board)
            ImGui::SetTooltip("No key at R%d C%d", geometry.row, geometry.column);

        if (m_Mode == Mode::SignalLevels && events.clickedKey && key)
            ClickKey(*key);
    }

    std::string DiagnosticsSection::MoverOf(const JudgedKey& judged) const
    {
        return judged.movedBy && *judged.movedBy < m_Keys.size() ? m_Keys[*judged.movedBy].name : std::string();
    }

    std::string DiagnosticsSection::TooltipOf(size_t key) const
    {
        const Key&       k      = m_Keys[key];
        const JudgedKey& judged = m_Health.keys[key];
        const KeyStats&  st     = judged.stats;

        // Its place in QMK's matrix and on the controller's connectors, as Key presses says it (Rico,
        // 2026-11-15): the board view has no rulers.
        std::string text = k.name + "  ·  row " + std::to_string(k.row) + ", column " + std::to_string(k.column);
        if (k.isMapped)
            text += "  ·  connectors R" + std::to_string(k.controllerRow) + " C" + std::to_string(k.controllerColumn);
        if (m_Info.thresholds.size() > 1)
            text += "  ·  bin " + std::to_string(k.bin);
        text += "\n" + std::string(WordOf(judged.verdict));
        if (!judged.reasons.empty())
            text += ": " + ReasonsOf(judged, "; ", MoverOf(judged));
        // Three levels, as the firmware reads them (Rico, 2026-10-17: "firmest hold 11 past" was unclear).
        text += "\nthreshold " + std::to_string(k.threshold) + "  ·  at rest " +
                (st.restMedian ? std::to_string(*st.restMedian) : "-") + "  ·  firmest hold " +
                (st.pressMargin ? std::to_string(k.threshold + m_Scale.direction * *st.pressMargin) : "-");
        return text;
    }

    // --- The panel --------------------------------------------------------------------------------

    void DiagnosticsSection::DrawPanel()
    {
        ImGui::PushTextWrapPos(0.0f);

        if (m_Link == Link::Gone)
        {
            ImGui::TextUnformatted(m_Message.c_str());
        }
        else if (m_Link == Link::Failed)
        {
            ColouredText(PanelColour::Warning, "%s", m_Message.c_str());
            ColouredText(PanelColour::Muted, "Choose a mode in the strip to try again.");
        }
        else if (m_Info.thresholds.empty())
        {
            ImGui::TextUnformatted("Opening the board...");
        }
        else
        {
            switch (m_Mode)
            {
            case Mode::KeyPresses:   DrawKeyPressesPanel(); break;
            case Mode::SignalLevels: DrawLevelsPanel(); break;
            case Mode::Device:       DrawDevicePanel(); break;
            }
        }

        ImGui::PopTextWrapPos();
    }

    // Off from the section's opening to its leaving, every mode, as the tool keeps it off while
    // connected (Rico, 2026-10-17).
    void DiagnosticsSection::DrawKeyOutputLine()
    {
        ColouredText(PanelColour::Warning, "Key output off: the keyboard types nothing while Diagnostics shows");
    }

    // A controller wired to no matrix: one sentence instead of the analysis (Rico, 2026-10-17).
    void DiagnosticsSection::DrawUnconnected(const char* title, const char* what)
    {
        ImGui::TextUnformatted(title);
        ImGui::Separator();
        ImGui::TextUnformatted("This controller is not connected to a keyboard matrix.");
        ColouredText(PanelColour::Muted,
                     "At start-up its firmware found no switch, and set every threshold to %d so that nothing ever "
                     "registers. %s It measures again each time the keyboard is plugged in.",
                     leydenjar::UnconnectedThreshold(m_Info.details.technology), what);
        ImGui::Separator();
        DrawKeyOutputLine();
    }

    void DiagnosticsSection::DrawKeyPressesPanel()
    {
        if (IsUnconnected())
        {
            DrawUnconnected("Key presses", "There are no key presses to show.");
            return;
        }

        ImGui::AlignTextToFramePadding();   // the line has buttons: its words level with them
        ImGui::TextUnformatted("Key presses");
        ImGui::SameLine();
        ColouredText(PanelColour::Muted, "press keys on the keyboard: each lights while it is down");

        RightAlign(SegmentsWidth({ "Board", "QMK matrix", "Controller" }));
        if (const int chosen = Segments({ "Board", "QMK matrix", "Controller" }, static_cast<int>(m_View)); chosen >= 0)
            m_View = static_cast<View>(chosen);
        ImGui::Separator();

        // Two independent reads of the same switches, alike on a healthy board: said, or the second
        // looks like a duplicate (tester-feedback.md, 7).
        if (m_View == View::QmkMatrix)
            ColouredText(PanelColour::Muted, "QMK's matrix: each key at the row and column the firmware gives it. "
                                             "Controller reads the controller's connectors themselves. On a healthy "
                                             "board the two agree; a key lit in one and not the other points at the "
                                             "mapping between them.");
        else if (m_View == View::Controller)
            ColouredText(PanelColour::Muted, "The controller's connectors, read straight from them, before QMK maps "
                                             "them to its rows and columns. QMK matrix reads the firmware's own. On a "
                                             "healthy board the two agree; a key lit in one and not the other points "
                                             "at the mapping between them.");

        size_t seen = 0;
        for (const Key& key : m_Keys)
            if (key.row < m_Seen.size() && key.column < 32 && (m_Seen[key.row] >> key.column & 1u) != 0)
                ++seen;

        ImGui::AlignTextToFramePadding();
        DrawKeyOutputLine();
        char count[64];
        std::snprintf(count, sizeof(count), "seen %zu of %zu keys", seen, m_Keys.size());
        RightAlign(ImGui::CalcTextSize(count).x + ImGui::GetStyle().ItemSpacing.x + ButtonWidth("Clear"));
        ColouredText(PanelColour::Muted, "%s", count);
        ImGui::SameLine();
        if (ImGui::Button("Clear"))
        {
            std::fill(m_Seen.begin(), m_Seen.end(), 0u);
            std::fill(m_ControllerSeen.begin(), m_ControllerSeen.end(), uint8_t{ 0 });
        }
    }

    // --- Signal levels ----------------------------------------------------------------------------

    void DiagnosticsSection::DrawLevelsPanel()
    {
        if (IsUnconnected())
        {
            DrawUnconnected("Signal levels", "There are no levels to show.");
            return;
        }

        const float u = Unit();

        // The first line: the instruction, then the margins, the numbers' legend and the view.
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Signal levels");
        ImGui::SameLine();
        ColouredText(PanelColour::Muted, "press each key firmly twice, holding it a moment: the second press shows the keys it moves");

        // For everyone, Advanced tools or not -- Diagnostics is an expert's section (Rico, 2026-10-17): the threshold
        // margins, 3 unless changed for the session, set apart by a divider from the sample key and
        // Board / Controller.
        const float spacing = ImGui::GetStyle().ItemSpacing.x;
        const float field   = 70 * u;
        const float divider = 4 * spacing + 1.0f;
        const float legend  = ImGui::CalcTextSize("each key:").x + SampleKeySize().x + 2 * spacing;
        const float width   = SegmentsWidth({ "Board", "Controller" }) + ImGui::CalcTextSize("Threshold margin").x +
                            ImGui::CalcTextSize("rest").x + ImGui::CalcTextSize("press").x + 2 * field + divider +
                            legend + 5 * spacing;
        RightAlign(width);
        {
            const char* explained = "How close to its threshold a key may get before it is at risk, each side's.";
            ColouredText(PanelColour::Muted, "Threshold margin");
            ImGui::SetItemTooltip("%s", explained);
            ImGui::SameLine();

            const auto margin = [&](const char* label, const char* id, int& value, const char* tip)
            {
                ImGui::TextUnformatted(label);
                ImGui::SetItemTooltip("%s", tip);
                ImGui::SameLine();
                ImGui::SetNextItemWidth(field);
                if (ImGui::InputInt(id, &value, 1, 1))
                    value = std::clamp(value, 0, 99);
                ImGui::SetItemTooltip("%s", tip);
                ImGui::SameLine();
            };
            margin("rest", "##rest", m_SafeMargins.rest,
                   "At rest: a key resting closer than this to its threshold is at risk -- it may type by itself.\n"
                   "3 by default, the Leyden Jar tool's; back to 3 when Nazg starts again.");
            margin("press", "##press", m_SafeMargins.press,
                   "Pressed: a key whose firmest hold gets less than this past its threshold is at risk -- it may miss\n"
                   "presses. 3 by default, the Leyden Jar tool's; back to 3 when Nazg starts again.");

            // The divider: the margins judge, what follows only shows.
            ImGui::SameLine(0.0f, 2 * spacing);
            const ImVec2 at = ImGui::GetCursorScreenPos();
            ImGui::GetWindowDrawList()->AddLine(ImVec2(at.x, at.y + 2 * u), ImVec2(at.x, at.y + ImGui::GetFrameHeight() - 2 * u),
                                                GridColour());
            ImGui::Dummy(ImVec2(1.0f, ImGui::GetFrameHeight()));
            ImGui::SameLine(0.0f, 2 * spacing);

            // The numbers always on the keys, what each one is said by a sample key: the Levels button
            // that switched them is gone -- one control per thing (Rico, 2026-11-17; tester-feedback.md, 25).
            ColouredText(PanelColour::Muted, "each key:");
            ImGui::SameLine();
            DrawSampleKey(m_Info.thresholds.size() > 1);
            ImGui::SameLine();
        }
        if (const int chosen = Segments({ "Board", "Controller" }, m_View == View::Controller ? 1 : 0); chosen >= 0)
            m_View = chosen == 1 ? View::Controller : View::Board;
        ImGui::Separator();

        DrawFollowLine();
        ImGui::Separator();

        DrawSummary();
        ImGui::Separator();

        // The list and a key's levels share one height, the list scrolling inside it.
        const float lineHeight = ImGui::GetFrameHeightWithSpacing();
        const float height     = std::max(c_ListMinHeight * u, ImGui::GetContentRegionAvail().y - lineHeight - 4 * u);
        // The Bin map takes the whole width, a key's levels set aside while it shows (Rico, 2026-11-29):
        // its table needs some 740 points, which 56 % of the panel gives only in a window 1560 wide.
        const bool  binMap    = m_Tab == ListTab::BinMap;
        const float listWidth = binMap ? ImGui::GetContentRegionAvail().x : std::floor(ImGui::GetContentRegionAvail().x * 0.56f);

        ImGui::BeginChild("keys", ImVec2(listWidth, height));
        ImGui::PushTextWrapPos(0.0f);
        DrawKeyList();
        ImGui::PopTextWrapPos();
        ImGui::EndChild();

        if (!binMap)
        {
            // A vertical line between the two, no box around the key's levels (Rico, 2026-10-17).
            ImGui::SameLine(0.0f, spacing);
            const ImVec2 line = ImGui::GetCursorScreenPos();
            ImGui::GetWindowDrawList()->AddLine(line, ImVec2(line.x, line.y + height), GridColour());
            ImGui::Dummy(ImVec2(1.0f, height));
            ImGui::SameLine(0.0f, 2 * spacing);
            ImGui::BeginChild("levels", ImVec2(0.0f, height));
            ImGui::PushTextWrapPos(0.0f);
            DrawKeyLevels();
            ImGui::PopTextWrapPos();
            ImGui::EndChild();
        }

        DrawKeyOutputLine();
    }

    // The key in focus -- pressed or clicked last (Rico, 2026-11-07, levels-on-keys.html):
    // its name and its numbers large -- what the tester did, pressing Q while watching its levels,
    // without reading a key's corner -- while it is held and after, then its readings on one scale:
    // where it rests, the threshold, its highest, now.
    void DiagnosticsSection::DrawFollowLine()
    {
        if (!m_Selected || *m_Selected >= m_Keys.size())
        {
            ImGui::AlignTextToFramePadding();
            ColouredText(PanelColour::Muted, "Press a key, or click one: its levels show here, and stay once it is let go.");
            return;
        }

        const float u = Unit();
        const Key&  k = m_Keys[*m_Selected];
        std::optional<uint16_t> now, highest, lowest;
        if (k.isMapped)
        {
            const size_t position = size_t{ k.controllerColumn } * m_Info.details.controllerRows + k.controllerRow;
            if (position < m_Tool.size())
            {
                now     = m_Tool[position].Now();
                highest = m_Tool[position].Max();
                lowest  = m_Tool[position].Min();
            }
        }
        const bool pressed = IsPressedNow(*m_Selected);

        // The name, then each number large over its word.
        const float big = ImGui::GetStyle().FontSizeBase * 1.45f;
        ImGui::BeginGroup();
        PushHeaderFont(big);
        ImGui::TextUnformatted(k.name.c_str());
        ImGui::PopFont();
        ImGui::EndGroup();
        ImGui::SameLine(0.0f, 0.0f);
        ImGui::Dummy(ImVec2(std::max(0.0f, 110 * u - ImGui::GetItemRectSize().x), 1.0f));

        const auto number = [&](std::optional<int> value, const char* word, std::optional<ImU32> colour)
        {
            ImGui::SameLine(0.0f, 22 * u);
            ImGui::BeginGroup();
            PushHeaderFont(big);
            const std::string text = value ? std::to_string(*value) : "–";
            if (colour)
                ImGui::PushStyleColor(ImGuiCol_Text, *colour);
            ImGui::TextUnformatted(text.c_str());
            if (colour)
                ImGui::PopStyleColor();
            ImGui::PopFont();
            ColouredText(PanelColour::Muted, "%s", word);
            ImGui::EndGroup();
        };
        const auto asInt = [](std::optional<uint16_t> value) { return value ? std::optional<int>(*value) : std::nullopt; };
        number(asInt(now), "now", pressed ? std::optional<ImU32>(PressColour()) : std::nullopt);
        number(asInt(highest), "highest", std::nullopt);
        number(asInt(lowest), "lowest", std::nullopt);
        number(k.threshold, "threshold", U32(PanelColour::Warning));
        if (m_Info.thresholds.size() > 1)
            number(k.bin, "bin", BoardColours::Legend(LegendInk::Value, KeyFill::Alpha));

        // Until its second press alone, what the breathing outline asks, beside the numbers watched
        // while pressing: in the accent colour, outlined round (Rico, 2026-11-17; tester-feedback.md, 27).
        if (AsksAnotherPress())
        {
            const char* const asked = m_Health.keys[*m_Selected].pressesAlone == 0 ? "press it twice, alone" : "press it again, alone";
            const ImVec2      text  = ImGui::CalcTextSize(asked);
            const ImVec2      pad(10 * u, 4 * u);
            const float       tall = big + ImGui::GetTextLineHeightWithSpacing();   // a number over its word
            ImGui::SameLine(0.0f, 22 * u);
            const ImVec2 at  = ImGui::GetCursorScreenPos();
            const ImVec2 p0(at.x, at.y + std::max(0.0f, (tall - text.y) / 2 - pad.y));
            const ImVec2 p1(p0.x + text.x + 2 * pad.x, p0.y + text.y + 2 * pad.y);
            const ImU32  accent = ImGui::GetColorU32(ImGuiCol_CheckMark);
            ImGui::GetWindowDrawList()->AddRect(p0, p1, accent, (p1.y - p0.y) / 2, 0, std::max(1.0f, 1.5f * u));
            ImGui::GetWindowDrawList()->AddText(ImVec2(p0.x + pad.x, p0.y + pad.y), accent, asked);
            ImGui::Dummy(ImVec2(p1.x - p0.x, tall));
        }

        // Its readings on one line, at the right: the resting band, the threshold, the highest ring,
        // now the dot -- filled in the pressed colour once past.
        const float  width = 240 * u, height = 24 * u;
        const float  words = ImGui::CalcTextSize("rest · threshold · highest ○ · now ●").x;
        RightAlign(std::max(width, words));
        ImGui::BeginGroup();
        const ImVec2 at = ImGui::GetCursorScreenPos();
        ImGui::Dummy(ImVec2(width, height));
        ColouredText(PanelColour::Muted, "rest · threshold · highest ○ · now ●");
        ImGui::EndGroup();

        std::optional<int> restLow, restHigh;
        if (*m_Selected < m_Health.keys.size())
            if (const KeyStats& st = m_Health.keys[*m_Selected].stats; st.restMedian)
            {
                restLow  = *st.restMedian - std::max(1, st.restSpread / 2);
                restHigh = *st.restMedian + std::max(1, st.restSpread / 2);
            }

        int lo = k.threshold, hi = k.threshold;
        for (const std::optional<int> value : { asInt(now), asInt(highest), asInt(lowest), restLow, restHigh })
            if (value)
            {
                lo = std::min(lo, *value);
                hi = std::max(hi, *value);
            }
        lo -= 8;
        hi += 8;
        const auto x = [&](int level) { return at.x + 6 * u + (width - 12 * u) * static_cast<float>(level - lo) / static_cast<float>(hi - lo); };
        const float cy = at.y + height / 2;

        ImDrawList* const drawList = ImGui::GetWindowDrawList();
        drawList->AddLine(ImVec2(at.x + 6 * u, cy), ImVec2(at.x + width - 6 * u, cy), GridColour(), 2 * u);
        if (restLow)
            drawList->AddRectFilled(ImVec2(x(*restLow), cy - 5 * u), ImVec2(std::max(x(*restHigh), x(*restLow) + 2 * u), cy + 5 * u),
                                    Faded(RestColour(), 0.6f), 2 * u);
        drawList->AddLine(ImVec2(x(k.threshold), at.y + 1 * u), ImVec2(x(k.threshold), at.y + height - 1 * u),
                          U32(PanelColour::Warning), 2 * u);
        if (highest)
            drawList->AddCircle(ImVec2(x(*highest), cy), 4.5f * u, PressColour(), 0, 2 * u);
        if (now)
            drawList->AddCircleFilled(ImVec2(x(*now), cy), 5 * u, pressed ? PressColour() : TextColour());
    }

    // Good, at risk, failing, to check -- only when there is one -- and to do: the counts, each but
    // good a filter on the list (Rico, 2026-10-17).
    void DiagnosticsSection::DrawSummary()
    {
        size_t counts[5] = {};
        for (const JudgedKey& judged : m_Health.keys)
            ++counts[static_cast<int>(judged.verdict)];
        if (m_Health.keys.empty())
            counts[static_cast<int>(KeyVerdict::ToDo)] = m_Keys.size();

        const float       u        = Unit();
        const KeyVerdict  order[]  = { KeyVerdict::Good, KeyVerdict::AtRisk, KeyVerdict::Failing, KeyVerdict::ToCheck,
                                       KeyVerdict::ToDo };
        ImDrawList* const drawList = ImGui::GetWindowDrawList();
        bool              first    = true;

        for (KeyVerdict verdict : order)
        {
            const size_t count = counts[static_cast<int>(verdict)];
            if (verdict == KeyVerdict::ToCheck && count == 0)
                continue;
            if (!first)
                ImGui::SameLine(0.0f, 14 * u);
            first = false;

            char text[48];
            std::snprintf(text, sizeof(text), "%zu %s", count, WordOf(verdict));
            const float  box   = 9 * u;
            const ImVec2 size(box + 5 * u + ImGui::CalcTextSize(text).x, ImGui::GetFrameHeight());
            const ImVec2 at      = ImGui::GetCursorScreenPos();
            const bool   filters = verdict != KeyVerdict::Good && count > 0;

            ImGui::PushID(static_cast<int>(verdict));
            if (filters)
            {
                if (ImGui::Selectable("##filter", m_Filter == verdict, 0, size))
                {
                    m_Filter = m_Filter == verdict ? std::nullopt : std::optional(verdict);
                    m_Tab    = ListTab::Keys;
                }
                ImGui::SetItemTooltip("Show only these keys");
            }
            else
            {
                ImGui::Dummy(size);
            }
            ImGui::PopID();

            const ImVec2 b0(at.x, at.y + (size.y - box) / 2);
            const ImVec2 b1(b0.x + box, b0.y + box);
            if (verdict == KeyVerdict::Good)
                drawList->AddRectFilled(b0, b1, BoardColours::Fill(KeyFill::Alpha, 0.0f).face, 2 * u);
            else if (verdict != KeyVerdict::ToDo)
                drawList->AddRectFilled(b0, b1, BoardColours::ConditionTint(ConditionOf(verdict)), 2 * u);
            drawList->AddRect(b0, b1, verdict == KeyVerdict::Good ? BoardColours::Outline() : VerdictColour(verdict), 2 * u);
            drawList->AddText(ImVec2(b1.x + 5 * u, at.y + (size.y - ImGui::GetTextLineHeight()) / 2), TextColour(), text);
        }

        // Save report... beside Clear (Rico, 2026-11-15): what Signal levels shows, as one HTML file.
        RightAlign(ButtonWidth("Save report...") + ImGui::GetStyle().ItemSpacing.x + ButtonWidth("Clear"));
        ImGui::BeginDisabled(m_ReadingTimes.empty());
        if (ImGui::Button("Save report..."))
            SaveReport();
        ImGui::EndDisabled();
        ImGui::SetItemTooltip("Signal levels as one web page -- the keyboard, every key's levels and why, and every reading\n"
                              "since Clear -- to keep, or to send to whoever repairs or builds the board");
        ImGui::SameLine();
        if (ImGui::Button("Clear"))
            ClearReadings();
        ImGui::SetItemTooltip("Start a new pass: every reading so far forgotten");
    }

    // The list: problems first -- failing, then a weak controller column folded into one row, then
    // at risk and to check -- the weakest first within each.
    std::vector<DiagnosticsSection::ListRow> DiagnosticsSection::ListRows() const
    {
        std::vector<int> weak;
        for (const WeakColumn& column : m_Health.columns)
            weak.push_back(column.column);

        // A key of a weak column whose one problem is its weak press is said by the column's row.
        const auto inWeakColumn = [&](size_t key)
        {
            const JudgedKey& judged = m_Health.keys[key];
            return judged.verdict == KeyVerdict::AtRisk && judged.reasons == std::vector<KeyReason>{ KeyReason::OnlyJustPast } &&
                   std::find(weak.begin(), weak.end(), m_Keys[key].controllerColumn) != weak.end();
        };

        std::vector<size_t> loose;
        for (size_t key = 0; key < m_Health.keys.size(); ++key)
        {
            const KeyVerdict verdict = m_Health.keys[key].verdict;
            if (verdict != KeyVerdict::Good && verdict != KeyVerdict::ToDo && !inWeakColumn(key))
                loose.push_back(key);
        }
        std::stable_sort(loose.begin(), loose.end(), [this](size_t a, size_t b)
        {
            const JudgedKey& x = m_Health.keys[a];
            const JudgedKey& y = m_Health.keys[b];
            return OrderOf(x.verdict) != OrderOf(y.verdict) ? OrderOf(x.verdict) < OrderOf(y.verdict) : x.health < y.health;
        });

        std::vector<ListRow> rows;
        for (size_t key : loose)
            if (m_Health.keys[key].verdict == KeyVerdict::Failing)
                rows.push_back({ key, std::nullopt });
        for (const WeakColumn& column : m_Health.columns)
            rows.push_back({ std::nullopt, column.column });
        for (size_t key : loose)
            if (m_Health.keys[key].verdict != KeyVerdict::Failing)
                rows.push_back({ key, std::nullopt });

        if (!m_Filter)
            return rows;
        std::vector<ListRow> filtered;
        for (const ListRow& row : rows)
            if (row.column ? *m_Filter == KeyVerdict::AtRisk : m_Health.keys[*row.key].verdict == *m_Filter)
                filtered.push_back(row);
        return filtered;
    }

    void DiagnosticsSection::DrawKeyList()
    {
        const float u = Unit();
        m_HoveredKey.reset();
        m_HoveredColumn.reset();
        m_HoveredBin.reset();
        m_HoveringNotPressed = false;

        // Keys and Whole board: two answers to where the problems are, sharing one place; the Bin map,
        // the controller's calibration beside what each bin's keys show.
        if (const int chosen = Segments({ "Keys", "Whole board", "Bin map" }, static_cast<int>(m_Tab)); chosen >= 0)
            m_Tab = static_cast<ListTab>(chosen);
        ImGui::SameLine();

        if (m_Tab == ListTab::BinMap)
        {
            ColouredText(PanelColour::Muted, "the controller's calibration, one row per bin: hover a row to see its keys");
            ImGui::BeginChild("bins");
            DrawBinMap();
            ImGui::EndChild();
            return;
        }

        if (m_Tab == ListTab::WholeBoard)
        {
            ColouredText(PanelColour::Muted, "one dot per key: hover for its name, click to select it");
            ImGui::BeginChild("dots");
            ImGui::PushTextWrapPos(0.0f);
            DrawWholeBoard();
            ImGui::PopTextWrapPos();
            ImGui::EndChild();
            return;
        }

        const std::vector<ListRow> rows = ListRows();
        ColouredText(PanelColour::Muted, rows.empty() ? "the weakest first" : "the weakest first, hover a dot for its numbers");

        // When a quarter of the keys share one problem it is the keyboard's: said once.
        if (!m_Filter)
            for (const BoardNote& note : m_Health.notes)
                ColouredText(PanelColour::Warning, "%zu of %zu keys %s.", note.keys, m_Health.judged,
                             PluralOf(note.reason).c_str());

        if (!rows.empty())
            DrawBarsHeader();

        ImGui::BeginChild("rows");
        ImGui::PushTextWrapPos(0.0f);
        for (size_t index = 0; index < rows.size(); ++index)
        {
            const ListRow& row = rows[index];
            ImGui::PushID(static_cast<int>(index));
            const ImVec2 at       = ImGui::GetCursorScreenPos();
            const float  rowWidth = ImGui::GetContentRegionAvail().x;
            const float  rowH     = std::max(ImGui::GetTextLineHeight(), 16 * u) + 4 * u;

            if (row.column)
            {
                const WeakColumn* weak = nullptr;
                for (const WeakColumn& column : m_Health.columns)
                    if (column.column == *row.column)
                        weak = &column;

                // One row for the column: its keys light on the board under the pointer, not listed
                // one by one, which would push the other problems out of sight.
                if (ImGui::Selectable("##column", false, 0, ImVec2(rowWidth, rowH)))
                    m_View = View::Controller;
                if (ImGui::IsItemHovered())
                    m_HoveredColumn = *row.column;
                char name[48];
                std::snprintf(name, sizeof(name), "Column C%d  ·  %zu keys", *row.column, weak ? weak->keys : size_t{ 0 });
                ImDrawList* drawList = ImGui::GetWindowDrawList();
                drawList->AddText(ImVec2(at.x + 4 * u, at.y + 2 * u), VerdictColour(KeyVerdict::AtRisk), name);
                drawList->AddText(ImVec2(at.x + 158 * u, at.y + 2 * u), RestColour(),
                                  "its keys register more weakly than the rest of the keyboard");
            }
            else
            {
                const size_t     key    = *row.key;
                const JudgedKey& judged = m_Health.keys[key];
                if (ImGui::Selectable("##key", m_Selected == key, 0, ImVec2(rowWidth, rowH)))
                    ClickKey(key);
                const bool hovered = ImGui::IsItemHovered();
                if (hovered)
                    m_HoveredKey = key;

                ImDrawList*  drawList = ImGui::GetWindowDrawList();
                const ImVec2 nameAt(at.x + 4 * u, at.y + 2 * u);
                drawList->PushClipRect(nameAt, ImVec2(at.x + 150 * u, at.y + rowH), true);
                drawList->AddText(nameAt, VerdictColour(judged.verdict), m_Keys[key].name.c_str());
                drawList->PopClipRect();
                if (hovered && ImGui::GetIO().MousePos.x < at.x + 150 * u)
                    ImGui::SetTooltip("%s", ReasonsOf(judged, "\n", MoverOf(judged)).c_str());

                DrawBar(key, ImVec2(at.x + 158 * u, at.y + 2 * u), std::max(0.0f, rowWidth - 158 * u));
            }
            ImGui::PopID();
        }

        // Keys not pressed yet are a to-do, not a problem: one line each kind, plain on the board.
        const bool showToDo = !m_Filter || *m_Filter == KeyVerdict::ToDo;
        bool       anyToDo  = false;
        if (showToDo)
        {
            const std::pair<KeyToDo, const char*> kinds[] = { { KeyToDo::PressAgain, "Press again, firmly" },
                                                               { KeyToDo::Hold, "Hold a moment to measure" },
                                                               { KeyToDo::Press, "Not pressed yet" } };
            for (const auto& [kind, words] : kinds)
            {
                std::vector<std::string> names;
                if (m_Health.keys.empty() && kind == KeyToDo::Press)
                    for (const Key& key : m_Keys)
                        names.push_back(key.name);
                for (size_t key = 0; key < m_Health.keys.size(); ++key)
                    if (m_Health.keys[key].verdict == KeyVerdict::ToDo && m_Health.keys[key].toDo == kind)
                        names.push_back(m_Keys[key].name);
                if (names.empty())
                    continue;
                anyToDo = true;

                std::string line = std::string(words) + ": ";
                for (size_t index = 0; index < names.size() && index < 8; ++index)
                    line += (index == 0 ? "" : ", ") + names[index];
                if (names.size() > 8)
                    line += " and " + std::to_string(names.size() - 8) + " more";
                ColouredText(PanelColour::Muted, "%s.", line.c_str());
            }
        }
        if (rows.empty() && !(showToDo && anyToDo))
            ColouredText(PanelColour::Muted, "No key looks at risk.");

        ImGui::PopTextWrapPos();
        ImGui::EndChild();
    }

    // A key named in a cell, drawn as a small keycap -- so that "2" reads as the key, not as a number
    // (Rico, 2026-11-29). Its tooltip and click are the board's.
    bool DiagnosticsSection::DrawKeyChip(size_t key, const char* id)
    {
        const float        u    = Unit();
        const std::string& name = m_Keys[key].name;
        const ImVec2       text = ImGui::CalcTextSize(name.c_str());
        const ImVec2       size(std::max(text.x + 8 * u, 20 * u), ImGui::GetTextLineHeight() + 2 * u);
        const ImVec2       at = ImGui::GetCursorScreenPos();

        ImGui::PushID(id);
        const bool clicked = ImGui::InvisibleButton("##key", size);
        ImGui::PopID();
        const bool hovered = ImGui::IsItemHovered();
        if (hovered)
        {
            m_HoveredKey = key;
            if (key < m_Health.keys.size())
                ImGui::SetTooltip("%s", TooltipOf(key).c_str());
        }

        const BoardColours::Keycap colours  = BoardColours::Fill(KeyFill::Neutral, 0.0f);
        ImDrawList* const          drawList = ImGui::GetWindowDrawList();
        const ImVec2               end(at.x + size.x, at.y + size.y);
        drawList->AddRectFilled(at, end, colours.face, 3 * u);
        drawList->AddRect(at, end, hovered ? BoardColours::Highlighted() : BoardColours::Outline(), 3 * u, 0,
                          hovered ? 2.0f : 1.0f);
        drawList->AddText(ImVec2(at.x + (size.x - text.x) / 2, at.y + (size.y - text.y) / 2), colours.legend, name.c_str());
        if (clicked)
            ClickKey(key);
        return clicked;
    }

    // The Bin map (Rico, 2026-11-29; tester-feedback.md, 26; ui-design/bin-map.html): one row per bin
    // -- what the controller set at power-up, then what its keys show. The firmware sorts the keys by
    // their level at rest, cuts them into equal bins and gives each its median plus the activation
    // offset; so a bin's keys failing together blame its threshold rather than the keys. A table, not
    // a drawing: the Whole board shows the dots already. No colour per bin: a row hovered lights its
    // keys on the board.
    void DiagnosticsSection::DrawBinMap()
    {
        const float  u     = Unit();
        const size_t count = std::max<size_t>(1, m_Info.thresholds.size());
        const bool   many  = count > 1;

        struct Bin
        {
            size_t                keys = 0, atRisk = 0, failing = 0, notPressed = 0;
            std::optional<size_t> nearestRest;    // the key resting closest to the threshold
            std::optional<size_t> weakestPress;   // the key whose firmest press goes least past it
        };
        std::vector<Bin> bins(count);

        // A press that never crossed is weaker than any that did.
        const auto pressScore = [](const KeyStats& st) -> std::optional<int>
        {
            if (st.pressMargin)
                return *st.pressMargin;
            if (st.closest)
                return -std::max(0, *st.closest) - 1;
            return std::nullopt;
        };

        for (size_t key = 0; key < m_Keys.size(); ++key)
        {
            if (m_Keys[key].bin >= count)
                continue;
            Bin& bin = bins[m_Keys[key].bin];
            ++bin.keys;
            if (IsNotPressed(key))
                ++bin.notPressed;
            if (key >= m_Health.keys.size())
                continue;

            const JudgedKey& judged = m_Health.keys[key];
            const KeyStats&  st     = judged.stats;
            if (judged.verdict == KeyVerdict::AtRisk)
                ++bin.atRisk;
            if (judged.verdict == KeyVerdict::Failing)
                ++bin.failing;
            if (st.restMargin &&
                (!bin.nearestRest || *st.restMargin < *m_Health.keys[*bin.nearestRest].stats.restMargin))
                bin.nearestRest = key;
            if (const std::optional<int> score = pressScore(st);
                score && (!bin.weakestPress || *score < *pressScore(m_Health.keys[*bin.weakestPress].stats)))
                bin.weakestPress = key;
        }

        // Each header says what it is under the pointer.
        struct Column
        {
            const char* name;
            const char* tip;
        };
        const Column columns[] = {
            { many ? "bin" : "", "The controller's calibration bins, as numbered on each key" },
            { "threshold", "The level at which a key of this bin counts as pressed, set at power-up" },
            { "at rest", "The bin's median level at rest, measured at power-up: the threshold is this plus the "
                         "activation offset" },
            { "keys", "How many keys the controller put in this bin" },
            { "nearest at rest", "The key whose level at rest comes closest to the threshold, and how far it stays "
                                 "from it: too close, it may type by itself" },
            { "weakest press", "The key whose firmest press goes least far past the threshold: too little, presses "
                               "may be missed" },
            { "at risk", "Keys of this bin at risk: many in one bin point at its threshold rather than at the keys" },
            { "failing", "Keys of this bin that never reach the threshold, or type by themselves" },
            { "not pressed", "Keys of this bin not pressed yet: hover the number to see them on the board" },
        };
        constexpr int c_Columns = static_cast<int>(sizeof(columns) / sizeof(columns[0]));

        ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(8 * u, 3 * u));
        const ImGuiTableFlags flags =
            ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_ScrollY;
        if (ImGui::BeginTable("bins", c_Columns, flags))
        {
            for (const Column& column : columns)
                ImGui::TableSetupColumn(column.name);
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
            for (int index = 0; index < c_Columns; ++index)
            {
                ImGui::TableSetColumnIndex(index);
                ImGui::TableHeader(columns[index].name);
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("%s", columns[index].tip);
            }

            const auto level = [](size_t bin, const std::vector<uint16_t>& levels)
            {
                if (bin < levels.size())
                    ImGui::Text("%u", static_cast<unsigned>(levels[bin]));
                else
                    ColouredText(PanelColour::Muted, "-");
            };
            const auto tally = [](size_t value, std::optional<PanelColour> colour)
            {
                if (value == 0)
                    ColouredText(PanelColour::Muted, "-");
                else if (colour)
                    ColouredText(*colour, "%zu", value);
                else
                    ImGui::Text("%zu", value);
            };

            for (size_t index = 0; index < bins.size(); ++index)
            {
                const Bin& bin = bins[index];
                ImGui::PushID(static_cast<int>(index));
                ImGui::TableNextRow(0, ImGui::GetTextLineHeight() + 4 * u);

                // A bin no key is in, greyed (Rico, 2026-11-29): the firmware bins every controller
                // position, so on the F77 -- 75 keys of 128 -- the positions without a switch, resting
                // lowest, fill bin 0. Hovering it lights nothing.
                const bool empty = bin.keys == 0;
                if (empty)
                    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));

                // The row, hoverable across every column; the keycaps and the count drawn over it.
                ImGui::TableNextColumn();
                const std::string label = many ? std::to_string(index) : "one bin";
                ImGui::Selectable(label.c_str(), false, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap);
                bool hovered = ImGui::IsItemHovered();

                ImGui::TableNextColumn();
                level(index, m_Info.thresholds);
                ImGui::TableNextColumn();
                level(index, m_Info.referenceLevels);
                ImGui::TableNextColumn();
                ImGui::Text("%zu", bin.keys);

                ImGui::TableNextColumn();
                if (bin.nearestRest)
                {
                    DrawKeyChip(*bin.nearestRest, "rest");
                    hovered = hovered || ImGui::IsItemHovered();
                    ImGui::SameLine();
                    const int margin = *m_Health.keys[*bin.nearestRest].stats.restMargin;
                    if (margin < 0)
                        ColouredText(PanelColour::Error, "%d past", -margin);
                    else if (margin < m_SafeMargins.rest)
                        ColouredText(PanelColour::Warning, "%d away", margin);
                    else
                        ImGui::Text("%d away", margin);
                }
                else
                {
                    ColouredText(PanelColour::Muted, "-");
                }

                ImGui::TableNextColumn();
                if (bin.weakestPress)
                {
                    DrawKeyChip(*bin.weakestPress, "press");
                    hovered = hovered || ImGui::IsItemHovered();
                    ImGui::SameLine();
                    const KeyStats& st = m_Health.keys[*bin.weakestPress].stats;
                    if (st.pressMargin && *st.pressMargin < m_SafeMargins.press)
                        ColouredText(PanelColour::Warning, "%d past", *st.pressMargin);
                    else if (st.pressMargin)
                        ImGui::Text("%d past", *st.pressMargin);
                    else if (*st.closest <= 0)
                        ColouredText(PanelColour::Error, "touched, never past");
                    else
                        ColouredText(PanelColour::Error, "%d short", *st.closest);
                }
                else
                {
                    ColouredText(PanelColour::Muted, "-");
                }

                ImGui::TableNextColumn();
                tally(bin.atRisk, PanelColour::Warning);
                ImGui::TableNextColumn();
                tally(bin.failing, PanelColour::Error);
                ImGui::TableNextColumn();
                tally(bin.notPressed, std::nullopt);
                if (bin.notPressed > 0 && ImGui::IsItemHovered())
                {
                    hovered              = true;
                    m_HoveringNotPressed = true;
                }

                if (hovered && !empty)
                    m_HoveredBin = static_cast<uint8_t>(index);
                if (empty)
                    ImGui::PopStyleColor();
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
        ImGui::PopStyleVar();
    }

    namespace
    {
        // The bars' geometry (key-health.html, barSvg()): the threshold at a fixed place, the resting
        // side left of it scaled to the offset, the pressed side right of it to most keys' press.
        // One width per level on both sides (Rico, 2026-10-17), the threshold placed so that 1.6
        // times the offset fits at rest and a little more than most keys' hold pressed.
        struct BarScale
        {
            float u = 1.0f, width = 300.0f, x0 = 110.0f, perLevel = 1.0f;
            int   typical = 1;

            float At(float x) const { return u * std::clamp(x, 4.0f, width - 4.0f); }
            float Rest(float margin) const { return At(x0 - margin * perLevel); }
            float Press(float margin) const { return At(x0 + margin * perLevel); }
        };

        BarScale BarScaleOf(float u, int offset, int typical)
        {
            const float rest  = std::max(1, offset) * 1.6f;
            const float press = std::max(1, typical) * 1.15f;

            BarScale scale;
            scale.u        = u;
            scale.perLevel = (scale.width - 18.0f) / (rest + press);
            scale.x0       = 8.0f + rest * scale.perLevel;
            scale.typical  = typical;
            return scale;
        }

        bool IsNear(ImVec2 point, ImVec2 centre, float radius)
        {
            return std::hypot(point.x - centre.x, point.y - centre.y) <= radius;
        }
    }

    // The bars' header, on their own geometry: each part named where it sits, what it tells in a
    // tooltip on its name (Rico, 2026-10-17: a legend of symbols was unreadable).
    void DiagnosticsSection::DrawBarsHeader()
    {
        const float    u     = Unit();
        const BarScale scale = BarScaleOf(u, m_Scale.offset, m_Health.typical);
        const ImVec2   start = ImGui::GetCursorScreenPos();
        const ImVec2   at(start.x + 158 * u, start.y);
        ImDrawList*    drawList = ImGui::GetWindowDrawList();
        const float    x0       = at.x + scale.x0 * u;
        const float    xu       = at.x + scale.Press(static_cast<float>(scale.typical));

        const char* rest  = "at rest";
        const char* press = "pressed";
        drawList->AddCircleFilled(ImVec2(x0 - 16 * u - ImGui::CalcTextSize(rest).x, at.y + 8 * u), 4 * u, RestColour());
        TippedText(drawList, ImVec2(x0 - 8 * u - ImGui::CalcTextSize(rest).x, at.y + 1 * u), RestColour(), rest,
                   "How far the key stays from its threshold when untouched, the band how much it wanders.\n"
                   "Further is safer: closer, it may type by itself.");
        TippedText(drawList, ImVec2(x0 + 8 * u, at.y + 1 * u), PressColour(), press,
                   "How far past its threshold the key usually gets when pressed, the band how much its presses vary.\n"
                   "Further is safer: closer, it may miss presses.");
        drawList->AddCircleFilled(ImVec2(x0 + 16 * u + ImGui::CalcTextSize(press).x, at.y + 8 * u), 4.5f * u, PressColour());

        const char* threshold = "threshold";
        const char* most      = "most keys";
        drawList->AddLine(ImVec2(x0, at.y + 2 * u), ImVec2(x0, at.y + 16 * u), GridColour());
        TippedText(drawList, ImVec2(x0 - ImGui::CalcTextSize(threshold).x / 2, at.y + 16 * u), TextColour(), threshold,
                   "The level at which the controller counts the key as pressed.");
        drawList->AddLine(ImVec2(x0, at.y + 30 * u), ImVec2(x0, at.y + 35 * u), TextColour(), 1.5f * u);
        TippedText(drawList, ImVec2(xu - ImGui::CalcTextSize(most).x / 2, at.y + 16 * u), RestColour(), most,
                   "Where most keys of this keyboard usually get to when pressed.");
        DashedLine(drawList, ImVec2(xu, at.y + 30 * u), ImVec2(xu, at.y + 35 * u), RestColour(), 2 * u, 2 * u, 1.0f);

        // The ring, named when a bar shows one, left of the threshold's word.
        bool rings = false;
        for (const JudgedKey& judged : m_Health.keys)
            rings = rings || judged.movedBy.has_value();
        if (rings)
        {
            const char*  another = "another key";
            const ImU32  colour  = U32(PanelColour::Warning);
            const float  x       = std::max(at.x + 12 * u, x0 - ImGui::CalcTextSize(threshold).x / 2 - 8 * u -
                                                               ImGui::CalcTextSize(another).x);
            const ImVec2 ring(x - 8 * u, at.y + 23 * u);
            drawList->AddCircleFilled(ring, 4 * u, ImGui::GetColorU32(ImGuiCol_ChildBg) | IM_COL32_A_MASK);
            drawList->AddCircle(ring, 4 * u, colour, 0, 2 * u);
            TippedText(drawList, ImVec2(x, at.y + 16 * u), colour, another,
                       "At rest while another key is pressed alone: how close that key's press brings it to its\n"
                       "threshold -- shown when it comes closer than the rest margin.");
        }

        ImGui::Dummy(ImVec2(0.0f, 36 * u));
    }

    // A key's two margins on one track: its usual level at rest, the band how much it wanders; its
    // usual hold, the band how much its holds vary -- or, never across, a hollow dot where it stopped.
    void DiagnosticsSection::DrawBar(size_t key, ImVec2 at, float room)
    {
        const float      u      = Unit();
        const BarScale   scale  = BarScaleOf(u, m_Scale.offset, m_Health.typical);
        const JudgedKey& judged = m_Health.keys[key];
        const KeyStats&  st     = judged.stats;
        const float      cy     = at.y + 8 * u;
        const float      width  = std::min(scale.width * u, room);
        ImDrawList*      drawList = ImGui::GetWindowDrawList();
        const ImVec2     mouse    = ImGui::GetIO().MousePos;
        const bool       inWindow = ImGui::IsWindowHovered();

        drawList->PushClipRect(at, ImVec2(at.x + width, at.y + 16 * u), true);
        drawList->AddLine(ImVec2(at.x + 4 * u, cy), ImVec2(at.x + width - 4 * u, cy), GridColour(), 4 * u);
        const float xu = at.x + scale.Press(static_cast<float>(scale.typical));
        DashedLine(drawList, ImVec2(xu, at.y + 3 * u), ImVec2(xu, at.y + 13 * u), RestColour(), 2 * u, 2 * u, 1.0f);
        drawList->AddLine(ImVec2(at.x + scale.x0 * u, at.y), ImVec2(at.x + scale.x0 * u, at.y + 16 * u), TextColour(), 1.5f * u);

        std::string tip;
        if (st.medianMargin)
        {
            const float a      = at.x + scale.Rest(static_cast<float>(*st.medianMargin));
            const float spread = std::min(scale.x0 - 4.0f, st.restSpread * scale.perLevel) * u;
            drawList->AddRectFilled(ImVec2(a - spread / 2, cy - 3 * u), ImVec2(a - spread / 2 + std::max(2 * u, spread), cy + 3 * u),
                                    Faded(RestColour(), 0.35f), 3 * u);

            std::optional<float> p;
            if (st.pressMedianMargin)
            {
                const float x1 = at.x + scale.Press(static_cast<float>(st.pressBand->first));
                const float x2 = at.x + scale.Press(static_cast<float>(st.pressBand->second));
                drawList->AddRectFilled(ImVec2(std::min(x1, x2), cy - 3 * u),
                                        ImVec2(std::min(x1, x2) + std::max(2 * u, std::abs(x2 - x1)), cy + 3 * u),
                                        Faded(PressColour(), 0.3f), 3 * u);
                p = at.x + scale.Press(static_cast<float>(*st.pressMedianMargin));
            }
            else if (st.closest)
            {
                p = at.x + scale.Press(static_cast<float>(-*st.closest));
            }

            if (p)
            {
                const ImU32 line = judged.verdict == KeyVerdict::Failing ? VerdictColour(KeyVerdict::Failing)
                                   : judged.verdict == KeyVerdict::AtRisk ? VerdictColour(KeyVerdict::AtRisk)
                                                                           : PressColour();
                drawList->AddLine(ImVec2(a, cy), ImVec2(*p, cy), line, 2 * u);
                if (st.pressMedianMargin)
                    drawList->AddCircleFilled(ImVec2(*p, cy), 4.5f * u, PressColour());
                else
                {
                    drawList->AddCircleFilled(ImVec2(*p, cy), 4.5f * u, ImGui::GetColorU32(ImGuiCol_ChildBg) | IM_COL32_A_MASK);
                    drawList->AddCircle(ImVec2(*p, cy), 4.5f * u, VerdictColour(KeyVerdict::Failing), 0, 2 * u);
                }

                if (inWindow && IsNear(mouse, ImVec2(*p, cy), 6 * u))
                {
                    if (st.pressMedianMargin)
                    {
                        tip = "Pressed: usually " + std::to_string(*st.pressMedianMargin) + " past its threshold";
                        if (st.pressBand->second > st.pressBand->first)
                            tip += ", its presses from " + std::to_string(st.pressBand->first) + " to " +
                                   std::to_string(st.pressBand->second);
                        tip += " -- most keys " + std::to_string(m_Health.typical);
                    }
                    else
                    {
                        tip = *st.closest <= 0 ? "Pressed: touched its threshold, never held past it"
                                               : "Pressed: never got past its threshold -- stopped " +
                                                     std::to_string(*st.closest) + " short";
                    }
                }
            }

            // Where another key's press takes it at rest, a ring on the same line: else a key resting
            // far from its threshold would be listed with a bar that looks healthy (Rico, 2026-11-15).
            if (const KeyCoupling* coupling = NamedCouplingOf(key))
            {
                const ImVec2 ring(at.x + scale.Rest(static_cast<float>(coupling->left)), cy);
                const ImU32  colour = BoardColours::Tie(TieOf(*coupling));
                drawList->AddCircleFilled(ring, 5 * u, ImGui::GetColorU32(ImGuiCol_ChildBg) | IM_COL32_A_MASK);
                drawList->AddCircle(ring, 5 * u, colour, 0, 2.5f * u);
                if (inWindow && IsNear(mouse, ring, 6 * u))
                    tip = "At rest while " + m_Keys[coupling->pressed].name + " is pressed: " +
                          (coupling->left <= 0 ? "past its threshold by " + std::to_string(-coupling->left)
                                               : std::to_string(coupling->left) + " from its threshold") +
                          ", against " + std::to_string(*st.medianMargin) + " untouched";
            }

            drawList->AddCircleFilled(ImVec2(a, cy), 4 * u, RestColour());
            if (inWindow && IsNear(mouse, ImVec2(a, cy), 6 * u))
                tip = "At rest: " + std::to_string(*st.medianMargin) + " from its threshold" +
                      (st.restSpread ? ", wandering by " + std::to_string(st.restSpread) : std::string());
        }
        else if (st.stuck)
        {
            const ImVec2 dot(at.x + scale.Press(scale.typical * 0.8f), cy);
            drawList->AddCircleFilled(dot, 4.5f * u, VerdictColour(KeyVerdict::Failing));
            if (inWindow && IsNear(mouse, dot, 6 * u))
                tip = "Seen pressed without being touched";
        }
        drawList->PopClipRect();

        if (!tip.empty())
            ImGui::SetTooltip("%s", tip.c_str());
    }

    // One dot per key, two rows -- at rest, pressed -- the threshold between them, each row on its
    // own scale; the orange zones are where a dot means at risk (Rico, 2026-10-17: it replaced the
    // histograms, whose bars said neither what they counted nor which keys they held).
    void DiagnosticsSection::DrawWholeBoard()
    {
        const float  u        = Unit();
        const float  w        = std::max(300 * u, std::min(500 * u, ImGui::GetContentRegionAvail().x));
        const float  rowH     = 46 * u;
        const float  lineH    = ImGui::GetTextLineHeight();
        const ImVec2 at       = ImGui::GetCursorScreenPos();
        ImDrawList*  drawList = ImGui::GetWindowDrawList();

        // The rows' names in a gutter of their own, the hints on a line above the rows: no dot ever
        // lands on a word.
        const char* restName  = "at rest";
        const char* pressName = "pressed";
        const float gutter    = std::max(ImGui::CalcTextSize(restName).x, ImGui::CalcTextSize(pressName).x) + 12 * u;
        const float left      = at.x + gutter;   // the dots' area
        const float right     = at.x + w;

        // One scale for both rows, a level as wide on each (Rico, 2026-10-17), the threshold placed so
        // that the widest margin of each side fits.
        float restMax  = m_Scale.offset * 1.6f;
        float pressMax = m_Health.typical * 1.6f;
        for (const JudgedKey& judged : m_Health.keys)
        {
            restMax  = std::max(restMax, static_cast<float>(judged.stats.medianMargin.value_or(0)));
            pressMax = std::max(pressMax, static_cast<float>(judged.stats.pressMargin.value_or(0)));
        }
        restMax  = std::max(restMax, 1.0f);
        pressMax = std::max(pressMax, 1.0f);

        const float inset   = 8 * u;
        const float perStep = (right - left - 2 * inset) / (restMax + pressMax);
        const float x0      = left + inset + restMax * perStep;
        const auto  xr      = [&](float margin) { return std::clamp(x0 - margin * perStep, left + inset, right - inset); };
        const auto  xp      = [&](float margin) { return std::clamp(x0 + margin * perStep, left + inset, right - inset); };
        const float top    = at.y + lineH + 4 * u;   // under the hints
        const float yRest  = top + rowH / 2;
        const float yPress = top + rowH + 10 * u + rowH / 2;
        const float bottom = yPress + rowH / 2;
        const ImU32 zone   = BoardColours::ConditionTint(KeyCondition::AtRisk);
        const ImU32 red    = VerdictColour(KeyVerdict::Failing);

        drawList->AddRectFilled(ImVec2(xr(static_cast<float>(m_JudgedMargins.rest)), yRest - rowH / 2), ImVec2(x0, yRest + rowH / 2), zone);
        drawList->AddRectFilled(ImVec2(x0, yPress - rowH / 2), ImVec2(xp(static_cast<float>(m_JudgedMargins.press)), bottom), zone);
        drawList->AddLine(ImVec2(x0, top), ImVec2(x0, bottom + 4 * u), red, 1.5f * u);

        const char* threshold = "threshold";
        drawList->AddText(ImVec2(x0 - ImGui::CalcTextSize(threshold).x / 2, bottom + 6 * u), red, threshold);
        drawList->AddText(ImVec2(at.x, yRest - lineH / 2), RestColour(), restName);
        drawList->AddText(ImVec2(at.x, yPress - lineH / 2), RestColour(), pressName);

        const char* restSafer  = "<- further from it is safer";
        const char* pressSafer = "further past it is safer ->";
        drawList->AddText(ImVec2(std::max(left, x0 - 8 * u - ImGui::CalcTextSize(restSafer).x), at.y), RestColour(), restSafer);
        drawList->AddText(ImVec2(x0 + 8 * u, at.y), RestColour(), pressSafer);

        const ImVec2              mouse = ImGui::GetIO().MousePos;
        std::optional<size_t>     under;
        float                     nearest = 7 * u;
        for (size_t key = 0; key < m_Health.keys.size(); ++key)
        {
            const JudgedKey& judged = m_Health.keys[key];
            const float      jitter = static_cast<float>(static_cast<int>(key * 37 % 13) - 6) * 2.6f * u;
            const bool       good   = judged.verdict == KeyVerdict::Good;
            const bool       chosen = m_Selected == key;
            const float      r      = (chosen ? 6.0f : good ? 3.0f : 4.5f) * u;
            const ImU32      colour = good ? Faded(RestColour(), 0.55f) : VerdictColour(judged.verdict);

            const auto dot = [&](float x, float y, bool hollow)
            {
                const ImVec2 centre(x, y + jitter * (good ? 1.0f : 0.4f));
                drawList->AddCircleFilled(centre, r, hollow ? (ImGui::GetColorU32(ImGuiCol_ChildBg) | IM_COL32_A_MASK) : colour);
                drawList->AddCircle(centre, r, chosen ? BoardColours::Selected() : colour, 0, (chosen ? 2.5f : 1.5f) * u);
                const float distance = std::hypot(mouse.x - centre.x, mouse.y - centre.y);
                if (distance < nearest)
                {
                    nearest = distance;
                    under   = key;
                }
            };

            const KeyStats& st = judged.stats;
            if (st.stuck)
            {
                dot(std::min(x0 + 30 * u, right - inset), yRest, false);
                continue;
            }
            if (st.medianMargin)
                dot(xr(static_cast<float>(*st.medianMargin)), yRest, false);
            if (st.pressMargin)
                dot(xp(static_cast<float>(*st.pressMargin)), yPress, false);
            else if (st.closest)
                dot(xp(-static_cast<float>(std::max(0, *st.closest))) - (*st.closest <= 0 ? 6 * u : 0.0f), yPress, true);
        }

        ImGui::InvisibleButton("##dots", ImVec2(w, bottom + 8 * u + lineH - at.y));
        if (under && ImGui::IsItemHovered())
        {
            const JudgedKey& judged = m_Health.keys[*under];
            ImGui::SetTooltip("%s  ·  %s%s%s", m_Keys[*under].name.c_str(), WordOf(judged.verdict),
                              judged.reasons.empty() ? "" : ": ", ReasonsOf(judged, "; ", MoverOf(judged)).c_str());
            m_HoveredKey = *under;
            if (ImGui::IsItemClicked())
                ClickKey(*under);
        }
        ColouredText(PanelColour::Muted, "Healthy keys crowd far from the threshold on both rows. A dot in the orange zone "
                                         "is at risk; a hollow dot on the pressed row never got past the threshold.");
    }

    // A key's levels: its own last presses, side by side, whenever they were -- a window of the last
    // seconds would lose a key pressed a minute ago -- each saying what it held past the threshold,
    // too short to measure, or not across; at their left its resting readings (Rico, 2026-10-17).
    void DiagnosticsSection::DrawKeyLevels()
    {
        if (!m_Selected || *m_Selected >= m_Health.keys.size() || !m_Keys[*m_Selected].isMapped)
        {
            ImGui::TextUnformatted("A key's levels");
            ColouredText(PanelColour::Muted, "Click a key, on the board or in the list, to see its levels.");
            return;
        }

        const float      u      = Unit();
        const Key&       k      = m_Keys[*m_Selected];
        const JudgedKey& judged = m_Health.keys[*m_Selected];
        const KeyStats&  st     = judged.stats;
        const std::vector<uint16_t>& trace =
            m_Traces[size_t{ k.controllerColumn } * m_Info.details.controllerRows + k.controllerRow];
        const size_t n = std::min(trace.size(), m_JudgedReadings);   // the readings judged

        ImGui::TextUnformatted(k.name.c_str());
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, judged.verdict == KeyVerdict::Good ? ImGui::GetColorU32(ImGuiCol_TextDisabled)
                                                                                : VerdictColour(judged.verdict));
        ImGui::Text("·  %s", WordOf(judged.verdict));
        ImGui::PopStyleColor();

        // The scale: every reading of the key, its threshold and its bin's resting level.
        int lo = k.threshold;
        int hi = k.threshold;
        for (size_t i = 0; i < n; ++i)
            if (trace[i] > 0)
            {
                lo = std::min<int>(lo, trace[i]);
                hi = std::max<int>(hi, trace[i]);
            }
        if (k.bin < m_Info.referenceLevels.size())
        {
            lo = std::min<int>(lo, m_Info.referenceLevels[k.bin]);
            hi = std::max<int>(hi, m_Info.referenceLevels[k.bin]);
        }
        lo -= 5;
        hi += 5;

        // Three lines under each press: what it held, where the key rested before it, when.
        const float  lineH = ImGui::GetTextLineHeight();
        const float  top = 14 * u, bottom = 3 * lineH + 8 * u, H = top + 90 * u + bottom;
        const float  wordsY = H - bottom + 6 * u;
        const ImVec2 at = ImGui::GetCursorScreenPos();
        const auto   Y  = [&](int v) { return at.y + top + (1.0f - static_cast<float>((v > 0 ? v : lo) - lo) / (hi - lo)) * (H - top - bottom); };
        ImDrawList*  drawList = ImGui::GetWindowDrawList();
        const ImU32  red      = VerdictColour(KeyVerdict::Failing);

        // At rest: its resting readings' range as a band, its usual level as a line.
        std::vector<bool> inPress(n);
        for (const PressAttempt& press : st.presses)
            for (size_t x = press.first; x <= press.last && x < n; ++x)
                inPress[x] = true;
        std::optional<int> rLo, rHi;
        for (size_t i = 0; i < n; ++i)
            if (!inPress[i])
            {
                rLo = std::min<int>(rLo.value_or(trace[i]), trace[i]);
                rHi = std::max<int>(rHi.value_or(trace[i]), trace[i]);
            }
        drawList->AddText(ImVec2(at.x + 4 * u, at.y), RestColour(), "at rest");
        if (rLo && st.restMedian)
        {
            drawList->AddRectFilled(ImVec2(at.x + 10 * u, std::min(Y(*rHi), Y(*rLo))),
                                    ImVec2(at.x + 38 * u, std::max(Y(*rHi), Y(*rLo)) + 2 * u), Faded(RestColour(), 0.35f));
            drawList->AddLine(ImVec2(at.x + 10 * u, Y(*st.restMedian)), ImVec2(at.x + 38 * u, Y(*st.restMedian)), RestColour(), 2 * u);
            const std::string range = std::to_string(*rLo) + "-" + std::to_string(*rHi);
            drawList->AddText(ImVec2(at.x + 24 * u - ImGui::CalcTextSize(range.c_str()).x / 2, at.y + wordsY), RestColour(),
                              range.c_str());
        }
        DashedLine(drawList, ImVec2(at.x + 6 * u, Y(k.threshold)), ImVec2(at.x + 42 * u, Y(k.threshold)), red, 5 * u, 3 * u, 1.0f);

        static const std::vector<PressAttempt> c_None;
        const std::vector<PressAttempt>&       presses = st.stuck ? c_None : st.presses;
        if (presses.empty())
        {
            drawList->AddText(ImVec2(at.x + 60 * u, at.y + H / 2 - 7 * u), RestColour(),
                              st.stuck ? "Seen pressed all the time: no press to show" : "Not pressed yet");
        }
        else
        {
            const size_t first = presses.size() > 4 ? presses.size() - 4 : 0;
            // Each box as wide as the longest of the words under it, so they never run into each other.
            const float  pw = std::max(76 * u, ImGui::CalcTextSize("too short to measure").x + 4 * u);
            const float  gap = 8 * u, x0 = 52 * u;
            const double now = m_ReadingTimes.empty() ? 0.0 : m_ReadingTimes[std::min(n, m_ReadingTimes.size()) - 1];
            for (size_t j = first; j < presses.size(); ++j)
            {
                const PressAttempt& press = presses[j];
                const size_t        a     = press.first >= 2 ? press.first - 2 : 0;
                const size_t        z     = std::min(n - 1, press.last + 2);
                const float         left  = at.x + x0 + static_cast<float>(j - first) * (pw + gap);
                const auto          X     = [&](size_t i) { return left + static_cast<float>(i - a) / std::max<size_t>(1, z - a) * pw; };

                drawList->AddRect(ImVec2(left - 2 * u, at.y + top - 4 * u), ImVec2(left + pw + 2 * u, at.y + H - bottom + 4 * u),
                                  GridColour(), 4 * u);
                DashedLine(drawList, ImVec2(left - 2 * u, Y(k.threshold)), ImVec2(left + pw + 2 * u, Y(k.threshold)), red,
                           5 * u, 3 * u, 1.0f);

                std::vector<ImVec2> points;
                for (size_t i = a; i <= z; ++i)
                    points.emplace_back(X(i), Y(trace[i]));
                drawList->AddPolyline(points.data(), static_cast<int>(points.size()),
                                      press.registered ? PressColour() : RestColour(), 0, 1.6f * u);
                for (size_t i = a; i <= z; ++i)
                    if (std::find(st.outliers.begin(), st.outliers.end(), i) != st.outliers.end())
                        drawList->AddCircle(ImVec2(X(i), Y(trace[i])), 4 * u, BoardColours::HighlightedSecond(), 0, 1.5f * u);

                std::string what = !press.registered ? "not across"
                                   : press.held ? "held " + std::to_string(m_Scale.direction * (*press.held - k.threshold)) + " past"
                                                : "too short to measure";
                const ImU32 colour = press.registered ? ImGui::ColorConvertFloat4ToU32(ColourOf(PanelColour::Success)) : RestColour();
                const auto  centred = [&](const std::string& text, float y, ImU32 ink)
                {
                    drawList->AddText(ImVec2(left + pw / 2 - ImGui::CalcTextSize(text.c_str()).x / 2, at.y + y), ink, text.c_str());
                };
                centred(what, wordsY, colour);

                // Where the key rested just before the press -- its last readings at rest, up to five, by
                // their median -- or, pressed from the first reading, just after it (Rico, 2026-10-17).
                std::vector<int> before;
                for (size_t i = press.first; i > 0 && before.size() < 5;)
                    if (!inPress[--i])
                        before.push_back(trace[i]);
                for (size_t i = press.last + 1; before.empty() && i < n && i <= press.last + 5; ++i)
                    if (!inPress[i])
                        before.push_back(trace[i]);
                if (!before.empty())
                {
                    std::sort(before.begin(), before.end());
                    const int margin = m_Scale.direction * (k.threshold - before[before.size() / 2]);
                    centred("rest " + std::to_string(margin) + (m_Scale.direction > 0 ? " below" : " above"), wordsY + lineH,
                            RestColour());
                }

                centred(press.first < m_ReadingTimes.size() ? Seconds(now - m_ReadingTimes[press.first]) : std::string(),
                        wordsY + 2 * lineH, RestColour());
            }
        }
        ImGui::Dummy(ImVec2(0.0f, H + 4 * u));

        std::string caption = ReasonsOf(judged, ". ", MoverOf(judged));
        if (!caption.empty())
            caption += ". ";
        if (!presses.empty())
            caption += "The dashed line: its threshold, " + std::to_string(k.threshold) +
                       ". The band at rest: its resting readings, the line its usual level.";
        if (!st.outliers.empty())
            caption += " Circled: the spring's overshoot, left out.";
        ColouredText(PanelColour::Muted, "%s", caption.c_str());

        DrawMovedBy(*m_Selected);
    }

    // What the other keys' presses do to it, on one scale (Rico, 2026-11-15): a line per key moving
    // it, from its usual level at rest to where that key's press takes it; the threshold dashed, the
    // rest margin before it shaded. In margins, so a Beam Spring reads the same way.
    void DiagnosticsSection::DrawMovedBy(size_t key)
    {
        const float     u  = Unit();
        const KeyStats& st = m_Health.keys[key].stats;

        std::vector<const KeyCoupling*> moving;   // the closest to its threshold first, as kept
        for (const KeyCoupling& coupling : m_Health.couplings)
            if (coupling.moved == key)
                moving.push_back(&coupling);

        ImGui::Spacing();
        ImGui::TextUnformatted("While other keys are pressed");
        if (moving.empty() || !st.medianMargin)
        {
            ColouredText(PanelColour::Muted, "No other key's press moves it.");
            return;
        }

        const KeyCoupling& worst = *moving.front();
        const std::string& by    = m_Keys[worst.pressed].name;
        if (worst.left <= 0)
            ImGui::Text("It goes past its threshold each time %s is pressed: it types by itself.", by.c_str());
        else if (worst.left < m_JudgedMargins.rest)
            ImGui::Text("%s brings it close to its threshold: it may type by itself while %s is held.", by.c_str(), by.c_str());
        else
        {
            std::string names;
            for (size_t index = 0; index < moving.size(); ++index)
                names += (index == 0 ? "" : index + 1 == moving.size() ? " and " : ", ") + m_Keys[moving[index]->pressed].name;
            ColouredText(PanelColour::Muted, "%s move%s it a little: it stays well short of its threshold.", names.c_str(),
                         moving.size() > 1 ? "" : "s");
        }

        // Margins from the threshold, left to right: its rest and a little more, then the threshold
        // and a little past.
        const float lineH  = ImGui::GetTextLineHeight();
        const float rowH   = std::max(20 * u, lineH + 4 * u);
        const float labelW = 110 * u;
        const float width  = std::min(380 * u, std::max(labelW + 120 * u, ImGui::GetContentRegionAvail().x));
        const int   far    = *st.medianMargin + std::max(3, st.restSpread) + 3;
        const int   past   = 4;
        const float top    = 4 * u;
        const float height = top + rowH * static_cast<float>(moving.size() + 1);
        const ImVec2 at    = ImGui::GetCursorScreenPos();
        const auto  X      = [&](int margin)
        {
            const int clamped = std::clamp(margin, -past, far);
            return at.x + labelW + (width - labelW - 10 * u) * static_cast<float>(far - clamped) / static_cast<float>(far + past);
        };
        ImDrawList* const drawList = ImGui::GetWindowDrawList();
        const ImU32       muted    = ImGui::GetColorU32(ImGuiCol_TextDisabled);
        const ImU32       warning  = U32(PanelColour::Warning);

        // The rest margin before the threshold, shaded; the threshold dashed through every line.
        drawList->AddRectFilled(ImVec2(X(m_JudgedMargins.rest), at.y + top), ImVec2(X(0), at.y + height),
                                Faded(warning, 0.12f));
        DashedLine(drawList, ImVec2(X(0), at.y), ImVec2(X(0), at.y + height), warning, 4 * u, 3 * u, 2 * u);

        const auto label = [&](float y, const std::string& text, ImU32 colour)
        {
            const ImVec2 size = ImGui::CalcTextSize(text.c_str());
            drawList->AddText(ImVec2(at.x + labelW - 8 * u - size.x, y - size.y / 2), colour, text.c_str());
        };

        // Nothing pressed: its band at rest.
        float y = at.y + top + rowH / 2;
        label(y, "nothing pressed", muted);
        const int halfSpread = std::max(1, st.restSpread / 2);
        drawList->AddRectFilled(ImVec2(X(*st.medianMargin + halfSpread), y - 5 * u),
                                ImVec2(std::max(X(*st.medianMargin - halfSpread), X(*st.medianMargin + halfSpread) + 3 * u), y + 5 * u),
                                Faded(RestColour(), 0.45f), 2 * u);

        // Each key moving it: an arrow from its rest to where that press takes it.
        for (const KeyCoupling* coupling : moving)
        {
            y += rowH;
            const ImU32 colour = TieOf(*coupling) == KeyTie::Safe ? TextColour() : BoardColours::Tie(TieOf(*coupling));
            label(y, m_Keys[coupling->pressed].name + " pressed", TextColour());
            const float from = X(*st.medianMargin), to = X(coupling->left);
            drawList->AddLine(ImVec2(from, y), ImVec2(to - 5 * u, y), colour, 2 * u);
            drawList->AddTriangleFilled(ImVec2(to, y), ImVec2(to - 7 * u, y - 4 * u), ImVec2(to - 7 * u, y + 4 * u), colour);
        }

        ImGui::Dummy(ImVec2(width, height));
        const char*  threshold = "threshold";
        const ImVec2 cursor    = ImGui::GetCursorScreenPos();
        drawList->AddText(ImVec2(X(0) - ImGui::CalcTextSize(threshold).x / 2, cursor.y), warning, threshold);
        ImGui::Dummy(ImVec2(width, lineH));
    }

    // --- Device -----------------------------------------------------------------------------------

    void DiagnosticsSection::DrawDevicePanel()
    {
        ImGui::TextUnformatted("Leyden Jar controller");
        ImGui::SameLine();
        ColouredText(PanelColour::Muted, "its firmware's own commands, beside Vial's");
        ImGui::Separator();
        DrawKeyOutputLine();
        ImGui::Separator();

        const leydenjar::ControllerInfo& info    = m_Info;
        const leydenjar::Details&        details = info.details;
        char                             text[160];

        const auto line = [&text](const char* name, const std::string& value)
        {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ColouredText(PanelColour::Muted, "%s", name);
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(value.c_str());
            (void)text;
        };

        // Unwrapped: in a column sized to fit, wrapping would fit it to one character.
        ImGui::PushTextWrapPos(-1.0f);
        if (ImGui::BeginTable("device", 3, ImGuiTableFlags_BordersInnerV))
        {
            ImGui::TableNextColumn();
            ImGui::TextUnformatted("Leyden Jar");
            if (ImGui::BeginTable("controller", 2, ImGuiTableFlags_SizingFixedFit))
            {
                std::snprintf(text, sizeof(text), "%u.%u.%u", info.version.major, info.version.mid, info.version.minor);
                line("Protocol", text);
                line("Switches", details.technology == leydenjar::SwitchTechnology::BeamSpring ? "Beam Spring" : "Model F");
                const char* wiring = info.mapping.wiring == static_cast<uint8_t>(leydenjar::MatrixWiring::LeydenJar) ? "the Leyden Jar's own"
                                     : info.mapping.wiring == static_cast<uint8_t>(leydenjar::MatrixWiring::XWhatsit) ? "an xwhatsit's"
                                     : info.mapping.wiring == static_cast<uint8_t>(leydenjar::MatrixWiring::Wcass)    ? "a Wcass's"
                                                                                                                      : "unknown";
                line("Wiring", wiring);
                std::snprintf(text, sizeof(text), "%u rows x %u columns", details.logicalRows, details.logicalColumns);
                line("QMK matrix", text);
                std::snprintf(text, sizeof(text), "%u rows x %u columns", details.controllerRows, details.controllerColumns);
                line("Controller", text);
                if (info.version >= leydenjar::c_SplitVersion)
                    line("Half", info.isLeftHalf ? "left" : "right");

                std::string calibration;
                for (size_t bin = 0; bin < info.thresholds.size(); ++bin)
                {
                    if (!calibration.empty())
                        calibration += "\n";
                    if (info.thresholds.size() > 1)
                        calibration += "bin " + std::to_string(bin) + ": ";
                    calibration += "threshold " + std::to_string(info.thresholds[bin]);
                    if (bin < info.referenceLevels.size())
                        calibration += ", at rest " + std::to_string(info.referenceLevels[bin]);
                }
                line("Calibration", calibration);
                ImGui::EndTable();
            }

            ImGui::TableNextColumn();
            ImGui::TextUnformatted(m_Keyboard.report.isVial ? "Vial" : "VIA");
            if (ImGui::BeginTable("vial", 2, ImGuiTableFlags_SizingFixedFit))
            {
                if (m_Keyboard.report.isVial)
                {
                    line("Protocol", std::to_string(m_Keyboard.report.vialProtocol));
                    if (m_Vial)
                    {
                        std::snprintf(text, sizeof(text), "%016llX", static_cast<unsigned long long>(m_Vial->keyboardUid));
                        line("Keyboard UID", text);
                    }
                }
                line("VIA protocol", std::to_string(m_Keyboard.report.viaProtocol));
                if (m_Keyboard.report.isVial)
                    line("Definition", std::to_string(m_DefinitionSize) + " bytes, from the board");
                ImGui::EndTable();
            }

            ImGui::TableNextColumn();
            ImGui::TextUnformatted("USB");
            if (ImGui::BeginTable("usb", 2, ImGuiTableFlags_SizingFixedFit))
            {
                std::snprintf(text, sizeof(text), "%04X : %04X", m_Identity.vendorId, m_Identity.productId);
                line("Vendor : product", text);
                line("Manufacturer", m_Identity.manufacturer);
                std::snprintf(text, sizeof(text), "%X.%02X", m_Identity.release >> 8, m_Identity.release & 0xFF);
                line("Release", text);
                line("Interface", "usage page FF60, usage 61");
                ImGui::EndTable();
            }
            ImGui::EndTable();
        }
        ImGui::PopTextWrapPos();

        ImGui::Separator();
        ImGui::TextUnformatted("Actions");

        // Enter bootloader at once, as the tool; Erase EEPROM asks first (Rico, 2026-10-17).
        const bool canAct = m_Link == Link::Open && !IsRequesting();
        if (ImGui::BeginTable("actions", 2))
        {
            // The buttons as wide as they are, what they do wrapping in the rest.
            ImGui::TableSetupColumn("action", ImGuiTableColumnFlags_WidthFixed);
            ImGui::TableSetupColumn("what", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::BeginDisabled(!canAct);
            if (ImGui::Button("Enter bootloader"))
                m_Request = Leave(false);
            ImGui::EndDisabled();
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            ColouredText(PanelColour::Muted, "to flash a new firmware: the board leaves Nazg and shows as a drive");

            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::BeginDisabled(!canAct);
            ImGui::PushStyleColor(ImGuiCol_Text, ColourOf(PanelColour::Error));
            if (ImGui::Button("Erase EEPROM"))
                m_EraseAsked = true;
            ImGui::PopStyleColor();
            ImGui::EndDisabled();
            ImGui::TableNextColumn();
            ImGui::AlignTextToFramePadding();
            ColouredText(PanelColour::Muted, "every layer, macro, tap dance, combo, override and setting back to the "
                                             "firmware's own -- the board restarts");
            ImGui::EndTable();
        }

        DrawEraseQuestion();
    }

    // In a dialog, naming what is lost.
    void DiagnosticsSection::DrawEraseQuestion()
    {
        const std::string title = "Erase the EEPROM of the " + m_Keyboard.Name() + "?###erase";
        if (m_EraseAsked && !ImGui::IsPopupOpen(title.c_str()))
            ImGui::OpenPopup(title.c_str());

        ImGui::SetNextWindowSize(ImVec2(430 * Unit(), 0.0f));
        if (!ImGui::BeginPopupModal(title.c_str(), nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings))
            return;

        ImGui::TextWrapped("Every layer, macro, tap dance, combo, key override and QMK setting goes back to the "
                           "firmware's own. It cannot be undone. The board restarts and comes back in the list.");
        ImGui::Spacing();

        const float width = ButtonWidth("Cancel") + ButtonWidth("Erase") + ImGui::GetStyle().ItemSpacing.x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, ImGui::GetContentRegionAvail().x - width));
        if (ImGui::Button("Cancel") || !m_EraseAsked)
        {
            m_EraseAsked = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Button, ColourOf(PanelColour::Error));
        if (ImGui::Button("Erase"))
        {
            m_EraseAsked = false;
            ImGui::CloseCurrentPopup();
            if (m_Link == Link::Open && !IsRequesting())
                m_Request = Leave(true);
        }
        ImGui::PopStyleColor();
        ImGui::EndPopup();
    }
}
