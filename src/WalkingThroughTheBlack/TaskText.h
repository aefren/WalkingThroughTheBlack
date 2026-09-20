// Walking Through the Black - GPL-3.0-or-later
#pragma once
#include <string>
class Tasker;
namespace Ogre { class Vector3; }
namespace TaskText
{
    bool Inspect(const Tasker* order, int& task, std::string& subject,
                 Ogre::Vector3& point, std::string& label, std::string& subjectName);
    std::string Read(const Tasker* order, int task, const std::string& subject);
    bool MoveLocation(const Tasker* order, const std::string& subject,
                      Ogre::Vector3& point);
}
