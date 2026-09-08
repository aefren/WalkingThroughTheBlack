// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.

#include "Camera.h"
#include "Bearings.h"
#include "Config.h"
#include "Game.h"
#include "Keys.h"
#include "L10n.h"
#include "Log.h"
#include "Speech.h"
#include "Text.h"

#include <cmath>
#include <cstdlib>
#include <string>

namespace
{
    const float kPi = 3.14159265358979323846f;

    CameraClass* Get()
    {
        if (::ou == NULL || ::ou->player == NULL)
        {
            return NULL;
        }
        CameraClass* camera = ::ou->player->getCamera();
        return camera != NULL && camera->isInitialised() ? camera : NULL;
    }

    std::string Whole(float value)
    {
        if (_finite(value) == 0)
        {
            return std::string("non-finite");
        }
        return Text::Signed(static_cast<long long>(value));
    }

    std::string Thousandths(float value)
    {
        if (_finite(value) == 0)
        {
            return std::string("non-finite");
        }
        return Text::Signed(static_cast<long long>(value * 1000.0f));
    }

    // The camera's own direction, unit length. Everything this module reports
    // comes from here rather than from the yaw and pitch fields: those are a
    // recovered header's bare floats of unknown convention, and this is the
    // direction the game itself hands out -- the same one Navigation already
    // measures every clock position from.
    bool ReadFacing(CameraClass* camera, float& x, float& y, float& z)
    {
        const Ogre::Vector3 facing = camera->getFacingDirection();
        const float length = std::sqrt(facing.x * facing.x +
                                       facing.y * facing.y +
                                       facing.z * facing.z);
        if (_finite(length) == 0 || length < 0.001f)
        {
            return false;
        }
        x = facing.x / length;
        y = facing.y / length;
        z = facing.z / length;
        return true;
    }

    // Degrees clockwise from +Z, which is the axis Bearings calls north. Not
    // corrected by sonar_north_offset_degrees: that offset belongs to the
    // spoken name, and this is the raw quantity the game moves.
    bool RawHeading(CameraClass* camera, float& degrees)
    {
        float x = 0.0f, y = 0.0f, z = 0.0f;
        if (!ReadFacing(camera, x, y, z))
        {
            return false;
        }
        if (std::sqrt(x * x + z * z) < 0.001f)
        {
            // Straight up or straight down: there is no heading to report, and
            // inventing one would be exactly the guessed heading the View
            // struct already refuses to make.
            return false;
        }
        degrees = Bearings::HeadingDegrees(x, z);
        return true;
    }

    // Reads a row of Matrix4's documented row-major storage directly, the same
    // trick Explorer.cpp uses for the same reason: Ogre::Matrix4's inline
    // operator[] is a dllimport under this SDK, and OgreMain is not one of
    // this plugin's libraries.
    const float* MatrixRow(const Ogre::Matrix4& matrix, size_t row)
    {
        return reinterpret_cast<const float*>(&matrix) + row * 4;
    }

    // The camera's pitch, read from the view matrix rather than from
    // getFacingDirection.
    //
    // Measurement found getFacingDirection().y pinned at zero in every one of
    // a hundred and five presses, on a camera the screenshots show plainly
    // tilted -- so that call answers only the FLAT heading, not the pitch, and
    // RawHeading above keeps using it for exactly that half. The view matrix
    // is the other instrument this file already trusts: Explorer.cpp projects
    // the world cursor through the very same getViewMatrix() and lands within
    // centimetres, so its third row -- the camera's own "backward" axis,
    // expressed in world coordinates, which is what a world-to-eye rotation's
    // rows always are -- is read on faith earned elsewhere in this codebase,
    // not asserted fresh here. Forward is that axis negated.
    bool ElevationAngle(CameraClass* camera, float& degrees)
    {
        if (camera->camera == NULL)
        {
            return false;
        }
        const Ogre::Matrix4& view = camera->camera->getViewMatrix();
        const float* back = MatrixRow(view, 2);
        const float lengthSquared =
            back[0] * back[0] + back[1] * back[1] + back[2] * back[2];
        if (_finite(lengthSquared) == 0 || lengthSquared < 0.0001f)
        {
            return false;
        }
        float y = -back[1] / std::sqrt(lengthSquared);
        if (y > 1.0f)  y = 1.0f;
        if (y < -1.0f) y = -1.0f;
        degrees = std::asin(y) * 180.0f / kPi;
        return true;
    }

    // How far the camera sits from what it is looking at. Measured from the
    // two points the game hands out rather than read from a member, for the
    // same reason as the heading: this one is documented by arithmetic.
    bool ZoomDistance(CameraClass* camera, float& units)
    {
        const Ogre::Vector3 eye = camera->getCameraPos();
        const Ogre::Vector3 centre = camera->getCenter();
        const float dx = eye.x - centre.x;
        const float dy = eye.y - centre.y;
        const float dz = eye.z - centre.z;
        units = std::sqrt(dx * dx + dy * dy + dz * dz);
        return _finite(units) != 0;
    }

    float ShortestAngle(float degrees)
    {
        while (degrees > 180.0f)  degrees -= 360.0f;
        while (degrees < -180.0f) degrees += 360.0f;
        return degrees;
    }

    // Field units per degree of measured movement, one for each axis.
    //
    // CameraClass::rotate takes two floats and the recovered header says
    // nothing about what they are. Radians is the reasonable guess for an
    // Ogre-based camera, and a guess is not what this project ships: so the
    // first turn of each axis MEASURES the ratio -- ask for a movement, see
    // how much arrived, divide -- and every turn after that is aimed with the
    // measured value. Sign is inside the ratio, so a field that runs the other
    // way corrects itself on the first press instead of turning backwards for
    // the rest of the campaign.
    // The old atan2(x, z) increased counterclockwise. Clockwise heading negates
    // that measurement, so its field-per-degree scale also changes sign.
    // Keep the first probe in the requested direction; calibration still
    // measures the magnitude and retains its existing sign-change guard.
    float g_yawScale = -kPi / 180.0f;
    float g_pitchScale = kPi / 180.0f;
    bool g_yawMeasured = false;
    bool g_pitchMeasured = false;

    const float kScaleSmallest = 0.0005f;
    const float kScaleLargest = 20.0f;

    float& ScaleFor(bool yawAxis)
    {
        return yawAxis ? g_yawScale : g_pitchScale;
    }

    bool Measure(CameraClass* camera, bool yawAxis, float& degrees)
    {
        return yawAxis ? RawHeading(camera, degrees)
                       : ElevationAngle(camera, degrees);
    }

    // Which call actually moves CameraClass, since rotate() alone measured
    // zero movement in a hundred and five presses of both axes: every one of
    // them left "field yaw 0 pitch 0" exactly as it started. rotate() is
    // marked private in the recovered header despite sitting in the same
    // single public: block as everything else here, which is consistent with
    // it being the wrong half of a two-step API rather than dead: this is a
    // player-driven mouse-drag camera, so the plausible shape is rotate()
    // accumulating a pending delta and a second call applying it to the scene
    // node -- rotationUpdate() is the obvious candidate by name, and update()
    // is what the game's own per-frame tick almost certainly calls it from.
    //
    // Once a method is seen to move an axis, it is trusted from then on: a
    // later "did not move" from a KNOWN-good method is a clamp, which is
    // exactly the ambiguity this exists to remove.
    enum ApplyMethod
    {
        ApplyUnknown,
        ApplyRotateOnly,
        ApplyRotateThenRotationUpdate,
        ApplyRotateThenUpdate
    };

    ApplyMethod g_yawMethod = ApplyUnknown;
    ApplyMethod g_pitchMethod = ApplyUnknown;

    ApplyMethod& MethodFor(bool yawAxis)
    {
        return yawAxis ? g_yawMethod : g_pitchMethod;
    }

    const char* MethodName(ApplyMethod method)
    {
        switch (method)
        {
        case ApplyRotateOnly:               return "rotate() alone";
        case ApplyRotateThenRotationUpdate: return "rotate()+rotationUpdate()";
        case ApplyRotateThenUpdate:         return "rotate()+update()";
        default:                            return "nothing";
        }
    }

    void PerformMethod(CameraClass* camera, bool yawAxis, float applied,
                       ApplyMethod method)
    {
        if (yawAxis) camera->rotate(applied, 0.0f);
        else         camera->rotate(0.0f, applied);

        if (method == ApplyRotateThenRotationUpdate)
        {
            camera->rotationUpdate();
        }
        else if (method == ApplyRotateThenUpdate)
        {
            // Mirrors whatever the game currently has control set to, rather
            // than assuming: this call is meant to stand in for the game's
            // own per-frame tick, not to change what "control enabled" means
            // while it runs.
            const bool controlEnabled =
                ::key != NULL ? ::key->controlEnabled : true;
            camera->update(controlEnabled);
        }
    }

    // Applies one step of rotation and reports how far it actually moved.
    //
    // Every candidate method is tried in the SAME call the first time an axis
    // is asked to move, rather than one method per press across several
    // presses -- otherwise a clamp on the first candidate would look
    // identical to a wrong method, which is precisely the confusion measured
    // play could not tell apart. Once one candidate is seen to move the
    // camera, it is cached and every later call goes straight to it.
    float ApplyStep(CameraClass* camera, bool yawAxis, float applied,
                    float before, const char* what)
    {
        ApplyMethod& cached = MethodFor(yawAxis);
        const ApplyMethod candidates[] =
        {
            ApplyRotateOnly, ApplyRotateThenRotationUpdate,
            ApplyRotateThenUpdate
        };
        const int candidateCount =
            static_cast<int>(sizeof(candidates) / sizeof(candidates[0]));

        for (int i = 0; i < candidateCount; ++i)
        {
            const ApplyMethod method = candidates[i];
            if (cached != ApplyUnknown && method != cached)
            {
                // The winner is already known; do not also fire the other
                // two, which would rotate the camera further than the caller
                // asked for.
                continue;
            }

            PerformMethod(camera, yawAxis, applied, method);

            float after = 0.0f;
            if (!Measure(camera, yawAxis, after))
            {
                return before;
            }
            const float arrived = ShortestAngle(after - before);
            if (std::fabs(arrived) >= 0.05f)
            {
                if (cached == ApplyUnknown)
                {
                    cached = method;
                    Log::Write(std::string("Camera: ") + what +
                               " moves the camera through " +
                               MethodName(method) + ".");
                }
                return after;
            }
        }
        return before;
    }

    // Aims one axis at an absolute angle by asking, measuring, and asking
    // again.
    //
    // The loop answers two unknowns at once. It does not need to know the
    // field's unit or sign, and it does not need to know where Kenshi clamps
    // its own pitch: a request that runs into a clamp simply stops arriving,
    // the loop sees that nothing moved and gives up, and the caller announces
    // the angle that was MEASURED afterwards. That is why an elevation the
    // game refuses is spoken as the elevation the game allowed, and never as
    // the one that was asked for.
    bool Converge(CameraClass* camera, bool yawAxis, float target,
                  const char* what)
    {
        float current = 0.0f;
        if (!Measure(camera, yawAxis, current))
        {
            Log::Write(std::string("Camera: ") + what +
                       " could not be measured; nothing was moved.");
            return false;
        }

        const float started = current;
        bool moved = false;
        for (int attempt = 0; attempt < 4; ++attempt)
        {
            const float error = ShortestAngle(target - current);
            if (std::fabs(error) < 0.5f)
            {
                break;
            }

            const float applied = error * ScaleFor(yawAxis);
            const float after = ApplyStep(camera, yawAxis, applied, current, what);
            const float arrived = ShortestAngle(after - current);
            current = after;
            if (std::fabs(arrived) < 0.05f)
            {
                // Every apply method this file knows either does not reach
                // the scene graph from here, or the axis is against a clamp
                // that the known-good method also cannot cross. Both deserve
                // the log line, and neither deserves a second identical
                // attempt.
                Log::Write(std::string("Camera: ") + what +
                           " did not move for " + Thousandths(applied) +
                           " thousandths of field via " +
                           MethodName(MethodFor(yawAxis)) + "; it stays at " +
                           Whole(current) + " degrees.");
                break;
            }

            moved = true;
            const float measured = applied / arrived;
            if (_finite(measured) != 0 &&
                std::fabs(measured) >= kScaleSmallest &&
                std::fabs(measured) <= kScaleLargest)
            {
                const bool first = yawAxis ? !g_yawMeasured : !g_pitchMeasured;
                // The same sign guard the elevation carries, for the same
                // reason: a magnitude that drifts costs frames, a sign that
                // flips costs the axis.
                if (!first && (measured < 0.0f) != (ScaleFor(yawAxis) < 0.0f))
                {
                    Log::Write(std::string("Camera: ignored a ") + what +
                               " scale of " + Thousandths(measured) +
                               " thousandths that would have inverted the axis.");
                    continue;
                }
                ScaleFor(yawAxis) = measured;
                if (yawAxis) g_yawMeasured = true; else g_pitchMeasured = true;
                if (first)
                {
                    Log::Write(std::string("Camera: ") + what +
                               " measured at " + Thousandths(measured) +
                               " thousandths of field per degree; radians "
                               "would be 17.");
                }
            }
        }

        Log::Write(std::string("Camera: ") + what + " asked for " +
                   Whole(target) + ", went from " + Whole(started) + " to " +
                   Whole(current) + " degrees; field yaw " +
                   Thousandths(camera->yaw) + " pitch " +
                   Thousandths(camera->pitch) + " thousandths.");
        return moved;
    }

    // The named elevations, from the horizon up to straight down. Named and
    // not numeric because degrees are exact and mean nothing out loud, and
    // because these are the rungs the elevation keys climb.
    struct Elevation
    {
        const char* name;   // as written in camera_presets
        const char* key;    // as spoken
        float degrees;
    };

    const Elevation kElevations[] =
    {
        { "level",    "camera.elevation.level",     -2.0f },
        { "low",      "camera.elevation.low",      -15.0f },
        { "oblique",  "camera.elevation.oblique",  -35.0f },
        { "high",     "camera.elevation.high",     -60.0f },
        // Sixty-six and not eighty-five, because Kenshi will not go further.
        // Two travels aimed at -85 on 4 September both stopped dead at -67 and
        // -68 with the controller still pushing, which is a clamp and not a
        // failure to converge. A rung the game refuses to stand on is a key
        // press that reports the rung below it instead, every time.
        { "overhead", "camera.elevation.overhead", -66.0f }
    };
    const int kElevationCount =
        static_cast<int>(sizeof(kElevations) / sizeof(kElevations[0]));

    int NearestElevation(float degrees)
    {
        int best = 0;
        float bestGap = 1000.0f;
        for (int i = 0; i < kElevationCount; ++i)
        {
            const float gap = std::fabs(degrees - kElevations[i].degrees);
            if (gap < bestGap)
            {
                bestGap = gap;
                best = i;
            }
        }
        return best;
    }

    // The elevation runs across frames, and the heading does not. That is not
    // a preference: it is what measurement found.
    //
    // rotate() feeds the heading through rotationUpdate() inside our own call
    // -- one press, one measurable result, which is why Converge above stays
    // exactly as it is. The pitch does not work that way. rotate() only
    // ACCUMULATES it, and Kenshi's update() discharges the total over the
    // frames that follow. A loop that pushes and measures inside one call
    // therefore reads "nothing moved" every time while quietly stacking a
    // backlog, and the log of 4 September has the whole accident in it:
    // twenty-six presses stacked, one update() discharged them together, and
    // the camera flew from thirty degrees down to twelve degrees UP -- past
    // the horizon, into the sky, against Kenshi's own ceiling.
    //
    // So the pitch gets a controller instead of a loop. One push per frame,
    // re-reading the truth each time, which is the only shape that is correct
    // when the effect of a push arrives after the push. It converges without
    // needing to know the unit, and it cannot stack a backlog, because it
    // never pushes twice without looking in between.
    struct TiltRun
    {
        bool active;
        float target;
        unsigned framesLeft;
        bool pushed;
        float pushedFrom;
        float pushedField;
    };

    TiltRun g_tilt = { false, 0.0f, 0, false, 0.0f, 0.0f };

    // Field units per degree, sign included. Seeded from the heading's
    // measured 15 because the two go through the same rotate(), and corrected
    // from observation on the way.
    float g_pitchGain = 15.0f;
    bool g_pitchGainKnown = false;

    const float kPitchGainSmallest = 0.0005f;
    const float kPitchGainLargest = 500.0f;

    // Close enough to stop, how far one frame may ask for, and how far a
    // single probe may ask for while the gain is still a guess -- because a
    // guess includes its sign, and a wrong sign should cost two degrees the
    // wrong way, not forty.
    const float kTiltDoneDegrees = 1.0f;
    const float kTiltMaxDegreesPerFrame = 8.0f;
    const float kTiltProbeDegrees = 2.0f;

    // Asks for half the error rather than all of it, and gets three times the
    // frames to do it in.
    //
    // Both numbers come from the 4 September run: thirty-three of forty-seven
    // travels landed inside a degree, and the seven that missed by eleven to
    // twenty-seven degrees all took about half a second where a good one takes
    // forty milliseconds -- which at this frame rate is the sixty-frame budget
    // running out, not the camera refusing to move. A proportional push on a
    // plant whose effect arrives a frame or two late does not settle, it
    // oscillates around the target, and the cure for dead time is less gain
    // per step and more steps. Asking for the whole error every frame is what
    // guarantees the overshoot that the next frame then has to undo.
    const float kTiltDamping = 0.5f;
    const unsigned kTiltMaxFrames = 180;

    void LearnPitchGain(float appliedField, float arrivedDegrees)
    {
        const float candidate = appliedField / arrivedDegrees;
        if (_finite(candidate) == 0)
        {
            return;
        }
        const float magnitude = std::fabs(candidate);
        if (magnitude < kPitchGainSmallest || magnitude > kPitchGainLargest)
        {
            return;
        }

        // The sign is learned once and never allowed to flip afterwards.
        //
        // This is the guard the runaway earned. A gain measured while the
        // camera was still discharging a backlog of its own came out NEGATIVE
        // for an axis that is not, and from that moment every press pushed the
        // pitch harder into the ceiling it was already against: a hundred and
        // seven presses that could not come back down. A wrong magnitude costs
        // a few extra frames. A wrong sign costs the control itself.
        if (g_pitchGainKnown && (candidate < 0.0f) != (g_pitchGain < 0.0f))
        {
            Log::Write("Camera: ignored an elevation gain of " +
                       Thousandths(candidate) +
                       " thousandths that would have inverted the axis.");
            return;
        }

        const bool first = !g_pitchGainKnown;
        g_pitchGain = candidate;
        g_pitchGainKnown = true;
        if (first)
        {
            Log::Write("Camera: elevation gain measured at " +
                       Thousandths(candidate) +
                       " thousandths of field per degree.");
        }
    }

    // One frame of the controller. Returns true while it still has work.
    bool RunTilt(CameraClass* camera)
    {
        if (!g_tilt.active)
        {
            return false;
        }

        float current = 0.0f;
        if (!ElevationAngle(camera, current))
        {
            Log::Write("Camera: the elevation could not be read; the tilt stops.");
            g_tilt.active = false;
            return false;
        }

        if (g_tilt.pushed)
        {
            const float arrived = current - g_tilt.pushedFrom;
            if (std::fabs(arrived) >= 0.05f)
            {
                LearnPitchGain(g_tilt.pushedField, arrived);
            }
        }

        const float error = g_tilt.target - current;
        if (std::fabs(error) < kTiltDoneDegrees || g_tilt.framesLeft == 0)
        {
            // Said from where the camera IS, never from where it was sent.
            // Kenshi clamps its own pitch, and a clamp reached is an answer,
            // not a failure to report.
            Log::Write("Camera: elevation settled at " + Whole(current) +
                       " degrees for a target of " + Whole(g_tilt.target) +
                       "; gain " + Thousandths(g_pitchGain) +
                       " thousandths of field per degree.");
            g_tilt.active = false;
            return false;
        }

        float wanted = error * kTiltDamping;
        const float cap = g_pitchGainKnown ? kTiltMaxDegreesPerFrame
                                           : kTiltProbeDegrees;
        if (wanted >  cap) wanted =  cap;
        if (wanted < -cap) wanted = -cap;

        const float applied = wanted * g_pitchGain;
        camera->rotate(0.0f, applied);
        // update() and not rotationUpdate(): measured on 4 September, the
        // second applies the heading and leaves the pitch untouched, and only
        // the first discharges what rotate() accumulated on this axis.
        camera->update(::key != NULL ? ::key->controlEnabled : true);

        g_tilt.pushed = true;
        g_tilt.pushedFrom = current;
        g_tilt.pushedField = applied;
        --g_tilt.framesLeft;
        return true;
    }

    void StartTilt(float target, const char* why)
    {
        g_tilt.active = true;
        g_tilt.target = target;
        g_tilt.framesLeft = kTiltMaxFrames;
        g_tilt.pushed = false;
        g_tilt.pushedFrom = 0.0f;
        g_tilt.pushedField = 0.0f;
        Log::Write(std::string("Camera: elevation ") + why + " aiming at " +
                   Whole(target) + " degrees.");
    }

    // What the camera is doing, in the words the rest of the mod already uses.
    // Every one of these reads the camera; not one of them remembers what was
    // last asked for.
    std::string SpokenHeading(CameraClass* camera)
    {
        float x = 0.0f, y = 0.0f, z = 0.0f;
        if (!ReadFacing(camera, x, y, z))
        {
            return L10n::T("camera.facing_unknown");
        }
        const float flat = std::sqrt(x * x + z * z);
        if (flat < 0.001f)
        {
            return L10n::T("camera.facing_unknown");
        }
        Bearings::View view;
        view.facingX = x / flat;
        view.facingZ = z / flat;
        view.facingKnown = true;
        return L10n::Format("camera.facing", L10n::T(Bearings::Compass(view)));
    }

    std::string SpokenElevation(CameraClass* camera)
    {
        float degrees = 0.0f;
        if (!ElevationAngle(camera, degrees))
        {
            return std::string();
        }
        return L10n::Format("camera.angle",
                            L10n::T(kElevations[NearestElevation(degrees)].key));
    }

    std::string SpokenZoom(CameraClass* camera)
    {
        float units = 0.0f;
        if (!ZoomDistance(camera, units))
        {
            return std::string();
        }
        const unsigned metres = Bearings::Metres(units);
        return L10n::Format(metres == 1 ? "camera.zoom_one"
                                        : "camera.zoom_many",
                            Text::Number(metres));
    }

    void TurnToWind(CameraClass* camera, int winds)
    {
        float raw = 0.0f;
        if (!RawHeading(camera, raw))
        {
            Log::Write("Camera: there is no heading to turn from.");
            return;
        }

        // Snapped in COMPASS space and not in raw space, so that the wind the
        // player is told is the wind the camera is actually on, even when
        // sonar_north_offset_degrees is not a multiple of forty-five.
        const float offset =
            static_cast<float>(Config::SonarNorthOffsetDegrees());
        float compass = raw + offset;
        while (compass < 0.0f)    compass += 360.0f;
        while (compass >= 360.0f) compass -= 360.0f;

        const float step = 45.0f;
        const float nearest = std::floor(compass / step + 0.5f) * step;
        float target;

        // Ten degrees of slack around a wind, and not one, because the camera
        // DRIFTS a few degrees on its own between presses -- the 4 September
        // log has a heading left at -93 by one press and read as -54 from -46
        // by the next. With a one-degree window a camera sitting three degrees
        // off a wind is not "on" it, so the press towards that wind is spent
        // arriving at it: four degrees of travel instead of forty-five, while
        // the very same press in the other direction gives a full wind. The
        // asymmetry is what gives it away as a tolerance problem rather than a
        // rounding one.
        if (std::fabs(ShortestAngle(compass - nearest)) < 10.0f)
        {
            // Already on a wind, so a press is a whole wind. Anywhere else, a
            // press is the move onto the next wind in that direction:
            // snapping alone would spend the press without leaving the spot.
            target = nearest + step * static_cast<float>(winds);
        }
        else
        {
            target = winds > 0 ? std::ceil(compass / step) * step
                               : std::floor(compass / step) * step;
        }

        Converge(camera, true, target - offset, "heading");
    }

    void TurnFine(CameraClass* camera, int direction)
    {
        float raw = 0.0f;
        if (!RawHeading(camera, raw))
        {
            Log::Write("Camera: there is no heading to turn from.");
            return;
        }
        const float step =
            static_cast<float>(Config::CameraFineYawDegrees()) *
            static_cast<float>(direction);
        Converge(camera, true, raw + step, "heading");
    }

    // Where the next elevation step counts from.
    //
    // A run still in flight counts from where it was SENT, not from where the
    // camera happens to be halfway there. Otherwise a second press during the
    // first one's travel lands on the rung it is already crossing and the
    // press appears to do nothing -- which for a player who cannot see the
    // camera moving is indistinguishable from a dead key.
    float TiltOrigin(float measured)
    {
        return g_tilt.active ? g_tilt.target : measured;
    }

    void TiltStep(CameraClass* camera, int steps)
    {
        float degrees = 0.0f;
        if (!ElevationAngle(camera, degrees))
        {
            Log::Write("Camera: there is no elevation to tilt from.");
            return;
        }
        int index = NearestElevation(TiltOrigin(degrees)) + steps;
        if (index < 0) index = 0;
        if (index >= kElevationCount) index = kElevationCount - 1;
        StartTilt(kElevations[index].degrees, "step");
    }

    void TiltFine(CameraClass* camera, int direction)
    {
        float degrees = 0.0f;
        if (!ElevationAngle(camera, degrees))
        {
            Log::Write("Camera: there is no elevation to tilt from.");
            return;
        }
        float target = TiltOrigin(degrees) -
            static_cast<float>(Config::CameraFinePitchDegrees()) *
            static_cast<float>(direction);
        if (target < -89.0f) target = -89.0f;
        if (target > 5.0f)   target = 5.0f;
        StartTilt(target, "fine step");
    }

    void ZoomTo(CameraClass* camera, float units, const char* why)
    {
        const float smallest = Bearings::Units(Config::CameraZoomMinMetres());
        const float largest = Bearings::Units(Config::CameraZoomMaxMetres());
        if (units < smallest) units = smallest;
        if (units > largest)  units = largest;

        float before = 0.0f;
        ZoomDistance(camera, before);
        camera->setZoomDist(units);
        float after = 0.0f;
        ZoomDistance(camera, after);
        Log::Write(std::string("Camera: zoom ") + why + " asked for " +
                   Whole(units) + " units, went from " + Whole(before) +
                   " to " + Whole(after) + ".");
    }

    void ZoomBy(CameraClass* camera, int direction, bool fine)
    {
        float units = 0.0f;
        if (!ZoomDistance(camera, units))
        {
            Log::Write("Camera: the zoom distance could not be measured.");
            return;
        }
        const float factor = fine ? 1.15f : 1.4f;
        ZoomTo(camera, direction > 0 ? units * factor : units / factor, "step");
    }

    // The presets, read from the file rather than compiled in, because which
    // pair of angle and distance is worth a key is a question about how this
    // player plays and not a fact about Kenshi. Each entry is an elevation
    // name from the table above and a distance in metres.
    struct Preset
    {
        int elevation;
        unsigned metres;
    };

    bool ReadPreset(const std::string& text, Preset& out)
    {
        const size_t at = text.find_first_not_of(" \t");
        if (at == std::string::npos) return false;
        const size_t gap = text.find_first_of(" \t", at);
        if (gap == std::string::npos) return false;
        const std::string name = text.substr(at, gap - at);

        int index = -1;
        for (int i = 0; i < kElevationCount; ++i)
        {
            if (name == kElevations[i].name) index = i;
        }
        if (index < 0) return false;

        const size_t number = text.find_first_not_of(" \t", gap);
        if (number == std::string::npos) return false;
        const int metres = std::atoi(text.c_str() + number);
        if (metres <= 0) return false;

        out.elevation = index;
        out.metres = static_cast<unsigned>(metres);
        return true;
    }

    bool PresetAt(int wanted, Preset& out)
    {
        const std::string& list = Config::CameraPresets();
        int index = 0;
        size_t at = 0;
        for (;;)
        {
            const size_t comma = list.find(',', at);
            const std::string piece = list.substr(
                at, comma == std::string::npos ? std::string::npos : comma - at);
            if (piece.find_first_not_of(" \t") != std::string::npos)
            {
                if (index == wanted)
                {
                    if (ReadPreset(piece, out)) return true;
                    Log::Write("Camera: preset " +
                               Text::Number(static_cast<unsigned long long>(wanted + 1)) +
                               " is not an elevation name and a distance: \"" +
                               piece + "\".");
                    return false;
                }
                ++index;
            }
            if (comma == std::string::npos) return false;
            at = comma + 1;
        }
    }

    // What is still owed to the player, and cannot be said yet.
    //
    // Two of the three axes answer late. The elevation now runs across frames
    // by construction, and the zoom always did: setZoomDist sets a target
    // Kenshi eases towards, so reading the distance back inside the same call
    // returns the distance BEFORE the press -- which is exactly what the mod
    // was announcing, one step behind, for every zoom of the 4 September log.
    // Speaking from a measurement taken too early is the same fault as
    // speaking from the request instead of the result.
    enum Pending
    {
        PendingNone,
        PendingElevation,
        PendingZoom,
        PendingReport
    };

    Pending g_pending = PendingNone;
    unsigned g_pendingFrames = 0;

    void Expect(Pending what)
    {
        g_pending = what;
        g_pendingFrames = 2;
    }

    bool ApplyPreset(CameraClass* camera, int wanted)
    {
        Preset preset;
        if (!PresetAt(wanted, preset))
        {
            return false;
        }
        Log::Write("Camera: preset " +
                   Text::Number(static_cast<unsigned long long>(wanted + 1)) +
                   " is " + kElevations[preset.elevation].name + " at " +
                   Text::Number(preset.metres) + " metres.");
        StartTilt(kElevations[preset.elevation].degrees, "preset");
        ZoomTo(camera, Bearings::Units(preset.metres), "preset");
        return true;
    }
}

namespace Camera
{
    std::string Report()
    {
        CameraClass* camera = Get();
        if (camera == NULL)
        {
            return L10n::T("camera.unavailable");
        }
        std::string text = SpokenHeading(camera);
        text = Bearings::Append(text, SpokenElevation(camera));
        text = Bearings::Append(text, SpokenZoom(camera));
        return text;
    }

    bool HandleKey(int keyCode, bool shift, bool control, bool alt,
                   std::string& spoken)
    {
        const Keys::Action action =
            Keys::GameplayOf(keyCode, shift, control, alt);
        switch (action)
        {
        case Keys::CameraTurnLeft:
        case Keys::CameraTurnRight:
        case Keys::CameraAngleUp:
        case Keys::CameraAngleDown:
        case Keys::CameraZoomIn:
        case Keys::CameraZoomOut:
        case Keys::CameraReport:
        case Keys::CameraPreset1:
        case Keys::CameraPreset2:
        case Keys::CameraPreset3:
            break;
        default:
            return false;
        }

        CameraClass* camera = Get();
        if (camera == NULL)
        {
            spoken = L10n::T("camera.unavailable");
            Log::Write("Camera: the game's camera could not be reached.");
            return true;
        }

        try
        {
            switch (action)
            {
            case Keys::CameraTurnLeft:
                if (shift) TurnFine(camera, -1); else TurnToWind(camera, -1);
                spoken = SpokenHeading(camera);
                break;
            case Keys::CameraTurnRight:
                if (shift) TurnFine(camera, 1); else TurnToWind(camera, 1);
                spoken = SpokenHeading(camera);
                break;
            case Keys::CameraAngleUp:
                if (shift) TiltFine(camera, 1); else TiltStep(camera, 1);
                Expect(PendingElevation);
                break;
            case Keys::CameraAngleDown:
                if (shift) TiltFine(camera, -1); else TiltStep(camera, -1);
                Expect(PendingElevation);
                break;
            case Keys::CameraZoomIn:
                ZoomBy(camera, -1, shift);
                Expect(PendingZoom);
                break;
            case Keys::CameraZoomOut:
                ZoomBy(camera, 1, shift);
                Expect(PendingZoom);
                break;
            case Keys::CameraPreset1:
            case Keys::CameraPreset2:
            case Keys::CameraPreset3:
            {
                const int wanted = action == Keys::CameraPreset1 ? 0
                                 : action == Keys::CameraPreset2 ? 1 : 2;
                if (ApplyPreset(camera, wanted)) Expect(PendingReport);
                else spoken = L10n::T("camera.preset_unset");
                break;
            }
            default:
                spoken = Report();
                break;
            }
        }
        catch (...)
        {
            // The camera belongs to the game, and a fault here is a fault
            // inside the player's process with an unsaved campaign in it.
            // Losing one press is the acceptable outcome; nothing else is.
            Log::Write("Camera: failed while moving the camera.");
            g_pending = PendingNone;
            g_tilt.active = false;
            spoken = L10n::T("camera.unavailable");
        }

        // An empty line is not a fault here: it means the answer has not
        // arrived yet and Tick will say it once it has.
        return true;
    }

    void Tick(bool available)
    {
        try
        {
            if (!available)
            {
                g_tilt.active = false;
                g_pending = PendingNone;
                return;
            }
            CameraClass* camera = Get();
            if (camera == NULL)
            {
                g_tilt.active = false;
                g_pending = PendingNone;
                return;
            }

            const bool tilting = RunTilt(camera);
            if (g_pending == PendingNone || tilting)
            {
                return;
            }
            if (g_pendingFrames > 0)
            {
                --g_pendingFrames;
                return;
            }

            std::string text;
            switch (g_pending)
            {
            case PendingElevation: text = SpokenElevation(camera); break;
            case PendingZoom:      text = SpokenZoom(camera);      break;
            case PendingReport:    text = Report();                break;
            default: break;
            }
            g_pending = PendingNone;
            if (text.empty())
            {
                return;
            }

            // This finishes an explicit camera key, never a cursor reading.
            Speech::Say(text, Speech::Interrupt, "camera");
        }
        catch (...)
        {
            g_tilt.active = false;
            g_pending = PendingNone;
            Log::Write("Camera: failed while settling the camera.");
        }
    }
}
