// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "RegionMenu.h"
#include "RegionMap.h"
#include "Bearings.h"
#include "Config.h"
#include "Keys.h"
#include "L10n.h"
#include "Listener.h"
#include "Log.h"
#include "MarkerAudio.h"
#include "MarkerMath.h"
#include "Modal.h"
#include "Ring.h"
#include "Speech.h"
#include "Text.h"
#include "Widgets.h"
#include "Game.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <float.h>

#pragma warning(push)
#pragma warning(disable: 4099)
#include <kenshi/util/UtilityT.h>
#pragma warning(pop)

namespace
{
    const char* kOwner = "adjacent regions";
    enum Section { Regions, Settlements, SectionCount };
    enum Page { ListPage, TooltipPage };
    struct Settlement
    {
        std::string name, handle;
        float x, z, distance;
        Settlement() : x(0), z(0), distance(0) {}
    };
    bool g_open = false;
    Section g_section = Regions;
    Page g_page = ListPage;
    size_t g_regionIndex = 0, g_settlementIndex = 0, g_tooltipIndex = 0;
    unsigned g_generation = 0;
    float g_originX = 0, g_originZ = 0;
    Bearings::View g_settlementView;
    std::string g_regionGuide, g_settlementGuide, g_tooltipGuide;
    std::vector<RegionMap::Neighbour> g_rows;
    std::vector<Settlement> g_settlements;
    std::vector<std::string> g_tooltipRows;

    void StopAudio()
    {
        MarkerAudio::StopAll(MarkerAudio::Regions);
    }

    void PlayAudio(const RegionMap::Neighbour& row)
    {
        Bearings::View view;
        if (!Listener::Read(view) || !view.facingKnown) return;
        const float units = static_cast<float>(Config::SonarUnitsPerMetre());
        const float x = (row.x - g_originX) / units;
        const float z = (row.z - g_originZ) / units;
        const float distance = std::sqrt(x * x + z * z);
        if (!_finite(x) || !_finite(z) || !_finite(distance)) return;
        float rightX = 0, rightZ = 0;
        Bearings::CameraRight(view.facingX, view.facingZ, rightX, rightZ);
        const MarkerMath::Mix mix = MarkerMath::Calculate(distance,
            x * rightX + z * rightZ, x * view.facingX + z * view.facingZ,
            Config::MarkerPanningStrength(), Config::MarkerPitchScale(),
            Config::RegionPitchDistanceMetres(), Config::RegionFadeMetres(),
            Config::MarkerNearMetres(), Config::MarkerNearMs(), Config::MarkerFarMs());
        if (!MarkerAudio::Prepare(1, MarkerAudio::Item1, MarkerAudio::Regions) ||
            !MarkerAudio::PlaySelection(1, mix.pan, mix.pitch, mix.volume, 0,
                                        MarkerAudio::Regions))
        {
            MarkerAudio::Remove(1, MarkerAudio::Regions);
            Log::Write("Region menu: item1 audio unavailable.");
            return;
        }
        Log::Write("Region menu audio: " + row.name + "; metres " +
            Text::Decimal(distance, 3) + "; pan " + Text::Decimal(mix.pan, 3) +
            "; pitch " + Text::Decimal(mix.pitch, 3) + "; volume " +
            Text::Decimal(mix.volume, 3));
    }

    void PlaySettlementAudio(const Settlement& row)
    {
        if (!g_settlementView.facingKnown) return;
        const float units = static_cast<float>(Config::SonarUnitsPerMetre());
        const float x = (row.x - g_settlementView.x) / units;
        const float z = (row.z - g_settlementView.z) / units;
        const float distance = std::sqrt(x * x + z * z);
        if (!_finite(x) || !_finite(z) || !_finite(distance)) return;
        float rightX = 0, rightZ = 0;
        Bearings::CameraRight(g_settlementView.facingX, g_settlementView.facingZ,
                              rightX, rightZ);
        const MarkerMath::Mix mix = MarkerMath::Calculate(distance,
            x * rightX + z * rightZ,
            x * g_settlementView.facingX + z * g_settlementView.facingZ,
            Config::MarkerPanningStrength(), Config::MarkerPitchScale(),
            Config::RegionPitchDistanceMetres(), Config::RegionFadeMetres(),
            Config::MarkerNearMetres(), Config::MarkerNearMs(), Config::MarkerFarMs());
        if (!MarkerAudio::Prepare(1, MarkerAudio::Item1, MarkerAudio::Regions) ||
            !MarkerAudio::PlaySelection(1, mix.pan, mix.pitch, mix.volume, 0,
                                        MarkerAudio::Regions))
        {
            MarkerAudio::Remove(1, MarkerAudio::Regions);
            Log::Write("Settlement menu: item1 audio unavailable.");
            return;
        }
        Log::Write("Settlement menu audio: " + row.name + "; metres " +
            Text::Decimal(distance, 3) + "; pan " + Text::Decimal(mix.pan, 3) +
            "; pitch " + Text::Decimal(mix.pitch, 3) + "; volume " +
            Text::Decimal(mix.volume, 3));
    }

    bool SettlementLess(const Settlement& a, const Settlement& b)
    {
        if (a.distance != b.distance) return a.distance < b.distance;
        if (a.name != b.name) return a.name < b.name;
        return a.handle < b.handle;
    }

    bool SnapshotSettlements(std::vector<Settlement>& out, Bearings::View& view)
    {
        if (::shou == NULL || ::shou->townList == NULL || !Listener::Read(view))
            return false;
        const lektor<RootObject*>& towns = ::shou->townList->getAllTowns();
        for (unsigned i = 0; i < towns.size(); ++i)
        {
            TownBase* town = dynamic_cast<TownBase*>(towns[i]);
            if (town == NULL || !town->isValid() || !town->isDiscovered() ||
                town->townType == TOWN_NULL || town->townType == TOWN_NEST ||
                town->townType == TOWN_NEST_MARKER)
                continue;
            const Ogre::Vector3 position = town->getPosition();
            const std::string name = town->getKnownName();
            if (name.empty() || !_finite(position.x) || !_finite(position.z)) continue;
            Settlement row;
            row.name = name;
            row.handle = town->getHandle().toString();
            row.x = position.x; row.z = position.z;
            row.distance = Bearings::Distance(view.x, view.z, row.x, row.z);
            if (!row.handle.empty() && _finite(row.distance)) out.push_back(row);
        }
        std::sort(out.begin(), out.end(), SettlementLess);
        return true;
    }

    TownBase* ResolveSettlement(const Settlement& row)
    {
        hand value;
        value.fromString(row.handle);
        TownBase* town = value.getTown();
        if (town == NULL || !town->isValid() || !town->isDiscovered() ||
            town->townType == TOWN_NULL || town->townType == TOWN_NEST ||
            town->townType == TOWN_NEST_MARKER)
            return NULL;
        return town;
    }

    void CopyNativeTooltipRows(const ToolTip* tooltip, std::vector<std::string>& rows)
    {
        for (size_t i = 0; i < tooltip->lines.size(); ++i)
        {
            const ToolTip::ToolTipLine* line = tooltip->lines[i];
            if (line == NULL || line->content == NULL) continue;
            // Steam 1.0.65 leaves rightBox uninitialised when the right caption
            // is empty. Only enumerate children actually created by MyGUI;
            // the native constructor creates the left column before the right.
            std::string text;
            const size_t count = line->content->getChildCount();
            for (size_t column = 0; column < count; ++column)
            {
                const std::string caption = Widgets::Caption(line->content->getChildAt(column));
                if (Text::Clean(caption).empty()) continue;
                if (!text.empty()) text += " ";
                text += caption;
            }
            if (!text.empty()) rows.push_back(text);
        }
    }

    bool ReadNativeTooltip(TownBase* town, std::vector<std::string>& rows)
    {
        if (town == NULL || ::gui == NULL) return false;
        ToolTip* tooltip = ::gui->getToolTip();
        MyGUI::Gui* mygui = MyGUI::Gui::getInstancePtr();
        if (tooltip == NULL || mygui == NULL) return false;
        MyGUI::Widget* probe = NULL;
        try
        {
            probe = mygui->createWidgetT("Widget", "PanelEmpty",
                MyGUI::IntCoord(0, 0, 1, 1), MyGUI::Align::Default,
                "Main", "wttbSettlementTooltipProbe");
            probe->setNeedMouseFocus(false);
            probe->setNeedKeyFocus(false);
            tooltip->setup(probe, town->getHandle());
            probe->eventToolTip(probe, MyGUI::ToolTipInfo(
                MyGUI::ToolTipInfo::Show, MyGUI::ITEM_NONE, MyGUI::IntPoint(0, 0)));
            CopyNativeTooltipRows(tooltip, rows);
            tooltip->hide();
            tooltip->clear(probe);
            mygui->destroyWidget(probe);
            return !rows.empty();
        }
        catch (...)
        {
            try
            {
                tooltip->hide();
                if (probe != NULL)
                {
                    tooltip->clear(probe);
                    mygui->destroyWidget(probe);
                }
            }
            catch (...) {}
            rows.clear();
            return false;
        }
    }

    bool OwnsModal()
    {
        const char* holder = Modal::Holder();
        return holder != NULL && std::strcmp(holder, kOwner) == 0;
    }

    void Close(bool announce, int code)
    {
        const bool wasOpen = g_open;
        g_open = false;
        StopAudio();
        g_rows.clear(); g_settlements.clear(); g_tooltipRows.clear();
        g_regionGuide.clear(); g_settlementGuide.clear(); g_tooltipGuide.clear();
        g_regionIndex = 0; g_settlementIndex = 0; g_tooltipIndex = 0;
        g_section = Regions; g_page = ListPage;
        g_originX = 0; g_originZ = 0;
        if (wasOpen && OwnsModal()) Modal::Leave(code);
        if (wasOpen) Log::Write("Region menu: closed.");
        if (wasOpen && announce)
            Speech::Say(L10n::T("regions.closed"), Speech::Interrupt, "regions-close");
    }

    void Announce()
    {
        StopAudio();
        std::string text;
        size_t index = 0, count = 0;
        if (g_page == TooltipPage)
        {
            index = g_tooltipIndex; count = g_tooltipRows.size();
            text = index == 0 ? g_tooltipGuide : g_tooltipRows[index - 1];
        }
        else if (g_section == Regions)
        {
            index = g_regionIndex; count = g_rows.size(); text = g_regionGuide;
            if (index != 0)
            {
                const RegionMap::Neighbour& row = g_rows[index - 1];
                const unsigned metres = Bearings::Metres(row.distance);
                const std::string distance = L10n::Format(metres == 1 ?
                    "sonar.distance_one" : "sonar.distance_many", Text::Number(metres));
                text = L10n::Format("regions.row", row.name,
                    L10n::T(row.direction.c_str()), distance);
                PlayAudio(row);
            }
        }
        else
        {
            index = g_settlementIndex; count = g_settlements.size();
            text = g_settlementGuide;
            if (index != 0)
            {
                const Settlement& row = g_settlements[index - 1];
                text = Bearings::Append(row.name, Bearings::Bearing(
                    Bearings::Clock(g_settlementView, row.x, row.z),
                    Bearings::Metres(row.distance), 0));
                PlaySettlementAudio(row);
            }
        }
        const std::string line = L10n::Format("journal.append", text,
            Ring::Position(index, count));
        Log::Write("Region menu: " + line);
        Speech::Say(line, Speech::Interrupt, "regions-menu");
    }

    void ChangeSection(Keys::Action action)
    {
        if (action == Keys::SectionNext)
            g_section = static_cast<Section>((g_section + 1) % SectionCount);
        else
            g_section = static_cast<Section>((g_section + SectionCount - 1) % SectionCount);
        Announce();
    }

    size_t SelectedPlayerCharacters(PlayerInterface* player)
    {
        if (player == NULL) return 0;
        size_t count = 0;
        const ogre_unordered_set<hand>::type& selected = player->selectedCharacters;
        for (ogre_unordered_set<hand>::type::const_iterator it = selected.begin();
             it != selected.end(); ++it)
        {
            Character* character = it->isValid() ? it->getCharacter() : NULL;
            if (character != NULL && character->isPlayerCharacter()) ++count;
        }
        return count;
    }

    void TravelToSettlement(int closingKey)
    {
        StopAudio();
        if (g_section != Settlements || g_settlementIndex == 0)
        {
            Announce();
            return;
        }
        const Settlement row = g_settlements[g_settlementIndex - 1];
        TownBase* town = ResolveSettlement(row);
        PlayerInterface* player = ::ou != NULL ? ::ou->player : NULL;
        const size_t selected = SelectedPlayerCharacters(player);
        Log::Write("Settlement travel requested: " + row.name + "; handle " +
            row.handle + "; selected " + Text::Number(selected) + ".");
        if (town == NULL || player == NULL || selected == 0)
        {
            Log::Write(town == NULL ? "Settlement travel: town unavailable." :
                "Settlement travel: no player characters selected.");
            Speech::Say(L10n::T(town == NULL ? "settlements.travel_unavailable" :
                "settlements.travel_no_selection"), Speech::Interrupt,
                "settlement-travel");
            return;
        }
        Ogre::Vector3 destination = town->getPosition();
        destination.y = UtilityT::getTerrainWithWaterHeight(destination.x, destination.z);
        if (!_finite(destination.x) || !_finite(destination.y) || !_finite(destination.z))
        {
            Log::Write("Settlement travel: native destination unavailable.");
            Speech::Say(L10n::T("settlements.travel_unavailable"),
                Speech::Interrupt, "settlement-travel");
            return;
        }
        // MapScreen::mapMouseReleased uses this exact normal-click order in
        // Steam 1.0.65. Going through playerMove here can select its local-world
        // branch because our accessible list is open instead of the native map.
        player->addOrderSelectedCharacters(NULL, MOVE_CUS_ORDERED, NULL,
                                            false, true, destination);
        Log::Write("Settlement travel dispatched: " + row.name + "; selected " +
            Text::Number(selected) + "; destination " +
            Text::Signed(static_cast<long long>(destination.x)) + "," +
            Text::Signed(static_cast<long long>(destination.y)) + "," +
            Text::Signed(static_cast<long long>(destination.z)) + ".");
        Close(false, closingKey);
        Speech::Say(L10n::Format("settlements.travel", row.name),
            Speech::Interrupt, "settlement-travel");
    }

    void OpenTooltip()
    {
        StopAudio();
        if (g_section != Settlements || g_settlementIndex == 0) return;
        const Settlement& row = g_settlements[g_settlementIndex - 1];
        Log::Write("Settlement tooltip requested: " + row.name + "; handle " + row.handle);
        TownBase* town = ResolveSettlement(row);
        std::vector<std::string> lines;
        if (town == NULL || !ReadNativeTooltip(town, lines))
        {
            Log::Write(town == NULL ? "Settlement tooltip: town unavailable." :
                "Settlement tooltip: native reader returned no rows.");
            Speech::Say(L10n::T("settlements.tooltip_unavailable"),
                        Speech::Interrupt, "settlement-tooltip");
            return;
        }
        g_tooltipRows.swap(lines); g_tooltipIndex = 0; g_page = TooltipPage;
        g_tooltipGuide = L10n::Format("settlements.tooltip_guide", row.name,
            Text::Number(g_tooltipRows.size()), Keys::KeyFor(Keys::Back));
        Log::Write("Settlement tooltip: " + row.name + "; " +
            Text::Number(g_tooltipRows.size()) + " native rows.");
        Announce();
    }
}

namespace RegionMenu
{
    bool IsOpen() { return g_open; }

    void Open(float x, float z)
    {
        if (g_open || Modal::Holder() != NULL) return;
        try
        {
            const unsigned generation = RegionMap::Generation();
            RegionMap::Place place;
            std::vector<RegionMap::Neighbour> rows;
            std::vector<Settlement> settlements;
            Bearings::View settlementView;
            bool partial = false;
            if (!RegionMap::Neighbours(x, z, place, rows, partial))
            {
                Speech::Say(L10n::T("regions.unavailable"), Speech::Interrupt, "regions-menu");
                return;
            }
            const bool settlementsAvailable = SnapshotSettlements(settlements, settlementView);
            const std::string sectionKeys = Keys::KeyFor(Keys::SectionPrevious) +
                "/" + Keys::KeyFor(Keys::SectionNext);
            std::string regionGuide = L10n::Format("regions.guide", place.region,
                Text::Number(rows.size()), Keys::KeyFor(Keys::Back));
            regionGuide += ". " + L10n::Format("regions.sections", sectionKeys);
            if (partial) regionGuide += ". " + L10n::T("regions.partial");
            if (rows.empty()) regionGuide += ". " + L10n::T("regions.empty");
            std::string settlementGuide = settlementsAvailable
                ? L10n::Format("settlements.guide", Text::Number(settlements.size()),
                    Config::KeyDescribe(), Keys::KeyFor(Keys::Back)) + ". " +
                    L10n::Format("settlements.travel_guide",
                        Keys::KeyFor(Keys::Activate)) +
                    ". " + L10n::Format("regions.sections", sectionKeys)
                : L10n::T("settlements.unavailable");
            if (settlementsAvailable && settlements.empty())
                settlementGuide += ". " + L10n::T("settlements.empty");
            if (generation != RegionMap::Generation() || !Modal::Enter(kOwner)) return;
            // Enter can call native pause/input. A nested load invalidates the
            // snapshot even if it has already ended before Enter returns.
            if (generation != RegionMap::Generation())
            {
                if (OwnsModal()) Modal::Leave(0);
                return;
            }
            g_rows.swap(rows); g_settlements.swap(settlements);
            g_regionGuide = regionGuide; g_settlementGuide = settlementGuide;
            g_regionIndex = 0; g_settlementIndex = 0; g_tooltipIndex = 0;
            g_section = Regions; g_page = ListPage;
            g_settlementView = settlementView;
            g_originX = x; g_originZ = z;
            g_generation = generation; g_open = true;
            Announce();
        }
        catch (...)
        {
            Close(false, 0);
            if (OwnsModal()) Modal::Leave(0);
            Log::Write("Region menu: opening failed.");
            Speech::Say(L10n::T("regions.unavailable"), Speech::Interrupt, "regions-menu");
        }
    }

    void HandleKey(int code, bool shift, bool control, bool alt)
    {
        if (!g_open) return;
        try
        {
            if (g_generation != RegionMap::Generation() || !OwnsModal()) { Close(false, 0); return; }
            const Keys::Action verb = Keys::GameplayOf(code, shift, control, alt);
            const Keys::Action action = (!control && !alt) ? Keys::Of(code, shift) : Keys::None;
            if (verb == Keys::AdjacentRegions)
                Close(true, code);
            else if (g_page == TooltipPage)
            {
                if (action == Keys::Back)
                {
                    g_page = ListPage; g_tooltipRows.clear(); g_tooltipGuide.clear();
                    g_tooltipIndex = 0; Announce();
                }
                else if (Ring::Move(action, g_tooltipIndex, g_tooltipRows.size()) ||
                         action == Keys::Activate || action == Keys::Repeat)
                    Announce();
            }
            else if (action == Keys::Back)
                Close(true, code);
            else if (action == Keys::SectionNext || action == Keys::SectionPrevious)
                ChangeSection(action);
            else if (verb == Keys::Describe)
                OpenTooltip();
            else if (action == Keys::Activate)
                TravelToSettlement(code);
            else if ((g_section == Regions && Ring::Move(action, g_regionIndex, g_rows.size())) ||
                     (g_section == Settlements && Ring::Move(action, g_settlementIndex, g_settlements.size())) ||
                     action == Keys::Repeat)
                Announce();
        }
        catch (...)
        {
            Log::Write("Region menu: navigation failed; closing.");
            Close(false, 0);
        }
    }

    void Tick(bool eligible)
    {
        if (g_open && (!eligible || g_generation != RegionMap::Generation() || !OwnsModal()))
            Close(false, 0);
    }

    void Reset() { Close(false, 0); }
}
