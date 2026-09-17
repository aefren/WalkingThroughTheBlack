// Walking Through the Black - GPL-3.0-or-later
#define WTTB_GAME_CHARACTER_ACTION
#include "Game.h"
#include "TaskText.h"
#include "Text.h"

namespace TaskText
{
    bool MoveLocation(const Tasker* order, const std::string& subject,
                      Ogre::Vector3& point)
    {
        if (order == NULL || order->getTaskData() == NULL ||
            order->key() != MOVE_CUS_ORDERED || order->subject.toString() != subject)
            return false;
        point = order->getLocation();
        return true;
    }

    std::string Read(const Tasker* order, int task, const std::string& subject)
    {
        // Do not dereference TaskData fields. With v100 the SDK places its
        // description at +0x128, but Steam 1.0.65 stores it at +0x138.
        // The native getters own that layout and return the game's wording.
        if (order == NULL || order->getTaskData() == NULL ||
            order->key() != task || order->subject.toString() != subject)
            return std::string();
        return Text::Clean(order->getDescription());
    }
}
