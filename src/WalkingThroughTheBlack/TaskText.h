// Walking Through the Black - GPL-3.0-or-later
#pragma once
#include <string>
class Tasker;
namespace TaskText
{
    std::string Read(const Tasker* order, int task, const std::string& subject);
}
