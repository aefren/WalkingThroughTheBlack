// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#pragma once
#include "MarkerAudio.h"
#include <map>
#include <vector>

namespace RadarFloors
{
    // Call after refreshing the native floor of existing members. Splitting a
    // cached group keeps its pending round, ready time and (for combat) last
    // pulse. Moving upstairs must neither replay an exhausted manual scan nor
    // lose an unplayed member. The next normal scan rebuilds the distance cover.
    template<class Group>
    bool SplitChanged(std::vector<Group>& groups, unsigned& nextVoice, MarkerAudio::Owner owner)
    {
        bool changed = false;
        for (size_t i = 0; i < groups.size(); ++i)
            for (size_t j = 0; j < groups[i].members.size(); ++j)
                if (groups[i].members[j].floor != groups[i].floor) changed = true;
        if (!changed) return false;

        std::vector<Group> next;
        std::vector<unsigned> stop;
        for (size_t i = 0; i < groups.size(); ++i)
        {
            const Group& old = groups[i];
            bool split = false;
            for (size_t j = 0; j < old.members.size(); ++j)
                if (old.members[j].floor != old.floor) split = true;
            if (!split) { next.push_back(old); continue; }
            std::map<int, Group> floors;
            for (size_t j = 0; j < old.members.size(); ++j)
            {
                const int floor = old.members[j].floor;
                typename std::map<int, Group>::iterator it = floors.find(floor);
                if (it == floors.end())
                {
                    Group part = old;
                    part.members.clear();
                    part.floor = floor;
                    part.centre = old.members[j].id;
                    part.sound = 0;
                    part.voice = floors.empty() ? old.voice : nextVoice++;
                    it = floors.insert(std::make_pair(floor, part)).first;
                }
                it->second.members.push_back(old.members[j]);
            }
            for (typename std::map<int, Group>::const_iterator it = floors.begin(); it != floors.end(); ++it)
                next.push_back(it->second);
            stop.push_back(old.voice);
        }
        for (size_t i = 0; i < stop.size(); ++i) MarkerAudio::Stop(stop[i], owner);
        groups.swap(next);
        return true;
    }
}
