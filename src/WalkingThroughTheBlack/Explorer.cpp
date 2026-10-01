// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Explorer.h"
#include "RegionMap.h"
#include "RegionMenu.h"
#include "ExplorerFeedback.h"
#include "Bearings.h"
#include "Config.h"
#include "Descriptions.h"
#include "Game.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "Navigation.h"
#include "Listener.h"
#include "Speech.h"
#include "TargetInfo.h"
#include "Sonar.h"
#include "Markers.h"
#include "SonarCategories.h"
#include "SonarSettings.h"
#include "Text.h"
#include "World.h"

#pragma warning(push)
#pragma warning(disable: 4099)
#include <kenshi/util/UtilityT.h>
#pragma warning(pop)

#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace
{
    using namespace ExplorerFeedback;
    // The cursor itself: three world coordinates and a floor. Not an
    // Ogre::Vector3, and that is the same link-time reason the sonar records in
    // its own file -- a Vector3 that is default-built and then assigned does
    // not link against these import libraries. Three floats can be assigned all
    // day, and the game is handed a Vector3 built from them at the moment it
    // needs one.
    bool g_hasCursor = false;
    float g_x = 0.0f;
    float g_y = 0.0f;
    float g_z = 0.0f;
    int g_floor = 0;

    // Frames still to wait before asking the game what its pointer is over. The
    // answer is worked out on Kenshi's own mouse path, which does not run
    // inside our hook, so the question is worth asking a frame late.
    // Only an explicit world key schedules this work.
    unsigned g_reportPending = 0;

    // Extra frames granted to a stalled ray before the explorer gives up and
    // says it cannot tell, rather than a clean answer it does not have. Reset
    // whenever a fresh announcement is scheduled.
    unsigned g_reportRetries = 0;
    bool g_pointerLogged = false;
    bool g_stairAuditPending = false;
    bool g_projectionValid = false;
    bool g_projectionOutside = false;
    float g_pointerX = 0.0f;
    float g_pointerY = 0.0f;
    std::string g_projectionFailure;
    bool g_pendingAnnouncement = false;
    std::string g_pendingPrefix;

    // The settlement and the region the last reading spoke, so the next one can
    // stay quiet about them.
    //
    // These are the one pair of facts the explorer knows that almost never
    // change between two presses of an arrow: a step is a metre and a town is
    // hundreds across, so a cursor sweeping a room would say the same two
    // clauses on every line for as long as the player kept moving. That is the
    // failure Bearings::Floor already names -- a word repeated on every reading
    // stops being heard -- and it would cost the tail of every line, which is
    // where the bearing lives.
    //
    // Saying them only when they change turns the same data into the opposite
    // thing. Silence means "still where you were", and a spoken region means a
    // border was just crossed, which is a fact a blind player has had no way of
    // learning at all. explorer_repeat_location turns the thrift off.
    std::string g_saidTown;
    std::string g_saidRegion;
    std::string g_saidBiome;

    // What the last reading ESTABLISHED, which is a different thing from what
    // it said out loud, and has to be kept separately from it: the thrift above
    // is about words, and the location key needs the facts.
    //
    // The town is held as its name and not as the object that vouched for it.
    // A RootObject* kept across frames is a pointer into a world that goes on
    // living -- the sonar keeps handles rather than pointers for exactly this
    // reason, and out here there is no IUnlinkWidget to hear about a death.
    // `g_townKnown` is whether the town was determinable at all this reading,
    // which is not the same as there being no town here: open country really
    // does belong to no settlement, and only the difference between those two
    // makes leaving one announceable.
    std::string g_townHere;
    bool g_townKnown = false;

    // Say the location on the next reading whatever it is, changed or not.
    // Set on first use and by the repeat key, both of which are
    // requests for the whole answer rather than for what is new in it.
    bool g_sayLocation = false;
    std::vector<std::string> g_viewSpeech;
    size_t g_viewNext = 0;
    std::string g_viewAudit;
    bool g_explainFocusIssue = false;
    bool g_locationTapArmed = false;
    bool g_locationDoubleTap = false;
    DWORD g_locationTapAt = 0;

    void CancelViewSpeech()
    {
        g_viewSpeech.clear();
        g_viewNext = 0;
    }

    void SpeakNextSector()
    {
        if (g_viewNext >= g_viewSpeech.size()) return;
        const Speech::Channel channel = g_viewNext == 0
            ? Speech::Interrupt : Speech::Queued;
        Speech::Say(g_viewSpeech[g_viewNext++], channel, "explorer-view-sector");
        if (g_viewNext == g_viewSpeech.size()) CancelViewSpeech();
    }

    struct ViewGroup
    {
        unsigned count;
        // Only names and numbers survive the query; never game pointers.
        // Native names are grouped exactly, without inventing English plurals.
        std::map<std::string, unsigned> names;
        ViewGroup() : count(0) {}
        void Add(const std::string& name, bool detailed)
        {
            ++count;
            if (detailed) ++names[name.empty() ? L10n::T("sonar.unnamed") : name];
        }
    };

    struct ViewSector
    {
        ViewGroup categories[SonarCategories::FilterCount];
        ViewGroup towns;
    };

    Character* SelectedCharacter()
    {
        if (::ou == NULL || ::ou->player == NULL)
        {
            return NULL;
        }
        return ::ou->player->selectedCharacter.getCharacter();
    }

    // The cursor as the game wants it.
    //
    // It cannot be built: Ogre::Vector3 is declared dllimport in these headers,
    // OgreMain is not among the libraries this plugin links, and so even its
    // inline three-float constructor is an unresolved external. What does work
    // is borrowing one the game hands back and overwriting its three fields --
    // which is the same constraint the sonar met from the other side when it
    // found that a default-built Vector3 does not link either.
    Ogre::Vector3 Cursor()
    {
        Ogre::Vector3 point = ::ou->getCameraPos();
        point.x = g_x;
        point.y = g_y;
        point.z = g_z;
        return point;
    }

    void FocusCamera()
    {
        if (::ou == NULL || ::ou->player == NULL)
        {
            return;
        }
        ::ou->player->setCurrentFloor(g_floor);
        ::ou->player->stopTrackCharacter();
        CameraClass* camera = ::ou->player->getCamera();
        if (camera != NULL)
        {
            // PlayerInterface::focusCamera only gives the camera a destination;
            // its easing update does not advance while the player has the
            // world paused. teleport moves the camera centre immediately and
            // preserves the current orientation and zoom.
            camera->teleport(Cursor());
        }
    }

    float RowTimesPoint(const Ogre::Matrix4& matrix, size_t row,
                        float x, float y, float z, float w)
    {
        // Matrix4 is sixteen consecutive Ogre::Real values. Its inline
        // operator[] nevertheless becomes a dllimport with this SDK and would
        // require linking OgreMain, which the plugin deliberately does not do.
        // Reading the documented row-major storage directly keeps projection
        // on the same side of that ABI boundary as the rest of the explorer.
        const float* values = reinterpret_cast<const float*>(&matrix);
        const size_t first = row * 4;
        return values[first] * x + values[first + 1] * y +
               values[first + 2] * z + values[first + 3] * w;
    }

    // Projects the real three-dimensional cursor through Ogre's current view
    // and projection matrices. Even with an immediate camera move, terrain
    // height and perspective mean that "the cursor is the centre" is not a
    // safe substitute for this calculation.
    std::string Scaled(float value)
    {
        if (_finite(value) == 0)
        {
            return std::string("non-finite");
        }
        return Text::Signed(static_cast<long long>(value * 1000.0f));
    }

    bool ProjectPoint(const Ogre::Vector3& worldPoint,
                      float screenWidth, float screenHeight,
                      float& pixelX, float& pixelY, std::string& failure,
                      bool* outsideView = NULL)
    {
        if (outsideView != NULL) *outsideView = false;
        if (::ou == NULL || ::ou->player == NULL ||
            screenWidth <= 0.0f || screenHeight <= 0.0f)
        {
            failure = "the player or screen size is unavailable";
            return false;
        }
        CameraClass* camera = ::ou->player->getCamera();
        if (camera == NULL || camera->camera == NULL)
        {
            failure = "the Ogre camera is unavailable";
            return false;
        }

        Ogre::Vector3 point = worldPoint;
        if (::au != NULL && ::au->render != NULL)
        {
            // Kenshi keeps gameplay positions in its absolute world but moves
            // Ogre's scene around a floating origin to retain precision. The
            // camera matrices consume the latter. Passing an absolute point
            // here put even the character about 25 screen widths away.
            const Ogre::Vector3 origin = ::au->render->getSceneRelativeOrigin();
            point.x -= origin.x;
            point.y -= origin.y;
            point.z -= origin.z;
        }
        const Ogre::Matrix4& view = camera->camera->getViewMatrix();
        const float viewX = RowTimesPoint(view, 0, point.x, point.y, point.z, 1.0f);
        const float viewY = RowTimesPoint(view, 1, point.x, point.y, point.z, 1.0f);
        const float viewZ = RowTimesPoint(view, 2, point.x, point.y, point.z, 1.0f);
        const float viewW = RowTimesPoint(view, 3, point.x, point.y, point.z, 1.0f);

        const Ogre::Matrix4& projection = camera->camera->getProjectionMatrix();
        const float clipX =
            RowTimesPoint(projection, 0, viewX, viewY, viewZ, viewW);
        const float clipY =
            RowTimesPoint(projection, 1, viewX, viewY, viewZ, viewW);
        const float clipW =
            RowTimesPoint(projection, 3, viewX, viewY, viewZ, viewW);
        if (_finite(clipX) == 0 || _finite(clipY) == 0 ||
            _finite(clipW) == 0 || clipW <= 0.0001f)
        {
            if (outsideView != NULL && _finite(clipX) != 0 &&
                _finite(clipY) != 0 && _finite(clipW) != 0 && clipW < 0.0f)
                *outsideView = true;
            failure =
                "invalid clip coordinates x=" + Scaled(clipX) +
                " y=" + Scaled(clipY) + " w=" + Scaled(clipW) +
                " (thousandths)";
            return false;
        }

        const float ndcX = clipX / clipW;
        const float ndcY = clipY / clipW;
        if (_finite(ndcX) == 0 || _finite(ndcY) == 0 ||
            ndcX < -1.0f || ndcX > 1.0f ||
            ndcY < -1.0f || ndcY > 1.0f)
        {
            if (outsideView != NULL && _finite(ndcX) != 0 && _finite(ndcY) != 0)
                *outsideView = true;
            failure =
                "the projected point is outside the viewport, NDC x=" +
                Scaled(ndcX) + " y=" + Scaled(ndcY) +
                " w=" + Scaled(clipW) + " (thousandths)";
            return false;
        }

        const float normalX = (ndcX + 1.0f) * 0.5f;
        const float normalY = (1.0f - ndcY) * 0.5f;
        pixelX = normalX * screenWidth;
        pixelY = normalY * screenHeight;
        return true;
    }

    // Projects the cursor to the screen, and puts Kenshi's own mouse pointer
    // there.
    //
    // The projection always runs now, because the physics ray below is aimed
    // with it and that ray is where the name of the thing under the cursor
    // comes from. Writing Kenshi's pointer is the separate, optional half: it
    // steers the physics query and is restored immediately afterwards.
    //
    // Only the pointer position is ever written. The buttons are never touched:
    // a click the player did not ask for is an order given in their name.
    //
    // Runtime measurement settled the ambiguous field names: a stationary
    // pointer at screen centre has mPos 0,0 and mPosAbs 960,540. mPos is mouse
    // motion, not a normalised position, so it must remain untouched; only the
    // absolute pixel coordinate belongs to this operation.
    struct PointerGuard
    {
        InputHandler* input;
        float x;
        float y;
        PointerGuard() : input(::key), x(0.0f), y(0.0f)
        {
            if (input != NULL) { x = input->mPosAbs.x; y = input->mPosAbs.y; }
        }
        ~PointerGuard()
        {
            if (input != NULL && input == ::key)
            {
                input->mPosAbs.x = x;
                input->mPosAbs.y = y;
            }
        }
    };

    void PointMouse()
    {
        g_projectionValid = false;
        g_projectionOutside = false;
        g_projectionFailure.clear();
        if (::key == NULL)
        {
            g_projectionFailure = "Kenshi's input handler is unavailable";
            return;
        }
        MyGUI::RenderManager* render = MyGUI::RenderManager::getInstancePtr();
        if (render == NULL)
        {
            g_projectionFailure = "MyGUI's render manager is unavailable";
            return;
        }
        const MyGUI::IntSize& size = render->getViewSize();
        float screenWidth = static_cast<float>(size.width);
        float screenHeight = static_cast<float>(size.height);
        if (::au != NULL && ::au->render != NULL)
        {
            const float rendererWidth = ::au->render->getScreenWidth();
            const float rendererHeight = ::au->render->getScreenHeight();
            if (_finite(rendererWidth) != 0 && _finite(rendererHeight) != 0 &&
                rendererWidth > 0.0f && rendererHeight > 0.0f)
            {
                screenWidth = rendererWidth;
                screenHeight = rendererHeight;
            }
        }
        if (!g_pointerLogged)
        {
            g_pointerLogged = true;
            Log::Write("Explorer: the view is " +
                       Text::Signed(size.width) + " by " +
                       Text::Signed(size.height) +
                       ", the renderer is " +
                       Text::Signed(static_cast<long long>(screenWidth)) +
                       " by " +
                       Text::Signed(static_cast<long long>(screenHeight)) +
                       ", and Kenshi's pointer was at mPos " +
                       Text::Signed(static_cast<long long>(::key->mPos.x)) +
                       "," +
                       Text::Signed(static_cast<long long>(::key->mPos.y)) +
                       " mPosAbs " +
                       Text::Signed(static_cast<long long>(::key->mPosAbs.x)) +
                       "," +
                       Text::Signed(static_cast<long long>(::key->mPosAbs.y)) +
                       ".");
        }
        if (!ProjectPoint(Cursor(), screenWidth, screenHeight,
                          g_pointerX, g_pointerY, g_projectionFailure,
                          &g_projectionOutside))
        {
            return;
        }
        g_projectionValid = true;

        if (!Config::ExplorerMousePointer())
        {
            return;
        }
        // Field by field rather than by assigning a Vector2, for the same
        // import-library reason the cursor is three loose floats.
        ::key->mPosAbs.x = g_pointerX;
        ::key->mPosAbs.y = g_pointerY;
    }

    // Every collision group. Kenshi packs the storey into the collision group
    // of a shape -- UtilityT::getFloorNumber(int) is the reverse of it -- so a
    // mask with any bit missing would quietly stop seeing a floor. What comes
    // back is judged on where it landed, not on which group it belonged to.
    const unsigned kAllCollisionGroups = 0xFFFFFFFFu;

    // Extra frames a stalled ray gets before the explorer gives up on this
    // announcement and says so, rather than keeping the player waiting on a
    // press that plainly worked. Three covers the aborted traces seen under a
    // fast burst of arrow presses without turning every one of them into a
    // long pause on the ones that do not need it.
    const unsigned kFocusRetryFrames = 3;

    // One cast of Kenshi's physics ray, and everything worth knowing about it.
    struct Trace
    {
        bool hit;
        bool aborted;
        unsigned group;

        // World units between where the ray landed and where it was aimed.
        float offset;
        // Positive when the hit is nearer the camera than the cursor. The
        // view matrix transforms a difference vector without a floating origin.
        float towardsCamera;
        float normalY;
        bool hasObject;
        RootObject* object;

        Trace()
            : hit(false), aborted(false), group(0), offset(0.0f),
              towardsCamera(0.0f), normalY(0.0f), hasObject(false), object(NULL)
        {
        }
    };

    // Fires Kenshi's own picking ray. screenX/screenY name the point it is
    // meant to hit -- see the note on ReportPointer for what actually steers
    // it, which measurement showed is not this argument.
    //
    // This replaces PlayerInterface::mouseScan as the source of "what is under
    // the cursor", and the log is why: driven from this path the native scan
    // answered nothing, every time, on ground where things plainly stood.
    // selectedObject is filled by the game's mouse handling, which is precisely
    // the code that does not run while the explorer holds gameplay input.
    // UtilityT::mouseTrace needs none of that -- what comes back is the
    // physical intersection, so height, collision and occlusion decide it. No
    // proximity search is involved anywhere in this, which is the whole point.
    void RunTrace(float screenX, float screenY, Trace& out)
    {
        // Borrowed and overwritten rather than built, for the same reason the
        // cursor is three loose floats: Ogre::Vector2 is dllimport in these
        // headers and OgreMain is not one of this plugin's libraries.
        Ogre::Vector2 mouse = ::key->mPosAbs;
        mouse.x = screenX;
        mouse.y = screenY;

        // doNotAbort stays false on purpose. A trace that gives up returns an
        // empty answer and says so in the log; a trace that refuses to give up
        // would be waiting on the physics scene from the UI thread, and a hang
        // here is somebody's unsaved campaign.
        physHit hit(false, true, g_y);
        UtilityT::mouseTrace(hit, mouse, kAllCollisionGroups);

        out.hit = hit.hit;
        out.aborted = hit._traceWasAborted;
        if (!out.hit)
        {
            return;
        }
        out.group = hit._group;
        const float dx = hit.position.x - g_x;
        const float dy = hit.position.y - g_y;
        const float dz = hit.position.z - g_z;
        out.offset = std::sqrt(dx * dx + dy * dy + dz * dz);
        out.normalY = hit.normal.y;
        out.hasObject = !hit.hitObject.isNull();
        CameraClass* camera = ::ou->player->getCamera();
        if (camera != NULL && camera->camera != NULL)
        {
            out.towardsCamera = RowTimesPoint(
                camera->camera->getViewMatrix(), 2, dx, dy, dz, 0.0f);
        }
        out.object =
            hit.hitObject.isValid() ? hit.hitObject.getRootObject() : NULL;
    }

    // Whether a hit has earned the right to be called "what is at the cursor".
    //
    // The discarded proximity search had no such check and that is exactly what
    // was wrong with it: it named a Camp Bed over empty ground. A ray aimed at
    // the cursor is different in kind, but only if the answer is held to the
    // aim -- a hit that stops thirty metres short is a wall between the camera
    // and the point, and calling that "here" would be the same lie by another
    // route.
    bool Lands(const Trace& trace, float tolerance)
    {
        return trace.hit && !trace.aborted &&
               _finite(trace.offset) != 0 && trace.offset <= tolerance;
    }

    std::string TraceText(const Trace& trace)
    {
        std::string text = std::string("ray hit=") +
            (trace.hit ? "yes" : "no");
        if (trace.aborted)
        {
            text += ", aborted";
        }
        if (trace.hit)
        {
            text += ", group " + Text::Number(trace.group) + ", " +
                    Scaled(trace.offset) +
                    " off aim, towards camera " + Scaled(trace.towardsCamera) +
                    ", normal y " + Scaled(trace.normalY) +
                    " (thousandths), requested floor " + Text::Signed(g_floor) +
                    ", hit floor " + Text::Signed(UtilityT::getFloorNumber(trace.group)) +
                    ", object " +
                    (trace.object != NULL ? trace.object->getName()
                                          : std::string("nothing"));
        }
        return text;
    }

    // What is at the cursor, or whether that could even be asked this frame.
    //
    // The physics ray decides. Native mouseScan is not invoked: a read must
    // leave Kenshi's live selection and context-menu target untouched.
    //
    // Only one screen convention is fired at the ray. A frame that fired both
    // pixels and screen fractions at once, so the two could never agree by
    // coincidence, came back with byte-for-byte identical hits regardless: the
    // argument this call receives is not what steers it. What visibly does is
    // ::key->mPosAbs -- Kenshi's own live pointer, which PointMouse wrote right
    // before this ran. The coordinate below is kept only as the honest record
    // of what the mod meant to aim at.
    FocusResult ReportPointer(RootObject*& object)
    {
        object = NULL;
        if (::ou == NULL || ::ou->player == NULL || ::key == NULL)
        {
            return FocusUnavailable;
        }
        if (!g_projectionValid)
        {
            Log::Write("Explorer: no ray was cast because " +
                       (g_projectionFailure.empty()
                            ? std::string("projection failed")
                            : g_projectionFailure) + ".");
            return g_projectionOutside ? FocusOutsideView : FocusUnavailable;
        }

        const float tolerance =
            Bearings::Units(Config::ExplorerFocusToleranceMetres());

        Trace trace;
        RunTrace(g_pointerX, g_pointerY, trace);

        // A trace that gave up answered nothing, not "nothing is there" --
        // treating the two alike is exactly the false negative a stalled
        // frame under a rapid burst of key presses produced in play.
        FocusResult result;
        if (trace.aborted || (trace.hit && _finite(trace.offset) == 0))
        {
            result = FocusUnavailable;
        }
        else if (!trace.hit)
        {
            result = FocusSurfaceUnconfirmed;
        }
        else if (Lands(trace, tolerance))
        {
            if (trace.object != NULL && trace.object->isValid() &&
                trace.object->getFloor() == g_floor)
            {
                object = trace.object;
                result = FocusObject;
            }
            else
            {
                // An unresolved object is not bare ground. An anonymous
                // upward-facing surface can be described as ground, without
                // claiming clearance or a walkable route. Walls/ceilings cannot.
                if ((trace.object != NULL && trace.object->isValid() &&
                     trace.object->getFloor() != g_floor) ||
                    (!trace.hasObject &&
                     UtilityT::getFloorNumber(trace.group) != g_floor))
                    result = FocusFloorUnconfirmed;
                else
                    result = !trace.hasObject && _finite(trace.normalY) != 0 &&
                             trace.normalY > 0.0f
                                 ? FocusGround : FocusSurfaceUnconfirmed;
            }
        }
        else if (_finite(trace.towardsCamera) != 0 &&
                 trace.towardsCamera > 0.0f)
        {
            result = FocusObscured;
        }
        else
        {
            // A hit beyond the aim does not establish what is at the aim.
            result = FocusSurfaceUnconfirmed;
        }

        Log::Write("Explorer: aimed at pixel " +
                   Text::Signed(static_cast<long long>(g_pointerX)) + "," +
                   Text::Signed(static_cast<long long>(g_pointerY)) + "; " +
                   TraceText(trace) + "; tolerance " +
                   Text::Signed(static_cast<long long>(tolerance)) +
                   " units; result " +
                    (result == FocusObject ? "object " + object->getName()
                                           : std::string(FocusName(result))) + ".");
        return result;
    }

    // What the ground at the cursor is made of, as an L10n key, or nothing.
    //
    // ZoneManager::getGroundType takes the position it is asked about, so this
    // is the cursor's own surface and not the player's -- the same property
    // that makes getBiome usable here. It is the answer to a question the ray
    // structurally cannot take: the ray reports what STANDS somewhere, and
    // bare ground is precisely the case where it reports nothing at all, so
    // until now the least informative line the explorer speaks was also the
    // one it speaks most often.
    //
    // GROUND_WATER is why this is worth the syllable rather than colour. Every
    // other value refines "open ground"; that one contradicts it, and it is
    // the difference between a walk and a drowning. Kenshi's own footstep
    // sounds come off this same reading.
    //
    // An unknown value returns nothing rather than a guess. The enum is
    // recovered, not documented, and a tenth ground type would otherwise be
    // announced as whichever of the nine it happened to sort beside.
    const char* GroundKey()
    {
        if (::ou == NULL || ::ou->zoneMgr == NULL)
        {
            return NULL;
        }

        // Three independent reads of the same spot, because one of them has
        // answered "dirt" and nothing else for three sessions running -- across
        // the Hub, out past its walls, and over the rock of Swampfeeder Canyon
        // in a dust storm. That may be honest: the Border Zone is dirt almost
        // everywhere, and this is Kenshi's footstep classification rather than
        // a description of the scenery. But "may be honest" is exactly what was
        // said about a units-per-metre constant that turned out to be wrong by
        // a factor of ten, and about a mouse scan that answered nothing forever.
        //
        // The index is the raw material slot before it is bucketed into the
        // nine sounds, and the sound is Kenshi's own name for the result. If
        // the index moves while the type does not, the bucketing is where the
        // detail dies. If neither moves, the ground really is all one thing.
        // Either way it stops being a guess.
        const Ogre::Vector3 at = Cursor();
        const GroundType kind = ::ou->zoneMgr->getGroundType(at);
        const int index = ::ou->zoneMgr->getGroundTypeIndex(at);
        const char* sound = ::ou->zoneMgr->getGroundSound(at);
        Log::Write("Explorer: ground type " +
                   Text::Signed(static_cast<long long>(kind)) + ", index " +
                   Text::Signed(static_cast<long long>(index)) + ", sound '" +
                   (sound != NULL ? std::string(sound) : std::string("none")) +
                   "'.");

        switch (kind)
        {
        case GROUND_SAND:     return "ground.sand";
        case GROUND_GRASS:    return "ground.grass";
        case GROUND_CONCRETE: return "ground.concrete";
        case GROUND_WOOD:     return "ground.wood";
        case GROUND_METAL:    return "ground.metal";
        case GROUND_WATER:    return "ground.water";
        case GROUND_MUD:      return "ground.mud";
        case GROUND_SNOW:     return "ground.snow";
        case GROUND_DIRT:     return "ground.dirt";
        default:              return NULL;
        }
    }

    // Terrain biome and geographic region at the same retained point.
    RegionMap::Place PlaceHere()
    {
        return RegionMap::Read(g_x, g_y, g_z);
    }

    // Explicit Z query: label each fact and report unavailable fields.
    std::string LocationText(const std::string& town, const RegionMap::Place& place)
    {
        std::string text;
        if (!town.empty())
        {
            text = L10n::Format("sonar.in_town", town);
        }
        text = Bearings::Append(text, place.biome.empty() ? L10n::T("regions.biome_unknown")
            : L10n::Format("sonar.biome", place.biome));
        text = Bearings::Append(text, place.region.empty() ? L10n::T("regions.region_unknown")
            : L10n::Format("sonar.region", place.region));
        return text;
    }

    // Which settlement contains the cursor, asked of the POINT.
    //
    // This is the call the first version of the location clause deliberately
    // did not make, and the 5 September log is what settled it. That version
    // took the town from the object the ray had touched, on the reasoning that
    // an object metres from the cursor vouches for a place hundreds of metres
    // across. The reasoning is sound and the result was useless: the town
    // flickered on and off with the ray. A cursor swept from twenty to ninety
    // metres inside the Hub, never once leaving it, reported "The Hub" only on
    // the frames where the ray happened to land on a Defensive Wall Ramp, and
    // said nothing at all across every frame of open dirt in between. The
    // question a player asks is "which town is this spot in", and an answer
    // that depends on whether something happened to be standing at the spot is
    // an answer to a different question.
    //
    // `asked` is whether the question could be put at all, which is not the
    // same as the answer being no. Open country genuinely belongs to no
    // settlement and has to be able to say so -- that is what makes leaving a
    // town announceable -- but a missing global is silence, and the two must
    // not collapse into each other.
    //
    // skipPlayerTowns is false: an outpost the player built is a place, and
    // arriving at your own gate is exactly the moment worth being told about.
    std::string TownAtPoint(bool& asked)
    {
        asked = false;
        if (::shou == NULL || ::shou->townList == NULL)
        {
            return std::string();
        }
        asked = true;
        const Ogre::Vector3 at = Cursor();
        TownBase* town = ::shou->townList->getNearestWithinItsRadius(at, false);

        // Kenshi answers "no settlement" with a settlement.
        //
        // TownList keeps a null town -- it came back named "Nowhere", radius
        // 125 metres, four and a half KILOMETRES from the cursor -- and hands
        // it out instead of a null pointer. Taking the name at face value made
        // the mod announce "In Nowhere" thirty-six times in one session. It is
        // rejected by identity and not by that name, because the name is FCS
        // text and will be something else in another language.
        if (town == NULL || town == ::shou->townList->getNullTown())
        {
            Log::Write("Explorer: town at point is the null town.");
            return std::string();
        }

        // The measurements, and then the judgement they paid for.
        //
        // getNearestWithinItsRadius does honour the radius its name promises --
        // it was the radius that was surprising. The Hub's is 2500 units, two
        // hundred and fifty metres, which is its whole claimed territory: that
        // is why a cursor two hundred and thirty-four metres out, well past
        // walls the same sweep had just reported, was still told it was in the
        // Hub. The call was right and the question was too wide.
        //
        // withinBordersRange is the narrower question, and it turned out to be
        // the same radius with a dial on it: at x0.5 it flipped between 125 and
        // 129 metres, which is exactly half of 250. So the multiplier is the
        // fraction of the claimed territory that counts as being IN the place.
        //
        // A quarter is not a taste. Every wall the ray struck in that session
        // sat between 370 and 544 units of the town centre -- eleven hits on
        // Defensive Wall IV and its short variant -- and a quarter of 2500 is
        // 625, which clears the furthest of them with about fifteen per cent to
        // spare. It is one town and eleven samples, which is why it is a
        // setting and why this comment says how it was arrived at.
        const float radius = town->getRadius();
        const float distance = town->distanceTo(at);
        const float fraction =
            static_cast<float>(Config::ExplorerTownBordersPercent()) / 100.0f;
        const bool inside = town->withinBordersRange(at, fraction);
        Log::Write("Explorer: town shape '" + town->getKnownName() +
                   "' radius " + Text::Signed(static_cast<long long>(radius)) +
                   " units (" + Text::Number(Bearings::Metres(radius)) +
                   " m), distance " +
                   Text::Signed(static_cast<long long>(distance)) +
                   " units (" + Text::Number(Bearings::Metres(distance)) +
                   " m), inside at " +
                   Text::Number(Config::ExplorerTownBordersPercent()) +
                   "% " + (inside ? "yes" : "no") + ".");
        if (!inside)
        {
            return std::string();
        }

        // getKnownName and not getName, exactly as the sonar has it: Kenshi
        // keeps a place nameless until the player has found it, and the mod
        // does not hand over what the player has not.
        return town->getKnownName();
    }

    // The same question put to the thing the ray touched: the fallback, and the
    // second opinion in the log.
    //
    // Worth keeping for both. If the point query is ever unavailable this is
    // still better than nothing, and while both answer, the log holds the two
    // side by side -- which is the only way a disagreement between them would
    // ever be noticed, since the player hears one clause and not two.
    std::string TownOfObject(RootObject* focused, bool& vouched)
    {
        vouched = focused != NULL && focused->isValid();
        if (!vouched)
        {
            return std::string();
        }
        TownBase* town = focused->getCurrentTownLocation();
        return town != NULL ? town->getKnownName() : std::string();
    }

    // The retained point's settlement, terrain biome and geographic region.
    // Use the same labels as Alt+L, tracking each identity independently.
    //
    // Both now come from the point itself. Leaving a settlement is spoken as
    // well as entering one, and it needs its own phrase rather than silence:
    // silence is what an unchanged reading sounds like, and having just walked
    // out of the Hub is the opposite of unchanged.
    std::string DescribeLocation(RootObject* focused)
    {
        bool asked = false;
        const std::string fromPoint = TownAtPoint(asked);

        bool vouched = false;
        const std::string fromObject = TownOfObject(focused, vouched);

        // The point wins whenever it could be asked, including when its answer
        // is "no settlement". The object is the fallback for a game that has
        // not handed us a town list, and there the old rule still holds: ground
        // vouches for nothing and must not be read as having left a town.
        const bool known = asked || vouched;
        const std::string town = asked ? fromPoint : fromObject;
        const RegionMap::Place place = PlaceHere();
        const std::string& region = place.region;

        Log::Write("Explorer: location town '" + town + "' (point " +
                   (asked ? "'" + fromPoint + "'" : std::string("not asked")) +
                   ", object " +
                   (vouched ? "'" + fromObject + "'"
                            : std::string("nothing vouched")) +
                   "), biome '" + place.biome + "' [" + place.biomeId + "], region '" + region +
                   "' [" + place.regionId + "]; last said town '" + g_saidTown +
                   "', region '" + g_saidRegion + "'.");

        g_townHere = town;
        g_townKnown = known;

        const bool always = g_sayLocation || Config::ExplorerRepeatLocation();
        g_sayLocation = false;

        // Three cases and not two. Arriving names the place; leaving names the
        // place being left, because that is the only wording that says which
        // boundary was just crossed; and a town that has not changed says
        // nothing at all.
        std::string spokenTown;
        if (known && (always || town != g_saidTown))
        {
            if (!town.empty())
            {
                spokenTown = L10n::Format("sonar.in_town", town);
            }
            else if (!g_saidTown.empty())
            {
                spokenTown = L10n::Format("explorer.out_of_town", g_saidTown);
            }
        }
        if (known)
        {
            g_saidTown = town;
        }

        const bool sayRegion =
            !region.empty() && (always || place.regionId != g_saidRegion);
        const bool sayBiome = !place.biome.empty() && (always || place.biomeId != g_saidBiome);
        if (!place.biome.empty()) g_saidBiome = place.biomeId;

        // Only a region that was actually read is remembered, for the same
        // reason `known` guards the town above: an empty answer here means the
        // zone manager could not be asked, not that the cursor left the map.
        // Writing that emptiness down would make the next successful reading
        // announce the region again as though a border had been crossed --
        // which is exactly the news this clause exists to carry, spoken about
        // a crossing that never happened.
        if (!region.empty())
        {
            g_saidRegion = place.regionId;
        }

        // The thrift is applied HERE and not inside LocationText, because the
        // location key shares that helper and must never be filtered: it is a
        // question, and a question is answered in full or it is not answered.
        return Bearings::Append(Bearings::Append(spokenTown,
            sayBiome ? L10n::Format("sonar.biome", place.biome) : std::string()),
            sayRegion ? L10n::Format("sonar.region", region) : std::string());
    }

    // The cursor's own position, said the way a row of the sonar is said.
    std::string WhereCursor(const Bearings::View& from)
    {
        return Bearings::Bearing(
            Bearings::Clock(from, g_x, g_z),
            Bearings::Metres(Bearings::Distance(from.x, from.z, g_x, g_z)),
            g_floor - from.floor);
    }

    std::string DescribeGround()
    {
        const float metres = g_y /
            static_cast<float>(Config::SonarUnitsPerMetre());
        const long long level = static_cast<long long>(
            metres < 0.0f ? std::ceil(metres - 0.5f)
                          : std::floor(metres + 0.5f));

        // A detected surface, never a claim of clearance or reachability.
        const char* ground = GroundKey();
        const std::string said = ground != NULL
            ? L10n::Format("explorer.empty_surface", L10n::T(ground),
                           Text::Signed(level))
            : L10n::Format("explorer.empty", Text::Signed(level));
        return said;
    }

    // What is in the box around the cursor, whatever stands in the way.
    //
    // This is the answer to the one thing the ray structurally cannot do. A ray
    // stops at the first solid thing between the camera and the point, so a
    // fallen beam laid across a shack hides everybody behind it, and no amount
    // of tolerance or aim fixes that: it is what a ray IS. Asking the game what
    // occupies a volume asks a different question, one that has no notion of
    // line of sight, which is the same property that lets the sonar hear
    // through walls.
    //
    // Three things keep this from becoming the proximity search that was taken
    // out in disgrace for announcing a Camp Bed over empty ground:
    //
    //   * It is a BOX, tested here, not the sphere the game's query takes. The
    //     old one was flat -- horizontal distance only -- which is exactly how
    //     it caught something lying on the floor while the cursor was elsewhere
    //     in the vertical. Width and height are separate settings because they
    //     answer separate questions.
    //   * It is a metre, not four.
    //   * And it never claims to BE the cursor. The ray says what is at the
    //     point because it touched it; this says what is near the point. They
    //     stay in two clauses so a listener can tell which one they just heard,
    //     and the object the ray already named is dropped so it is not said
    //     twice under two different kinds of claim.
    struct Neighbour
    {
        bool staircase;
        Neighbour() : staircase(false), distance(0), height(0), x(0), z(0), floor(0) {}
        hand handle;
        float distance;
        float height;
        float x;
        float z;
        int floor;
        std::string targetName;
        std::string name;
    };

    // Membership and order belong to the last explicit cursor reading. Handles
    // survive frames; resolved objects never do. Equal names remain separate.
    std::vector<Neighbour> g_cursorItems;
    std::string g_itemsObserver;
    bool g_itemsReady = false;
    bool g_itemActive = false;
    bool g_hasItem = false;
    size_t g_itemIndex = 0;
    std::vector<int> g_pendingItemSteps;

    void ClearCursorItems()
    {
        g_cursorItems.clear();
        g_itemsObserver.clear();
        g_itemsReady = false;
        g_itemActive = false;
        g_hasItem = false;
        g_itemIndex = 0;
        g_pendingItemSteps.clear();
    }

    void ReadObjectNeighbour(RootObject* object, Neighbour& out,
                             const SonarCategories::Squad& squad)
    {
        const Ogre::Vector3 position = object->getPosition();
        const float flat = Bearings::Distance(g_x, g_z, position.x, position.z);
        out.height = position.y - g_y;
        out.distance = std::sqrt(flat * flat + out.height * out.height);
        out.x = position.x;
        out.z = position.z;
        out.floor = object->getFloor();
        out.handle = object->getHandle();
        out.targetName = object->getName();
        if (out.targetName.empty()) out.targetName = L10n::T("sonar.unnamed");
        out.name = SonarCategories::DescribeCharacter(object, squad);
        if (out.name.empty()) out.name = World::DescribeObject(object);
        if (out.name.empty()) out.name = out.targetName;
    }

    std::string NeighbourText(const Neighbour& item, const Bearings::View& from)
    {
        Bearings::View cursorView = from;
        cursorView.x = g_x;
        cursorView.z = g_z;
        std::string one = item.name;
        const char* direction = Bearings::RelativeDirection(cursorView, item.x, item.z);
        if (direction != NULL)
            one = L10n::Format("explorer.nearby_join", one, L10n::T(direction));
        const unsigned metres = Bearings::Metres(item.distance);
        // The small nearby radius makes per-object distances redundant. Keep
        // the existing at-cursor cue and vertical information for navigation.
        if (metres == 0)
            one = L10n::Format("explorer.nearby_join", one,
                L10n::T(item.staircase ? "world.stairs_close" : "explorer.at_cursor"));
        const std::string height = Bearings::Height(item.height);
        if (!height.empty()) one = L10n::Format("explorer.nearby_join", one, height);
        if (item.floor != g_floor)
            one = Bearings::Append(one, Bearings::Floor(item.floor, false));
        return one;
    }

    void SayItem(const std::string& text)
    {
        Log::Write("Explorer item: " + text);
        Speech::Say(text, Speech::Interrupt, "explorer-item");
    }

    bool CheckCursorItems()
    {
        if (!g_itemsReady)
        {
            SayItem(L10n::T(g_pendingAnnouncement ? "explorer.items_pending"
                                                : "explorer.items_empty"));
            return false;
        }
        if (g_itemsObserver != Listener::Identity())
        {
            ClearCursorItems();
            g_itemActive = true;
            SayItem(L10n::T("explorer.items_changed_camera"));
            return false;
        }
        if (g_cursorItems.empty())
        {
            SayItem(L10n::T("explorer.items_empty"));
            return false;
        }
        return true;
    }

    void SelectItem(int step)
    {
        const size_t count = g_cursorItems.size();
        if (count == 0) return;
        g_itemIndex = !g_hasItem ? (step > 0 ? 0 : count - 1)
            : step > 0 ? (g_itemIndex + 1) % count : (g_itemIndex + count - 1) % count;
        g_hasItem = true;
        g_itemActive = true;
    }

    RootObject* CurrentItemObject()
    {
        if (!g_hasItem || g_itemIndex >= g_cursorItems.size()) return NULL;
        const Neighbour& item = g_cursorItems[g_itemIndex];
        RootObject* object = item.handle.isValid() ? item.handle.getRootObject() : NULL;
        return object != NULL && object->isValid() ? object : NULL;
    }

    void AnnounceItem()
    {
        if (!CheckCursorItems() || !g_hasItem) return;
        Neighbour& item = g_cursorItems[g_itemIndex];
        RootObject* object = CurrentItemObject();
        std::string text;
        if (!item.staircase && object == NULL)
            text = L10n::Format("explorer.item_gone", item.targetName);
        else
        {
            if (object != NULL)
                ReadObjectNeighbour(object, item, SonarCategories::ReadSquad());
            Bearings::View from;
            Navigation::ReadView(SelectedCharacter(), from);
            Neighbour spoken = item;
            const std::string identity = SonarCategories::DescribeCharacter(
                object, SonarCategories::ReadSquad(), false);
            if (!identity.empty()) spoken.name = identity;
            text = NeighbourText(spoken, from);
            // Only an individually selected item asks for these extra facts.
            // Never store them in item.name: arrows reuse its concise form.
            text = Bearings::Append(text, SonarCategories::DescribeCharacterDetails(object));
            const std::string location = Sonar::DescribeCharacterLocation(
                dynamic_cast<Character*>(object), true);
            if (!location.empty())
                text = Config::SonarLocationBefore()
                    ? Bearings::Append(location, text)
                    : Bearings::Append(text, location);
        }
        text = Bearings::Append(text, L10n::Format("ui.position",
            Text::Number(g_itemIndex + 1), Text::Number(g_cursorItems.size())));
        Log::Write("Explorer item: selected [" +
            (item.staircase ? std::string("staircase") : item.handle.toString()) + "].");
        SayItem(text);
    }

    struct ByNeighbour
    {
        bool operator()(const Neighbour& left, const Neighbour& right) const
        {
            if (left.distance != right.distance)
            {
                return left.distance < right.distance;
            }
            return left.name < right.name;
        }
    };

    bool InBox(RootObject* object, float reach, float rise,
               Neighbour& out, const SonarCategories::Squad& squad)
    {
        if (object == NULL || !object->isValid() || object->getFloor() != g_floor)
        {
            return false;
        }
        const Ogre::Vector3 position = object->getPosition();
        const float dx = position.x - g_x;
        const float dz = position.z - g_z;
        const float dy = position.y - g_y;
        const float flat = std::sqrt(dx * dx + dz * dz);
        if (_finite(flat) == 0 || flat > reach ||
            _finite(dy) == 0 || dy > rise || dy < -rise)
        {
            return false;
        }
        ReadObjectNeighbour(object, out, squad);
        return true;
    }

    void Collect(lektor<RootObject*>& found, float reach, float rise,
                 RootObject* focused, Character* selected,
                 std::set<RootObject*>& seen,
                 std::vector<Neighbour>& out, bool judgeBuildings,
                 const SonarCategories::Squad& squad,
                 const SonarCategories::CategoryRules& rules)
    {
        // Open doors can disappear from the physical scan while remaining
        // attached to their building. They belong in Nearby, with the same
        // distance/height checks, never promoted to a ray hit by proximity.
        std::vector<RootObject*> candidates;
        for (size_t i = 0; i < found.size(); ++i)
        {
            RootObject* object = found[static_cast<unsigned int>(i)];
            if (object == NULL || !object->isValid()) continue;
            candidates.push_back(object);
            Building* building = judgeBuildings
                ? dynamic_cast<Building*>(object) : NULL;
            if (building == NULL) continue;
            for (size_t d = 0; d < building->doors.size(); ++d)
                candidates.push_back(building->doors[static_cast<unsigned int>(d)]);
        }
        for (size_t i = 0; i < candidates.size(); ++i)
        {
            RootObject* object = candidates[i];
            // The selected character is dropped here and not by the game.
            // Passing it to getCharactersWithinSphere looks like it asks for
            // that and does not: the sonar guards against the same thing by
            // hand, and the first run of this scan announced the player to
            // themselves ten times over -- "Nearby: Bark", standing on Bark.
            if (object == NULL || !object->isValid() ||
                object == focused || object == selected ||
                seen.find(object) != seen.end())
            {
                continue;
            }
            seen.insert(object);

            // Share the actual category decision, including resources, ramps,
            // explicit assignments and physical objects awaiting review in Misc.
            if (judgeBuildings)
            {
                std::string why;
                if (SonarCategories::BuildingCategory(object, rules, why) ==
                    SonarCategories::FilterCount)
                {
                    continue;
                }
            }

            Neighbour neighbour;
            if (InBox(object, reach, rise, neighbour, squad))
            {
                out.push_back(neighbour);
            }
        }
    }

    // A full query may have stopped before returning every candidate. Grow
    // its capacity until the answer fits, before applying our spatial and
    // building filters. The legacy speech limit must not hide objects here.
    bool GrowNearbyQuery(size_t returned, int& maximum)
    {
        const int largest = (std::numeric_limits<int>::max)();
        if (returned < static_cast<size_t>(maximum) || maximum == largest)
        {
            return false;
        }
        maximum = maximum > largest / 2 ? largest : maximum * 2;
        return true;
    }

    std::string DescribeNearby(RootObject* focused, const Bearings::View& from,
                               const SonarCategories::Squad& squad)
    {
        const unsigned batch = Config::ExplorerNearbyMax();
        if (batch == 0 || ::ou == NULL || ::ou->player == NULL)
        {
            return std::string();
        }
        const float reach =
            Bearings::Units(Config::ExplorerNearbyRadiusMetres());
        const float rise =
            Bearings::Units(Config::ExplorerNearbyHeightMetres());
        if (reach <= 0.0f && rise <= 0.0f)
        {
            return std::string();
        }

        // The game only takes a sphere, so ask for one big enough to hold the
        // box and throw away the corners here.
        const float sphere = std::sqrt(reach * reach + rise * rise);
        const int initialMaximum = static_cast<int>(batch) * 8;
        Character* selected = SelectedCharacter();
        const Ogre::Vector3 centre = Cursor();

        std::set<RootObject*> seen;
        std::vector<Neighbour> neighbours;
        const SonarCategories::CategoryRules rules = SonarCategories::ReadCategoryRules();

        int maximum = initialMaximum;
        for (;;)
        {
            lektor<RootObject*> people;
            ::ou->getCharactersWithinSphere(people, centre, sphere, sphere / 3.0f,
                                            sphere / 10.0f, maximum, maximum,
                                            selected);
            if (GrowNearbyQuery(people.size(), maximum)) continue;
            Collect(people, reach, rise, focused, selected, seen, neighbours,
                    false, squad, rules);
            break;
        }

        const itemType kinds[] =
            { ITEM, WEAPON, CROSSBOW, ARMOUR, CONTAINER, BUILDING };
        for (size_t i = 0; i < sizeof(kinds) / sizeof(kinds[0]); ++i)
        {
            maximum = initialMaximum;
            for (;;)
            {
                lektor<RootObject*> found;
                ::ou->getObjectsWithinSphere(found, centre, sphere, kinds[i],
                                             maximum, selected);
                if (GrowNearbyQuery(found.size(), maximum)) continue;
                Collect(found, reach, rise, focused, selected, seen, neighbours,
                        kinds[i] == BUILDING, squad, rules);
                break;
            }
        }

        std::vector<World::Staircase> stairs;
        bool partialStairs = false;
        World::FindStaircases(g_x, g_y, g_z, sphere, selected, stairs,
                             g_stairAuditPending && Config::LogScreens(), partialStairs);
        g_stairAuditPending = false;
        for (size_t i = 0; i < stairs.size(); ++i)
        {
            float x, y, z;
            World::NearestStairPoint(stairs[i], g_x, g_y, g_z, x, y, z);
            const float flat = Bearings::Distance(g_x, g_z, x, z);
            const float height = y - g_y;
            if (flat > reach || std::fabs(height) > rise) continue;
            Neighbour neighbour;
            neighbour.staircase = true;
            neighbour.distance = std::sqrt(flat * flat + height * height);
            neighbour.height = height;
            neighbour.x = x;
            neighbour.z = z;
            neighbour.floor = g_floor;
            neighbour.targetName = stairs[i].name;
            neighbour.name = stairs[i].name;
            neighbours.push_back(neighbour);
        }

        std::sort(neighbours.begin(), neighbours.end(), ByNeighbour());

        Log::Write("Explorer: " + Text::Number(neighbours.size()) +
                   " things within " +
                   Text::Signed(static_cast<long long>(reach)) + " by " +
                   Text::Signed(static_cast<long long>(rise)) +
                   " units of the cursor.");
        if (neighbours.empty())
        {
            return partialStairs ? L10n::T("explorer.nearby_partial") : std::string();
        }

        std::string list;
        // Equal names can be different people or objects. Collect removes
        // repeated identities; every remaining entry is spoken in full.
        for (size_t i = 0; i < neighbours.size(); ++i)
        {
            // Direction and height locate each neighbour. Distance still
            // determines order, but is no longer spoken for every object.
            g_cursorItems.push_back(neighbours[i]);
            const std::string one = NeighbourText(neighbours[i], from);
            // Entries are separated by a full stop and their own parts by
            // commas, so a listener can hear where one thing ends.
            list = Bearings::Append(list, one);
        }
        const std::string text = L10n::Format("explorer.nearby", list);
        return partialStairs ? Bearings::Append(text, L10n::T("explorer.nearby_partial")) : text;
    }

    // What the ray landed on, and nothing else. Empty for ground and for a
    // frame that could not answer.
    std::string DescribeFocus(FocusResult result, RootObject* focused,
                              const SonarCategories::Squad& squad)
    {
        if (result != FocusObject || focused == NULL || !focused->isValid())
        {
            return std::string();
        }
        Neighbour item;
        ReadObjectNeighbour(focused, item, squad);
        g_cursorItems.push_back(item);
        return item.name;
    }

    void Announce(const std::string& prefix, FocusResult result,
                  RootObject* focused)
    {
        Bearings::View from;
        Navigation::ReadView(SelectedCharacter(), from);

        // Keep uncertainty first on EVERY request. No speech-completion signal
        // exists here, so a previous submission cannot acknowledge this warning.
        const char* status = FocusStatusKey(result);
        const char* help = g_explainFocusIssue ? FocusHelpKey(result) : NULL;
        g_explainFocusIssue = false;
        std::string text = status != NULL ? L10n::T(status) : std::string();
        if (help != NULL) text = Bearings::Append(text, L10n::T(help));
        text = Bearings::Append(text, prefix);
        g_cursorItems.clear();
        g_itemsReady = false;
        const SonarCategories::Squad squad = SonarCategories::ReadSquad();
        text = Bearings::Append(text, DescribeFocus(result, focused, squad));
        const std::string nearby = DescribeNearby(focused, from, squad);
        g_itemsObserver = Listener::Identity();
        g_itemsReady = true;
        Log::Write("Explorer: retained " + Text::Number(g_cursorItems.size()) +
                   " cursor objects.");
        if (!g_pendingItemSteps.empty())
        {
            for (size_t i = 0; i < g_pendingItemSteps.size(); ++i)
                SelectItem(g_pendingItemSteps[i]);
            g_pendingItemSteps.clear();
            AnnounceItem();
            return;
        }
        text = Bearings::Append(text, nearby);
        if (result == FocusGround) text = Bearings::Append(text, DescribeGround());
        // Name the second origin only when a nearby list introduced the first.
        // Bare-point readings already have one unambiguous cursor position.
        const std::string where = WhereCursor(from);
        text = Bearings::Append(text, nearby.empty() ? where
            : L10n::Format("explorer.cursor_from_character", where));

        // Last of all, and usually not at all. The settlement and the region
        // are the widest thing said and the slowest to change, so they belong
        // behind the bearing rather than in front of it -- and because they are
        // only spoken when they have changed, hearing them at all is itself the
        // news.
        text = Bearings::Append(text, DescribeLocation(focused));
        Log::Write("Explorer: " + text);
        Speech::Say(text, Speech::Interrupt, "explorer-cursor");
    }

    // Native focus is obtained a couple of HUD frames after moving the camera
    // and pointer. Holding the spoken response until then avoids saying ground
    // and immediately interrupting it with an object name.
    void ScheduleAnnouncement(const std::string& prefix)
    {
        ClearCursorItems();
        CancelViewSpeech();
        if (!Config::ExplorerMousePointer())
        {
            // Nothing steers the ray without this: see PointMouse. With it
            // off, only the position and nearby query remain established.
            g_reportPending = 0;
            g_reportRetries = 0;
            g_pendingAnnouncement = false;
            g_pendingPrefix.clear();
            Announce(prefix, FocusDisabled, NULL);
            return;
        }
        g_pendingPrefix = prefix;
        g_pendingAnnouncement = true;
        g_reportPending = 2;
        g_reportRetries = 0;
    }

    // Bands use the same rounded horizontal metres that the sonar speaks.
    // A spoken 50 metres therefore belongs to Medium, never to Near.
    int ViewBand(unsigned metres)
    {
        return metres <= Config::ExplorerViewVeryNearMetres() ? 0
             : metres < Config::ExplorerViewNearMetres() ? 1
             : metres < Config::ExplorerViewMediumMetres() ? 2
             : metres < Config::ExplorerViewFarMetres() ? 3 : 4;
    }

    bool ViewDistance(const Bearings::View& from, const Ogre::Vector3& position,
                      unsigned& metres)
    {
        const float distance = Bearings::Distance(from.x, from.z, position.x, position.z);
        const float converted = distance / static_cast<float>(Config::SonarUnitsPerMetre());
        if (_finite(converted) == 0 || converted < 0.0f ||
            converted >= static_cast<float>((std::numeric_limits<unsigned>::max)()))
        {
            g_viewAudit += "distance unavailable\n";
            return false;
        }
        metres = Bearings::Metres(distance);
        return true;
    }

    // Screen columns retain the original projection. Vertical screen position
    // says nothing about distance: a nearby attacker may appear above a town.
    // This remains a frustum query, not an occlusion guarantee.
    int ScreenSector(CameraClass* camera, const Ogre::Vector3& position, unsigned metres)
    {
        if (!camera->isVisible(position)) return -1;
        float x = 0.0f, y = 0.0f;
        std::string failure;
        if (!ProjectPoint(position, 1.0f, 1.0f, x, y, failure)) return -1;
        const int column = x < 1.0f / 3.0f ? 0 : x < 2.0f / 3.0f ? 1 : 2;
        return ViewBand(metres) * 3 + column;
    }

    void CountViewObject(RootObject* object, bool people, bool buildings,
                         CameraClass* camera, Character* selected,
                         const SonarCategories::CategoryRules& rules,
                         const SonarCategories::Squad& squad,
                         const Bearings::View& from,
                         std::set<RootObject*>& counted, ViewSector* sectors, bool& partial)
    {
        if (object == NULL || !object->isValid() || object == selected ||
            !object->getVisible() || counted.find(object) != counted.end()) return;
        if (object->getFloor() != g_floor)
        {
            g_viewAudit += "floor skipped " + object->getName() + " floor " +
                Text::Signed(object->getFloor()) + "\n";
            return;
        }
        const Ogre::Vector3 position = object->getPosition();
        unsigned metres = 0;
        if (!ViewDistance(from, position, metres))
        {
            partial = true;
            return;
        }
        const int sector = ScreenSector(camera, position, metres);
        if (sector < 0) return;
        std::string why;
        const SonarCategories::Filter category = people
            ? SonarCategories::CharacterCategory(object, squad)
            : buildings ? SonarCategories::BuildingCategory(object, rules, why)
                        : SonarCategories::FilterItems;
        if (category == SonarCategories::FilterCount) return;
        counted.insert(object);
        sectors[sector].categories[category].Add(object->getName(),
            SonarSettings::Detailed(category));
        g_viewAudit += "sector " + Text::Signed(sector) + " " +
            SonarCategories::FilterName(category) + " " + object->getName() +
            " [" + object->getHandle().toString() + "] floor " +
            Text::Signed(object->getFloor()) + " distance " +
            Text::Number(metres) + " metres\n";
    }

    void CountViewObjects(const lektor<RootObject*>& found, bool people,
                          bool buildings, CameraClass* camera, Character* selected,
                          const SonarCategories::CategoryRules& rules,
                          const SonarCategories::Squad& squad,
                          const Bearings::View& from, const Ogre::Vector3& origin, float radius,
                          std::set<RootObject*>& counted, ViewSector* sectors, bool& partial)
    {
        for (size_t i = 0; i < found.size(); ++i)
        {
            RootObject* object = found[static_cast<unsigned int>(i)];
            CountViewObject(object, people, buildings, camera, selected,
                            rules, squad, from, counted, sectors, partial);
            // As in the sonar, door leaves may exist only in their owner's list.
            // Judge each leaf's own visibility, floor and position even when the
            // owner itself is excluded, and deduplicate against direct hits.
            if (!buildings || object == NULL || !object->isValid()) continue;
            Building* building = dynamic_cast<Building*>(object);
            if (building == NULL) continue;
            for (size_t d = 0; d < building->doors.size(); ++d)
            {
                Building* door = building->doors[static_cast<unsigned int>(d)];
                if (door == NULL || !door->isValid()) continue;
                const Ogre::Vector3 position = door->getPosition();
                const float dx = position.x - origin.x;
                const float dy = position.y - origin.y;
                const float dz = position.z - origin.z;
                if (dx * dx + dy * dy + dz * dz <= radius * radius)
                    CountViewObject(door, false, true, camera, selected,
                                    rules, squad, from, counted, sectors, partial);
            }
        }
    }

    void CountViewTowns(CameraClass* camera, const Bearings::View& from,
                        ViewSector* sectors, bool& partial)
    {
        const unsigned metres = Config::ExplorerLandmarkRadiusMetres();
        if (metres == 0) return;
        if (::shou == NULL || ::shou->townList == NULL)
        {
            partial = true;
            return;
        }
        const float radius = Bearings::Units(metres);
        const lektor<RootObject*>& towns = ::shou->townList->getAllTowns();
        std::set<RootObject*> counted;
        for (size_t i = 0; i < towns.size(); ++i)
        {
            RootObject* object = towns[static_cast<unsigned int>(i)];
            if (object == NULL || !object->isValid()) continue;
            TownBase* town = dynamic_cast<TownBase*>(object);
            if (town == NULL || town == ::shou->townList->getNullTown() ||
                town->getKnownName().empty() || counted.find(town) != counted.end())
                continue;
            Ogre::Vector3 position = town->getPosition();
            unsigned distanceMetres = 0;
            if (!ViewDistance(from, position, distanceMetres))
            {
                partial = true;
                continue;
            }
            if (Bearings::Distance(from.x, from.z, position.x, position.z) > radius)
                continue;
            if (!Navigation::PutOnFloor(position, 0))
            {
                partial = true;
                continue;
            }
            const int sector = ScreenSector(camera, position, distanceMetres);
            if (sector < 0) continue;
            counted.insert(town);
            sectors[sector].towns.Add(town->getKnownName(), SonarSettings::DetailedTowns());
            g_viewAudit += "sector " + Text::Signed(sector) +
                          " settlement " + town->getKnownName() + " distance " +
                          Text::Number(distanceMetres) + " metres to centre\n";
        }
    }

    void AppendViewNames(const ViewGroup& group, std::vector<std::string>& parts)
    {
        for (std::map<std::string, unsigned>::const_iterator it = group.names.begin();
             it != group.names.end(); ++it)
            parts.push_back(L10n::Format("explorer.view_named_count",
                Text::Number(it->second), it->first));
    }

    std::string ViewCounts(const ViewSector& sector)
    {
        std::vector<std::string> parts;
        for (int i = 0; i < SonarCategories::FilterCount; ++i)
        {
            const ViewGroup& group = sector.categories[i];
            if (group.count == 0) continue;
            const SonarCategories::Filter category = static_cast<SonarCategories::Filter>(i);
            if (SonarSettings::Detailed(category))
                AppendViewNames(group, parts);
            else
                parts.push_back(L10n::Format(SonarCategories::FilterCountKey(
                    category, group.count), Text::Number(group.count)));
        }
        if (sector.towns.count != 0)
        {
            if (SonarSettings::DetailedTowns())
                AppendViewNames(sector.towns, parts);
            else
                parts.push_back(L10n::Format(sector.towns.count == 1
                    ? "explorer.view_town" : "explorer.view_towns",
                    Text::Number(sector.towns.count)));
        }
        std::string counts;
        for (size_t i = 0; i < parts.size(); ++i)
        {
            if (i == 0) counts = parts[i];
            else counts = L10n::Format(i + 1 == parts.size()
                ? "explorer.view_join" : "explorer.view_list", counts, parts[i]);
        }
        return counts;
    }

    void SpeakView()
    {
        const DWORD started = GetTickCount();
        CancelViewSpeech();
        g_viewAudit.clear();
        // A late cursor report must not interrupt the sectors just requested.
        g_reportPending = 0;
        g_reportRetries = 0;
        g_pendingAnnouncement = false;
        g_pendingPrefix.clear();
        CameraClass* camera = ::ou != NULL && ::ou->player != NULL
            ? ::ou->player->getCamera() : NULL;
        Character* selected = SelectedCharacter();
        if (camera == NULL || camera->camera == NULL || selected == NULL ||
            ::au == NULL || ::au->render == NULL)
        {
            Speech::Say(L10n::T("explorer.view_unavailable"), Speech::Interrupt,
                        "explorer-view");
            return;
        }
        ViewSector sectors[15];
        const SonarCategories::CategoryRules rules = SonarCategories::ReadCategoryRules();
        const SonarCategories::Squad squad = SonarCategories::ReadSquad();
        std::set<RootObject*> counted;
        bool partial = false;
        Bearings::View from;
        Navigation::ReadView(selected, from);
        const Ogre::Vector3 at = Cursor();
        const float radius = Bearings::Units(Config::SonarRadiusMetres());
        const int cap = static_cast<int>(Config::SonarMaxResults());
        g_viewAudit = "cursor " + Scaled(at.x) + "," +
                   Scaled(at.y) + "," + Scaled(at.z) +
                   " (thousandths), radius " +
                   Text::Number(Config::SonarRadiusMetres()) + " metres, floor " +
                   Text::Signed(g_floor) + "\n" +
                   "distance origin character " + Scaled(from.x) + "," +
                   Scaled(from.y) + "," + Scaled(from.z) + " (thousandths); very near <= " +
                   Text::Number(Config::ExplorerViewVeryNearMetres()) + "; other bands < " +
                   Text::Number(Config::ExplorerViewNearMetres()) + "," +
                   Text::Number(Config::ExplorerViewMediumMetres()) + "," +
                   Text::Number(Config::ExplorerViewFarMetres()) + " metres\n";

        lektor<RootObject*> characters;
        ::ou->getCharactersWithinSphere(characters, at, radius, radius, 0.0f,
                                        cap, cap, NULL);
        partial = characters.size() >= static_cast<size_t>(cap);
        CountViewObjects(characters, true, false, camera, selected,
                         rules, squad, from, at, radius, counted, sectors, partial);
        const itemType kinds[] = { BUILDING, ITEM, WEAPON, CROSSBOW, ARMOUR, CONTAINER };
        for (size_t i = 0; i < sizeof(kinds) / sizeof(kinds[0]); ++i)
        {
            lektor<RootObject*> objects;
            const bool buildings = kinds[i] == BUILDING;
            const int limit = buildings ? static_cast<int>(SonarCategories::BuildingScanLimit()) : cap;
            ::ou->getObjectsWithinSphere(objects, at, radius, kinds[i], limit, NULL);
            if (objects.size() >= static_cast<size_t>(limit)) partial = true;
            CountViewObjects(objects, false, buildings, camera, selected,
                             rules, squad, from, at, radius, counted, sectors, partial);
        }
        std::vector<World::Staircase> stairs;
        World::FindStaircases(g_x, g_y, g_z, radius, selected, stairs,
                             Config::LogScreens(), partial);
        for (size_t i = 0; i < stairs.size(); ++i)
        {
            // A stair spans heights. The owner's floor and partFloor do not
            // establish its two endpoints. Use its volume on the cursor's
            // level, including either end, instead of dropping it by owner floor.
            const float rise = Bearings::Units(Config::ExplorerNearbyHeightMetres());
            if (!stairs[i].visible || g_y < stairs[i].y - stairs[i].halfY - rise ||
                g_y > stairs[i].y + stairs[i].halfY + rise) continue;
            Ogre::Vector3 position = at;
            position.x = stairs[i].x; position.y = stairs[i].y; position.z = stairs[i].z;
            Ogre::Vector3 nearest = position;
            World::NearestStairPoint(stairs[i], from.x, from.y, from.z,
                                     nearest.x, nearest.y, nearest.z);
            unsigned metres = 0;
            if (!ViewDistance(from, nearest, metres))
            {
                partial = true;
                continue;
            }
            const int sector = ScreenSector(camera, position, metres);
            if (sector < 0) continue;
            sectors[sector].categories[SonarCategories::FilterNavigation].Add(stairs[i].name,
                SonarSettings::Detailed(SonarCategories::FilterNavigation));
            g_viewAudit += "sector " + Text::Signed(sector) +
                " navigation structure " + stairs[i].name + " distance " +
                Text::Number(metres) + " metres to volume\n";
        }
        CountViewTowns(camera, from, sectors, partial);

        const char* columns[] = { "explorer.view_left", "explorer.view_centre",
                                  "explorer.view_right" };
        const char* bands[] = { "explorer.view_very_near", "explorer.view_near", "explorer.view_medium",
                                "explorer.view_far", "explorer.view_very_far" };
        std::string text;
        for (int band = 0; band < 5; ++band)
        {
            bool firstInBand = true;
            for (int column = 0; column < 3; ++column)
            {
                const ViewSector& sector = sectors[band * 3 + column];
                const std::string counts = ViewCounts(sector);
                if (counts.empty()) continue;
                const std::string part = L10n::Format(columns[column], counts);
                const std::string line = firstInBand ? L10n::Format(bands[band], part) : part;
                firstInBand = false;
                g_viewSpeech.push_back(line);
                text = Bearings::Append(text, line);
            }
        }
        if (g_viewSpeech.empty()) g_viewSpeech.push_back(L10n::T("explorer.view_empty"));
        if (partial) g_viewSpeech[0] = Bearings::Append(
            L10n::T("explorer.view_partial"), g_viewSpeech[0]);
        // Speak before disk I/O. One open/close for the whole audit, not one
        // for every entity (the measured 750 ms delay before NVDA could start).
        SpeakNextSector();
        const DWORD queuedAt = GetTickCount();
        Log::Write("Explorer view: first sector queued in " +
                   Text::Number(queuedAt - started) + " ms; " + text + "\n" + g_viewAudit);
        g_viewAudit.clear();
    }

    // Z re-queries settlement, biome and region at the retained cursor.
    // This needs no picking ray and never moves the character or the cursor.
    void SpeakLocation()
    {
        CancelViewSpeech();
        // Z may be the first world key, or may replace a pending arrow read.
        // Query the retained point instead of reporting the previous point's town.
        bool asked = false;
        const std::string currentTown = TownAtPoint(asked);
        if (asked)
        {
            g_townHere = currentTown;
            g_townKnown = true;
        }
        const std::string town = g_townKnown ? g_townHere : std::string();
        const RegionMap::Place place = PlaceHere();
        std::string text = LocationText(town, place);

        Log::Write("Explorer: location asked for; town '" + town +
                   (g_townKnown ? "' (known)" : "' (not determinable)") +
                   ", biome '" + place.biome + "' [" + place.biomeId + "], region '" +
                   place.region + "' [" + place.regionId + "]; cursor " +
                   Text::Decimal(g_x, 3) + ", " + Text::Decimal(g_y, 3) + ", " + Text::Decimal(g_z, 3) + ".");
        Speech::Say(text, Speech::Interrupt, "explorer-location");
    }

    void SpeakSelectedLocation()
    {
        CancelViewSpeech();
        Character* character = SelectedCharacter();
        if (character == NULL || !character->isValid())
        {
            Speech::Say(L10n::T("hud.no_character"), Speech::Interrupt,
                        "explorer-character-location");
            return;
        }

        const Ogre::Vector3 at = character->getPosition();
        bool townAsked = ::shou != NULL && ::shou->townList != NULL;
        TownBase* town = townAsked
            ? ::shou->townList->getNearestWithinItsRadius(at, false) : NULL;
        if (town != NULL && town == ::shou->townList->getNullTown()) town = NULL;

        bool insideTown = false;
        float radius = 0.0f;
        float distance = 0.0f;
        std::string townName;
        if (town != NULL)
        {
            radius = town->getRadius();
            distance = town->distanceTo(at);
            insideTown = town->withinBordersRange(at, 1.0f);
            if (insideTown) townName = Text::Clean(town->getKnownName());
        }

        std::string text = Text::Clean(character->getName());
        text = Bearings::Append(text, Sonar::DescribeCharacterLocation(character));
        if (!townName.empty())
            text = Bearings::Append(text, L10n::Format("sonar.in_town", townName));
        else
            text = Bearings::Append(text, L10n::T(townAsked
                ? "explorer.character_no_town" : "explorer.character_town_unavailable"));

        Log::Write("Explorer: selected character location; character=\"" +
                   Text::Clean(character->getName()) + "\"; handle=" +
                   character->getHandle().toString() + "; position=" +
                   Text::Decimal(at.x, 3) + ", " + Text::Decimal(at.y, 3) + ", " +
                   Text::Decimal(at.z, 3) + "; town_query=" +
                   (townAsked ? "available" : "unavailable") + "; town=\"" +
                   townName + "\"; radius=" + Text::Decimal(radius, 3) +
                   " units (" + Text::Number(Bearings::Metres(radius)) +
                   " m); distance=" + Text::Decimal(distance, 3) + " units (" +
                   Text::Number(Bearings::Metres(distance)) +
                   " m); inside_native_radius=" + (insideTown ? "yes" : "no") + ".");
        Speech::Say(text, Speech::Interrupt, "explorer-character-location");
    }

    void MoveCursor(int right, int forward, bool longStep)
    {
        const unsigned metres = longStep ? Config::ExplorerLongStepMetres()
                                         : Config::ExplorerStepMetres();
        const float step = Bearings::Units(metres);

        // The arrows now walk the screen: up follows the camera and right is a
        // quarter turn from it. This is the frame a player has actually chosen
        // by rotating the camera, and the same frame the clock now speaks.
        Bearings::View view;
        Navigation::ReadView(SelectedCharacter(), view);
        const float forwardX = view.facingKnown ? view.facingX : 0.0f;
        const float forwardZ = view.facingKnown ? view.facingZ : 1.0f;
        float rightX = 0.0f, rightZ = 0.0f;
        Bearings::CameraRight(forwardX, forwardZ, rightX, rightZ);

        g_x += (forwardX * static_cast<float>(forward) +
                rightX * static_cast<float>(right)) * step;
        g_z += (forwardZ * static_cast<float>(forward) +
                rightZ * static_cast<float>(right)) * step;
        g_townKnown = false;

        Ogre::Vector3 point = Cursor();
        if (Navigation::PutOnFloor(point, g_floor))
        {
            g_y = point.y;
        }

        FocusCamera();
        ScheduleAnnouncement(std::string());
    }

    void Recentre(bool announce)
    {
        g_explainFocusIssue = false;
        Character* selected = SelectedCharacter();
        if (selected == NULL)
        {
            Speech::Say(L10n::T("hud.no_character"), Speech::Interrupt,
                        "explorer-no-character");
            return;
        }
        const Ogre::Vector3 origin = selected->getPosition();
        g_x = origin.x;
        g_y = origin.y;
        g_z = origin.z;
        g_floor = selected->getFloor();
        g_townKnown = false;
        if (::ou != NULL && ::ou->player != NULL)
        {
            ::ou->player->setCurrentFloor(g_floor);
        }
        FocusCamera();
        if (announce)
        {
            ScheduleAnnouncement(
                L10n::Format("explorer.recentred", selected->getName()));
        }
    }

    void ChangeFloor(int step)
    {
        if (::ou == NULL || ::ou->player == NULL)
        {
            return;
        }
        // Set it and then ask what was accepted, rather than assuming. Kenshi
        // owns how many floors a place has, and a floor the mod announced but
        // the game refused would be a lie the player has no way to check.
        const int previousFloor = g_floor;
        const float previousY = g_y;
        g_explainFocusIssue = false;
        ::ou->player->setCurrentFloor(g_floor + step);
        g_floor = ::ou->player->getCurrentFloor();

        Ogre::Vector3 point = Cursor();
        if (Navigation::PutOnFloor(point, g_floor))
        {
            g_y = point.y;
            FocusCamera();
        }
        else
        {
            ::ou->player->setCurrentFloor(previousFloor);
            g_floor = previousFloor;
            ScheduleAnnouncement(L10n::T("explorer.floor_unavailable"));
            return;
        }

        std::string text;
        if (g_floor > 0)
        {
            text = L10n::Format("sonar.floor",
                Text::Number(static_cast<unsigned long long>(g_floor)));
        }
        else if (g_floor < 0)
        {
            text = L10n::Format("sonar.floor_below_ground",
                Text::Number(static_cast<unsigned long long>(-g_floor)));
        }
        else
        {
            text = L10n::T("explorer.floor_ground");
        }
        Log::Write("Explorer: floor " + Text::Signed(previousFloor) + " -> " +
                   Text::Signed(g_floor) + ", y " + Scaled(previousY) + " -> " +
                   Scaled(g_y) + " (thousandths). Nearby and view filter this floor.");
        ScheduleAnnouncement(text);
    }

    // Sends whoever is selected to the cursor's ground position.
    //
    // This is what the explorer can do that the list cannot: the destination
    // does not have to be a thing. Walking to a patch of open ground is most of
    // what moving around Kenshi actually is, and until now a blind player could
    // only travel from one named object to another.
    //
    // Nearby objects are deliberately irrelevant here. Proximity is not focus:
    // using the nearest object made a four-metre ground step claim distant beds,
    // upper-floor furniture and object pivots the camera was not pointing at.
    // Named targets remain the sonar's job; this cursor's unique job is reaching
    // an arbitrary piece of terrain.
    bool Order()
    {
        Character* who = SelectedCharacter();
        if (who == NULL || ::ou == NULL || ::ou->player == NULL)
        {
            Speech::Say(L10n::T("hud.no_character"), Speech::Interrupt,
                        "explorer-no-character");
            return false;
        }

        Bearings::View from;
        Navigation::ReadView(who, from);
        const std::string where = WhereCursor(from);
        return Navigation::OrderToPoint(who, Cursor(), g_floor, where);
    }

    bool SyncCameraCursor()
    {
        Bearings::View view;
        if (!Listener::Read(view)) return false;
        if (!g_hasCursor)
        {
            g_sayLocation = true;
            g_explainFocusIssue = false;
            g_stairAuditPending = true;
            Log::Write("Explorer: cursor initialised at the camera centre.");
        }
        if (g_x != view.x || g_z != view.z || g_floor != view.floor)
            g_townKnown = false;
        g_x = view.x;
        g_y = view.y;
        g_z = view.z;
        g_floor = view.floor;
        g_hasCursor = true;
        return true;
    }

    bool EnsureCursor()
    {
        if (SelectedCharacter() == NULL || ::ou == NULL || ::ou->player == NULL)
        {
            Speech::Say(L10n::T("hud.no_character"), Speech::Interrupt,
                        "explorer-no-character");
            return false;
        }
        if (SyncCameraCursor()) return true;
        Speech::Say(L10n::T("camera.unavailable"), Speech::Interrupt, "explorer-camera");
        return false;
    }
}

namespace Explorer
{
    void CancelLocationTap()
    {
        g_locationTapArmed = false;
        g_locationDoubleTap = false;
    }

    void ObserveWorldPress(int keyCode, bool shift, bool control, bool alt,
                           bool worldAvailable)
    {
        if (!worldAvailable)
        {
            CancelLocationTap();
            return;
        }
        if (keyCode == OIS::KC_LMENU || keyCode == OIS::KC_RMENU ||
            keyCode == OIS::KC_LSHIFT || keyCode == OIS::KC_RSHIFT ||
            keyCode == OIS::KC_LCONTROL || keyCode == OIS::KC_RCONTROL) return;
        const Keys::Action action = Keys::GameplayOf(keyCode, shift, control, alt);
        if (action != Keys::LocationReport)
        {
            CancelLocationTap();
            return;
        }
        const DWORD now = GetTickCount();
        g_locationDoubleTap = g_locationTapArmed &&
            now - g_locationTapAt <= Config::SonarDoubleTapMs();
        g_locationTapArmed = !g_locationDoubleTap;
        g_locationTapAt = now;
    }

    bool ProjectWorld(float x, float y, float z, float& screenX, float& screenY)
    {
        // UtilityT::mouseTrace reads InputHandler::mPos and passes it directly
        // to Ogre::Camera::getCameraToViewportRay: normalised [0,1], not pixels.
        std::string failure;
        return ProjectPoint(Ogre::Vector3(x, y, z), 1.0f, 1.0f, screenX, screenY, failure);
    }
    bool ProjectWorld(float x, float y, float z, float& screenX, float& screenY,
        bool& outsideView, std::string& failure)
    {
        failure.clear();
        return ProjectPoint(Ogre::Vector3(x, y, z), 1.0f, 1.0f,
            screenX, screenY, failure, &outsideView);
    }
    void Suspend()
    {
        CancelViewSpeech();
        g_pendingItemSteps.clear();
        if (!g_itemsReady) g_itemActive = false;
        g_explainFocusIssue = false;
        g_reportPending = 0;
        g_reportRetries = 0;
        g_pendingAnnouncement = false;
        g_pendingPrefix.clear();
    }

    void ReleaseItemFocus()
    {
        g_itemActive = false;
        g_pendingItemSteps.clear();
    }

    bool HandleItemKey(int keyCode, bool shift, bool control, bool alt)
    {
        const Keys::Action action = Keys::WorldOf(keyCode, shift, control, alt);
        const Keys::Action verb = Keys::GameplayOf(keyCode, shift, control, alt);
        const bool cycle = action == Keys::ExplorerItemPrevious ||
                           action == Keys::ExplorerItemNext;
        if (!cycle && (!g_itemActive || (action != Keys::Repeat &&
            verb != Keys::SonarOrder && verb != Keys::SonarSteal &&
            verb != Keys::SonarGoTo && verb != Keys::SonarActions &&
            verb != Keys::Describe && verb != Keys::MarkerMenu &&
            verb != Keys::TargetStats))) return false;
        try
        {
            Sonar::ReleaseFocus();
            g_itemActive = true;
            if (g_pendingAnnouncement)
            {
                // Do not cancel the scan and fall back to the previous point
                // when Ctrl+Page arrives before its bounded ray retries finish.
                if (cycle)
                    g_pendingItemSteps.push_back(action == Keys::ExplorerItemNext ? 1 : -1);
                else
                    SayItem(L10n::T("explorer.items_pending"));
                g_explainFocusIssue = false;
                return true;
            }
            Suspend();
            g_itemActive = true;
            if (!CheckCursorItems()) return true;
            if (cycle)
            {
                SelectItem(action == Keys::ExplorerItemNext ? 1 : -1);
                AnnounceItem();
                return true;
            }
            if (!g_hasItem) return true;
            if (action == Keys::Repeat) { AnnounceItem(); return true; }

            Neighbour& item = g_cursorItems[g_itemIndex];
            if (item.staircase)
            {
                SayItem(L10n::T("world.stairs_no_access"));
                return true;
            }
            RootObject* object = CurrentItemObject();
            if (object == NULL)
            {
                SayItem(L10n::Format("explorer.item_gone", item.targetName));
                return true;
            }
            if (verb == Keys::TargetStats)
                TargetInfo::Open(item.handle);
            else if (verb == Keys::MarkerMenu)
                Markers::OpenTarget(item.handle, item.targetName);
            else if (verb == Keys::Describe)
            {
                if (!Descriptions::Open(object)) SayItem(L10n::T("sheet.no_description"));
            }
            else if (verb == Keys::SonarOrder || verb == Keys::SonarSteal ||
                     verb == Keys::SonarGoTo)
                Sonar::OrderTarget(item.handle, item.targetName,
                    verb == Keys::SonarGoTo, shift && verb == Keys::SonarOrder,
                    verb == Keys::SonarSteal);
            else if (verb == Keys::SonarActions)
                Sonar::OpenTargetActions(item.handle, item.targetName);
        }
        catch (...)
        {
            Suspend();
            ClearCursorItems();
            g_itemActive = true;
            Log::Write("Explorer: cursor object command failed; snapshot cleared.");
            SayItem(L10n::T("explorer.items_empty"));
        }
        return true;
    }

    bool HandleKey(int keyCode, bool shift, bool control, bool alt)
    {
        const Keys::Action action = Keys::WorldOf(keyCode, shift, control, alt);
        const Keys::Action verb = Keys::GameplayOf(keyCode, shift, control, alt);
        if (action == Keys::None && verb != Keys::SonarOrder && verb != Keys::SonarGoTo &&
            verb != Keys::LocationReport && verb != Keys::AdjacentRegions) return false;
        try
        {
            Suspend();
            ReleaseItemFocus();
            if (!EnsureCursor()) return true;
            if (verb == Keys::SonarOrder || verb == Keys::SonarGoTo)
            {
                // Ordering keeps both the cursor and the player's pause state.
                Order();
                return true;
            }
            if (verb == Keys::LocationReport)
            {
                const bool selectedLocation = g_locationDoubleTap;
                g_locationDoubleTap = false;
                if (selectedLocation) SpeakSelectedLocation();
                else SpeakLocation();
                return true;
            }
            if (verb == Keys::AdjacentRegions) { RegionMenu::Open(g_x, g_z); return true; }
            switch (action)
            {
            case Keys::Previous: MoveCursor(0, 1, shift); break;
            case Keys::Next: MoveCursor(0, -1, shift); break;
            case Keys::Increase: MoveCursor(1, 0, shift); break;
            case Keys::Decrease: MoveCursor(-1, 0, shift); break;
            case Keys::First: Recentre(true); break;
            case Keys::Last: SpeakView(); break;
            // Match Kenshi: Page Up raises the floor, Page Down lowers it.
            case Keys::SectionPrevious: ChangeFloor(1); break;
            case Keys::SectionNext: ChangeFloor(-1); break;
            case Keys::Repeat:
                g_sayLocation = true;
                g_explainFocusIssue = true;
                ScheduleAnnouncement(std::string());
                break;
            default: break;
            }
        }
        catch (...)
        {
            Suspend();
            ClearCursorItems();
            Log::Write("Explorer: world command failed; controls and pause unchanged.");
        }
        return true;
    }

    void Tick(bool available)
    {
        try
        {
            if (!available || SelectedCharacter() == NULL)
            {
                Suspend();
                return;
            }
            // Native number-key focus and subsequent tracking move the camera
            // without calling Explorer. Read it before rays and before the
            // next arrow, so old free-cursor coordinates cannot pull it back.
            if (!SyncCameraCursor()) { Suspend(); return; }
            SpeakNextSector();
            if (g_reportPending == 0) return;
            --g_reportPending;
            if (g_reportPending != 0) return;

            RootObject* focused = NULL;
            FocusResult result;
            {
                PointerGuard pointer;
                PointMouse();
                result = ReportPointer(focused);
            }
            if (RetryFocus(result) && g_reportRetries < kFocusRetryFrames)
            {
                ++g_reportRetries;
                g_reportPending = 1;
            }
            else if (g_pendingAnnouncement)
            {
                const std::string prefix = g_pendingPrefix;
                g_pendingAnnouncement = false;
                g_pendingPrefix.clear();
                g_reportRetries = 0;
                Announce(prefix, result, focused);
            }
        }
        catch (...)
        {
            Suspend();
            ClearCursorItems();
            Log::Write("Explorer: requested reading failed; cursor retained.");
        }
    }

    void Reset()
    {
        Listener::Tick(false);
        Suspend();
        ClearCursorItems();
        g_hasCursor = false;
        g_pointerLogged = false;
        g_projectionValid = false;
        g_projectionOutside = false;
        g_explainFocusIssue = false;
        g_saidTown.clear();
        g_saidRegion.clear();
        g_saidBiome.clear();
        g_townHere.clear();
        g_townKnown = false;
        g_sayLocation = false;
        CancelLocationTap();
    }
}
