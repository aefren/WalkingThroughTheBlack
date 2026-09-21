// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#include "BuildAccess.h"
#include "Bearings.h"
#include "Config.h"
#include "Cursor.h"
#include "Explorer.h"
#include "Game.h"
#include "GameplayInput.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "MarkerAudio.h"
#include "Modal.h"
#include "Navigation.h"
#include "Ring.h"
#include "Sonar.h"
#include "Speech.h"
#include "Text.h"
#include "Widgets.h"

#include <algorithm>
#include <stdexcept>
#include <vector>
#include "BuildWallState.h"

namespace
{
    BuildModeWindow* g_window = NULL;
    MyGUI::Widget* g_root = NULL;
    MyGUI::Widget* g_sink = NULL;
    bool g_ready = false, g_open = false, g_wired = false, g_spatial = false, g_failed = false;
    bool g_closing = false;
    bool g_down[256] = {false};
    unsigned g_loading = 0;
    DWORD g_thread = 0;
    size_t g_section = 0, g_index[6] = {0, 0, 0, 0, 0, 0};
    float g_x = 0, g_y = 0, g_z = 0;
    float g_previewX = 0, g_previewY = 0, g_previewZ = 0;
    int g_previewFloor = 0;
    bool g_hasPreviewPosition = false;
    // mouseTrace/isBuildMode are shared engine entry points, including worker
    // threads. A thread-local scope keeps those calls out of our UI state.
    __declspec(thread) bool g_inPlayer = false;
    bool g_aimed = false, g_place = false;
    bool g_attempted = false, g_placed = false, g_readPreview = false;
    DWORD g_requestedAt = 0;
    Keys::Action g_adjust = Keys::None;
    std::string g_variant, g_pendingVariant, g_message, g_nativeCommands;
    std::string g_reasons;
    bool g_waitVariant = false;
    bool g_projectionLogged = false;
    bool g_wallReady = false, g_wallFrame = false, g_wallArmed = false, g_finish = false, g_finishing = false;
    unsigned g_generation = 0;

    struct Row
    {
        std::string id, text;
        int top, left;
        Row() : top(0), left(0) {}
    };
    typedef std::vector<Row> Rows;
    Rows g_rows[6];
    struct Binding
    {
        int code;
        InputHandler::GameMode mode;
        std::string command;
    };
    std::vector<Binding> g_nativeBindings;
    InputHandler* g_input = NULL;

    void Say(const std::string& text)
    {
        Log::Write("Construction: " + text);
        Speech::Say(text, Speech::Interrupt, "construction");
    }
    void PlayCheckSound(bool passed)
    {
        const unsigned sound = passed ? MarkerAudio::Building1 : MarkerAudio::Building2;
        if (!MarkerAudio::Prepare(1, sound, MarkerAudio::Construction) ||
            !MarkerAudio::Update(1, 0.0f, 1.0f, 1.0f, true, MarkerAudio::Construction))
            Log::Write(std::string("Construction: could not play ") +
                (passed ? "building1.wav." : "building2.wav."));
    }
    std::string Join(const std::string& a, const std::string& b)
    {
        return a.empty() ? b : b.empty() ? a : L10n::Format("build.join", a, b);
    }
    void Discard()
    {
        ++g_generation;
        g_finish = false; g_finishing = false; g_wallFrame = false; g_wallArmed = false;
        g_attempted = false; g_placed = false;
        g_place = false; g_readPreview = false; g_adjust = Keys::None;
        g_waitVariant = false;
        g_reasons.clear();
        g_hasPreviewPosition = false;
    }
    class Unlinker : public MyGUI::IUnlinkWidget
    {
        virtual void _unlinkWidget(MyGUI::Widget* widget)
        {
            if (widget == g_root) { g_root = NULL; g_window = NULL; Discard(); }
            if (widget == g_sink) g_sink = NULL;
        }
    } g_unlinker;

    bool Foreground()
    {
        DWORD process = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &process);
        return process == GetCurrentProcessId();
    }
    bool Eligible()
    {
        MyGUI::InputManager* input = MyGUI::InputManager::getInstancePtr();
        return g_loading == 0 && GetCurrentThreadId() == g_thread && Foreground() &&
            !Cursor::OwnsGameplay() && input != NULL && !input->isModalAny();
    }
    BuildModeWindow* VisibleWindow()
    {
        if (g_loading != 0 || g_window == NULL || g_root == NULL ||
            g_window->mMainWidget != g_root || g_window->levelEditorMode ||
            !g_root->getInheritedVisible() || ::ou == NULL || ::ou->player == NULL) return NULL;
        return g_window;
    }
    BuildModeWindow* Window()
    {
        BuildModeWindow* window = VisibleWindow();
        return window != NULL && ::ou->player->isBuildMode() ? window : NULL;
    }
    void Barrier()
    {
        for (int i = 0; i < 256; ++i)
            g_down[i] = ::key != NULL && ::key->keyboard != NULL &&
                ::key->keyboard->isKeyDown(static_cast<OIS::KeyCode>(i));
    }
    void Reserve()
    {
        if (g_input != NULL || ::key == NULL) return;
        g_input = ::key;
        const char* commands[] = {"toggle_build", "build_apply", "build_undo",
            "build_rotate_left", "build_rotate_right", "build_move_down",
            "build_move_up", "build_tilt_decrease", "build_tilt_increase",
            "floor_down", "floor_up"};
        for (size_t i = 0; i < sizeof(commands) / sizeof(commands[0]); ++i)
        {
            const lektor<int> keys = g_input->getBoundKeys(commands[i]);
            const InputHandler::GameMode mode = g_input->getMode(commands[i]);
            for (unsigned j = 0; j < keys.size(); ++j)
            {
                Binding item; item.code = keys[j]; item.mode = mode; item.command = commands[i];
                g_nativeBindings.push_back(item);
                g_input->unbind(item.code, mode);
            }
        }
    }
    void RestoreBindings()
    {
        if (g_input != NULL && g_input == ::key)
            for (size_t i = 0; i < g_nativeBindings.size(); ++i)
            {
                const Binding& b = g_nativeBindings[i];
                // getBoundCommand dereferences the command even for an unbound
                // key. Inspect the native map without inserting an empty slot.
                // A later mod/rebinding owns any occupied slot.
                const bool occupied = b.mode == InputHandler::EDITOR
                    ? (g_input->editMap.find(b.code) != g_input->editMap.end() &&
                       g_input->editMap.find(b.code)->second != NULL)
                    : (g_input->map.find(b.code) != g_input->map.end() &&
                       g_input->map.find(b.code)->second != NULL);
                if (!occupied)
                    g_input->bind(b.command, b.code);
            }
        g_nativeBindings.clear(); g_input = NULL;
    }
    void Release(int closingKey)
    {
        if (!g_open) return;
        if (closingKey == 0 && ::key != NULL && ::key->keyboard != NULL)
            for (int i = 1; i < 256; ++i)
                if (::key->keyboard->isKeyDown(static_cast<OIS::KeyCode>(i))) { closingKey = i; break; }
        g_closing = closingKey != 0;
        g_open = false; g_spatial = false; Discard();
        MarkerAudio::StopAll(MarkerAudio::Construction);
        try
        {
            MyGUI::InputManager* input = MyGUI::InputManager::getInstancePtr();
            if (input != NULL && g_sink != NULL && input->getKeyFocusWidget() == g_sink)
                input->resetKeyFocusWidget(g_sink);
            if (g_sink != NULL) g_sink->setVisible(false);
        }
        catch (...) { Log::Write("Construction: key focus cleanup failed."); }
        try { RestoreBindings(); }
        catch (...) { Log::Write("Construction: could not restore a native binding."); }
        Modal::Leave(closingKey);
        for (size_t s = 0; s < 6; ++s) { g_rows[s].clear(); g_index[s] = 0; }
        Log::Write("Construction: accessible session released.");
    }
    void Close(int closingKey)
    {
        BuildModeWindow* w = Window();
        Discard();
        if (w != NULL) w->close(w->closeButton);
        Release(closingKey);
        Say(L10n::T("build.closed"));
    }
    void Fail(const char* reason)
    {
        g_failed = true;
        Log::Write(std::string("Construction: failure: ") + reason);
        // A failure must never confirm or discard the player's pending plans.
        Discard();
        Release(0);
        Say(L10n::T("build.unavailable"));
    }
    MyGUI::Widget* Find(const char* name)
    {
        return g_root == NULL ? NULL : Widgets::Find(g_root, name);
    }
    std::string Caption(const char* name) { return Widgets::Caption(Find(name)); }
    std::string Help()
    {
        std::string text = L10n::T("build.help.title");
        text = Join(text, L10n::Format("build.help.panels", Config::KeyBuildSectionPrevious(), Config::KeyBuildSectionNext()));
        text = Join(text, L10n::Format("build.help.select", Config::KeyBuildPrevious(), Config::KeyBuildNext()));
        text = Join(text, L10n::Format("build.help.variants", Config::KeyBuildLeft(), Config::KeyBuildRight()));
        text = Join(text, L10n::Format("build.help.activate", Config::KeyBuildActivate()));
        text = Join(text, L10n::Format("build.wall.help", Config::KeyBuildActivate(), Config::KeyBuildFinish()));
        text = Join(text, L10n::Format("build.help.describe", Config::KeyBuildDescribe(), Config::KeyBuildRepeat()));
        text = Join(text, L10n::Format("build.help.nearby", Config::KeyBuildNearby(),
            Text::Number(Config::BuildNearbyRadiusMetres())));
        text = Join(text, L10n::Format("build.help.move", Config::KeyBuildHome(), Config::KeyBuildSectionPrevious(), Config::KeyBuildSectionNext()));
        text = Join(text, L10n::Format("build.help.rotate", Config::KeyBuildRotateLeft(), Config::KeyBuildRotateRight()));
        text = Join(text, L10n::Format("build.help.height", Config::KeyBuildHeightDown(), Config::KeyBuildHeightUp()));
        text = Join(text, L10n::Format("build.help.tilt", Config::KeyBuildTiltDown(), Config::KeyBuildTiltUp()));
        text = Join(text, L10n::Format("build.help.floor", Config::KeyBuildFloorUp(), Config::KeyBuildFloorDown()));
        return Join(text, L10n::Format("build.help.close", Config::KeyBuildUndo(), Config::KeyBuild(), Config::KeyBuildClose()));
    }
    std::string Message(BuildModeWindow* w)
    {
        if (w == NULL) return "";
        const std::string text = w->messageTextBox != NULL && w->messageTextBox->getInheritedVisible()
            ? Widgets::Caption(w->messageTextBox) : "";
        // Kenshi also puts its static mouse instructions in messageTextBox.
        // Keep real messages, even when they use that same widget later.
        return text == g_nativeCommands ? "" : text;
    }
    std::string Reasons(PreviewBuilding* preview)
    {
        if (preview->entitiesList.empty()) return L10n::T("build.reason.preview");
        std::string text;
        if (!preview->isCollisionOK()) text = Join(text, L10n::T("build.reason.collision"));
        if (!preview->charactersOK) text = Join(text, L10n::T("build.reason.characters"));
        if (!preview->isFloorOk()) text = Join(text, L10n::T("build.reason.floor"));
        if (!preview->isIndoorsOk()) text = Join(text, L10n::T("build.reason.indoors"));
        if (!preview->slopeOK) text = Join(text, L10n::T("build.reason.slope"));
        if (!preview->isOnValidGround()) text = Join(text, L10n::T("build.reason.ground"));
        if (!preview->isNodesOk()) text = Join(text, L10n::T("build.reason.nodes"));
        if (preview->isBlockingBuildingsNodes()) text = Join(text, L10n::T("build.reason.blocked"));
        if (!preview->isGoodAboveAndBelow()) text = Join(text, L10n::T("build.reason.clearance"));
        return text;
    }
    void HoldFocus()
    {
        if (g_sink == NULL) return;
        g_sink->setVisible(true);
        MyGUI::InputManager::getInstance().setKeyFocusWidget(g_sink);
        GameplayInput::Hold(GameplayInput::List);
    }
    bool Earlier(const Row& a, const Row& b)
    {
        return a.top != b.top ? a.top < b.top : a.left != b.left ? a.left < b.left : a.id < b.id;
    }
    void AddRow(Rows& rows, const std::string& id, const std::string& text, MyGUI::Widget* widget = NULL)
    {
        if (text.empty()) return;
        Row r; r.id = id; r.text = text;
        if (widget != NULL) { r.top = widget->getAbsoluteTop(); r.left = widget->getAbsoluteLeft(); }
        rows.push_back(r);
    }
    void ListRows(MyGUI::ListBox* list, Rows& rows)
    {
        if (list == NULL) throw std::runtime_error("native list missing");
        for (size_t i = 0; i < list->getItemCount(); ++i)
            AddRow(rows, Text::Number(i), list->getItemNameAt(i).asUTF8());
    }
    void Snapshot()
    {
        BuildModeWindow* w = Window();
        if (w == NULL) throw std::runtime_error("native window unavailable");
        for (size_t s = 0; s < 6; ++s) g_rows[s].clear();
        ListRows(w->categoriesList, g_rows[0]); ListRows(w->buildingsList, g_rows[1]);
        g_variant = w->currentBuildingInfo == NULL ? "" : w->currentBuildingInfo->stringID;
        AddRow(g_rows[2], g_variant, Widgets::Caption(w->buildingTxt));
        DatapanelGUI* panel = w->statsDataPanel;
        if (panel != NULL)
        {
            const int cat = panel->getCurrentCategory();
            for (int i = 0; i < panel->getNumLines(cat); ++i)
            {
                DataPanelLine* line = panel->getLineByNum(cat, i);
                if (line == NULL) continue;
                MyGUI::Widget* anchor = line->w1 != NULL ? line->w1 : line->w2;
                if (anchor == NULL || !anchor->getInheritedVisible()) continue;
                AddRow(g_rows[3], line->keyValue,
                    Join(Widgets::Caption(line->w1), Widgets::Caption(line->w2)), anchor);
            }
            std::sort(g_rows[3].begin(), g_rows[3].end(), Earlier);
        }
        AddRow(g_rows[3], "description", Caption("DescriptionText"));
        AddRow(g_rows[4], "confirm", Widgets::Caption(w->confirmButton));
        AddRow(g_rows[4], "undo", Widgets::Caption(w->undoButton));
        AddRow(g_rows[4], "close", L10n::T("build.cancel"));
        AddRow(g_rows[5], "floor", Widgets::Caption(w->floorText));
        AddRow(g_rows[5], "commands", Help());
        AddRow(g_rows[5], "message", Message(w));
        for (size_t s = 0; s < 6; ++s)
            if (g_index[s] > g_rows[s].size()) g_index[s] = 0;
    }
    std::string Section()
    {
        if (g_section == 0) return Caption("lbCategories");
        if (g_section == 1) return Caption("lbBuildings");
        const char* labels[] = {"", "", "build.variants", "build.details", "build.actions", "build.floor_commands"};
        return L10n::T(labels[g_section]);
    }
    void Announce()
    {
        Snapshot(); HoldFocus();
        const size_t i = g_index[g_section];
        std::string text = i == 0 ? Section() : g_rows[g_section][i - 1].text;
        if (g_rows[g_section].empty()) text = Join(text, L10n::T("build.empty"));
        if (g_section == 4 && i > 0)
        {
            BuildModeWindow* w = Window();
            MyGUI::Button* button = i == 1 ? w->confirmButton : i == 2 ? w->undoButton : w->closeButton;
            if (button != NULL && !button->getInheritedEnabled()) text = Join(text, L10n::T("build.disabled"));
        }
        Say(text);
        Log::Write("Construction: section " + Text::Number(g_section) + ", row " + Text::Number(i) +
            ", variant '" + g_variant + "'.");
    }
    void Describe()
    {
        Snapshot();
        std::string text = Caption("BuildingName");
        for (size_t i = 0; i < g_rows[3].size(); ++i) text = Join(text, g_rows[3][i].text);
        if (g_spatial) text = Join(text, Join(g_reasons, Message(Window())));
        Say(text.empty() ? L10n::T("build.empty") : text);
    }
    void Nearby()
    {
        if (!g_spatial || !g_hasPreviewPosition)
        {
            Say(L10n::T("build.nearby_unavailable"));
            return;
        }
        Character* selected = ::ou != NULL && ::ou->player != NULL
            ? ::ou->player->selectedCharacter.getCharacter() : NULL;
        Bearings::View view;
        if (selected == NULL || !Navigation::ReadView(selected, view) ||
            !view.facingKnown)
        {
            Say(L10n::T("build.nearby_unavailable"));
            return;
        }
        view.x = g_previewX; view.y = g_previewY; view.z = g_previewZ;
        view.floor = g_previewFloor;
        std::vector<Sonar::NearbyBuilding> buildings;
        bool partial = false;
        if (!Sonar::FindNearbyBuildings(g_previewX, g_previewY, g_previewZ, view,
            Config::BuildNearbyRadiusMetres(), Config::BuildNearbyMax(), buildings, partial))
        {
            Say(L10n::T("build.nearby_unavailable"));
            return;
        }
        if (buildings.empty())
        {
            Say(L10n::Format("build.nearby_empty",
                Text::Number(Config::BuildNearbyRadiusMetres())));
            return;
        }
        std::string text = L10n::Format("build.nearby_count", Text::Number(buildings.size()),
            Text::Number(Config::BuildNearbyRadiusMetres()));
        for (size_t i = 0; i < buildings.size(); ++i)
            text = Join(text, L10n::Format("build.nearby_row", buildings[i].name,
                Bearings::Bearing(buildings[i].clock, buildings[i].metres, buildings[i].floors)));
        if (partial) text = Join(text, L10n::Format("build.nearby_partial",
            Text::Number(buildings.size())));
        Say(text);
    }
    void Select()
    {
        BuildModeWindow* w = Window();
        if (w == NULL || g_section > 1 || g_index[g_section] == 0) return;
        MyGUI::ListBox* list = g_section == 0 ? w->categoriesList : w->buildingsList;
        const size_t i = g_index[g_section] - 1;
        if (list == NULL || i >= list->getItemCount()) throw std::runtime_error("selection changed");
        list->beginToItemAt(i);
        if (g_section == 0)
        {
            if (i >= w->playerCategories.size() || w->playerCategories[i] == NULL)
                throw std::runtime_error("category data missing");
            if (list->getIndexSelected() != i || w->currentBuildingCategory != w->playerCategories[i])
            {
                Discard(); list->setIndexSelected(i); w->categorySelected(list, i);
                if (Window() != w || w->currentBuildingCategory != w->playerCategories[i])
                    throw std::runtime_error("native category not applied");
                g_index[1] = 0;
            }
        }
        else if (list->getIndexSelected() != i || w->currentBuildingInfo == NULL)
        {
            Discard(); list->setIndexSelected(i);
            w->buildingSelected(list, i); // Also starts the native preview; never call build() twice.
            if (Window() != w) throw std::runtime_error("building selection replaced window");
            g_index[2] = 1; g_index[3] = 0;
        }
        Snapshot();
        Log::Write("Construction: applied native list " + Text::Number(g_section) + ", index " +
            Text::Number(i) + ", buildings " + Text::Number(g_rows[1].size()) + ", variant '" + g_variant + "'.");
    }
    void RequestPreview()
    {
        g_projectionLogged = false;
        g_readPreview = true; g_requestedAt = GetTickCount();
    }
    bool ProjectCursor(float x, float y, float z, float& px, float& py, bool announce)
    {
        bool outside = false;
        std::string failure;
        if (Explorer::ProjectWorld(x, y, z, px, py, outside, failure)) return true;
        if (announce || (g_readPreview && !g_projectionLogged))
        {
            Log::Write("Construction: cursor projection failed at " + Text::Decimal(x, 3) + "," +
                Text::Decimal(y, 3) + "," + Text::Decimal(z, 3) +
                "; outside=" + (outside ? "yes" : "no") + "; " + failure);
            g_projectionLogged = true;
        }
        if (announce) Say(L10n::T(outside ? "build.cursor_offscreen" : "build.projection_unavailable"));
        return false;
    }
    bool Anchor()
    {
        if (::ou == NULL || ::ou->player == NULL) return false;
        Bearings::View view;
        if (!Navigation::ReadView(::ou->player->selectedCharacter.getCharacter(), view)) return false;
        g_x = view.x; g_y = view.y; g_z = view.z;
        return true;
    }
    void BeginSpatial()
    {
        Snapshot();
        if (g_variant.empty() || !Anchor()) { Say(L10n::T("build.choose")); return; }
        BuildWallState::State native;
        if (g_wallReady && BuildWallState::Read(Window()->playerBuildMode, native) && native.current == NULL)
            Window()->build(); // A finished trace has no current preview; restart via the catalog's native action.
        g_spatial = true; Barrier(); RequestPreview();
        Say(L10n::Format("build.spatial", Config::KeyBuildActivate(), Config::KeyBuildSectionNext()));
    }
    void Variant(bool next)
    {
        BuildModeWindow* w = Window();
        if (w == NULL || g_waitVariant) return;
        // Native changeCurrentIndex takes a remainder by this group's size.
        // Visible/enabled variant buttons do not guarantee a selected group.
        if (w->currentBuildingInfo == NULL || w->currentBuildingGroup.buildings.empty())
        {
            Log::Write("Construction: variant rejected: no selected building or empty native group.");
            Say(L10n::T("build.choose"));
            return;
        }
        MyGUI::Button* button = next ? w->buildingTypeNextButton : w->buildingTypePrevButton;
        if (button == NULL || !button->getInheritedVisible() || !button->getInheritedEnabled())
        { Say(L10n::T("build.disabled")); return; }
        Discard(); g_pendingVariant = g_variant;
        if (next) w->buildingTypeNext(button); else w->buildingTypePrev(button);
        g_waitVariant = true; g_requestedAt = GetTickCount();
    }
    void Execute(Keys::Action action, int code)
    {
        BuildModeWindow* w = Window();
        if (w == NULL) return;
        if (action == Keys::Build || action == Keys::Back) { Close(code); return; }
        if (action == Keys::BuildUndo)
        {
            Discard();
            if (w->undoButton != NULL && w->undoButton->getInheritedEnabled())
            { w->undo(w->undoButton); Say(L10n::T("build.undo")); if (g_spatial) RequestPreview(); }
            else Say(L10n::T("build.disabled"));
            return;
        }
        if (action == Keys::BuildFloorUp || action == Keys::BuildFloorDown)
        {
            Discard();
            MyGUI::Button* button = action == Keys::BuildFloorUp ? w->floorUpButton : w->floorDownButton;
            if (button != NULL && button->getInheritedEnabled())
            {
                if (action == Keys::BuildFloorUp) w->changeFloorButtonUp(button);
                else w->changeFloorButtonDown(button);
                if (Window() == w) Say(Widgets::Caption(w->floorText));
                if (g_spatial) RequestPreview();
            }
            return;
        }
        if (action == Keys::SectionNext || action == Keys::SectionPrevious)
        {
            Discard();
            if (g_spatial) g_spatial = false;
            else g_section = (g_section + (action == Keys::SectionNext ? 1 : 5)) % 6;
            Announce(); return;
        }
        if (action == Keys::Describe) { Describe(); return; }
        if (action == Keys::BuildNearby) { Nearby(); return; }
        if (action == Keys::Repeat) { Say(Help()); return; }
        if (g_spatial)
        {
            if (g_place || g_attempted || g_finish || g_finishing) return;
            if (action == Keys::BuildFinish)
            {
                BuildWallState::State native;
                if (!g_wallReady || !BuildWallState::Read(w->playerBuildMode, native) || !native.wall)
                { Say(L10n::T("build.wall.unavailable")); return; }
                Log::Write("Construction: wall finish requested; pending plans " + Text::Number(native.plans) + ".");
                g_finish = true; RequestPreview(); Barrier(); return;
            }
            if (action == Keys::Activate) { g_place = true; RequestPreview(); Barrier(); return; }
            if (action == Keys::First) { if (Anchor()) RequestPreview(); return; }
            if (action == Keys::BuildRotateLeft || action == Keys::BuildRotateRight ||
                action == Keys::BuildHeightUp || action == Keys::BuildHeightDown ||
                action == Keys::BuildTiltUp || action == Keys::BuildTiltDown)
            { g_adjust = action; RequestPreview(); return; }
            if (action == Keys::Next || action == Keys::Previous || action == Keys::Increase || action == Keys::Decrease)
            {
                Bearings::View view;
                if (!Navigation::ReadView(::ou->player->selectedCharacter.getCharacter(), view) || !view.facingKnown)
                { Say(L10n::T("build.position_unavailable")); return; }
                float dx = view.facingX, dz = view.facingZ;
                if (action == Keys::Increase || action == Keys::Decrease)
                    Bearings::CameraRight(view.facingX, view.facingZ, dx, dz);
                const float step = Bearings::Units(Config::BuildStepMetres()) *
                    (action == Keys::Next || action == Keys::Decrease ? -1.0f : 1.0f);
                const float x = g_x + dx * step, z = g_z + dz * step;
                float px = 0, py = 0;
                if (!ProjectCursor(x, g_y, z, px, py, true)) return;
                g_x = x; g_z = z; RequestPreview();
            }
            return;
        }
        if (action == Keys::Decrease || action == Keys::Increase)
        { Variant(action == Keys::Increase); return; }
        if (action == Keys::Activate)
        {
            if (g_section == 0) { Select(); g_section = 1; Announce(); }
            else if (g_section == 1 || g_section == 2) { Select(); BeginSpatial(); }
            else if (g_section == 4 && g_index[4] != 0)
            {
                const size_t i = g_index[4];
                if (i == 3) { Close(code); return; }
                if (i == 2) { Execute(Keys::BuildUndo, code); return; }
                if (w->confirmButton != NULL && w->confirmButton->getInheritedEnabled())
                {
                    Discard(); Barrier();
                    w->confirm(w->confirmButton);
                    if (!Cursor::OwnsGameplay()) Say(L10n::T("build.confirm"));
                }
                else Say(L10n::T("build.disabled"));
            }
            else Announce();
            return;
        }
        Snapshot();
        if (Ring::Move(action, g_index[g_section], g_rows[g_section].size()))
        { Select(); Announce(); }
    }
    void Adopt()
    {
        if (Window() == NULL || !g_ready || g_failed || !Eligible() || Modal::Holder() != NULL) return;
        MyGUI::Gui* gui = MyGUI::Gui::getInstancePtr();
        if (gui == NULL) return;
        BuildModeWindow* w = Window();
        if (!g_wired || w->categoriesList == NULL || w->buildingsList == NULL ||
            w->confirmButton == NULL || w->undoButton == NULL || w->closeButton == NULL ||
            w->buildingTxt == NULL || w->floorText == NULL)
            throw std::runtime_error("native construction controls missing");
        if (g_sink == NULL)
        {
            g_sink = gui->createWidgetT("Widget", "PanelEmpty", MyGUI::IntCoord(0, 0, 1, 1),
                MyGUI::Align::Default, "Main", "wttbConstructionKeys");
            g_sink->setNeedMouseFocus(false); g_sink->setNeedKeyFocus(true);
        }
        if (!Modal::Enter("construction")) return;
        g_open = true; g_spatial = false; g_section = 0; g_message.clear();
        Reserve(); Barrier(); Snapshot(); HoldFocus();
        Say(Help());
        for (size_t s = 0; s < 6; ++s)
            for (size_t i = 0; i < g_rows[s].size(); ++i)
                Log::Write("Construction: initial section " + Text::Number(s) + ", row " +
                    Text::Number(i) + ": " + g_rows[s][i].text);
    }
}

namespace BuildAccess
{
    void Ready(bool ready)
    {
        g_ready = ready;
        g_wallReady = ready && BuildWallState::Supported();
        Log::Write(g_wallReady ? "Construction: Steam 1.0.65 wall layout verified." :
            "Construction: wall layout unavailable; normal placement retained.");
    }
    bool IsOpen() { return g_open || g_closing; }
    void Register(BuildModeWindow* window)
    {
        try
        {
            if (window == NULL || window->levelEditorMode) return;
            Release(0); g_failed = false; g_window = window; g_root = window->mMainWidget; g_thread = GetCurrentThreadId();
            g_nativeCommands = Caption("CommandsTextBox");
            MyGUI::WidgetManager* manager = MyGUI::WidgetManager::getInstancePtr();
            if (!g_wired && manager != NULL) { manager->registerUnlinker(&g_unlinker); g_wired = true; }
            Log::Write("Construction: native player window registered.");
        }
        catch (...) { Fail("register"); }
    }
    void Destroy(BuildModeWindow* window)
    {
        if (g_window != window) return;
        g_window = NULL; g_root = NULL; Discard();
        // Release on the following UI tick, after the native close finishes.
    }
    void Open(MainBarGUI* mainbar)
    {
        try
        {
            if (!g_ready) { Say(L10n::T("build.unavailable")); return; }
            if (g_loading != 0 || g_open || mainbar == NULL || ::ou == NULL ||
                ::ou->player == NULL || Cursor::OwnsGameplay() || Modal::Holder() != NULL) return;
            g_failed = false;
            if (!::ou->player->isBuildMode()) mainbar->buildButton(NULL);
            if (Window() == NULL) { Say(L10n::T("build.unavailable")); return; }
            Adopt();
        }
        catch (const std::exception& e) { Fail(e.what()); }
        catch (...) { Fail("open"); }
    }
    void Tick()
    {
        try
        {
            if (g_closing && !g_open)
            {
                Barrier();
                for (int i = 0; i < 256; ++i) if (g_down[i]) return;
                g_closing = false;
            }
            if (!g_open) { if (g_window != NULL) Adopt(); return; }
            if (Window() == NULL) { Release(0); return; }
            if (::key == NULL || ::key->keyboard == NULL || !Eligible())
            { Discard(); Barrier(); return; }
            HoldFocus();
            if (g_waitVariant)
            {
                Snapshot();
                if (g_variant != g_pendingVariant || GetTickCount() - g_requestedAt >= Config::BuildWaitMs())
                {
                    g_waitVariant = false;
                    Say(g_variant == g_pendingVariant ? L10n::T("build.unchanged") : Caption("BuildingName"));
                }
            }
            if ((g_readPreview || g_place || g_adjust != Keys::None) &&
                GetTickCount() - g_requestedAt >= Config::BuildWaitMs())
            { Discard(); Say(L10n::T("build.position_unavailable")); }
            BuildModeWindow* w = Window();
            const std::string message = Message(w);
            if (message != g_message)
            {
                g_message = message;
                if (!message.empty()) Say(message);
            }
            const bool shift = ::key->keyboard->isKeyDown(OIS::KC_LSHIFT) || ::key->keyboard->isKeyDown(OIS::KC_RSHIFT);
            const bool ctrl = ::key->keyboard->isKeyDown(OIS::KC_LCONTROL) || ::key->keyboard->isKeyDown(OIS::KC_RCONTROL);
            const bool alt = ::key->keyboard->isKeyDown(OIS::KC_LMENU) || ::key->keyboard->isKeyDown(OIS::KC_RMENU);
            for (int i = 0; i < 256; ++i)
            {
                const bool down = ::key->keyboard->isKeyDown(static_cast<OIS::KeyCode>(i));
                const bool press = down && !g_down[i]; g_down[i] = down;
                if (press) { Execute(Keys::BuildOf(i, shift, ctrl, alt), i); if (!g_open) break; }
            }
        }
        catch (const std::exception& e) { Fail(e.what()); }
        catch (...) { Fail("tick"); }
    }
    void Reset() { try { Release(0); g_window = NULL; g_root = NULL; } catch (...) {} }
    void HudRebuilt() { try { Discard(); Release(0); } catch (...) {} }
    void BeginLoad() { ++g_loading; Reset(); }
    void EndLoad() { if (g_loading != 0) --g_loading; }

    void PlayerUpdate(PlayerInterface* player, void (*original)(PlayerInterface*))
    {
        // Keep native update exactly once, with RAII restoring the input even if it throws.
        // Only the UI thread owns this session; updateUT is deliberately not hooked.
        struct Scope
        {
            bool active;
            InputHandler* input;
            bool left, right, escape, space;
            Scope() : active(g_open && g_loading == 0 && GetCurrentThreadId() == g_thread), input(::key),
                left(false), right(false), escape(false), space(false)
            {
                if (!active || input == NULL) return;
                left = input->mLUp; right = input->mRUp; escape = input->escape; space = input->space;
                input->mLUp = input->mRUp = input->escape = input->space = false;
                g_inPlayer = true; g_aimed = false; g_attempted = false; g_placed = false;
                g_wallFrame = false; g_finishing = false; g_wallArmed = false;
            }
            ~Scope()
            {
                if (!active || input == NULL) return;
                g_inPlayer = false;
                if (input != ::key) return;
                input->mLUp = left; input->mRUp = right; input->escape = escape; input->space = space;
            }
        } scope;
        BuildModeWindow* frameWindow = Window();
        const unsigned generation = g_generation;
        BuildWallState::State before;
        bool captured = false;
        try
        {
            captured = scope.active && g_spatial && g_wallReady && frameWindow != NULL &&
                (g_readPreview || g_place || g_finish) && BuildWallState::Read(frameWindow->playerBuildMode, before);
        }
        catch (...) { captured = false; }
        g_wallArmed = captured && before.wall;
        try { original(player); }
        catch (...) { if (scope.active) Discard(); throw; }
        try
        {
            if (scope.active && generation == g_generation && Window() == frameWindow &&
                captured && (g_wallFrame || g_finishing) && Eligible())
            {
                BuildWallState::State after;
                if (!BuildWallState::Read(frameWindow->playerBuildMode, after))
                { Discard(); Say(L10n::T("build.wall.unavailable")); return; }
                Log::Write("Construction: wall result plans " + Text::Number(before.plans) + " -> " +
                    Text::Number(after.plans) + "; chain " + (before.chain ? "yes" : "no") + " -> " +
                    (after.chain ? "yes" : "no") + "; pieces " + Text::Number(after.pieces.size()));
                if (g_finishing)
                {
                    const bool finished = after.current == NULL && after.plans == before.plans;
                    Discard();
                    if (finished) g_spatial = false;
                    Say(L10n::T(finished ? "build.wall.finished" : "build.wall.unavailable"));
                    return;
                }
                if (g_attempted)
                {
                    if (after.plans > before.plans)
                        Say(L10n::Format("build.wall.added", Text::Number(after.plans - before.plans), Text::Number(after.plans)));
                    else if (!before.chain && after.chain)
                        Say(L10n::T("build.wall.started"));
                    else
                        Say(L10n::Format("build.rejected", Message(Window()).empty() ?
                            L10n::T("build.reason.unknown") : Message(Window())));
                    g_attempted = false;
                    g_readPreview = false;
                    // The wall owner can retire the controller. Never inspect before.current here.
                    g_hasPreviewPosition = false;
                    return;
                }
                if (g_readPreview && after.wall && after.current->isCurrent() &&
                    after.current->getGameData() != NULL && after.current->getGameData()->stringID == g_variant)
                {
                    PreviewBuilding* current = after.current;
                    const bool passed = current->placementVerification(); // virtual: validates the entire native chain
                    const Ogre::Vector3 position = after.chain ? after.end : current->getPosition();
                    if (!BuildWallState::Finite(position)) { Discard(); return; }
                    g_previewX = position.x; g_previewY = position.y; g_previewZ = position.z;
                    g_previewFloor = current->getFloor(); g_hasPreviewPosition = true; g_y = position.y;
                    g_reasons.clear();
                    if (!passed)
                    {
                        std::vector<std::string> reasons;
                        if (!after.chain) reasons.push_back(Reasons(current));
                        for (size_t i = 0; i < after.pieces.size(); ++i)
                        {
                            const std::string reason = Reasons(after.pieces[i]);
                            if (!reason.empty() && std::find(reasons.begin(), reasons.end(), reason) == reasons.end())
                                reasons.push_back(reason);
                        }
                        for (size_t i = 0; i < reasons.size(); ++i) g_reasons = Join(g_reasons, reasons[i]);
                        if (g_reasons.empty()) g_reasons = L10n::T("build.wall.blocked");
                    }
                    Bearings::View view;
                    if (Navigation::ReadView(::ou->player->selectedCharacter.getCharacter(), view))
                    {
                        std::string text = passed ? L10n::T("build.checks_pass") : g_reasons;
                        text = Join(text, L10n::T(after.chain ? "build.wall.extending" : "build.wall.choose_start"));
                        if (after.chain) text = Join(text, L10n::Format("build.wall.length",
                            Text::Number(after.pieces.size()), Text::Decimal(Bearings::Distance(after.start.x,
                                after.start.z, after.end.x, after.end.z) / Bearings::Units(1), 1)));
                        text = Join(text, L10n::Format("build.position", Text::Number(Bearings::Clock(view, position.x, position.z)),
                            Text::Number(Bearings::Metres(Bearings::Distance(view.x, view.z, position.x, position.z))),
                            Text::Signed(current->getFloor())));
                        text = Join(text, L10n::Format("build.orientation",
                            Text::Decimal(current->yaw / 0.017453292519943295f, 0), Text::Decimal(position.y, 2)));
                        PlayCheckSound(passed); Say(text);
                        Log::Write("Construction: wall preview at " + Text::Decimal(position.x, 3) + "," +
                            Text::Decimal(position.y, 3) + "," + Text::Decimal(position.z, 3) + "; " + text);
                    }
                    g_readPreview = false;
                }
            }
            if (scope.active && generation == g_generation && Window() == frameWindow && g_attempted)
            {
                if (!Cursor::OwnsGameplay())
                {
                    const std::string reason = Join(g_reasons, Message(Window()));
                    Say(g_placed ? L10n::T("build.placed") :
                        L10n::Format("build.rejected", reason.empty() ? L10n::T("build.reason.unknown") : reason));
                }
                g_attempted = false;
            }
        }
        catch (...) { Log::Write("Construction: placement result read failed."); }
    }
    void SuppressNativeClicks(const PlayerInterface* player)
    {
        // PlayerInterface::update derives its own release flags from mouse
        // history, independently of InputHandler::mLUp/mRUp. Its isBuildMode
        // calls precede the owner's placement handler. Clear those flags here;
        // keep an explicit finish armed through both queries in this update.
        if (g_inPlayer && g_open && GetCurrentThreadId() == g_thread && ::ou != NULL && ::ou->player == player)
        {
            PlayerInterface* live = ::ou->player;
            live->mLeftUp = live->mRightUp = live->mLeftDown = live->mRightDown = false;
            try
            {
                if ((g_finish || g_finishing) && g_spatial && Eligible() && g_wallReady && g_wallArmed)
                {
                    // We are inside isBuildMode's hook. Window() queries that
                    // same hook and would recurse before consuming g_finish.
                    BuildModeWindow* window = VisibleWindow();
                    BuildWallState::State state;
                    if (window != NULL && BuildWallState::Read(window->playerBuildMode, state) && state.wall)
                    {
                        if (g_finish) Log::Write("Construction: wall finish armed for native update.");
                        g_finish = false; g_finishing = true;
                        live->mRightUp = true; // Owner consumes right before calling the preview's virtual update.
                    }
                }
            }
            catch (...) { Discard(); }
        }
    }
    void Trace(physHit& hit, const Ogre::Vector2& mouse, unsigned mask,
        void (*original)(physHit&, const Ogre::Vector2&, unsigned))
    {
        bool redirect = false;
        float px = 0, py = 0;
        try
        {
            // Native construction casts 0x88c244 plus visible-floor bits, then
            // the same mask without bit 2. Preserve its mask and both passes.
            redirect = g_inPlayer && GetCurrentThreadId() == g_thread && g_spatial &&
                ::key != NULL && (mask & 0x88c240u) == 0x88c240u && Eligible() &&
                ProjectCursor(g_x, g_y, g_z, px, py, false);
        }
        catch (...) { redirect = false; }
        if (g_inPlayer && GetCurrentThreadId() == g_thread &&
            (mask & 0x88c240u) == 0x88c240u) g_aimed = false;
        if (redirect)
        {
            // The native ray ignores its argument and reads mPos (normalised
            // viewport coordinates). Leave the absolute pixel pointer alone.
            struct Pointer
            {
                InputHandler* input;
                float x, y;
                Pointer(float px, float py) : input(::key), x(input->mPos.x), y(input->mPos.y)
                { input->mPos.x = px; input->mPos.y = py; }
                ~Pointer()
                {
                    if (input == ::key) { input->mPos.x = x; input->mPos.y = y; }
                }
            } pointer(px, py);
            original(hit, Ogre::Vector2(px, py), mask);
            g_aimed = true;
            if (g_readPreview)
                Log::Write("Construction: ray viewport " + Text::Decimal(px, 5) + "," + Text::Decimal(py, 5) +
                    "; hit=" + (hit.hit ? "yes" : "no") + "; at " + Text::Decimal(hit.position.x, 3) +
                    "," + Text::Decimal(hit.position.y, 3) + "," + Text::Decimal(hit.position.z, 3));
        }
        else original(hit, mouse, mask);
    }
    void Preview(PreviewBuilding* preview, physHit& hit, bool& right, bool& left,
        void (*original)(PreviewBuilding*, physHit&, bool&, bool&))
    {
        const bool owned = g_open && GetCurrentThreadId() == g_thread;
        bool valid = false;
        bool requested = false;
        bool wall = false;
        try
        {
            wall = owned && preview->type() == PreviewBuilding::PREVIEW_WALL;
            BuildWallState::State state;
            const bool supported = !wall || (g_wallReady && g_wallArmed && Window() != NULL &&
                BuildWallState::Read(Window()->playerBuildMode, state) && state.wall && state.current == preview);
            valid = owned && g_inPlayer && g_spatial && g_aimed && Eligible() &&
                preview->isCurrent() && supported &&
                preview->getGameData() != NULL && preview->getGameData()->stringID == g_variant &&
                hit.hit && !hit.traceWasAborted();
            if (owned) { right = false; left = false; }
            if (valid)
            {
                const float radians = 0.017453292519943295f;
                if (g_adjust == Keys::BuildRotateLeft) preview->yawBy(-Config::BuildRotationDegrees() * radians);
                if (g_adjust == Keys::BuildRotateRight) preview->yawBy(Config::BuildRotationDegrees() * radians);
                if (g_adjust == Keys::BuildHeightUp) preview->moveHeightOffset(Config::BuildHeightStep());
                if (g_adjust == Keys::BuildHeightDown) preview->moveHeightOffset(-Config::BuildHeightStep());
                if (g_adjust == Keys::BuildTiltUp) preview->tilt(Config::BuildTiltDegrees() * radians);
                if (g_adjust == Keys::BuildTiltDown) preview->tilt(-Config::BuildTiltDegrees() * radians);
                g_adjust = Keys::None;
                if (g_place)
                {
                    g_place = false; g_attempted = true; requested = true; left = true;
                    Log::Write("Construction: one provisional placement requested for '" + g_variant + "'.");
                }
            }
        }
        catch (...) { valid = false; left = false; Discard(); }
        original(preview, hit, right, left);
        try
        {
            if (owned) { right = false; if (!requested) left = false; }
            if (!valid) return;
            if (wall) { g_wallFrame = true; return; } // Derived update still has to consume the start click.
            g_reasons = Reasons(preview);
            const Ogre::Vector3 position = preview->getPosition();
            if (_finite(position.x) == 0 || _finite(position.y) == 0 || _finite(position.z) == 0)
            { Discard(); return; }
            g_previewX = position.x; g_previewY = position.y; g_previewZ = position.z;
            g_previewFloor = preview->getFloor(); g_hasPreviewPosition = true;
            if (g_readPreview)
            {
                // Keep the requested horizontal cursor: native snapping or an
                // unready visual must not undo every arrow step. Use native height.
                g_y = position.y;
                Bearings::View view;
                if (Navigation::ReadView(::ou->player->selectedCharacter.getCharacter(), view))
                {
                    const bool passed = g_reasons.empty();
                    std::string text = passed ? L10n::T("build.checks_pass") : g_reasons;
                    text = Join(text, L10n::Format("build.position",
                        Text::Number(Bearings::Clock(view, position.x, position.z)),
                        Text::Number(Bearings::Metres(Bearings::Distance(view.x, view.z, position.x, position.z))),
                        Text::Signed(preview->getFloor())));
                    text = Join(text, L10n::Format("build.orientation",
                        Text::Decimal(preview->yaw / 0.017453292519943295f, 0), Text::Decimal(position.y, 2)));
                    if (Bearings::Distance(g_x, g_z, position.x, position.z) > (Bearings::Units(1) * 0.25f))
                        text = Join(text, L10n::Format("build.cursor_position",
                            Text::Number(Bearings::Clock(view, g_x, g_z)),
                            Text::Decimal(Bearings::Distance(view.x, view.z, g_x, g_z) / Bearings::Units(1), 1)));
                    if (!requested) { PlayCheckSound(passed); Say(text); }
                    Log::Write("Construction: preview '" + g_variant + "' at " +
                        Text::Decimal(position.x, 3) + "," + Text::Decimal(position.y, 3) + "," +
                        Text::Decimal(position.z, 3) + "; cursor " + Text::Decimal(g_x, 3) + "," +
                        Text::Decimal(g_z, 3) + "; entities " + Text::Number(preview->entitiesList.size()) + ": " + text);
                }
                g_readPreview = false;
            }
            // Preserve the native callback's right to consume/veto left.
            // Its OWNER then performs town, furniture, prospecting, collision
            // and other checks. Never call final placement here or retry a veto.
        }
        catch (...) { left = false; Discard(); Log::Write("Construction: preview read failed."); }
    }
    void Placed(PreviewBuilding* preview, void (*original)(PreviewBuilding*))
    {
        const bool observe = g_inPlayer && g_attempted && GetCurrentThreadId() == g_thread;
        original(preview);
        // Verified native method removes current and appends this live preview
        // to its provisional list. It does not delete it or finish construction.
        try { if (observe && !preview->isCurrent()) g_placed = true; }
        catch (...) { Log::Write("Construction: provisional placement observation failed."); }
    }
}
