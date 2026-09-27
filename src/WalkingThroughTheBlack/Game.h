// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

// The ONE place that includes somebody else's headers: KenshiLib, Kenshi's own
// reverse-engineered classes, MyGUI, and through them Ogre and Boost.
//
// It exists for two reasons, and the second one is the important one.
//
// 1. Warnings. This project compiles at /W4 with warnings as errors, which is
//    worth keeping: we run inside the game's process and a silent conversion
//    bug here is a crash in somebody's campaign. Third-party headers written in
//    2010 do not survive /W4, so they come in through here with the level
//    lowered and the usual suspects silenced. OUR code stays at /W4, because
//    nothing below this line is ours.
//
// 2. Containment. Every header this pulls in belongs to the v100 world: the
//    2010 ABI, MyGUI's exported classes, Boost 1.60. Keeping them behind one
//    door means the rest of the mod compiles against nothing but the standard
//    library, and a Kenshi update that moves a structure breaks a handful of
//    translation units instead of all of them. That is also why our own headers
//    forward-declare MyGUI::Widget rather than including this file.
//
// The include order matters once: <core/Functions.h> defines KLIB_EXPORT via
// Defines.h, and everything else in KenshiLib assumes it.

#pragma warning(push, 3)

// 4091 __declspec(dllimport) ignored on a class with no variable declared --
// BaseLayout is declared "__declspec(dllimport) class BaseLayout" and is then
// entirely inline, which is exactly the combination the warning describes.
// 4100 unreferenced formal parameter, 4127 conditional expression is constant,
// 4244/4245/4267 conversions, 4251/4275 dll-interface on STL members, 4512
// assignment operator could not be generated, 4640 static local in a
// constructor is not thread safe (MyGUI's RTTI macro does exactly this), 4996
// "deprecated" CRT calls. All of them come from headers we do not own and
// cannot fix.
#pragma warning(disable: 4091 4100 4127 4189 4239 4244 4245 4251 4267 4275     \
                         4310 4324 4355 4365 4512 4610 4619 4623 4625 4626     \
                         4640 4668 4701 4702 4800 4996)

#include <core/Functions.h>

#if defined(WTTB_GAME_CONTEXT_GUI)
// ContextMenu.h and PlayerInterface.h both define ContextMenu in this SDK.
// Keep the native widget reader in its own translation unit.
#include <ogre/OgreMemoryAllocatorConfig.h>
#elif defined(WTTB_GAME_SQUAD)
// Platoon.h and Building.h independently define BuildingDesignation in this
// SDK. Squad management needs only the former; keep them in separate units.
#include <kenshi/Globals.h>
#include <kenshi/GameWorld.h>
#include <kenshi/PlayerInterface.h>
#include <kenshi/Character.h>
#include <kenshi/Platoon.h>
#include <kenshi/InputHandler.h>
#include <kenshi/gui/ManagementScreen.h>
#include <kenshi/gui/MainBarGUI.h>
#elif defined(WTTB_GAME_ENVIRONMENT)
// PhysicsCollection.h also defines WeatherRegion. Keep the weather reader
// separate, like the two SDK definitions of taskPriority below.
class Weather;
class WeatherRegion;
class Season;
#include <kenshi/Globals.h>
#include <kenshi/GameWorld.h>
#include <kenshi/PlayerInterface.h>
#include <kenshi/Character.h>
#include <kenshi/GameData.h>
#include <kenshi/SharedKing.h>
#include <kenshi/ZoneManager.h>
#include <kenshi/gui/MainBarGUI.h>
#include <kenshi/Weather.h>
#else
#include <kenshi/gui/TitleScreen.h>
#include <kenshi/gui/NewGameWindow.h>
#include <kenshi/gui/NewGameOptionsWindow.h>
#include <kenshi/gui/CharacterEditWindow.h>
#include <kenshi/gui/OpenSaveFileDialog.h>
#include <kenshi/gui/LoadSaveWindow.h>
#include <kenshi/gui/OptionsWindow.h>
#include <kenshi/gui/MessageBoxManager.h>
#include <kenshi/gui/MainBarGUI.h>
#include <kenshi/gui/OrdersPanel.h>
#include <kenshi/gui/ManagementScreen.h>
#include <kenshi/gui/DialogueWindow.h>
#include <kenshi/gui/ForgottenGUI.h>
#include <kenshi/gui/ToolTip.h>
#include <kenshi/gui/FactionsScreen.h>
#include <kenshi/Faction.h>
#include <kenshi/gui/CharacterStatsWindow.h>
#include <kenshi/gui/DatapanelGUI.h>
#include <kenshi/gui/DataPanelLine.h>
#include <kenshi/CameraClass.h>
#include <kenshi/KingOfRenderThread.h>
#include <kenshi/Renderer.h>
#include <kenshi/InputHandler.h>
#include <kenshi/Globals.h>
#include <kenshi/GameWorld.h>
#include <kenshi/SaveManager.h>
#include <kenshi/PlayerInterface.h>
#include <kenshi/Building/Building.h>
#include <kenshi/gui/BuildModeWindow.h>
#include <kenshi/Building/DoorStuff.h>
#include <kenshi/PhysicsCollection.h>
#include <ogre/OgreMovableObject.h>
#include <kenshi/Character.h>
#include <kenshi/Inventory.h>
#include <kenshi/gui/InventoryGUI.h>
#include <kenshi/Item.h>
#include <kenshi/Gear.h>
#include <kenshi/CharStats.h>
#include <kenshi/MedicalSystem.h>
class GunClassPersonal;
#include <kenshi/GunClass.h>
#include <kenshi/CharMovement.h>
// The SDK defines taskPriority in both Tasker.h and AITaskSystem.h. A reader
// of body actions needs Tasker; order/navigation readers need AITaskSystem.
// Keep their declarations in separate translation units without editing the SDK.
#ifdef WTTB_GAME_CHARACTER_ACTION
#include <kenshi/Tasker.h>
#include <kenshi/CharBody.h>
#include <kenshi/Faction.h>
#else
#include <kenshi/AI/AITaskSystem.h>
#endif
#include <kenshi/GameData.h>
#include <kenshi/Town.h>
// The other global. `ou` is the running world; `shou` is the handful of things
// the game shares with its level editor, and the town list is one of them --
// GameWorld has no route to it at all.
#include <kenshi/SharedKing.h>
#include <kenshi/ZoneManager.h>
#endif

#include <mygui/MyGUI_Gui.h>
#include <mygui/MyGUI_Widget.h>
#include <mygui/MyGUI_TextBox.h>
#include <mygui/MyGUI_Button.h>
#include <mygui/MyGUI_EditBox.h>
#include <mygui/MyGUI_ComboBox.h>
#include <mygui/MyGUI_ListBox.h>
#include <mygui/MyGUI_MultiListBox.h>
#include <mygui/MyGUI_TabControl.h>
#include <mygui/MyGUI_TabItem.h>
#include <mygui/MyGUI_ScrollBar.h>
#include <mygui/MyGUI_Window.h>
#include <mygui/MyGUI_InputManager.h>
#include <mygui/MyGUI_WidgetManager.h>
#include <mygui/MyGUI_IUnlinkWidget.h>
#include <mygui/MyGUI_KeyCode.h>
#include <mygui/MyGUI_RenderManager.h>
#include <mygui/MyGUI_Delegate.h>

#if defined(WTTB_GAME_CONTEXT_GUI)
#include <kenshi/gui/ContextMenu.h>
#endif

#include <kenshi/gui/MyGUI_Slider.h>
#include <kenshi/gui/MyGUI_ListScrollBar.h>
#include <kenshi/gui/MyGUI_MultiSlider.h>

#pragma warning(pop)
