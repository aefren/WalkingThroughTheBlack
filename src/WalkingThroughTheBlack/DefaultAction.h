// Walking Through the Black - GPL-3.0-or-later
#pragma once
#include <string>
class hand;
namespace DefaultAction
{
    void Install();
    bool Request(const hand& target, const std::string& name, bool shifted = false,
                 bool stealing = false);
    void BeginLoad();
    void EndLoad();
}
