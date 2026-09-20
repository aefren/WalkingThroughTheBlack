// Walking Through the Black - GPL-3.0-or-later
#pragma once
#include "ContextGui.h"
class hand;
namespace ContextAccess
{
    void Install();
    bool Open(const hand& target, std::vector<ContextGui::Row>& rows);
    bool Valid();
    bool Focus(const ContextGui::Row& row);
    int Hovered(const std::vector<ContextGui::Row>& rows);
    bool Activate(const ContextGui::Row& row, bool shifted = false);
    void Close();
    void BeginLoad();
    void EndLoad();
}
