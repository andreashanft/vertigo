/***************************************************************************
 *  Copyright (C) 2010  Philipp Nordhus                                    *
 *                                                                         *
 *  This program is free software: you can redistribute it and/or modify   *
 *  it under the terms of the GNU General Public License as published by   *
 *  the Free Software Foundation, either version 3 of the License, or      *
 *  (at your option) any later version.                                    *
 *                                                                         *
 *  This program is distributed in the hope that it will be useful,        *
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of         *
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the          *
 *  GNU General Public License for more details.                           *
 *                                                                         *
 *  You should have received a copy of the GNU General Public License      *
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.  *
 ***************************************************************************/

#ifndef FIGHT_SIMPLEBOAT_H
#define FIGHT_SIMPLEBOAT_H


#include "fight/objects/simpleobject.h"
#include "fight/weapons/gun.h"
#include <glm/mat3x3.hpp>
#include <memory>

namespace fight {


class SimpleBoat : public SimpleObject
{
public:
    SimpleBoat(Scenario *scenario, txt::DesFile &file, const ObjectInfo &info, float yaw);
    ~SimpleBoat();

public:
    const glm::mat3& orientation() const { return m_orientation; }
    const Vector3D& dir() const { return m_orientationInverted[1]; }
    const Vector3D& up() const { return m_orientationInverted[2]; }
    const Vector3D& right() const { return m_orientationInverted[0]; }

    // A boat without a crew leaves no bodies in its wreck (the Biont scout; KNOWLEDGE.md 7.4).
    void setUnmanned(bool unmanned) { m_unmanned = unmanned; }

    float maxVelocity() const { return m_maxVelocity; }
    float minVelocity() const { return m_minVelocity; }
    float maxOrientationAcceleration() const { return m_maxOrientationAcceleration; }
    float minClimbingAngle() const { return m_minClimbingAngle; }
    float maxClimbingAngle() const { return m_maxClimbingAngle; }

    float velocityTarget() const { return m_velocityTarget; }
    void setVelocityTarget(float velocityTarget) { m_velocityTarget = velocityTarget; }
    bool fullThrottle() const { return m_fullThrottle; }
    void setFullThrottle(bool fullThrottle) { m_fullThrottle = fullThrottle; }
    void setTurnVelocity(const Vector3D &turnVelocity) { m_turnVelocity = turnVelocity; m_steered = false; }

    // steering for the AI orders: head for a point at a speed, the nose turning to the point's own
    // direction and the pitch to its true elevation (docs/ROADMAP.md, appendix J); pointAt() is
    // the same, for aiming the guns along the nose; turnBy() turns by the given errors (radians,
    // positive to the right and nose down); hold() stops, holding the heading and levelling off
    void steerTo(const Vector3D &point, float speed);
    void pointAt(const Vector3D &point, float speed);
    void turnBy(float yawError, float pitchError, float speed);
    void hold();
    // a push (m/s², world axes) on top of the engine's, as the ambush's hover and the escort's
    // pull into its place make; it stays until set again
    void setPush(const Vector3D &push) { m_push = push; }
    // stops dead where it is (an Explode order's wait)
    void freeze() { m_velocity = Vector3D(0); hold(); }
    // where the next torpedo leaves the hull ([TorpedoMagazine] RelativeN in turn, the nose
    // without any), in world coordinates
    Vector3D nextTorpedoTube();

    // the [Attack] settings of the object file, distances in metres
    // (docs/ROADMAP.md, appendix B and appendix J "The attack manoeuvre")
    struct AttackSettings
    {
        float alignFront = 0.5f, alignBack = 0, alignLeft = 0.25f, alignRight = 0.25f;
        float minAlignRadius = 50, maxAlignRadius = 100;
        float minAlignGamma = 0, maxAlignGamma = 0;    // radians above the target's horizon
        float minAlignTime = 4, maxAlignTime = 8;
        float alignTorpedo = 0;                        // chance of a torpedo while aligning
        float turnProbability = 1;                     // chance that the run is made turning in place
        float hitProbability = 0;                      // chance to attack at once when hit while aligning
        float attackTorpedo = 0;                       // chance of a torpedo during the run
        float minAttackTime = 6, maxAttackTime = 12;
        float minFlightRadius = 25, maxFlightRadius = 30;
        float minFlightTime = 3, maxFlightTime = 6;
        float flightUL = 1, flightUR = 0, flightDL = 0, flightDR = 0;  // where to break off to
        float flightTorpedo = 0;                       // chance of a torpedo when breaking off
        float flightHit = 0;                           // chance to break off when hit after the first shot
        // tanks: which way round the target the next align point lies
        float hook = 0.25f, cross = 0.25f, retain = 0.25f, change = 0.25f;
        float alignHit = 1;                            // chance to align anew when hit while aligning
    };
    const AttackSettings& attackSettings() const { return m_attackSettings; }
    // the sphere the boat is moved by over the ground and along obstacles (metres)
    float collisionRadius() const { return m_collisionRadius; }
    // the sphere it meets mines and debris by, and a mine meets it by (a cargo ship has no hull
    // of its own, so its segments are met by their shapes)
    float contactRadius() const override { return hullSphere(); }
    virtual bool isGroundVehicle() const { return false; }
    bool startTumbling() override;
    // the destruction sequence (docs/ROADMAP.md, appendix R): bursts of explosions and debris
    // over two seconds while the hull drifts and spins, then the hull is gone
    bool isWrecking() const { return m_wreckStep >= 0; }
    bool isDying() const override { return ActiveObject::isDying() || isWrecking(); }
    bool wreckGone() const { return m_wreckGone; }
    // the hull's radius (metres), which the death view keeps its distance by
    float hullRadius() const;
    // whether patrols and escorts fly attack runs at hostiles they detect (cargo ships leave it to their turrets)
    virtual bool engagesHostiles() const { return true; }
    // a big ship: its orders fly it straight to the order's cell, where patrols and attacks stay (Orders)
    virtual bool isBigShip() const { return false; }
    // how far the unit's position is above a height that the mission gives it (metres); only a
    // big ship has such an offset
    virtual float heightOffset() const { return 0; }
    // The point of the unit that the mission's position for it, the points of its orders and the
    // arrival at them refer to. It is the unit's position, except for a big ship.
    virtual Vector3D referencePoint() const { return m_position; }
    // The box that the place of an escort is measured from, in the unit's own coordinates. It is
    // the hull's box, except for a big ship.
    virtual const BoundingBox& escortBox() const { return m_localBox; }
    // the hull's roll into its turn (rad, about its length), which only the drawing and whatever
    // is mounted on the hull follow
    float bank() const { return m_bank; }
    // where the gun points; units with a turret turn it with aimAt()
    virtual Vector3D gunDirection() const { return dir(); }

public:
    void setPosition(const Vector3D &pos);
    // moves the boat there, pointing its nose in the direction (with no roll)
    void place(const Vector3D &pos, const Vector3D &direction);
    bool update(float elapsedTime);
    void updateVelocity(float elapsedTime);
    void updateOrientation(float elapsedTime);
    void updateTumble(float elapsedTime);
    void updateWreck(float elapsedTime);
    void draw();
    void arm(int model, txt::DesFile &file);
    bool intersect(const Vector3D &start, const Vector3D &dir, float radius, float &distance, Vector3D &normal);

protected:
    void updateBox();
    // turns and runs towards the point, the pitch making for its height over the given horizontal way
    void steer(const Vector3D &point, float speed, float reach);
    // moves by delta, sliding along the terrain and the objects in the way
    void move(Vector3D delta);
    // the part of delta that doesn't run into another unit, a tower or a building: up to the
    // contact, then along it (mines, effects and the unit it docks on are left out)
    // also sets off mines and runs into debris on the way, at the given speed (m/s; the
    // velocity's if negative)
    Vector3D slideAlongObjects(const Vector3D &position, const Vector3D &delta, float speed = -1);
    // big ships push through; the others steer round them
    virtual bool collidesWithObjects() const { return true; }
    bool startWreck() override;
    // the destruction sequence's variants (a bomber's): whether each step kicks the hull, a hook
    // at each step, the last step's debris, and the end of the hull (gone and counted destroyed)
    virtual bool wreckKicks() const { return true; }
    virtual void wreckStepped(int step) {}
    virtual void wreckLastDebris();
    virtual void wreckEnd();
    // a piece of debris flung out of the hull (ActiveObject::wreckDebris)
    void wreckDebris(int index, float minElevation, float maxElevation) { ActiveObject::wreckDebris(index, minElevation, maxElevation, m_position, hullRadius()); }
    void nextWreckStep();

protected:
    glm::mat3 m_orientation;
    glm::mat3 m_orientationInverted;

    float m_velocityTarget;
    float m_speedBoost = 1.0f;        // the booster's factors on the top speed (1: off) and the acceleration
    float m_accelerationBoost = 1.0f;
    bool m_fullThrottle;

    float m_maxVelocity;
    float m_minVelocity;
    float m_maxOrientationAcceleration;
    float m_maxOrientationRetardation;
    Vector3D m_orientationFriction;

    Vector3D m_angleVelocity;
    Vector3D m_turnVelocity;
    // the AI's turn (docs/ROADMAP.md, appendix J): the errors left to turn (x pitch, z yaw) drive
    // an angular acceleration of MaxAngleAcceleration times the error over pi, damped by
    // AngleFriction; m_steered is false while the turn rates are set directly (setTurnVelocity)
    Vector3D m_turnError;
    Vector3D m_maxAngleAcceleration;
    bool m_steered = false;
    Vector3D m_push;
    std::vector<Vector3D> m_torpedoTubes;   // metres in the hull's frame
    int m_nextTube = 0;
    float m_bank = 0;           // the hull's roll into its turn, as it is drawn (bank())
    Vector3D m_spin;            // the paralysed drift's angular velocity
    float m_tumbleEnd = 0;      // and when its way has run out

    int m_wreckStep = -1;              // the destruction sequence's next burst, -1 if none
    float m_wreckNext = 0;             // when it is due
    bool m_unmanned = false;           // no bodies in the wreck
    bool m_wreckRuns = false;          // a boat that keeps its course until it hits the ground
    bool m_wreckGone = false;          // the hull is gone (the player's death view goes on)
    Vector3D m_wreckAcceleration;      // m/s², drawn anew at every burst
    Vector3D m_wreckSpinAcceleration;  // rad/s² about the hull's own axes
    Vector3D m_wreckSpin;

    Vector3D m_maxAngleVelocity;
    Vector3D m_angleFriction;

    float m_collisionRadius; // for collisions with the terrain and other objects
    float m_currentFactor;   // how much the water current moves the boat
    float m_minClimbingAngle; // steepest dive and climb in radians (for ground vehicles: the most they tilt)
    float m_maxClimbingAngle;

    AttackSettings m_attackSettings;

    // the buzzer magazine (docs/ROADMAP.md, appendix S): with a torpedo after the boat within its
    // range, a buzzer at the given chance, then a pause; type 0 throws buzzers that work four
    // times in ten, 1 nine in ten, 2 none
    struct BuzzerMagazine
    {
        int type = 2;
        Vector3D relative;      // where it leaves the hull, game units (32 to the metre)
        float range = 0;        // m
        float probability = 0;
        float speed = 0;        // m/s
        float delay = 0;        // s between buzzers
        float interval = 0;     // s until the next look, at most 1 s before the first buzzer
        float lastLook = 0;
    };
    BuzzerMagazine m_buzzers;
    void updateBuzzers();
};


} // namespace fight


#endif // FIGHT_SIMPLEBOAT_H
