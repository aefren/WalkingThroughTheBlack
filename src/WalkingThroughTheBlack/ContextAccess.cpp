// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#include "ContextAccess.h"
#include "Game.h"
#include "Cursor.h"
#include "Dismantle.h"
#include "Explorer.h"
#include "Log.h"
#include "Navigation.h"
#include "Text.h"
#include <algorithm>
#include <stdexcept>

namespace
{
    ContextMenu* g_menu = NULL;
    MyGUI::Widget* g_roots[2] = { NULL, NULL };
    bool g_lost = false;
    bool g_ready = false;
    bool g_wired = false;
    unsigned g_loading = 0;
    unsigned g_generation = 0;
    hand g_target;
    std::string g_actor;
    std::vector<std::string> g_selection;
    std::vector<ContextGui::Row> g_options;
    std::vector<std::string> g_dependencies;
    std::string g_panelTargets[2];
    void (*g_cleanup)(ContextMenu*) = NULL;

    struct Unlink : MyGUI::IUnlinkWidget
    {
        virtual void _unlinkWidget(MyGUI::Widget* widget)
        {
            for (unsigned i = 0; i < 2; ++i)
                if (g_roots[i] == widget) { g_roots[i] = NULL; g_lost = true; }
        }
    } g_unlink;

    ContextMenu* Current()
    {
        return ::ou != NULL && ::ou->player != NULL ? &::ou->player->contextMenu : NULL;
    }

    bool Ready()
    {
        return g_ready && g_loading == 0 && Current() != NULL && ::key != NULL &&
            ::gui != NULL && ::gui->mainbar != NULL &&
            ::gui->mainbar->mMainWidget != NULL &&
            ::gui->mainbar->mMainWidget->getVisible() &&
            ::gui->mainbar->mMainWidget->getInheritedVisible() &&
            !::gui->isLoading() && !::gui->hasModalMessage() &&
            !Cursor::OwnsGameplay() && !::ou->player->isLevelEditMode() &&
            !::ou->player->isObjectPlacementMode();
    }

    std::vector<std::string> Selection()
    {
        std::vector<std::string> result;
        const ogre_unordered_set<hand>::type& selected = ::ou->player->selectedCharacters;
        for (ogre_unordered_set<hand>::type::const_iterator it = selected.begin();
             it != selected.end(); ++it)
        {
            if (!it->isValid() || it->getCharacter() == NULL) return std::vector<std::string>();
            result.push_back(it->toString());
        }
        std::sort(result.begin(), result.end());
        return result;
    }

    void CharacterDependencies(Character* actor, std::vector<std::string>& out)
    {
        if (actor == NULL) return;
        out.push_back(actor->getHandle().toString());
        out.push_back(actor->getCarryingObject().toString());
        out.push_back(actor->inWhat.toString());
        LockedArmour* shackles = actor->getChainedModeShackles();
        out.push_back(shackles != NULL ? shackles->getHandle().toString() : std::string());
    }

    std::vector<std::string> Dependencies()
    {
        std::vector<std::string> out;
        for (size_t i = 0; i < g_selection.size(); ++i)
        {
            hand member;
            member.fromString(g_selection[i]);
            CharacterDependencies(member.isValid() ? member.getCharacter() : NULL, out);
        }
        CharacterDependencies(g_target.isValid() ? g_target.getCharacter() : NULL, out);
        return out;
    }

    // Hold only while native menu code reads the button. No OS event, click,
    // timer or persistent input bit can escape this UI call.
    struct RightHeld
    {
        InputHandler* input;
        bool right;
        RightHeld() : input(::key), right(input->mRight) { input->mRight = true; }
        ~RightHeld() { if (input == ::key) input->mRight = right; }
    };

    struct Modifiers
    {
        InputHandler* input;
        bool shift, control, alt;
        Ogre::Vector2 position;
        explicit Modifiers(bool shifted = false) : input(::key), shift(input->shift), control(input->ctrl),
            alt(input->alt), position(input->mPosAbs)
        { input->shift = shifted; input->ctrl = input->alt = false; }
        ~Modifiers()
        {
            if (input != ::key) return;
            input->shift = shift; input->ctrl = control; input->alt = alt;
            input->mPosAbs = position;
        }
    };

    void CleanupHook(ContextMenu* menu)
    {
        // Deliberate/native dismissal always wins. Other menus, including V's
        // temporary query, retain the original mouse lifetime.
        if (menu == g_menu && !g_lost && g_loading == 0 && ::key != NULL &&
            menu == Current() && !menu->delayedDestroyFlag)
        {
            RightHeld held;
            g_cleanup(menu);
        }
        else g_cleanup(menu);
    }

    void Read(ContextMenu* menu, std::vector<ContextGui::Row>& rows)
    {
        ContextGui::Read(menu->menuGUI, 0, rows);
        ContextGui::Read(menu->menuGUI2, 1, rows);
    }

    void LogTarget(RootObject* object)
    {
        const itemType type = object->getDataType();
        std::string details = "Context: target type " + Text::Signed(type) +
            ", item " + Text::Number(object->typeIsAnItem() ? 1 : 0) +
            ", inventory " + Text::Number(object->getInventory() != NULL ? 1 : 0);
        if (type == BUILDING)
        {
            Building* building = static_cast<Building*>(object);
            details += ", destroyed " + Text::Number(building->isDestroyed() ? 1 : 0);
        }
        Log::Write(details + ".");
    }

    void LogProducer(ContextMenu* menu)
    {
        // This is the producer's final working list, not a shared index for
        // both panels. Membership exposed to the player still comes from GUI.
        if (menu->orders.size() > menu->orders.capacity() ||
            (menu->orders.size() != 0 && !menu->orders.valid()))
        {
            Log::Write("Context: producer final task list unreadable.");
            return;
        }
        std::string details = "Context: producer final tasks " + Text::Number(menu->orders.size());
        const unsigned count = (std::min)(menu->orders.size(), 64u);
        for (unsigned i = 0; i < count; ++i)
            details += " " + Text::Signed(menu->orders[i]);
        Log::Write(details + ".");
    }

    bool SameOption(const ContextGui::Row& a, const ContextGui::Row& b)
    {
        return a.panel == b.panel && a.task == b.task && a.target == b.target &&
            a.label == b.label && a.enabled == b.enabled;
    }

    bool HasOption(const std::vector<ContextGui::Row>& rows, const ContextGui::Row& row)
    {
        for (size_t i = 0; i < rows.size(); ++i)
            if (SameOption(rows[i], row)) return true;
        return false;
    }
}

namespace ContextAccess
{
    void Install()
    {
        if (g_ready) return;
        g_ready = KenshiLib::AddHook(
            KenshiLib::GetRealAddress(&ContextMenu::_destroyMenuGUICheck),
            CleanupHook, &g_cleanup) == KenshiLib::SUCCESS;
        Log::Write(g_ready ? "Context: native hold lifetime hooked." :
            "Context: hold hook unavailable; keyboard opening disabled.");
    }

    bool Valid()
    {
        if (!Ready() || g_menu == NULL || g_menu != Current() || g_lost ||
            g_menu->delayedDestroyFlag || !g_target.isValid() ||
            g_target.getRootObject() == NULL ||
            ::ou->player->selectedCharacter.toString() != g_actor ||
            Selection() != g_selection || Dependencies() != g_dependencies) return false;
        if (!(ContextGui::Root(g_menu->menuGUI) == g_roots[0] &&
            ContextGui::Root(g_menu->menuGUI2) == g_roots[1] &&
            (g_roots[0] != NULL || g_roots[1] != NULL))) return false;
        std::vector<ContextGui::Row> rows;
        Read(g_menu, rows);
        if (rows.size() != g_options.size()) return false;
        for (size_t i = 0; i < rows.size(); ++i)
            if (!SameOption(rows[i], g_options[i]) || rows[i].widget != g_options[i].widget)
                return false;
        return true;
    }

    void Close()
    {
        ++g_generation;
        ContextMenu* menu = g_menu;
        const bool owned = menu != NULL && menu == Current() && !g_lost &&
            ContextGui::Root(menu->menuGUI) == g_roots[0] &&
            ContextGui::Root(menu->menuGUI2) == g_roots[1] &&
            ContextGui::Target(menu->menuGUI) == g_panelTargets[0] &&
            ContextGui::Target(menu->menuGUI2) == g_panelTargets[1];
        g_menu = NULL;
        g_roots[0] = g_roots[1] = NULL;
        g_lost = false;
        g_target.setNull();
        g_actor.clear();
        g_selection.clear();
        g_options.clear();
        g_dependencies.clear();
        g_panelTargets[0].clear();
        g_panelTargets[1].clear();
        if (owned)
        {
            menu->showContextMenu(false, NULL);
            menu->update(); // Native delayed hide, including the second panel.
        }
    }

    bool Open(const hand& target, std::vector<ContextGui::Row>& rows)
    {
        rows.clear();
        Close();
        if (!Ready() || !target.isValid() || target.getRootObject() == NULL) return false;
        if (!g_wired)
        {
            MyGUI::WidgetManager* manager = MyGUI::WidgetManager::getInstancePtr();
            if (manager == NULL) return false;
            manager->registerUnlinker(&g_unlink);
            g_wired = true;
        }
        Character* actor = ::ou->player->selectedCharacter.getCharacter();
        if (actor == NULL || !actor->isPlayerCharacter()) return false;
        g_selection = Selection();
        if (g_selection.empty()) return false;
        g_actor = actor->getHandle().toString();
        g_target = target;
        g_dependencies = Dependencies();
        Log::Write("Context: opening held-right menu for " + target.toString() +
            ", actor " + g_actor + ", selected " + Text::Number(g_selection.size()) + ".");
        LogTarget(target.getRootObject());
        const unsigned generation = g_generation;
        ContextMenu* menu = Current();
        // Settle any previous native menu before show(): its GUI producer
        // intentionally skips rebuilding an already visible panel.
        menu->showContextMenu(false, NULL);
        menu->update();
        try
        {
            Modifiers modifiers;
            RightHeld held;
            const Ogre::Vector3 point = target.getRootObject()->getPosition();
            float x = 0.5f, y = 0.5f;
            if (!Explorer::ProjectWorld(point.x, point.y, point.z, x, y)) x = y = 0.5f;
            MyGUI::RenderManager* render = MyGUI::RenderManager::getInstancePtr();
            if (render != NULL)
            {
                const MyGUI::IntSize size = render->getViewSize();
                ::key->mPosAbs = Ogre::Vector2(x * size.width, y * size.height);
            }
            menu->showContextMenu(true, target.getRootObject());
        }
        catch (...)
        {
            if (generation == g_generation && menu == Current())
            {
                menu->showContextMenu(false, NULL);
                menu->update();
            }
            throw;
        }
        if (generation != g_generation || !Ready() || menu != Current())
        {
            // A reset during construction invalidates the request. Only the
            // still-current instance can be dismissed, never an old pointer.
            if (menu == Current() && g_menu == NULL)
            {
                menu->showContextMenu(false, NULL);
                menu->update();
            }
            return false;
        }
        g_menu = menu;
        g_roots[0] = ContextGui::Root(menu->menuGUI);
        g_roots[1] = ContextGui::Root(menu->menuGUI2);
        g_panelTargets[0] = ContextGui::Target(menu->menuGUI);
        g_panelTargets[1] = ContextGui::Target(menu->menuGUI2);
        Read(menu, rows);
        LogProducer(menu);
        Log::Write("Context: native panels visible " +
            Text::Number(g_roots[0] != NULL ? 1 : 0) + "/" +
            Text::Number(g_roots[1] != NULL ? 1 : 0) + ", rendered options " +
            Text::Number(rows.size()) + ", delayed close " +
            Text::Number(menu->delayedDestroyFlag ? 1 : 0) + ".");
        g_options = rows;
        if (!Valid()) { Close(); rows.clear(); return false; }
        if (rows.empty()) { Close(); return false; }
        for (size_t i = 0; i < rows.size(); ++i)
            Log::Write("Context: panel " + Text::Signed(rows[i].panel) + " target " +
                rows[i].target + ", task " + Text::Signed(rows[i].task) + ": " + rows[i].label);
        return true;
    }

    bool Focus(const ContextGui::Row& row)
    {
        if (!Valid()) return false;
        const bool first = ContextGui::Focus(g_menu->menuGUI, row);
        const bool second = ContextGui::Focus(g_menu->menuGUI2, row);
        return first || second;
    }

    int Hovered(const std::vector<ContextGui::Row>& rows)
    {
        if (!Valid()) return -1;
        for (size_t i = 0; i < rows.size(); ++i)
            if (ContextGui::Hovered(rows[i].panel == 0 ? g_menu->menuGUI : g_menu->menuGUI2,
                                    rows[i])) return static_cast<int>(i);
        return -1;
    }

    bool Activate(const ContextGui::Row& row, bool shifted)
    {
        if (!Valid() || !row.enabled) return false;
        const unsigned generation = g_generation;
        // Re-query the producer, including both panel targets. This query is
        // native-allocated and destroyed inside the current UI call, like V.
        std::vector<ContextGui::Row> current;
        {
            Modifiers modifiers;
            RightHeld held;
            ContextMenu query;
            query.showContextMenu(true, g_target.getRootObject());
            Read(&query, current);
        }
        if (generation != g_generation || !Valid() || !HasOption(current, row)) return false;
        current.clear();
        Read(g_menu, current);
        if (!HasOption(current, row)) return false;
        hand target;
        target.fromString(row.target);
        if (!target.isValid() || target.getRootObject() == NULL) return false;
        if (row.task == DISMANTLE) Dismantle::Requested(target);
        // Ctrl+Enter opened the menu. Only an explicit Shift on the confirming
        // Enter is lent to Kenshi, reproducing Shift-click on the native row.
        Modifiers modifiers(shifted);
        Log::Write("Context: native release requested, task " + Text::Signed(row.task) +
            ", target " + row.target + ", shift " + Text::Number(shifted ? 1 : 0) + ".");
        const bool requested = ContextGui::Activate(row.panel == 0 ? g_menu->menuGUI :
                                                    g_menu->menuGUI2, row);
        if (generation != g_generation) return false;
        if (requested) Navigation::Reset();
        Close();
        return requested;
    }

    void BeginLoad() { Close(); ++g_loading; }
    void EndLoad() { if (g_loading != 0) --g_loading; }
}
