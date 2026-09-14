// Walking Through the Black - GPL-3.0-or-later
#pragma once
#include <string>
#include <vector>
class ContextMenuGUI;
namespace MyGUI { class Widget; }

namespace ContextGui
{
    struct Row
    {
        int panel;
        int task;
        std::string target;
        std::string owner;
        std::string widget;
        std::string label;
        bool enabled;
        Row() : panel(0), task(0), enabled(false) { }
    };
    MyGUI::Widget* Root(ContextMenuGUI* menu);
    std::string Target(ContextMenuGUI* menu);
    void Read(ContextMenuGUI* menu, int panel, std::vector<Row>& rows);
    bool Focus(ContextMenuGUI* menu, const Row& row);
    bool Hovered(ContextMenuGUI* menu, const Row& row);
    bool Activate(ContextMenuGUI* menu, const Row& row);
}
