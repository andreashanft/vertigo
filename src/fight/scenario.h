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

#ifndef FIGHT_SCENARIO_H
#define FIGHT_SCENARIO_H

#include <functional>
#include <map>
#include <list>
#include <vector>
#include "util/geometry2d.h"
#include "util/geometry3d.h"
#include "util/deferreddeletable.h"
#include "gfx/texturemanager.h"
#include "game/input.hpp"
#include "txt/desfile.h"
#include "txt/stringtable.h"
#include "boats/player.h"
#include "objects/decoycontact.h"
#include "surface/surface.h"
#include "effects/effectmanager.h"
#include "conditionmanager.h"
#include "collisionmanager.h"
#include "modulemanager.h"
#include "sonar.h"
#include "target.h"
#include "headmotion.h"
#include "outsideview.h"
#include "util/string.hpp"

namespace game { class Boat; }

namespace fight {


class EngineSounds;
class Torpedo;

class Object;
class NavPoint;
class Mine;

class Scenario : public util::DeferredDeletable
{
public:
    Scenario(const String &name);
    ~Scenario();

    // the mission runs in steps of this length whatever the display's refresh, so the rules that
    // go once a step (a gun fires on the step after the one in which it is ready, a round's
    // barrels a step apart, a patrol's new point every step) go the same on every display
    static constexpr float Step = 1.0f/60;

    // the game's difficulty: 0 easy, 1 normal, 2 hard. Units whose "diff" key is higher stay out of the mission.
    static int difficulty();
    static void setDifficulty(int difficulty);
    // test mode: use this difficulty without storing it
    static void overrideDifficulty(int difficulty);
    // test mode: the same random numbers in every run (-1: seeded from the clock)
    static void setRandomSeed(int seed);

public:
    struct ObjectRecord
    {
        int id;
        int type;
        String des;
        Object *object;
    };

public:
    const String& name() const { return m_name; }
    const std::vector<ObjectRecord>& objectRecords() const { return m_records; }

    // everything the loader skipped or ignored, one line per occurrence
    StringList loadReport() const;

    const Matrix& projectionMatrix() const { return m_projectionMatrix; }
    const Matrix& projectionMatrixInverted() const { return m_projectionMatrixInverted; }
    // The frame to draw is this part of a step past the mission's last step (StepClock::ahead();
    // 0 for the step itself). The cameras below and whatever moves (Object::drawPosition()) are
    // drawn that far further along their way in that step, so that the picture moves evenly on a
    // display that shows more frames, or other ones, than the mission has steps.
    void setDrawAhead(float steps);
    float drawAhead() const { return m_drawAhead; }
    // the boat's camera, the pilot's eye, as the frame is drawn: the reticle and the HUD's symbols
    // go by it, also while the world is seen from outside
    const Matrix& cameraMatrix() const { return m_drawCamera; }
    const Matrix& cameraMatrixInverted() const { return m_drawCameraInverted; }
    // the camera the world is seen from: the boat's, or an outside view's
    const Matrix& viewMatrix() const { return m_outsideView.mode() == OutsideView::Mode::Cockpit ? m_drawCamera : m_drawOutsideCamera; }
    // the eye of the picture (the boat's camera, an outside view's, the pilot's head moved in the
    // 3D cockpit) and its axes (right, up, back): the sprites face it, the particles and the
    // ground around it are drawn and the sounds are heard there
    const Vector3D& eye() const { return m_eye; }
    const glm::mat3& eyeAxes() const { return m_eyeAxes; }
    const Vector3D& position() const { return m_position; }
    float yaw() const { return m_yaw; }
    float pitch() const { return m_pitch; }
    float height() const { return m_height; }
    float depth() const { return m_depth - m_position.z; }
    // the whole picture's brightness, 0 to 1: fading in at the start and out once the mission
    // has failed, as the original does, times the pause's dimming
    float brightness() const;
    // 1 normally, 0 when paused: the world goes into the water's dark blue
    void setDimming(float dimming) { m_dimming = dimming; }
    // less than this far below the surface the radiation symbol blinks and the monitors flicker,
    // less than RadiationAlertDepth the alert comes too (docs/ROADMAP.md, appendix D)
    static constexpr float RadiationDepth = 99;
    static constexpr float RadiationAlertDepth = 60;
    // the radiation's strength: 0 a hundred metres below the surface and deeper, 1 at the surface
    float radiation() const;
    // In the radiation a monitor shows nothing until its next refresh, at random, the more often
    // the closer the boat is to the surface; each monitor refreshes at its own rate
    enum class Monitor { Master, Slave0, Slave1, Round0, Round1 };
    bool monitorBlanked(Monitor monitor) const;
    // the height of the water's surface
    float surfaceLevel() const { return m_depth; }
    // the throttle set to that speed (m/s), as near the surface
    void holdThrottle(float velocity);
    // the CD track of the mission's music, as numbered on the CD (0: none)
    int cdTrack() const { return m_cdTrack > 0 ? m_cdTrack + 1 : 0; }
    float time() const { return m_time; }
    // the light the models are shaded with: at the eye, or for ShadingMode g above and behind it
    void shadeModels(bool gouraud);
    // the time the current frame advances the mission by (seconds)
    float frameTime() const { return m_frameTime; }
    int buzzers() const { return m_buzzers; }
    bool useBuzzer() { if (m_buzzers <= 0) return false; m_buzzers--; return true; }
    bool blink() const { return static_cast<int>(m_time/0.5f)%2 == 0; }
    int endType() const { return m_endType; }

    int playerId() const { return m_playerId; }
    // the player hit a unit; warns and fails the mission when it is a friend (see friendlyFire in scenario.cpp)
    void playerHit(ActiveObject *unit, bool destroyed);
    // whether the player's hits on the unit (the mission's object id) are friendly fire
    bool isFriendlyFire(int id, const ActiveObject *unit) const;
    // the player's boat is destroyed: the death view watches its destruction sequence from
    // outside (docs/ROADMAP.md, appendix R)
    void destroyPlayer();
    // the views from outside the boat (appendix V), and the death view
    OutsideView& outsideView() { return m_outsideView; }
    bool outside() const { return m_outsideView.mode() != OutsideView::Mode::Cockpit; }
    bool playerDestroyed() const { return m_eventPlayerDestroyed.isCompleted(); }

    Player* player() const { return m_player.get(); }
    // The difficulty caps how many units attack the player at once: 4 on easy, 6 on normal, 8 on
    // hard (docs/ROADMAP.md, appendix J). A unit asks before it takes the player as its target and
    // gets no target while the list is full; it lets go when it turns to something else.
    bool engagePlayer(ActiveObject *unit);
    void disengagePlayer(ActiveObject *unit);
    int playerAttackers() const { return int(m_playerAttackers.size()); }
    const std::vector<ActiveObject*>& playerAttackerList() const { return m_playerAttackers; }

    Surface& surface() { return m_surface; }

    // torpedoes in the water; some homing ones can be drawn away by decoys (buzzers, the Torch's torch)
    Torpedo* launchTorpedo(int type, const Vector3D &position, const Vector3D &direction, float speed, ActiveObject *owner, ActiveObject *target);
    const std::list<std::unique_ptr<Torpedo>>& torpedoes() const { return m_torpedoes; }
    int torpedoesLaunched() const { return m_torpedoesLaunched; }
    // homing torpedoes on their way to the unit, and the nearest of them (nullptr if none)
    int threatsTo(const ActiveObject *unit) const;
    const Torpedo* nearestThreatTo(const ActiveObject *unit) const;
    // the decoy that draws this homing torpedo away from its target, by its type's sensor; 0 if
    // none does (docs/ROADMAP.md, appendix S)
    int lure(const Torpedo *torpedo) const;
    // where that decoy is and how it moves, false once it is gone
    // where that decoy is and how it moves, false once it is gone
    bool decoy(int id, Vector3D &position, Vector3D &velocity) const;
    // the buzzers and the Torches' torches as contacts for the units' sensors; those gone stay, disabled
    const std::vector<std::unique_ptr<DecoyContact>>& decoyContacts() const { return m_decoyContacts; }
    // the buzzers and torches out this frame
    const std::vector<Particles::DecoyInfo>& decoys() const { return m_decoys; }

    // the water current's push at a position (m/s²), that of the cell the position is in
    Vector3D current(const Vector3D &position) const;
    struct CurrentCell { int x; int y; Vector3D push; int spd; };   // x, y: first map cell of the 2x2 block; the push in m/s²
    const std::vector<CurrentCell>& currentCells() const { return m_currentCells; }
    gfx::TextureManager& textureManager() { return m_textureManager; }
    ModuleManager& moduleManager() { return m_moduleManager; }
    EffectManager& effectManager() { return m_effectManager; }
    CollisionManager& collisionManager() { return m_collisionManager; }
    ConditionManager& conditionManager() { return m_conditionManager; }
    std::vector<ConditionRadio*>& radio() { return m_radio; }
    // the radio messages and the units' events as the log (the M key) lists them, oldest first
    enum class LogColor { Green, Red, Amber };
    struct LogEntry
    {
        float time;     // mission seconds
        String text;
        LogColor color;
    };
    const std::vector<LogEntry>& log() const { return m_log; }
    void log(const String &text, LogColor color);
    // "<name> wurde angegriffen" and the like (FIGHTEXT 5-10), in amber: the original logs a
    // unit's event only when the unit has a name and the mission uses that event
    void logEvent(const String &name, const ConditionEvent *event, txt::StringFight what);
    Sonar& sonar() { return m_sonar; }
    Target& target() { return m_target; }
    // the pilot's head in the cockpit (shown by the 3D cockpit only)
    HeadMotion& headMotion() { return m_headMotion; }
    // an explosion near the player shakes the cockpit; strength 1 for a torpedo
    void explosionAt(const Vector3D &position, float strength);

    std::vector<std::unique_ptr<Object>>::const_iterator begin() const { return m_objects.cbegin(); }
    std::vector<std::unique_ptr<Object>>::const_iterator end() const { return m_objects.cend(); }
    std::vector<NavPoint*>& navPoints() { return m_navPoints; }
    // the player is faction 8: every mission's attitude matrix makes the enemies hostile to it
    static const int PlayerFaction = 8;
    bool isFriend(int iffX, int iffY) const { return m_attitudeMatrix[iffY][iffX] == 0; }
    bool isHostile(int iffA, int iffB) const { return iffA >= 0 && iffA < 9 && iffB >= 0 && iffB < 9 && m_attitudeMatrix[iffB][iffA] == 2; }

public:
    void setBoat(game::Boat *boat);
    // fovY: vertical view angle of the 640x480 view in degrees
    void setRect(const RectF &rect, const Vector2D &center, float fovY = 60.0f);
    void update(float elapsedTime);
    void draw();
    // with another projection and camera, e.g. a wider view or the pilot's head moved
    void draw(const Matrix &projection, const Matrix &camera);
    void keyPressEvent(input::KeyEvent *);
    void keyReleaseEvent(input::KeyEvent *);
    // a game controller's stick steers as far as it is pushed (x right, y back; each from -1 to 1),
    // together with the keys
    void setStick(const Vector2D &stick) { m_stick = stick; }

private:
    // the cells of the towers and active buildings that have appeared, flattened to the height of
    // their corner, with the light part of the ground's shading at the unit's share
    void markGround();
    // The place of the section's unit from px, py, pz and hei: in the middle of its cell, or at
    // the cell's corner (px, py itself) with inCell 0
    Vector3D getPosition(float inCell = 0.5f);
    void loadIssue(const String &text);

private:
    enum Type
    {
        TypeBoat           = 2049,
        TypeBomber         = 2050,
        TypeTank           = 2051,
        TypeTower          = 2052,
        TypeCrawler        = 2053,
        TypeTrash          = 2054,
        TypeBuilding       = 2056,
        TypePlayer         = 2057,
        TypeMine           = 2058,
        TypeTorpedoTower   = 2059,
        TypeSpace          = 2060,
        TypeNavPoint       = 2061,
        TypeActiveBuilding = 2062,
        TypeCargoShip      = 2063,
    };

    Vector3D m_position;
    float m_yaw;
    float m_pitch;
    float m_height;
    int m_buzzers;
    std::unique_ptr<Player> m_player;
    float m_velocityTarget;

    txt::DesFile m_file;
    int m_depth;
    int m_cdTrack;

    Surface m_surface;
    gfx::TextureManager m_textureManager;
    ModuleManager m_moduleManager;
    EffectManager m_effectManager;
    CollisionManager m_collisionManager;
    ConditionManager m_conditionManager;
    std::vector<ConditionRadio*> m_radio;
    std::vector<LogEntry> m_log;
    Sonar m_sonar;
    Target m_target;
    HeadMotion m_headMotion;

    String m_name;
    StringList m_loadIssues;
    std::vector<std::unique_ptr<Object>> m_objects;
    std::vector<ObjectRecord> m_records;
    std::vector<CurrentCell> m_currentCells;
    std::unique_ptr<EngineSounds> m_engineSounds;
    std::list<std::unique_ptr<Torpedo>> m_torpedoes;
    int m_torpedoesLaunched = 0;
    std::map<std::pair<int, int>, Vector3D> m_currentGrid; // by 2x2 block
    // a tower or an active building in its cell, at the height z
    struct GroundMark { Object *object; int x, y; float shade; float z; };
    std::vector<GroundMark> m_groundMarks; // the units that haven't appeared yet
    // a mine of an entry: the original's ground under it, hei metres over that for the entry's
    // lowest mine and above metres for this one
    struct MineSeat { Mine *mine; float ground, hei, above; };
    std::vector<MineSeat> m_mineSeats;     // the mines that haven't got their height yet
    std::vector<NavPoint*> m_navPoints;
    std::vector<ActiveObject*> m_playerAttackers;
    std::vector<std::unique_ptr<DecoyContact>> m_decoyContacts;
    std::vector<Particles::DecoyInfo> m_decoys; // this frame's, after the effects' update
    int m_lastDecoyContact = 0;     // the decoy of the latest one

    char m_attitudeMatrix[9][9];
    int m_endType;
    int m_playerId;
    int m_friendlyHits = 0;          // frames with a hit on a friend
    int m_friendlyKills = 0;
    ActiveObject *m_friendlyHit = nullptr;     // this frame's
    ActiveObject *m_friendlyKilled = nullptr;
    void updateFriendlyFire();
    ConditionEvent m_eventPlayerDestroyed;

    float m_time;
    float m_frameTime = 0;
    gfx::Pipeline::TableShading m_modelShading = {};
    float m_failTime = -1;      // when the mission failed, -1 while it hasn't
    void updateDecoyContacts();
    void setEye(const Matrix &cameraInverted);
    OutsideView m_outsideView{this};
    Vector3D m_eye = Vector3D(0);
    glm::mat3 m_eyeAxes = glm::mat3(1);
    float m_dimming = 1;

    float m_left;
    float m_right;
    float m_up;
    float m_down;
    Vector2D m_stick = Vector2D(0);
    int m_forwards;
    int m_backwards;

    Matrix m_projectionMatrix;
    Matrix m_projectionMatrixInverted;
    // the boat's camera after the mission's last step, its place and axes, and when that step began
    Matrix m_cameraMatrixInverted;
    Matrix m_cameraStepStart;
    Matrix playerCamera() const;
    // the cameras of the frame to draw, that part of a step further on
    float m_drawAhead = 0;
    Matrix m_drawCamera;
    Matrix m_drawCameraInverted;
    Matrix m_drawOutsideCamera;
};

} // namespace fight

#endif // FIGHT_SCENARIO_H
