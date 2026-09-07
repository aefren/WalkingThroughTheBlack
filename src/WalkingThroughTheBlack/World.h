// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once

#include <string>
#include <vector>

class RootObject;
class Character;

// Which of the things Kenshi files as a BUILDING are worth telling a player
// about.
//
// This judgement was the hardest-won part of Phase 2.2 and it now has two
// callers -- the nearby-object list and the world explorer -- so it lives on
// its own. Two copies of it would drift, and the drift would be invisible: the
// list would offer a door the cursor said was not there, or the other way
// round, and nothing the player can hear would say which of the two was wrong.
namespace World
{
    // Copied geometry only. A staircase is a building part, not a RootObject
    // or a verified movement destination. Bounds never establish ray focus.
    struct Staircase
    {
        std::string name;
        float x, y, z;
        float halfX, halfY, halfZ;
        int partFloor;
        bool visible;
    };
    void FindStaircases(float x, float y, float z, float radius,
                        Character* selected, std::vector<Staircase>& out,
                        bool audit, bool& partial);
    void NearestStairPoint(const Staircase& stairs, float x, float y, float z,
                          float& nearX, float& nearY, float& nearZ);

    // Names only the object itself, never a house's door when aiming at its wall.
    // Door state is read on demand; no game pointer is retained.
    std::string DescribeObject(RootObject* object);

    // Does `text` contain any fragment of a comma-separated list, ignoring case
    // and surrounding blanks? The lists it serves live in the settings file, so
    // a player can add a word without waiting for a build.
    bool MatchesList(const std::string& text, const std::string& list);

    // Whether this building is an ore deposit rather than something built.
    //
    // Kenshi files a copper node exactly as it files a workbench, and no flag
    // separates them: a deposit answers yes to getUseableStuff for the same
    // reason a bench does, because a character goes and works at it. What it
    // does have is a name, so that is what gets asked -- and because a name is
    // language-shaped, the fragments to look for are a setting.
    bool IsResource(const std::string& name);

    // Whether the player has any business with this building.
    //
    // Kenshi files a carpet, a ceiling lamp, a wall shelf and a hanging sign as
    // BUILDING objects, exactly as it files a door, a bed, a shop counter and a
    // furnace. Nothing in the type says which is which, so the building itself
    // has to be asked, and the game does know: getUseableStuff, isDoor,
    // hasInterior, isAShop. Signs are thrown out even when something else says
    // yes, because a sign is the one building whose entire purpose is to be
    // read by somebody who can see it.
    //
    // `why` collects the reasons for the log. This judgement is ours, not the
    // game's, and it is the kind that can only be checked by ear: the log is
    // how what it decided becomes something anybody can read afterwards.
    bool IsInteractableBuilding(RootObject* object, std::string& why);
}
