// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#include "DefaultAction.h"
#include "Game.h"
#include "Cursor.h"
#include "L10n.h"
#include "Log.h"
#include "Loot.h"
#include "Navigation.h"
#include "Speech.h"
#include "Text.h"
#include "TaskText.h"
#include <vector>
#include <algorithm>
#include <float.h>

namespace
{
    bool g_ready = false;
    unsigned g_loading = 0, g_generation = 0;
    void (*g_addOrder)(Character*, Building*, TaskType, RootObject*, bool, bool,
                       const Ogre::Vector3&) = NULL;

    PlayerInterface* Player() { return ::ou != NULL ? ::ou->player : NULL; }

    // Only this UI call lends the release edge. Native callbacks also read the
    // live modifier flags: Shift creates jobs, while Alt/highlight requests
    // the same theft action as Alt+right-click in Kenshi.
    struct Release
    {
        PlayerInterface* player;
        InputHandler* input;
        bool leftUp, leftDown, rightUp, rightDown, shift, ctrl, alt, highlight, right;
        bool restored;
        Release(PlayerInterface* p, bool shifted, bool stealing) : player(p), input(::key),
            leftUp(p->mLeftUp), leftDown(p->mLeftDown), rightUp(p->mRightUp),
            rightDown(p->mRightDown), shift(input->shift), ctrl(input->ctrl),
            alt(input->alt), highlight(input->highlight), right(input->mRight), restored(false)
        {
            p->mLeftUp = p->mLeftDown = p->mRightDown = false;
            p->mRightUp = true;
            input->shift = shifted;
            input->ctrl = input->mRight = false;
            input->alt = input->highlight = stealing;
        }
        void Restore()
        {
            if (restored) return;
            restored = true;
            if (input == ::key)
            {
                input->shift = shift; input->ctrl = ctrl; input->alt = alt;
                input->highlight = highlight; input->mRight = right;
            }
            if (player == Player())
            {
                player->mLeftUp = leftUp; player->mLeftDown = leftDown;
                player->mRightUp = rightUp; player->mRightDown = rightDown;
            }
        }
        ~Release() { Restore(); }
    private:
        Release(const Release&);
        Release& operator=(const Release&);
    };

    struct Order
    {
        hand actor, subject;
        TaskType task;
        Ogre::Vector3 point;
        std::string label, subjectName;
    };
    struct Capture
    {
        PlayerInterface* player;
        unsigned generation;
        Release* release;
        std::vector<std::string> selected;
        std::vector<Order> orders;
        explicit Capture(PlayerInterface* p) : player(p), generation(g_generation), release(NULL) {}
    };

    struct Job
    {
        const Tasker* token;
        TaskType task;
        std::string subject, label, subjectName;
        Ogre::Vector3 point;
    };
    typedef std::vector<Job> Jobs;
    struct ActorJobs
    {
        hand actor;
        Jobs jobs;
    };
    typedef std::vector<ActorJobs> JobSnapshot;

    bool SameJob(const Job& a, const Job& b)
    {
        return a.token == b.token && a.task == b.task && a.subject == b.subject &&
            a.point.x == b.point.x && a.point.y == b.point.y && a.point.z == b.point.z;
    }

    bool ReadJobs(const ogre_unordered_set<hand>::type& selection, JobSnapshot& snapshot)
    {
        try
        {
            snapshot.clear();
            for (ogre_unordered_set<hand>::type::const_iterator it = selection.begin();
                 it != selection.end(); ++it)
            {
                Character* actor = it->isValid() ? it->getCharacter() : NULL;
                if (actor == NULL || !actor->isPlayerCharacter()) return false;
                const int count = actor->getPermajobCount();
                if (count < 0 || count > 10000) return false;
                ActorJobs owner;
                owner.actor = *it;
                for (int i = 0; i < count; ++i)
                {
                    const Tasker* task = actor->getPermajobData(i);
                    Job job;
                    job.token = task;
                    int taskKey = 0;
                    if (!TaskText::Inspect(task, taskKey, job.subject, job.point,
                                           job.label, job.subjectName)) return false;
                    job.task = static_cast<TaskType>(taskKey);
                    owner.jobs.push_back(job);
                }
                snapshot.push_back(owner);
            }
            return true;
        }
        catch (...) { snapshot.clear(); return false; }
    }

    bool AddedJobs(const JobSnapshot& before, const JobSnapshot& after, Jobs& added)
    {
        added.clear();
        if (before.size() != after.size()) return false;
        for (size_t i = 0; i < before.size(); ++i)
        {
            if (before[i].actor.toString() != after[i].actor.toString()) return false;
            for (size_t j = 0; j < after[i].jobs.size(); ++j)
            {
                bool present = false;
                for (size_t k = 0; k < before[i].jobs.size(); ++k)
                    if (SameJob(after[i].jobs[j], before[i].jobs[k])) { present = true; break; }
                if (!present) added.push_back(after[i].jobs[j]);
            }
        }
        return true;
    }
    // AI can issue orders on other threads. Never inspect their objects or
    // associate them with a keyboard request on the UI thread.
    __declspec(thread) Capture* g_capture = NULL;
    struct Scope
    {
        explicit Scope(Capture& capture) { g_capture = &capture; }
        ~Scope() { g_capture = NULL; }
    private:
        Scope(const Scope&);
        Scope& operator=(const Scope&);
    };

    void AddOrderHook(Character* actor, Building* indoors, TaskType task,
                      RootObject* subject, bool shift, bool clear, const Ogre::Vector3& point)
    {
        Capture* observed = NULL;
        size_t index = 0;
        try
        {
            Capture* capture = g_capture;
            if (capture != NULL && capture->generation == g_generation && g_loading == 0 &&
                capture->player == Player() && actor != NULL)
            {
                const std::string identity = actor->getHandle().toString();
                // Native code may redirect a carried selection to its own
                // carrier. Observe that recipient without changing selection.
                if (actor->isPlayerCharacter())
                {
                    Order order;
                    order.actor = actor->getHandle();
                    order.subject = subject != NULL ? subject->getHandle() : hand();
                    order.task = task; order.point = point;
                    order.subjectName = subject != NULL ? subject->getName() : std::string();
                    observed = capture;
                    index = capture->orders.size();
                    capture->orders.push_back(order);
                    Log::Write("Default: native order requested, actor " + identity +
                        ", task " + Text::Signed(task) + ", subject " + order.subject.toString() +
                        ", shift " + Text::Number(shift ? 1 : 0) +
                        ", clear " + Text::Number(clear ? 1 : 0) + ".");
                }
            }
        }
        catch (...) { Log::Write("Default: order observation failed."); }
        // Observe only. Preserve every argument and call the original once,
        // including its validation, recipient choice and native error messages.
        g_addOrder(actor, indoors, task, subject, shift, clear, point);
        try
        {
            if (observed == NULL || observed != g_capture ||
                observed->generation != g_generation || g_loading != 0 ||
                observed->player != Player() || index >= observed->orders.size()) return;
            Order& order = observed->orders[index];
            Character* recipient = order.actor.isValid() ? order.actor.getCharacter() : NULL;
            OrdersReceiver* receiver = recipient != NULL ? recipient->getOrdersReciever() : NULL;
            if (receiver == NULL) return;
            const std::string identity = order.subject.toString();
            const std::deque<Tasker*>& pending = receiver->orders.list;
            for (std::deque<Tasker*>::const_iterator it = pending.begin(); it != pending.end(); ++it)
            {
                order.label = TaskText::Read(*it, order.task, identity);
                if (!order.label.empty()) break;
            }
            if (order.label.empty())
            {
                const TaskMatch& goal = receiver->getCurrentGoal();
                AITaskSytem* tasks = dynamic_cast<AITaskSytem*>(receiver);
                if (tasks != NULL && goal.getTaskData() != NULL && goal.key() == order.task &&
                    goal.subject.toString() == identity)
                    order.label = Text::Clean(tasks->getCurrentGoalString());
            }
            Log::Write("Default: native task label " + Text::Signed(order.task) + ": " + order.label + ".");
        }
        catch (...) { Log::Write("Default: native task label unavailable."); }
    }

    bool Ready()
    {
        return g_ready && g_loading == 0 && Player() != NULL && ::key != NULL &&
            ::gui != NULL && ::gui->mainbar != NULL && ::gui->mainbar->mMainWidget != NULL &&
            ::gui->mainbar->mMainWidget->getVisible() &&
            ::gui->mainbar->mMainWidget->getInheritedVisible() &&
            !::gui->isLoading() && !::gui->hasModalMessage() && !Cursor::OwnsGameplay() &&
            !Player()->isLevelEditMode() && !Player()->isObjectPlacementMode();
    }

    bool SameWorld(const Capture& capture)
    {
        return capture.generation == g_generation && g_loading == 0 && capture.player == Player();
    }
}

namespace DefaultAction
{
    void Install()
    {
        if (g_ready) return;
        g_ready = KenshiLib::AddHook(KenshiLib::GetRealAddress(&Character::addOrder),
                                    AddOrderHook, &g_addOrder) == KenshiLib::SUCCESS;
        Log::Write(g_ready ? "Default: native order observer hooked." :
            "Default: native order observer unavailable.");
    }

    bool Request(const hand& requestedTarget, const std::string& requestedName,
                 bool shifted, bool stealing)
    {
        // Native callbacks can rebuild the originating sonar list.
        const hand target = requestedTarget;
        const std::string name = requestedName;
        try
        {
            if (g_capture != NULL) return false;
            if (!Ready() || !target.isValid())
            {
                Speech::Say(L10n::Format("default.unavailable", name), Speech::Queued, "default-action");
                return false;
            }
            PlayerInterface* player = Player();
            Character* actor = player->selectedCharacter.getCharacter();
            RootObject* object = target.getRootObject();
            if (actor == NULL || !actor->isPlayerCharacter() || object == NULL || !object->isValid())
                return false;
            const hand selected = player->selectedCharacter;
            Capture capture(player);
            const ogre_unordered_set<hand>::type& selection = player->selectedCharacters;
            for (ogre_unordered_set<hand>::type::const_iterator it = selection.begin();
                 it != selection.end(); ++it)
            {
                Character* member = it->isValid() ? it->getCharacter() : NULL;
                if (member == NULL || !member->isPlayerCharacter()) return false;
                capture.selected.push_back(it->toString());
            }
            if (capture.selected.empty()) return false;
            JobSnapshot jobsBefore;
            const bool observingJobs = shifted && ReadJobs(selection, jobsBefore);
            if (shifted && !observingJobs)
                Log::Write("Default: permanent job snapshot unavailable before native release.");
            const itemType type = object->getDataType();
            Log::Write("Default: right release for " + name + " " + target.toString() +
                ", type " + Text::Signed(type) + ", item " + Text::Number(object->typeIsAnItem() ? 1 : 0) +
                ", selected " + Text::Number(capture.selected.size()) +
                ", shift " + Text::Number(shifted ? 1 : 0) +
                ", steal " + Text::Number(stealing ? 1 : 0) + ".");
            {
                Release release(player, shifted, stealing);
                capture.release = &release;
                Scope scope(capture);
                // These are mouseScan's hit-target callbacks (Steam 1.0.65).
                // They decide the task at dispatch time, including occupied
                // furniture, doors, theft, stealth, wounds and relationships.
                Character* character = target.getCharacter();
                if (character != NULL) player->characterSelected(character);
                else if (object->typeIsAnItem()) player->itemSelected(static_cast<Item*>(object));
                else
                {
                    bool handled = false;
                    if (type == BUILDING)
                        handled = player->buildingSelected(static_cast<Building*>(object),
                                                           object->getPosition(), false);
                    if (!SameWorld(capture)) return false;
                    // Characters/items are always handled by mouseScan, even
                    // when they issue no task. Only a non-interactive building
                    // or a world landmark falls back to movement.
                    if (!handled && capture.orders.empty())
                    {
                        object = target.isValid() ? target.getRootObject() : NULL;
                        actor = selected.isValid() ? selected.getCharacter() : NULL;
                        if (object == NULL || actor == NULL) return false;
                        const Ogre::Vector3 point = object->getPositionForWaypoint(actor->getPosition());
                        if (!_finite(point.x) || !_finite(point.y) || !_finite(point.z)) return false;
                        player->playerMove(point, Navigation::IndoorsFor(actor, object, point));
                    }
                }
            }
            if (!SameWorld(capture)) return false;
            Jobs addedJobs;
            JobSnapshot jobsAfter;
            bool jobsCompared = false;
            if (observingJobs)
            {
                jobsCompared = ReadJobs(selection, jobsAfter) &&
                    AddedJobs(jobsBefore, jobsAfter, addedJobs);
                if (!jobsCompared)
                    Log::Write("Default: permanent job snapshot unavailable after native release.");
                else
                    Log::Write("Default: permanent jobs added " + Text::Number(addedJobs.size()) + ".");
            }
            if (capture.orders.empty() && addedJobs.empty())
            {
                Log::Write("Default: no order issued for " + target.toString() + ".");
                Speech::Say(L10n::Format("default.no_order", name), Speech::Queued, "default-action");
                return false;
            }
            Navigation::Reset();
            for (size_t i = 0; i < capture.orders.size(); ++i)
            {
                const Order& order = capture.orders[i];
                if ((order.task == LOOT_TARGET || order.task == LOOT_CONTAINER) && order.subject.isValid())
                    Loot::ObserveNativeOrder(order.actor, order.subject);
                if (order.task == MOVE_CUS_ORDERED && !order.subject.isValid() &&
                    order.actor.toString() == selected.toString() && order.actor.isValid())
                    Navigation::TrackNativeMove(order.actor.getCharacter(), order.point, name);
            }
            std::vector<std::string> announcements;
            for (size_t i = 0; i < addedJobs.size(); ++i)
            {
                const Job& job = addedJobs[i];
                const std::string label = job.label.empty() ?
                    L10n::Format("default.unnamed", Text::Signed(job.task)) : job.label;
                const std::string text = L10n::Format("default.job_added", label,
                    job.subjectName.empty() ? name : job.subjectName);
                if (std::find(announcements.begin(), announcements.end(), text) == announcements.end())
                {
                    announcements.push_back(text);
                    Speech::Say(text, Speech::Queued, "default-action");
                }
            }
            for (size_t i = 0; i < capture.orders.size(); ++i)
            {
                const Order& order = capture.orders[i];
                const std::string label = order.label.empty() ?
                    L10n::Format("default.unnamed", Text::Signed(order.task)) : order.label;
                const std::string text = L10n::Format("default.requested", label,
                    order.subjectName.empty() ? name : order.subjectName);
                if (std::find(announcements.begin(), announcements.end(), text) == announcements.end())
                {
                    announcements.push_back(text);
                    Speech::Say(text, Speech::Queued, "default-action");
                }
            }
            return true;
        }
        catch (...) { Log::Write("Default: native click callback threw; request not repeated."); }
        Speech::Say(L10n::Format("default.unavailable", name), Speech::Queued, "default-action");
        return false;
    }

    void BeginLoad()
    {
        if (g_capture != NULL && g_capture->release != NULL) g_capture->release->Restore();
        ++g_generation;
        ++g_loading;
        Loot::Reset(); // Handles may be reconstructed with identical values by a loaded save.
    }
    void EndLoad() { if (g_loading != 0) --g_loading; }
}
