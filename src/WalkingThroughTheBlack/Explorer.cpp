// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Explorer.h"
#include "Bearings.h"
#include "Config.h"
#include "Game.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "Modal.h"
#include "Navigation.h"
#include "Speech.h"
#include "Text.h"
#include "World.h"

#pragma warning(push)
#pragma warning(disable: 4099)
#include <kenshi/util/UtilityT.h>
#pragma warning(pop)

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace
{
    // The cursor itself: three world coordinates and a floor. Not an
    // Ogre::Vector3, and that is the same link-time reason the sonar records in
    // its own file -- a Vector3 that is default-built and then assigned does
    // not link against these import libraries. Three floats can be assigned all
    // day, and the game is handed a Vector3 built from them at the moment it
    // needs one.
    bool g_open = false;
    float g_x = 0.0f;
    float g_y = 0.0f;
    float g_z = 0.0f;
    int g_floor = 0;

    // Where the camera was before the explorer took it, and what it was
    // following. Moving the camera is an action the player did not ask for and
    // cannot see, so it is given back exactly as it was found.
    bool g_cameraSaved = false;
    float g_cameraX = 0.0f;
    float g_cameraY = 0.0f;
    float g_cameraZ = 0.0f;
    bool g_wasTracking = false;
    hand g_tracked;

    // Frames still to wait before asking the game what its pointer is over. The
    // answer is worked out on Kenshi's own mouse path, which does not run
    // inside our hook, so the question is worth asking a frame late.
    unsigned g_reportPending = 0;

    // Extra frames granted to a stalled ray before the explorer gives up and
    // says it cannot tell, rather than a clean answer it does not have. Reset
    // whenever a fresh announcement is scheduled.
    unsigned g_reportRetries = 0;
    bool g_pointerLogged = false;
    bool g_stairAuditPending = false;
    bool g_projectionValid = false;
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
    // Set when the explorer opens and by the repeat key, both of which are
    // requests for the whole answer rather than for what is new in it.
    bool g_sayLocation = false;
    std::vector<std::string> g_viewSpeech;
    size_t g_viewNext = 0;
    std::string g_viewAudit;
    int g_lastFocusResult = -1;
    bool g_repeatFocusStatus = true;

    void CancelViewSpeech()
    {
        g_viewSpeech.clear();
        g_viewNext = 0;
    }

    void SpeakNextSector()
    {
        if (g_viewNext >= g_viewSpeech.size()) return;
        Speech::Say(g_viewSpeech[g_viewNext++], Speech::Queued, "explorer-view-sector");
        if (g_viewNext == g_viewSpeech.size()) CancelViewSpeech();
    }

    struct ViewSector
    {
        unsigned people;
        unsigned animals;
        unsigned objects;
        unsigned towns;
        unsigned stairs;
        ViewSector() : people(0), animals(0), objects(0), towns(0), stairs(0) {}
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

    // The same borrowing, for the camera position the explorer has to put back.
    Ogre::Vector3 SavedCamera()
    {
        Ogre::Vector3 point = ::ou->getCameraPos();
        point.x = g_cameraX;
        point.y = g_cameraY;
        point.z = g_cameraZ;
        return point;
    }

    void FocusCamera()
    {
        if (::ou == NULL || ::ou->player == NULL)
        {
            return;
        }
        CameraClass* camera = ::ou->player->getCamera();
        if (camera != NULL)
        {
            // PlayerInterface::focusCamera only gives the camera a destination;
            // its easing update does not advance while this explorer has the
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
                      float& pixelX, float& pixelY, std::string& failure)
    {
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
    // buys the native scan and nothing else.
    //
    // Only the pointer position is ever written. The buttons are never touched:
    // a click the player did not ask for is an order given in their name.
    //
    // Runtime measurement settled the ambiguous field names: a stationary
    // pointer at screen centre has mPos 0,0 and mPosAbs 960,540. mPos is mouse
    // motion, not a normalised position, so it must remain untouched; only the
    // absolute pixel coordinate belongs to this operation.
    void PointMouse()
    {
        g_projectionValid = false;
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
                          g_pointerX, g_pointerY, g_projectionFailure))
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

    // Ground requires a measured surface at the aim. A hit short of it hides
    // the view; a miss, invalid result or disabled ray establishes nothing.
    enum FocusResult
    {
        FocusUnknown,
        FocusGround,
        FocusObject,
        FocusObscured
    };

    // What is at the cursor, or whether that could even be asked this frame.
    //
    // The physics ray decides. The native mouse scan is kept beside it in the
    // log as a comparison and nothing more: it remains the only path that
    // would ever hand the mod Kenshi's own order names instead of L10n's, so
    // it is worth watching even while it answers nothing.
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
            return FocusUnknown;
        }
        if (!g_projectionValid)
        {
            Log::Write("Explorer: no ray was cast because " +
                       (g_projectionFailure.empty()
                            ? std::string("projection failed")
                            : g_projectionFailure) + ".");
            return FocusUnknown;
        }

        const float tolerance =
            Bearings::Units(Config::ExplorerFocusToleranceMetres());

        Trace trace;
        RunTrace(g_pointerX, g_pointerY, trace);

        std::string native = "not asked for";
        if (Config::ExplorerMousePointer())
        {
            RootObject* before = ::ou->player->selectedObject.isValid()
                ? ::ou->player->selectedObject.getRootObject() : NULL;
            // The HUD tick that calls us runs after Kenshi's own player-control
            // pass, and gameplay control is deliberately disabled while
            // exploring, so the native scan has to be asked for by hand. No
            // mouse-button state is changed: this can focus, it cannot order.
            ::ou->player->mouseScan();
            RootObject* after = ::ou->player->selectedObject.isValid()
                ? ::ou->player->selectedObject.getRootObject() : NULL;
            native =
                (before != NULL ? before->getName() : std::string("nothing")) +
                " to " +
                (after != NULL ? after->getName() : std::string("nothing")) +
                " with " +
                Text::Number(::ou->player->contextMenu.orders.size()) +
                " orders";
        }

        // A trace that gave up answered nothing, not "nothing is there" --
        // treating the two alike is exactly the false negative a stalled
        // frame under a rapid burst of key presses produced in play.
        FocusResult result;
        if (trace.aborted || !trace.hit || _finite(trace.offset) == 0)
        {
            result = FocusUnknown;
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
                result = !trace.hasObject && _finite(trace.normalY) != 0 &&
                         trace.normalY > 0.0f &&
                         UtilityT::getFloorNumber(trace.group) == g_floor
                             ? FocusGround : FocusUnknown;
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
            result = FocusUnknown;
        }

        Log::Write("Explorer: aimed at pixel " +
                   Text::Signed(static_cast<long long>(g_pointerX)) + "," +
                   Text::Signed(static_cast<long long>(g_pointerY)) + "; " +
                   TraceText(trace) + "; tolerance " +
                   Text::Signed(static_cast<long long>(tolerance)) +
                   " units; native scan " + native + "; result " +
                   (result == FocusObject ? "object " + object->getName()
                    : result == FocusGround ? std::string("ground")
                    : result == FocusObscured ? std::string("obscured")
                                            : std::string("unknown")) + ".");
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

    // The region the cursor itself stands in.
    //
    // getBiome takes the position it is asked about, which is the whole reason
    // any of this is possible from here: this is the cursor's own region and
    // not the player's, so walking the cursor over a border is a thing the
    // explorer can report.
    std::string RegionHere()
    {
        if (::ou == NULL || ::ou->zoneMgr == NULL)
        {
            return std::string();
        }
        GameData* biome = ::ou->zoneMgr->getBiome(Cursor());
        return biome != NULL ? biome->name : std::string();
    }

    // The settlement and the region as one spoken clause, in the sonar's words
    // and the sonar's order. Empty when neither is known, which the two callers
    // answer differently: a reading says nothing more, and the location key has
    // to say that it cannot tell.
    std::string LocationText(const std::string& town, const std::string& region)
    {
        std::string text;
        if (!town.empty())
        {
            text = L10n::Format("sonar.in_town", town);
        }
        if (!region.empty())
        {
            text = Bearings::Append(text, L10n::Format("sonar.region", region));
        }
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

    // Where in the world the cursor is: the settlement, then the region.
    //
    // Both are said in the sonar's words, through the sonar's keys, and in the
    // sonar's order. That is not tidiness. A player who has learned "In The
    // Hub. Region Swampfeeder Canyon." from Alt+A must not be handed a second
    // phrasing for the same two facts by Alt+E, because the only thing a
    // difference in wording can mean to somebody who cannot see is that the
    // two disagree.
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
        const std::string region = RegionHere();

        Log::Write("Explorer: location town '" + town + "' (point " +
                   (asked ? "'" + fromPoint + "'" : std::string("not asked")) +
                   ", object " +
                   (vouched ? "'" + fromObject + "'"
                            : std::string("nothing vouched")) +
                   "), region '" + region + "'; last said town '" + g_saidTown +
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
            !region.empty() && (always || region != g_saidRegion);

        // Only a region that was actually read is remembered, for the same
        // reason `known` guards the town above: an empty answer here means the
        // zone manager could not be asked, not that the cursor left the map.
        // Writing that emptiness down would make the next successful reading
        // announce the region again as though a border had been crossed --
        // which is exactly the news this clause exists to carry, spoken about
        // a crossing that never happened.
        if (!region.empty())
        {
            g_saidRegion = region;
        }

        // The thrift is applied HERE and not inside LocationText, because the
        // location key shares that helper and must never be filtered: it is a
        // question, and a question is answered in full or it is not answered.
        return Bearings::Append(
            spokenTown,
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

    std::string DescribeGround(const Bearings::View& from)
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
        return Bearings::Append(said, WhereCursor(from));
    }

    // What gets said when the retries in Tick ran out and the ray still never
    // gave a clean answer. Never "open ground": the cursor's own position is
    // still known and still spoken, but that is the last thing this frame is
    // sure of.
    std::string DescribeUnknown(const Bearings::View& from)
    {
        return Bearings::Append(L10n::T("explorer.unknown"), WhereCursor(from));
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
        Neighbour() : staircase(false) {}
        float distance;
        float height;
        std::string name;

        // How many further things share this name, all of them further away.
        //
        // Kenshi gives its generic townsfolk one name between them, so a
        // corner of a bar reads "Drunken Bar Thug, 1 metre. Drunken Bar Thug,
        // 2 metres" -- two different people, and no way to hear that from the
        // words. Collapsing them is not deduplication, because there is
        // nothing duplicated: it is saying "and one more" instead of the same
        // noun twice, which is what a person would say. It also frees the
        // other slots in a short list for things that are actually different.
        unsigned extra;
    };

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
               Neighbour& out)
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
        out.distance = std::sqrt(flat * flat + dy * dy);
        out.height = dy;
        out.extra = 0;
        out.name = World::DescribeObject(object);
        if (out.name.empty())
        {
            out.name = L10n::T("sonar.unnamed");
        }
        return true;
    }

    void Collect(lektor<RootObject*>& found, float reach, float rise,
                 RootObject* focused, Character* selected,
                 std::set<RootObject*>& seen,
                 std::vector<Neighbour>& out, bool judgeBuildings)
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

            // The same judgement the sonar applies, for the same reason and
            // through the same code: on a wooden deck an unjudged scan reads
            // out the planks, the mats and the invisible sit-here markers.
            if (judgeBuildings)
            {
                std::string why;
                Building* building = dynamic_cast<Building*>(object);
                const bool door = building != NULL &&
                    (building->doorStuff() != NULL || building->isDoor());
                if (!World::IsInteractableBuilding(object, why) ||
                    (!door && World::IsResource(object->getName())))
                {
                    continue;
                }
            }

            Neighbour neighbour;
            if (InBox(object, reach, rise, neighbour))
            {
                out.push_back(neighbour);
            }
        }
    }

    std::string DescribeNearby(RootObject* focused)
    {
        const unsigned wanted = Config::ExplorerNearbyMax();
        if (wanted == 0 || ::ou == NULL || ::ou->player == NULL)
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
        const int maximum = static_cast<int>(wanted) * 8;
        Character* selected = SelectedCharacter();
        const Ogre::Vector3 centre = Cursor();

        std::set<RootObject*> seen;
        std::vector<Neighbour> neighbours;

        lektor<RootObject*> people;
        ::ou->getCharactersWithinSphere(people, centre, sphere, sphere / 3.0f,
                                        sphere / 10.0f, maximum, maximum,
                                        selected);
        Collect(people, reach, rise, focused, selected, seen, neighbours,
                false);

        const itemType kinds[] =
            { ITEM, WEAPON, CROSSBOW, ARMOUR, CONTAINER, BUILDING };
        for (size_t i = 0; i < sizeof(kinds) / sizeof(kinds[0]); ++i)
        {
            lektor<RootObject*> found;
            ::ou->getObjectsWithinSphere(found, centre, sphere, kinds[i],
                                         maximum, selected);
            Collect(found, reach, rise, focused, selected, seen, neighbours,
                    kinds[i] == BUILDING);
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
            neighbour.name = stairs[i].name;
            neighbour.extra = 0;
            neighbours.push_back(neighbour);
        }

        std::sort(neighbours.begin(), neighbours.end(), ByNeighbour());

        // Sorted by distance first, so the survivor of each name is the
        // nearest one and the count hangs off the one worth walking to.
        std::vector<Neighbour> named;
        std::map<std::string, size_t> firstSeen;
        for (size_t i = 0; i < neighbours.size(); ++i)
        {
            const std::map<std::string, size_t>::iterator at =
                firstSeen.find(neighbours[i].name);
            if (at == firstSeen.end())
            {
                firstSeen[neighbours[i].name] = named.size();
                named.push_back(neighbours[i]);
            }
            else
            {
                ++named[at->second].extra;
            }
        }
        neighbours.swap(named);

        Log::Write("Explorer: " + Text::Number(neighbours.size()) +
                   " things within " +
                   Text::Signed(static_cast<long long>(reach)) + " by " +
                   Text::Signed(static_cast<long long>(rise)) +
                   " units of the cursor.");
        if (neighbours.empty())
        {
            return std::string();
        }

        std::string list;
        const size_t count = neighbours.size() < wanted
            ? neighbours.size() : static_cast<size_t>(wanted);
        for (size_t i = 0; i < count; ++i)
        {
            // Distance and height travel with each name, and the distance is
            // what turns this from a yes-or-no into something to steer by:
            // sweeping the cursor towards somebody now reads three metres,
            // two, one. That is a bearing a blind player can follow, and it
            // is also what keeps a roomier box honest -- the discarded
            // proximity search said "Camp Bed" flatly, with no distance and
            // no height, which is what made it a claim about the cursor
            // rather than a report about its surroundings.
            std::string one = neighbours[i].name;
            const unsigned metres = Bearings::Metres(neighbours[i].distance);
            one = L10n::Format("explorer.nearby_join", one,
                metres == 0
                    ? L10n::T(neighbours[i].staircase ? "world.stairs_close" : "explorer.at_cursor")
                    : L10n::Format(metres == 1 ? "sonar.distance_one"
                                               : "sonar.distance_many",
                                   Text::Number(metres)));
            const std::string height = Bearings::Height(neighbours[i].height);
            if (!height.empty())
            {
                one = L10n::Format("explorer.nearby_join", one, height);
            }
            if (neighbours[i].extra > 0)
            {
                one = L10n::Format("explorer.nearby_join", one,
                    L10n::Format("explorer.nearby_more",
                        Text::Number(static_cast<unsigned long long>(
                            neighbours[i].extra))));
            }
            // Entries are separated by a full stop and their own parts by
            // commas, so a listener can hear where one thing ends.
            list = Bearings::Append(list, one);
        }
        return L10n::Format("explorer.nearby", list);
    }

    // What the ray landed on, and nothing else. Empty for ground and for a
    // frame that could not answer.
    std::string DescribeFocus(FocusResult result, RootObject* focused)
    {
        if (result != FocusObject || focused == NULL || !focused->isValid())
        {
            return std::string();
        }
        return World::DescribeObject(focused);
    }

    // Where the cursor is standing and what it is standing on: the ground, its
    // height, the clock position and the distance.
    //
    // Said LAST, after the things. This is the setting and they are the
    // subject: a player sweeping a cursor across a bar wants to hear that
    // somebody is two metres away before they hear which patch of dirt the
    // cursor is on, and a line that opens with "open ground" has spent its
    // first words on the least useful thing it knows. The context still gets
    // said, every time -- it is moved, not dropped.
    std::string DescribePlace(const Bearings::View& from, FocusResult result)
    {
        // Status is repeated on request, or when it changes. The cursor's
        // position remains audible on every step; silence never means ground.
        const bool sayStatus = g_repeatFocusStatus || g_sayLocation ||
                               g_lastFocusResult != static_cast<int>(result);
        g_repeatFocusStatus = false;
        g_lastFocusResult = static_cast<int>(result);
        if (result == FocusObscured)
        {
            return Bearings::Append(sayStatus ? L10n::T("explorer.obscured")
                                             : std::string(), WhereCursor(from));
        }
        if (result == FocusUnknown)
        {
            return sayStatus ? DescribeUnknown(from) : WhereCursor(from);
        }
        if (result == FocusGround)
        {
            return DescribeGround(from);
        }
        return WhereCursor(from);
    }

    void Announce(const std::string& prefix, FocusResult result,
                  RootObject* focused)
    {
        Bearings::View from;
        Navigation::ReadView(SelectedCharacter(), from);

        // Subject before setting: whatever the camera line has to say, then
        // what the ray touched, then what is around it, and the ground and the
        // position last.
        //
        // The nearby set is spoken even when the ray answered cleanly, and
        // especially when it did not: "open ground" with three people two
        // metres away is the case this exists for, and it is exactly the case
        // the ray reports most confidently.
        std::string text = Bearings::Append(prefix,
                                            DescribeFocus(result, focused));
        text = Bearings::Append(text, DescribeNearby(focused));
        text = Bearings::Append(text, DescribePlace(from, result));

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
        CancelViewSpeech();
        if (!Config::ExplorerMousePointer())
        {
            // Nothing steers the ray without this: see PointMouse. With it
            // off, only the position and nearby query remain established.
            g_reportPending = 0;
            g_reportRetries = 0;
            g_pendingAnnouncement = false;
            g_pendingPrefix.clear();
            Announce(prefix, FocusUnknown, NULL);
            return;
        }
        PointMouse();
        g_pendingPrefix = prefix;
        g_pendingAnnouncement = true;
        g_reportPending = 2;
        g_reportRetries = 0;
    }

    // Six equal screen regions, independent of label placement and of where
    // the selected character stands. Top is background, bottom foreground.
    // Like the old view, this is a frustum query, not an occlusion guarantee.
    int ScreenSector(CameraClass* camera, const Ogre::Vector3& position)
    {
        if (!camera->isVisible(position)) return -1;
        float x = 0.0f, y = 0.0f;
        std::string failure;
        if (!ProjectPoint(position, 1.0f, 1.0f, x, y, failure)) return -1;
        const int column = x < 1.0f / 3.0f ? 0 : x < 2.0f / 3.0f ? 1 : 2;
        return (y < 0.5f ? 0 : 3) + column;
    }

    void CountViewObjects(const lektor<RootObject*>& found, bool people,
                          bool buildings, CameraClass* camera,
                          Character* selected, std::set<RootObject*>& counted,
                          ViewSector* sectors)
    {
        for (size_t i = 0; i < found.size(); ++i)
        {
            RootObject* object = found[static_cast<unsigned int>(i)];
            if (object == NULL || !object->isValid() || object == selected ||
                !object->getVisible() || counted.find(object) != counted.end())
            {
                continue;
            }
            if (object->getFloor() != g_floor)
            {
                g_viewAudit += "floor skipped " + object->getName() + " floor " +
                    Text::Signed(object->getFloor()) + "\n";
                continue;
            }
            if (buildings)
            {
                std::string why;
                if (!World::IsInteractableBuilding(object, why) &&
                    !World::IsResource(object->getName())) continue;
            }
            const int sector = ScreenSector(camera, object->getPosition());
            if (sector < 0) continue;
            counted.insert(object);
            Character* character = people ? dynamic_cast<Character*>(object) : NULL;
            const bool animal = character != NULL && character->isAnimal() != NULL;
            if (animal) ++sectors[sector].animals;
            else if (people) ++sectors[sector].people;
            else ++sectors[sector].objects;
            g_viewAudit += "sector " + Text::Signed(sector) +
                       (animal ? " animal " : people ? " person " : " object ") +
                       object->getName() + " floor " + Text::Signed(object->getFloor()) + "\n";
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
            if (Bearings::Distance(from.x, from.z, position.x, position.z) > radius)
                continue;
            if (!Navigation::PutOnFloor(position, 0))
            {
                partial = true;
                continue;
            }
            const int sector = ScreenSector(camera, position);
            if (sector < 0) continue;
            counted.insert(town);
            ++sectors[sector].towns;
            g_viewAudit += "sector " + Text::Signed(sector) +
                          " settlement " + town->getKnownName() + "\n";
        }
    }

    std::string ViewCount(unsigned count, const char* singular, const char* plural)
    {
        return count == 0 ? std::string() :
            L10n::Format(count == 1 ? singular : plural, Text::Number(count));
    }

    std::string JoinViewCounts(const std::string& first, const std::string& second)
    {
        if (first.empty()) return second;
        if (second.empty()) return first;
        return L10n::Format("explorer.view_join", first, second);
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
            Speech::Say(L10n::T("explorer.view_unavailable"), Speech::Queued,
                        "explorer-view");
            return;
        }
        ViewSector sectors[6];
        std::set<RootObject*> counted;
        bool partial = false;
        const Ogre::Vector3 at = Cursor();
        const float radius = Bearings::Units(Config::SonarRadiusMetres());
        const int cap = static_cast<int>(Config::SonarMaxResults());
        g_viewAudit = "cursor " + Scaled(at.x) + "," +
                   Scaled(at.y) + "," + Scaled(at.z) +
                   " (thousandths), radius " +
                   Text::Number(Config::SonarRadiusMetres()) + " metres, floor " +
                   Text::Signed(g_floor) + "\n";

        lektor<RootObject*> characters;
        ::ou->getCharactersWithinSphere(characters, at, radius, radius, 0.0f,
                                        cap, cap, NULL);
        partial = characters.size() >= static_cast<size_t>(cap);
        CountViewObjects(characters, true, false, camera, selected, counted, sectors);
        const itemType kinds[] = { BUILDING, ITEM, WEAPON, CROSSBOW, ARMOUR, CONTAINER };
        for (size_t i = 0; i < sizeof(kinds) / sizeof(kinds[0]); ++i)
        {
            lektor<RootObject*> objects;
            const bool buildings = kinds[i] == BUILDING;
            const int limit = buildings ? cap * 10 : cap;
            ::ou->getObjectsWithinSphere(objects, at, radius, kinds[i], limit, NULL);
            if (objects.size() >= static_cast<size_t>(limit)) partial = true;
            CountViewObjects(objects, false, buildings, camera, selected, counted, sectors);
        }
        Bearings::View from;
        Navigation::ReadView(selected, from);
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
            const int sector = ScreenSector(camera, position);
            if (sector < 0) continue;
            ++sectors[sector].stairs;
            g_viewAudit += "sector " + Text::Signed(sector) + " " + stairs[i].name + "\n";
        }
        CountViewTowns(camera, from, sectors, partial);

        const char* columns[] = { "explorer.view_left", "explorer.view_centre",
                                  "explorer.view_right" };
        std::string text;
        for (int row = 0; row < 2; ++row)
        {
            bool firstInRow = true;
            for (int column = 0; column < 3; ++column)
            {
                const ViewSector& sector = sectors[row * 3 + column];
                std::string counts = JoinViewCounts(
                    ViewCount(sector.people, "explorer.view_person", "explorer.view_people"),
                    ViewCount(sector.objects, "explorer.view_object", "explorer.view_objects"));
                counts = JoinViewCounts(counts,
                    ViewCount(sector.animals, "explorer.view_animal", "explorer.view_animals"));
                counts = JoinViewCounts(counts,
                    ViewCount(sector.stairs, "explorer.view_stair", "explorer.view_stairs"));
                counts = JoinViewCounts(counts,
                    ViewCount(sector.towns, "explorer.view_town", "explorer.view_towns"));
                if (counts.empty()) continue;
                const std::string part = L10n::Format(columns[column], counts);
                const std::string line = firstInRow ? L10n::Format(row == 0
                    ? "explorer.view_background" : "explorer.view_foreground", part) : part;
                firstInRow = false;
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

    // The location key: settlement and region, on demand and on their own.
    //
    // Deliberately not a re-announcement of the whole line. The player pressing
    // this has already heard what is at the cursor -- they heard it when they
    // stepped onto it -- and is asking the one question the reading holds back.
    // Answering with the object, the neighbours, the ground and the bearing all
    // over again would bury the answer inside the line the question was asked
    // about.
    //
    // It fires no ray. The region is read straight from the cursor, which costs
    // nothing and is true whatever the ray last managed; the town is whatever
    // the last reading established, because that is the only evidence there is
    // and asking again this frame would produce the same answer from the same
    // source. Over open ground there is no town to give and none is invented:
    // falling back to the player's own would be a claim about a point the mod
    // has not measured, which is the whole reason the settlement question is
    // still open.
    void SpeakLocation()
    {
        CancelViewSpeech();
        const std::string town = g_townKnown ? g_townHere : std::string();
        const std::string region = RegionHere();
        std::string text = LocationText(town, region);

        // The one caller that has to speak when it knows nothing. A reading
        // that finds no location simply says less; a key pressed to ask where
        // you are must not answer with silence, which is indistinguishable
        // from a key that did not register.
        if (text.empty())
        {
            text = L10n::T("explorer.location_unknown");
        }

        Log::Write("Explorer: location asked for; town '" + town +
                   (g_townKnown ? "' (known)" : "' (not determinable)") +
                   ", region '" + region + "'.");
        Speech::Say(text, Speech::Interrupt, "explorer-location");
    }

    void MoveCursor(int east, int north, bool longStep)
    {
        const unsigned metres = longStep ? Config::ExplorerLongStepMetres()
                                         : Config::ExplorerStepMetres();
        const float step = Bearings::Units(metres);

        // The arrows now walk the screen: up follows the camera and right is a
        // quarter turn from it. This is the frame a player has actually chosen
        // by rotating the camera, and the same frame the clock now speaks.
        Bearings::View view;
        Navigation::ReadView(SelectedCharacter(), view);
        float forwardX = view.facingKnown ? view.facingX : 0.0f;
        float forwardZ = view.facingKnown ? view.facingZ : 1.0f;
        const float rightX = forwardZ;
        const float rightZ = -forwardX;

        g_x += (forwardX * static_cast<float>(north) +
                rightX * static_cast<float>(east)) * step;
        g_z += (forwardZ * static_cast<float>(north) +
                rightZ * static_cast<float>(east)) * step;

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
        g_repeatFocusStatus = true;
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
        g_repeatFocusStatus = true;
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

    void RestoreCamera()
    {
        if (!g_cameraSaved || ::ou == NULL || ::ou->player == NULL)
        {
            g_cameraSaved = false;
            return;
        }
        CameraClass* camera = ::ou->player->getCamera();
        if (camera != NULL)
        {
            camera->teleport(SavedCamera());
        }
        if (g_wasTracking && g_tracked.isValid())
        {
            RootObject* object = g_tracked.getRootObject();
            if (object != NULL)
            {
                ::ou->player->startTrackCharacter(object);
            }
        }
        g_cameraSaved = false;
        g_wasTracking = false;
        g_tracked.setNull();
    }

    void RestoreAll()
    {
        CancelViewSpeech();
        RestoreCamera();
        Modal::Abandon();
        g_reportPending = 0;
        g_reportRetries = 0;
        g_pendingAnnouncement = false;
        g_pendingPrefix.clear();
    }

    void Close(bool announce, int closingKey)
    {
        if (!g_open) return;
        g_open = false;
        CancelViewSpeech();
        // The camera goes back before the world starts moving again: it is the
        // explorer's own borrowing and nobody else knows it happened.
        RestoreCamera();
        g_reportPending = 0;
        g_reportRetries = 0;
        g_pendingAnnouncement = false;
        g_pendingPrefix.clear();
        Modal::Leave(closingKey);
        Log::Write("Explorer: closed.");
        if (announce)
        {
            Speech::Say(L10n::T("explorer.closed"), Speech::Interrupt,
                        "explorer-close");
        }
    }
}

namespace Explorer
{
    bool IsOpen()
    {
        return g_open;
    }

    void Open()
    {
        try
        {
            if (g_open || ::ou == NULL || ::ou->player == NULL) return;

            Character* selected = SelectedCharacter();
            if (selected == NULL)
            {
                Speech::Say(L10n::T("hud.no_character"), Speech::Interrupt,
                            "explorer-no-character");
                return;
            }

            // Paused for the same reason the list is: what is being read has to
            // hold still long enough to be read. The camera is handed back on
            // the way out for the same reason it is taken here -- it belongs to
            // the player, who did not ask for it to move.
            if (!Modal::Enter("the explorer")) return;

            const Ogre::Vector3 centre = ::ou->player->getCameraCenter();
            g_cameraX = centre.x;
            g_cameraY = centre.y;
            g_cameraZ = centre.z;
            g_wasTracking = ::ou->player->isTrackingCharacter();
            g_tracked = ::ou->player->trackedCharacterHandle;
            g_cameraSaved = true;
            if (g_wasTracking)
            {
                ::ou->player->stopTrackCharacter();
            }

            g_open = true;
            g_lastFocusResult = -1;
            g_repeatFocusStatus = true;
            g_pointerLogged = false;
            g_stairAuditPending = true;
            // Forgotten on the way in, so the first reading of a session always
            // says where the player is. The thrift is there to keep a sweep
            // terse, not to withhold the answer from somebody who has just
            // opened the explorer.
            g_saidTown.clear();
            g_saidRegion.clear();
            g_townHere.clear();
            g_townKnown = false;
            g_sayLocation = true;
            Recentre(false);
            Log::Write("Explorer: opened on " + selected->getName() + ".");
            ScheduleAnnouncement(L10n::T("explorer.open"));
        }
        catch (...)
        {
            RestoreAll();
            g_open = false;
            Log::Write("Explorer: failed while opening; the world is as it was.");
            Speech::Say(L10n::T("explorer.unavailable"), Speech::Interrupt,
                        "explorer-unavailable");
        }
    }

    void Refresh(const std::string& prefix)
    {
        if (!g_open) return;
        g_repeatFocusStatus = true;
        ScheduleAnnouncement(prefix);
    }

    void HandleKey(int keyCode, bool shift, bool control, bool alt)
    {
        try
        {
            if (!g_open) return;

            const Keys::Action verb =
                Keys::GameplayOf(keyCode, shift, control, alt);
            // Read without the shift flag on purpose: here shift means a longer
            // step, not a different verb, and Keys::Of would turn a shifted
            // "next" into "previous".
            const Keys::Action action = Keys::Of(keyCode, false);

            if (action == Keys::Back || verb == Keys::Explorer)
            {
                Close(true, keyCode);
                return;
            }
            if (verb == Keys::SonarOrder)
            {
                if (Order())
                {
                    // The order was the errand, and leaving this open would
                    // leave the world frozen with an order waiting inside it.
                    Close(false, keyCode);
                }
                return;
            }
            if (action == Keys::Previous) { MoveCursor(0, 1, shift);  return; }
            if (action == Keys::Next)     { MoveCursor(0, -1, shift); return; }
            if (action == Keys::Increase) { MoveCursor(1, 0, shift);  return; }
            if (action == Keys::Decrease) { MoveCursor(-1, 0, shift); return; }
            if (action == Keys::First)    { Recentre(true); return; }
            if (action == Keys::Last)     { SpeakView();    return; }
            if (action == Keys::SectionNext)     { ChangeFloor(1);  return; }
            if (action == Keys::SectionPrevious) { ChangeFloor(-1); return; }
            if (verb == Keys::LocationReport)
            {
                SpeakLocation();
                return;
            }
            if (action == Keys::Repeat)
            {
                // Repeat means say all of it again, location included.
                // Otherwise the key would answer a request to hear the line
                // once more with a shorter line than the one it is repeating,
                // which is the one thing a repeat key must never do.
                g_sayLocation = true;
                ScheduleAnnouncement(std::string());
                return;
            }
        }
        catch (...)
        {
            Log::Write("Explorer: failed while moving the cursor; closing it safely.");
            Close(false, 0);
        }
    }

    void Tick()
    {
        try
        {
            if (!g_open) return;

            // Kenshi writes its own pointer from the mouse every frame, so
            // ours has to be written every frame as well. Once camera
            // movement has settled, ReportPointer repeats the native scan
            // with these projected coordinates.
            PointMouse();
            SpeakNextSector();
            if (g_reportPending > 0)
            {
                --g_reportPending;
                if (g_reportPending == 0)
                {
                    RootObject* focused = NULL;
                    const FocusResult result = ReportPointer(focused);
                    if (result == FocusUnknown &&
                        g_reportRetries < kFocusRetryFrames)
                    {
                        // The ray did not answer; ask again next frame
                        // instead of speaking a guess.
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
            }
        }
        catch (...)
        {
            Log::Write("Explorer: failed while holding the cursor; closing it safely.");
            Close(false, 0);
        }
    }

    void Reset()
    {
        if (g_open)
        {
            Close(false, 0);
        }
        else
        {
            RestoreAll();
        }
        g_pointerLogged = false;
        g_saidTown.clear();
        g_saidRegion.clear();
        g_townHere.clear();
        g_townKnown = false;
        g_sayLocation = false;
    }
}
