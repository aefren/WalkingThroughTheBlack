// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Descriptions.h"
#include "Game.h"
#include "L10n.h"
#include "Log.h"
#include "Text.h"

namespace Descriptions
{
    std::string Read(RootObject* object)
    {
        if (object == NULL || !object->isValid()) return std::string();
        std::string text;
        std::string description;
        const GameData* data = object->getGameData();
        if (data != NULL)
        {
            const auto found = data->sdata.find("description");
            if (found != data->sdata.end()) description = Text::Clean(found->second);
        }
        std::string introduction;
        Item* item = object->typeIsAnItem() ? object->getHandle().getItem() : NULL;
        if (item != NULL)
        {
            // Same virtual tooltip builders for an item on the ground or in
            // a backpack. Kenshi fills the vector; Ogre owns its allocation.
            for (int panel = 1; panel <= 2; ++panel)
            {
                Ogre::vector<StringPair>::type lines;
                if (panel == 1) item->getTooltipData1(lines);
                else item->getTooltipData2(lines);
                for (size_t i = 0; i < lines.size(); ++i)
                {
                    std::string label = Text::Clean(lines[i].s1);
                    std::string value = Text::Clean(lines[i].s2);
                    // Identify the authored paragraph by its data, not by
                    // being the last line or by its length. Speak the native
                    // tooltip's copy first and keep all other fields in order.
                    if (!description.empty() && label == description)
                    {
                        introduction = label;
                        label.clear();
                    }
                    if (!description.empty() && value == description)
                    {
                        introduction = value;
                        value.clear();
                    }
                    const std::string piece = label.empty() ? value :
                        (value.empty() ? label : L10n::Format("pack.join", label, value));
                    if (!piece.empty()) text = text.empty() ? piece :
                        L10n::Format("pack.append", text, piece);
                }
            }
            if (!introduction.empty()) text = text.empty() ? introduction :
                L10n::Format("pack.append", introduction, text);
            Log::Write("Descriptions: authored paragraph " +
                std::string(introduction.empty() ? "not found in tooltip." : "moved to the beginning."));
        }
        if (text.empty())
        {
            // World objects have no item tooltip builder. Read only their
            // own FCS description, without creating a missing map entry or
            // substituting a race/faction biography for a person's description.
            if (data != NULL)
            {
                const auto found = data->sdata.find("description");
                if (found != data->sdata.end()) text = found->second;
                Log::Write("Descriptions: FCS " + data->stringID +
                           (found != data->sdata.end() ? " has description." :
                                                      " has no description field."));
            }
        }
        Log::Write("Descriptions: " + object->getName() + ": " +
                   (text.empty() ? std::string("(none)") : text));
        return text;
    }
}
