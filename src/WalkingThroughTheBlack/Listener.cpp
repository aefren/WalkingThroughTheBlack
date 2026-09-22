// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#include "Listener.h"
#include "Game.h"
#include "Text.h"
#include "L10n.h"
#include "Log.h"
#include "Speech.h"
#include <cmath>
#include <float.h>

namespace Listener
{
    bool Read(Bearings::View& view)
    {
        view = Bearings::View();
        CameraClass* camera = ::ou != NULL && ::ou->player != NULL
            ? ::ou->player->getCamera() : NULL;
        if (camera == NULL || !camera->isInitialised()) return false;
        // Native getCenter returns the same Node position teleport receives:
        // absolute world coordinates, not the derived render-space eye position.
        // Do not add the floating origin a second time.
        const Ogre::Vector3 centre = camera->getCenter();
        if (!_finite(centre.x) || !_finite(centre.y) || !_finite(centre.z)) return false;
        view.x = centre.x;
        view.y = centre.y;
        view.z = centre.z;
        view.floor = ::ou->player->getCurrentFloor();
        const Ogre::Vector3 facing = camera->getFacingDirection();
        if (!_finite(facing.x) || !_finite(facing.z)) return false;
        const float length = std::sqrt(facing.x * facing.x + facing.z * facing.z);
        if (!_finite(length) || length < 0.001f) return false;
        view.facingX = facing.x / length;
        view.facingZ = facing.z / length;
        view.facingKnown = true;
        return true;
    }

    bool Follows(Character* character)
    {
        CameraClass* camera = ::ou != NULL && ::ou->player != NULL
            ? ::ou->player->getCamera() : NULL;
        if (camera == NULL || character == NULL || !character->isValid()) return false;
        const hand& followed = camera->getFollowObject();
        return followed.isValid() && followed.canCastToRootObject() &&
            followed.getRootObject() == character;
    }

    std::string Identity()
    {
        CameraClass* camera = ::ou != NULL && ::ou->player != NULL
            ? ::ou->player->getCamera() : NULL;
        if (camera == NULL) return std::string();
        const hand& followed = camera->getFollowObject();
        return followed.isValid() ? followed.toString() : std::string("free");
    }

    void Tick(bool available)
    {
        static bool known = false;
        static std::string previous;
        try
        {
            Bearings::View view;
            if (!available || !Read(view)) { known = false; previous.clear(); return; }
            const hand& followed = ::ou->player->getCamera()->getFollowObject();
            RootObject* object = followed.isValid() && followed.canCastToRootObject()
                ? followed.getRootObject() : NULL;
            const std::string identity = object != NULL ? followed.toString() : std::string();
            if (!known || previous != identity)
            {
                const std::string line = object != NULL
                    ? L10n::Format("camera.following", object->getName())
                    : L10n::T("camera.free");
                Log::Write("Listener: " + line + "; centre " + Text::Decimal(view.x, 3) +
                    "," + Text::Decimal(view.y, 3) + "," + Text::Decimal(view.z, 3) +
                    "; floor " + Text::Signed(view.floor) + ".");
                if (known) Speech::Say(line, Speech::Queued, "camera-follow");
            }
            previous = identity;
            known = true;
        }
        catch (...) { known = false; previous.clear(); }
    }
}
