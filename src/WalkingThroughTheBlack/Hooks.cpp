// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Hooks.h"
#include "Cursor.h"
#include "Conversation.h"
#include "Config.h"
#include "Game.h"
#include "Hud.h"
#include "Environment.h"
#include "RegionMap.h"
#include "RegionMenu.h"
#include "StealthAccess.h"
#include "Explorer.h"
#include "Journal.h"
#include "Notices.h"
#include "CrimeNotice.h"
#include "Navigation.h"
#include "NavigationGuard.h"
#include "L10n.h"
#include "Log.h"
#include "Speech.h"
#include "Markers.h"
#include "HostileWatcher.h"
#include "CombatWatcher.h"
#include "CombatFeedback.h"
#include "NeutralWatcher.h"
#include "AnimalWatcher.h"
#include "AllyWatcher.h"
#include "Options.h"
#include "ResearchAccess.h"
#include "JobsAccess.h"
#include "SquadAccess.h"
#include "MapAccess.h"
#include "TargetInfo.h"
#include "ContextAccess.h"
#include "DefaultAction.h"
#include "Sonar.h"
#include "BuildAccess.h"
#include "Dismantle.h"
#include "Text.h"
#include "Version.h"
#include "Widgets.h"
#pragma warning(push)
#pragma warning(disable: 4099)
#include <kenshi/util/UtilityT.h>
#pragma warning(pop)

#include <string>

namespace
{
    // Higher visible priorities sit on top of lower ones. The values leave
    // room for later pre-game panels without changing the established order.
    const int kTitlePriority = 10;
    const int kNewGamePriority = 20;
    const int kAdvancedPriority = 30;
    const int kCharacterPriority = 40;
    const int kFileDialogPriority = 50;
    const int kMessagePriority = 100;

    TitleScreen* (*g_titleScreenCtor)(TitleScreen*) = 0;
    CharacterEditWindow* (*g_characterEditCtor)(
        CharacterEditWindow*, const lektor<Character*>&, CharacterEditMode,
        const Ogre::vector<GameDataReference>::type*) = 0;
    OpenSaveFileDialog* (*g_openSaveFileCtor)(OpenSaveFileDialog*, MyGUI::Widget*) = 0;
    LoadSaveWindow* (*g_loadSaveCtor)(LoadSaveWindow*, const std::string&) = 0;
    bool (*g_hideMessageBox)(bool) = 0;
    void (*g_dismissCharacter)(SquadManagementScreen*, int) = 0;

    MessageBoxManager::Box* (*g_messageBoxCtor)(MessageBoxManager::Box*) = 0;
    MainBarGUI* (*g_mainBarCtor)(MainBarGUI*) = 0;
    BuildModeWindow* (*g_buildCtor)(BuildModeWindow*, PlayerBuildMode*, bool) = 0;
    void (*g_buildDtor)(BuildModeWindow*) = 0;
    void (*g_buildUpdate)(BuildModeWindow*) = 0;
    void (*g_playerUpdate)(PlayerInterface*) = 0;
    bool (*g_isBuildMode)(const PlayerInterface*) = 0;
    void (*g_buildTrace)(physHit&, const Ogre::Vector2&, unsigned) = 0;
    void (*g_buildPreview)(PreviewBuilding*, physHit&, bool&, bool&) = 0;
    void (*g_buildPlaced)(PreviewBuilding*) = 0;
    void (*g_optionsCreate)(OptionsWindow*) = 0;
    DialogueWindow* (*g_dialogueCtor)(DialogueWindow*) = 0;
    void (*g_dialogueText)(DialogueWindow*, const std::string&) = 0;
    void (*g_dialogueResponses)(DialogueWindow*, const Ogre::vector<std::string>::type&) = 0;
    void (*g_mainBarUpdate)(MainBarGUI*) = 0;
    void (*g_stealthUpdate)(Character*, float) = 0;
    int (*g_saveGame)(SaveManager*, const std::string&, const std::string&) = 0;
    int (*g_loadGame)(SaveManager*, const std::string&, const std::string&) = 0;
    void (*g_resetGame)(GameWorld*) = 0;
    void (*g_addMessage)(ManagementScreen*, const std::string&,
                         const std::string&, MessageLogColor) = 0;
    void (*g_showPlayerMessage)(GameWorld*, const std::string&, bool) = 0;
    void (*g_showPlayerMessageWithLog)(GameWorld*, const std::string&, bool) = 0;
    __declspec(thread) const std::string* g_screenMessageWithLog = NULL;
    void (*g_xpMelee)(CharStats*, CharStats::DeadTimeState, Character*, const Damages&) = 0;
    GameData* (*g_addWound)(MedicalSystem*, bool, CutDirection, Damages&, int&,
                            RootObject*, AttackDirection::Enum&, Harpoon*) = 0;
    void (*g_rangedShoot)(GunClass*, Character*, RootObject*, StatsEnumerated,
                          const Ogre::Vector3&) = 0;

    void XpMeleeHook(CharStats* self, CharStats::DeadTimeState state,
                     Character* target, const Damages& damage)
    {
        g_xpMelee(self, state, target, damage);
        try
        {
            CombatFeedback::Melee(self, static_cast<int>(state), target, damage);
        }
        catch (...) { Log::Write("Hooks: combat feedback callback failed."); }
    }

    GameData* AddWoundHook(MedicalSystem* self, bool lowBlow, CutDirection area,
                           Damages& damage, int& material, RootObject* attacker,
                           AttackDirection::Enum& direction, Harpoon* projectile)
    {
        GameData* wound = g_addWound(self, lowBlow, area, damage, material,
                                     attacker, direction, projectile);
        try
        {
            CombatFeedback::Ranged(self->me, attacker, projectile,
                                   wound != NULL, damage);
        }
        catch (...) { Log::Write("Hooks: ranged combat feedback callback failed."); }
        return wound;
    }

    void RangedShootHook(GunClass* self, Character* shooter, RootObject* target,
                         StatsEnumerated stat, const Ogre::Vector3& aimPosition)
    {
        try { CombatFeedback::RangedShot(self, shooter, target, aimPosition); }
        catch (...) { Log::Write("Hooks: ranged shot feedback callback failed."); }
        g_rangedShoot(self, shooter, target, stat, aimPosition);
    }

    void StealthUpdateHook(Character* self, float time)
    {
        g_stealthUpdate(self, time);
        try { StealthAccess::Capture(self); }
        catch (...) { Log::Write("Hooks: stealth arrow snapshot failed."); }
    }

    bool NewGameVisible(void* context)
    {
        NewGameWindow* window = static_cast<NewGameWindow*>(context);
        return window != 0 && window->getVisible();
    }

    // The lower funnel includes quicksave/autosave and both public load
    // overloads. A queued request is not a completed save. Kenshi 1.0.68's
    // native implementations return zero on success (verified in the running
    // RE_Kenshi executable); the return value and arguments are untouched.
    struct EnvironmentLoadScope
    {
        explicit EnvironmentLoadScope(const char* reason) { CombatFeedback::Reset(); Navigation::Reset(); StealthAccess::BeginLoad(); JobsAccess::BeginLoad(); RegionMap::BeginLoad(); RegionMenu::Reset(); Explorer::Reset(); DefaultAction::BeginLoad(); ContextAccess::BeginLoad(); Sonar::Reset(); TargetInfo::BeginLoad(); Dismantle::BeginLoad(); BuildAccess::BeginLoad(); MapAccess::BeginLoad(); ResearchAccess::BeginLoad(); SquadAccess::BeginLoad(); HostileWatcher::BeginLoad(); CombatWatcher::BeginLoad(); NeutralWatcher::BeginLoad(); AnimalWatcher::BeginLoad(); AllyWatcher::BeginLoad(); Environment::BeginLoad(reason); }
        ~EnvironmentLoadScope() { Environment::EndLoad(); AllyWatcher::EndLoad(); AnimalWatcher::EndLoad(); NeutralWatcher::EndLoad(); CombatWatcher::EndLoad(); HostileWatcher::EndLoad(); SquadAccess::EndLoad(); ResearchAccess::EndLoad(); MapAccess::EndLoad(); BuildAccess::EndLoad(); Dismantle::EndLoad(); TargetInfo::EndLoad(); ContextAccess::EndLoad(); DefaultAction::EndLoad(); RegionMap::EndLoad(); JobsAccess::EndLoad(); StealthAccess::EndLoad(); }
    };

    int SaveGameHook(SaveManager* self, const std::string& location, const std::string& name)
    {
        const int result = g_saveGame(self, location, name);
        try
        {
            Log::Write("Markers: SaveManager::saveGame result " + Text::Signed(result));
            if (result == 0) Markers::Saved(location, name);
        }
        catch (...) { Log::Write("Markers: native save callback failed."); }
        return result;
    }

    int LoadGameHook(SaveManager* self, const std::string& location, const std::string& name)
    {
        EnvironmentLoadScope environmentLoad("SaveManager::loadGame");
        const int result = g_loadGame(self, location, name);
        try
        {
            Log::Write("Markers: SaveManager::loadGame result " + Text::Signed(result));
            if (result == 0) Markers::Load(location, name);
        }
        catch (...) { Log::Write("Markers: native load callback failed."); }
        return result;
    }

    void ResetGameHook(GameWorld* self)
    {
        EnvironmentLoadScope environmentLoad("GameWorld::resetGame");
        try { Markers::Reset("GameWorld::resetGame"); }
        catch (...) { Log::Write("Markers: world reset callback failed."); }
        try { Journal::Reset("world reset"); }
        catch (...) { Log::Write("Journal: world reset callback failed."); }
        try { Notices::Reset("world reset"); CrimeNotice::Reset(); }
        catch (...) { Log::Write("Notices: world reset callback failed."); }
        g_resetGame(self);
    }

    bool AdvancedOptionsVisible(void* context)
    {
        NewGameOptionsWindow* window = static_cast<NewGameOptionsWindow*>(context);
        return window != 0 && window->getVisible();
    }

    bool FileDialogVisible(void* context)
    {
        OpenSaveFileDialog* dialog = static_cast<OpenSaveFileDialog*>(context);
        return dialog != 0 && dialog->getVisible();
    }

    bool OptionsVisible(void* context)
    {
        return static_cast<OptionsWindow*>(context)->isVisible();
    }

    void OptionsCreateHook(OptionsWindow* self)
    {
        g_optionsCreate(self);
        try
        {
            Cursor::Register(self->mMainWidget, "screen.options", 0, 80, true,
                Widgets::Find(self->mMainWidget, "CloseButton"), OptionsVisible,
                self, std::string(), 0, 0, Cursor::OptionsMenu);
        }
        catch (...) { Log::Write("Hooks: failed to register Options."); }
    }

    bool EndsWith(const std::string& text, const char* suffix)
    {
        const std::string tail = suffix != 0 ? suffix : "";
        return text.size() >= tail.size() &&
               text.compare(text.size() - tail.size(), tail.size(), tail) == 0;
    }

    MyGUI::Widget* FindBySuffix(MyGUI::Widget* root, const char* suffix)
    {
        if (root == 0)
        {
            return 0;
        }
        if (EndsWith(root->getName(), suffix))
        {
            return root;
        }
        const size_t count = root->getChildCount();
        for (size_t i = 0; i < count; ++i)
        {
            MyGUI::Widget* found = FindBySuffix(root->getChildAt(i), suffix);
            if (found != 0)
            {
                return found;
            }
        }
        return 0;
    }

    MyGUI::Widget* LayoutRoot(wraps::BaseLayout* layout, const char* owner)
    {
        if (layout == 0 || layout->mMainWidget == 0)
        {
            Log::Write(std::string("Hooks: ") + owner + " has no BaseLayout root.");
            return 0;
        }

        MyGUI::Widget* root = layout->mMainWidget;
        const std::string& name = root->getName();
        if (!EndsWith(name, "Root"))
        {
            Log::Write(std::string("Hooks: ") + owner + " root is called '" + name +
                       "', which is not what BaseLayout normally builds. Using it anyway.");
        }
        return root;
    }

    void RegisterTitleFlow(TitleScreen* screen)
    {
        MyGUI::Widget* titleRoot = LayoutRoot(screen, "the title screen");
        if (titleRoot == 0)
        {
            titleRoot = screen->getWidget();
        }

        Cursor::Register(titleRoot, "screen.mainmenu", 0, kTitlePriority, false, 0,
                         0, 0,
                         L10n::Format("plugin.loaded", WTTB_NAME, WTTB_VERSION));

        NewGameWindow* newGame = screen->newGameWindow;
        if (newGame == 0)
        {
            Log::Write("Hooks: the title screen has no NewGameWindow.");
            return;
        }

        MyGUI::Widget* newGameRoot = LayoutRoot(newGame, "the new-game screen");
        if (newGameRoot == 0)
        {
            newGameRoot = newGame->getWidget();
        }
        Cursor::Register(newGameRoot, 0, "lbChooseBeginning", kNewGamePriority,
                         true, 0, NewGameVisible, newGame, std::string());

        NewGameOptionsWindow* advanced = newGame->newGameOptions;
        if (advanced == 0)
        {
            Log::Write("Hooks: the new-game screen has no advanced-options window.");
            return;
        }

        MyGUI::Widget* advancedRoot = LayoutRoot(advanced, "advanced options");
        MyGUI::Widget* advancedButton = FindBySuffix(newGameRoot, "AdvancedButton");
        Cursor::Register(advancedRoot, 0, 0, kAdvancedPriority, true,
                         advancedButton, AdvancedOptionsVisible, advanced,
                         std::string(), 0, 0, Cursor::AdvancedOptionsMenu);
    }

    TitleScreen* TitleScreenHook(TitleScreen* self)
    {
        TitleScreen* screen = g_titleScreenCtor(self);
        try
        {
            Log::Write("Hooks: the title screen was built.");
            MapAccess::Reset();
            Sonar::Reset();
            TargetInfo::Reset();
            SquadAccess::Reset();
            ResearchAccess::Reset();
            JobsAccess::Reset();
            BuildAccess::Reset();
            Dismantle::Reset();
            Markers::Reset("title screen");
            Journal::Reset("title screen");
            Notices::Reset("title screen");
            CrimeNotice::Reset();
            HostileWatcher::Reset();
            CombatWatcher::Reset();
            NeutralWatcher::Reset();
            AnimalWatcher::Reset();
            AllyWatcher::Reset();
            Environment::Reset("title screen");
            RegionMenu::Reset();
            StealthAccess::Reset();
            RegionMap::Reset();
            Explorer::Reset();
            Navigation::Reset();
            RegisterTitleFlow(screen);
        }
        catch (...)
        {
            Log::Write("Hooks: failed while registering the title-screen flow.");
        }
        return screen;
    }

    CharacterEditWindow* CharacterEditHook(
        CharacterEditWindow* self, const lektor<Character*>& characters,
        CharacterEditMode mode, const Ogre::vector<GameDataReference>::type* races)
    {
        CharacterEditWindow* editor = g_characterEditCtor(self, characters, mode, races);
        try
        {
            // Recruitment uses the same native editor during an existing game.
            // Register its tree too; restricting this to new games left the
            // player without keyboard access after paying for a recruit.
            if (mode == EDIT_NEWGAME || mode == EDIT_MIDGAME)
            {
                Log::Write(mode == EDIT_NEWGAME
                    ? "Hooks: the new-game character editor was built."
                    : "Hooks: the in-game character editor was built.");
                Cursor::Register(LayoutRoot(editor, "the character editor"),
                                 "screen.character", 0, kCharacterPriority,
                                 true, 0, 0, 0, std::string());
            }
        }
        catch (...)
        {
            Log::Write("Hooks: failed while registering the character editor.");
        }
        return editor;
    }

    OpenSaveFileDialog* OpenSaveFileHook(OpenSaveFileDialog* self, MyGUI::Widget* parent)
    {
        OpenSaveFileDialog* dialog = g_openSaveFileCtor(self, parent);
        try
        {
            MyGUI::Widget* root = LayoutRoot(dialog, "the character file dialog");
            Cursor::Register(root, "screen.character_file", 0, kFileDialogPriority,
                             true, FindBySuffix(root, "ButtonCancel"),
                             FileDialogVisible, dialog, std::string());
        }
        catch (...)
        {
            Log::Write("Hooks: failed while registering a character file dialog.");
        }
        return dialog;
    }

    LoadSaveWindow* LoadSaveHook(LoadSaveWindow* self, const std::string& layout)
    {
        LoadSaveWindow* window = g_loadSaveCtor(self, layout);
        try
        {
            // Import shares this base; register only the requested save/load layouts.
            if (EndsWith(layout, "Kenshi_SaveGamePanel.layout") ||
                EndsWith(layout, "Kenshi_LoadGamePanel.layout"))
            {
                MyGUI::Widget* root = LayoutRoot(window, "save/load games");
                Cursor::Register(root, "screen.saveload", "lbTitle", 85, true,
                    Widgets::Find(root, "CancelButton"), 0, 0, std::string(),
                    0, 0, Cursor::SaveLoadMenu);
                Log::Write("Save/load: registered native layout '" + layout + "'.");
            }
        }
        catch (...) { Log::Write("Hooks: failed to register save/load games."); }
        return window;
    }

    void DismissCharacterHook(SquadManagementScreen* screen, int result)
    {
        if (!SquadAccess::AllowDismiss(screen, result)) result = 0;
        g_dismissCharacter(screen, result);
    }

    bool HideMessageBoxHook(bool enter)
    {
        // Kenshi also handles Return through OIS and chooses the FIRST button,
        // irrespective of our focus. Accessible confirmation uses button clicks.
        if (enter && Cursor::OwnsConfirmation()) return true;
        return g_hideMessageBox(enter);
    }

    MessageBoxManager::Box* MessageBoxHook(MessageBoxManager::Box* self)
    {
        MessageBoxManager::Box* box = g_messageBoxCtor(self);
        try
        {
            // Box inherits BaseLayout privately, but the SDK records that base
            // at offset zero. The reinterpretation is therefore explicit and
            // isolated here instead of leaking the reversed layout elsewhere.
            wraps::BaseLayout* layout = reinterpret_cast<wraps::BaseLayout*>(box);
            Cursor::Register(LayoutRoot(layout, "a message box"), 0, 0,
                             kMessagePriority, true, 0, 0, 0, std::string(),
                             0, 0, Cursor::Confirmation);
        }
        catch (...)
        {
            Log::Write("Hooks: failed while registering a message box.");
        }
        return box;
    }

    DialogueWindow* DialogueHook(DialogueWindow* self)
    {
        DialogueWindow* window = g_dialogueCtor(self);
        try { Conversation::Register(window); }
        catch (...) { Log::Write("Hooks: failed to register conversation."); }
        return window;
    }

    void DialogueTextHook(DialogueWindow* self, const std::string& text)
    {
        g_dialogueText(self, text);
        Conversation::Changed();
    }

    void DialogueResponsesHook(DialogueWindow* self,
                              const Ogre::vector<std::string>::type& responses)
    {
        g_dialogueResponses(self, responses);
        Conversation::Changed();
    }

    MainBarGUI* MainBarHook(MainBarGUI* self)
    {
        MainBarGUI* mainbar = g_mainBarCtor(self);
        Hud::Register(mainbar);
        return mainbar;
    }

    BuildModeWindow* BuildCtorHook(BuildModeWindow* self, PlayerBuildMode* mode, bool editor)
    {
        BuildModeWindow* window = g_buildCtor(self, mode, editor);
        BuildAccess::Register(window);
        return window;
    }
    void BuildDtorHook(BuildModeWindow* self)
    {
        BuildAccess::Destroy(self);
        g_buildDtor(self);
    }
    void BuildUpdateHook(BuildModeWindow* self)
    {
        g_buildUpdate(self);
        BuildAccess::Tick();
    }
    void PlayerUpdateHook(PlayerInterface* self) { BuildAccess::PlayerUpdate(self, g_playerUpdate); }
    bool IsBuildModeHook(const PlayerInterface* self)
    {
        const bool result = g_isBuildMode(self);
        if (result) BuildAccess::SuppressNativeClicks(self);
        return result;
    }
    void BuildTraceHook(physHit& hit, const Ogre::Vector2& mouse, unsigned mask)
    { BuildAccess::Trace(hit, mouse, mask, g_buildTrace); }
    void BuildPreviewHook(PreviewBuilding* self, physHit& hit, bool& right, bool& left)
    { BuildAccess::Preview(self, hit, right, left, g_buildPreview); }
    void BuildPlacedHook(PreviewBuilding* self) { BuildAccess::Placed(self, g_buildPlaced); }

    void MainBarUpdateHook(MainBarGUI* self)
    {
        g_mainBarUpdate(self);
        Hud::Update(self);
        CrimeNotice::Tick(self);
        Notices::Tick();
    }

    // Kenshi's message log has exactly one door, and this is it: every line
    // that ever reaches the DIALOGUE tab of the management window arrives
    // here, with the speaker in the first parameter. Hooking it means the mod
    // never has to open that window to read it.
    //
    // The game calls this from threads that are not the UI thread -- the
    // shared_mutex beside the text box is the header saying so -- which is why
    // the body does nothing but hand the line to Journal, and why Journal
    // hands it to Speech, which queues and returns. Nothing here touches
    // MyGUI. The original runs first so that a fault of ours can never cost
    // the game its own log line.
    void AddMessageHook(ManagementScreen* self, const std::string& owner,
                        const std::string& message, MessageLogColor color)
    {
        g_addMessage(self, owner, message, color);
        try
        {
            const bool screenCopy = g_screenMessageWithLog != NULL && owner.empty() &&
                message == *g_screenMessageWithLog;
            Journal::Record(owner, message, static_cast<int>(color), !screenCopy);
        }
        catch (...)
        {
        }
    }

    // withLog calls MessageRoller directly, then addMessage synchronously.
    // Keep the native dialogue copy, but let Notices own its one announcement
    // and ping. Match the exact message on this thread, not all nested dialogue.
    struct ScreenMessageScope
    {
        const std::string* previous;
        explicit ScreenMessageScope(const std::string& message)
            : previous(g_screenMessageWithLog) { g_screenMessageWithLog = &message; }
        ~ScreenMessageScope() { g_screenMessageWithLog = previous; }
    };

    void ShowPlayerMessageWithLogHook(GameWorld* self, const std::string& message, bool queued)
    {
        ScreenMessageScope scope(message);
        g_showPlayerMessageWithLog(self, message, queued);
        Notices::Record(message, false, "screen-with-log");
    }

    void ShowPlayerMessageHook(GameWorld* self, const std::string& message,
                               bool queued)
    {
        // Preserve the visual notice even if accessibility handling fails.
        g_showPlayerMessage(self, message, queued);
        if (g_screenMessageWithLog == NULL || *g_screenMessageWithLog != message)
            Notices::Record(message, false, "screen");
    }

    template <typename Target, typename Hook, typename Original>
    bool Add(const Target& target, const Hook& hook, Original* original, const char* name)
    {
        const KenshiLib::HookStatus status =
            KenshiLib::AddHook(KenshiLib::GetRealAddress(target), hook, original);
        if (status != KenshiLib::SUCCESS)
        {
            Log::Write(std::string("Hooks: KenshiLib refused the ") + name + " hook.");
            return false;
        }
        Log::Write(std::string("Hooks: ") + name + " hooked.");
        return true;
    }
}

namespace Hooks
{
    bool Install()
    {
        try
        {
            const bool title = Add(&TitleScreen::_CONSTRUCTOR, TitleScreenHook,
                                   &g_titleScreenCtor, "TitleScreen");
            if (!title)
            {
                return false;
            }

            // These extend an already-working deterministic path. A failure is
            // logged but does not ask Plugin to start the old greeting timer.
            Add(&CharacterEditWindow::_CONSTRUCTOR, CharacterEditHook,
                &g_characterEditCtor, "CharacterEditWindow");
            Add(&OptionsWindow::create, OptionsCreateHook,
                &g_optionsCreate, "OptionsWindow::create");
            Add(&OpenSaveFileDialog::_CONSTRUCTOR, OpenSaveFileHook,
                &g_openSaveFileCtor, "OpenSaveFileDialog");
            Add(&LoadSaveWindow::_CONSTRUCTOR, LoadSaveHook,
                &g_loadSaveCtor, "LoadSaveWindow");
            Add(&SquadManagementScreen::dismissCharacter, DismissCharacterHook,
                &g_dismissCharacter, "SquadManagementScreen::dismissCharacter");
            Add(&MessageBoxManager::hideMessageBox, HideMessageBoxHook,
                &g_hideMessageBox, "MessageBoxManager::hideMessageBox");
            Add(&MessageBoxManager::Box::_CONSTRUCTOR, MessageBoxHook,
                &g_messageBoxCtor, "MessageBoxManager::Box");
            Add(&MainBarGUI::_CONSTRUCTOR, MainBarHook,
                &g_mainBarCtor, "MainBarGUI");
            Add(&DialogueWindow::_CONSTRUCTOR, DialogueHook,
                &g_dialogueCtor, "DialogueWindow");
            Add(&DialogueWindow::setNPCText, DialogueTextHook,
                &g_dialogueText, "DialogueWindow::setNPCText");
            Add(&DialogueWindow::setResponses, DialogueResponsesHook,
                &g_dialogueResponses, "DialogueWindow::setResponses");
            Add(&MainBarGUI::_NV_update, MainBarUpdateHook,
                &g_mainBarUpdate, "MainBarGUI::update");
            Add(&Character::stealthUpdate, StealthUpdateHook,
                &g_stealthUpdate, "Character::stealthUpdate");
            bool build = Add(&BuildModeWindow::_CONSTRUCTOR, BuildCtorHook, &g_buildCtor, "BuildModeWindow");
            build = Add(&BuildModeWindow::_DESTRUCTOR, BuildDtorHook, &g_buildDtor, "BuildModeWindow destructor") && build;
            build = Add(&BuildModeWindow::update, BuildUpdateHook, &g_buildUpdate, "BuildModeWindow::update") && build;
            build = Add(&PlayerInterface::update, PlayerUpdateHook, &g_playerUpdate, "PlayerInterface::update") && build;
            build = Add(&PlayerInterface::isBuildMode, IsBuildModeHook, &g_isBuildMode, "construction input gate") && build;
            build = Add(&UtilityT::mouseTrace, BuildTraceHook, &g_buildTrace, "construction mouseTrace") && build;
            build = Add(&PreviewBuilding::_NV_buildingPlacementUpdate, BuildPreviewHook, &g_buildPreview, "PreviewBuilding placement") && build;
            build = Add(&PreviewBuilding::_NV_placeFinalPreviewBuilding, BuildPlacedHook, &g_buildPlaced, "PreviewBuilding provisional placement") && build;
            BuildAccess::Ready(build);
            Dismantle::Install();
            NavigationGuard::Install();
            ContextAccess::Install();
            DefaultAction::Install();
            Add(&SaveManager::saveGame, SaveGameHook, &g_saveGame, "SaveManager::saveGame");
            Add(&SaveManager::loadGame, LoadGameHook, &g_loadGame, "SaveManager::loadGame");
            Add(&GameWorld::resetGame, ResetGameHook, &g_resetGame, "GameWorld::resetGame");
            Add(&CharStats::xpMelee, XpMeleeHook, &g_xpMelee, "CharStats::xpMelee");
            Add(&MedicalSystem::addWound, AddWoundHook, &g_addWound,
                "MedicalSystem::addWound");
            Add(&GunClass::shoot, RangedShootHook, &g_rangedShoot,
                "GunClass::shoot");

            // The lock has to exist before the first line can arrive, and the
            // first line can arrive on another thread the moment the hook is
            // accepted.
            Journal::Init();
            Add(&ManagementScreen::addMessage, AddMessageHook,
                &g_addMessage, "ManagementScreen::addMessage");

            Add(
                &GameWorld::showPlayerAMessage, ShowPlayerMessageHook,
                &g_showPlayerMessage, "GameWorld::showPlayerAMessage");
            Add(&GameWorld::showPlayerAMessage_withLog, ShowPlayerMessageWithLogHook,
                &g_showPlayerMessageWithLog, "GameWorld::showPlayerAMessage_withLog");

            return true;
        }
        catch (...)
        {
            Log::Write("Hooks: failed while installing; the game runs with any hooks already accepted.");
            return g_titleScreenCtor != 0;
        }
    }
}
