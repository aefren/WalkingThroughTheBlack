// Walking Through the Black - GPL-3.0-or-later
#pragma once

class BuildModeWindow;
class MainBarGUI;
class PlayerInterface;
class PreviewBuilding;
class physHit;
namespace Ogre { class Vector2; }

namespace BuildAccess
{
    void Ready(bool ready);
    bool IsOpen();
    void Open(MainBarGUI* mainbar);
    void Register(BuildModeWindow* window);
    void Destroy(BuildModeWindow* window);
    void Tick();
    void Reset();
    void HudRebuilt();
    void BeginLoad();
    void EndLoad();
    void PlayerUpdate(PlayerInterface* player, void (*original)(PlayerInterface*));
    void SuppressNativeClicks(const PlayerInterface* player);
    void Trace(physHit& hit, const Ogre::Vector2& mouse, unsigned mask,
        void (*original)(physHit&, const Ogre::Vector2&, unsigned));
    void Preview(PreviewBuilding* preview, physHit& hit, bool& right, bool& left,
        void (*original)(PreviewBuilding*, physHit&, bool&, bool&));
    void Placed(PreviewBuilding* preview, void (*original)(PreviewBuilding*));
}
