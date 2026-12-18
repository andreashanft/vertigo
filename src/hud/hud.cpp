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

#include "hud.h"
#include "gfx/framebuffer.hpp"
#include "gfx/gl.hpp"
#include <cmath>
#include "util/datapath.h"
#include "util/settings.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iostream>
#include "fight/scenario.h"
#include "fight/objects/navpoint.h"
#include "fight/objects/activeobject.h"
#include "fight/boats/playerturret.h"
#include "game/boat.h"
#include "game/window.h"
#include "gfx/image.h"
#include "gfx/pipeline.h"

#include <glm/gtx/transform.hpp>

#include "crosshair.h"
#include "heading.h"
#include "beta.h"
#include "meter.h"
#include "digiblock.h"
#include "radiomessage.h"
#include "energybar.h"
#include "shield.h"
#include "activesonar.h"
#include "master.h"
#include "mastermonitor.h"
#include "sfx/samplemap.h"
#include "sonarmonitor.h"
#include "autopilot.h"
#include "horizon.h"
#include "debugoverlay.h"
#include "missionmenu.h"
#include "pages.h"
#include "pause.h"
#include "alert.h"
#include "slavemonitor.h"
#include "symbols.h"
#include "cockpit3d.h"
#include "touchcontrols.h"
#include "sfx/soundsystem.h"

#include <SDL3/SDL_gamepad.h>
#include <SDL3/SDL_keyboard.h>
#include "txt/stringtable.h"


namespace hud {


namespace {

bool g_settingsRead = false;
HUD::CockpitMode g_cockpitMode = HUD::CockpitMode::Art;
float g_headMotion = 1;
bool g_lookFixed = false;
Vector2D g_look;
float g_fixedStep = 0;
float g_refreshPeriod = 0;      // the display's seconds per frame, 0 when unknown
// the touch controls are shown once a finger touched the screen in a mission, until a key or a
// game controller is used (on the iPad from the start without either)
bool g_touchControls = false;
bool g_touchControlsChecked = false;
// the keys held by touch buttons, after those of the game controller's buttons
const int TouchButtons = 100;

// mouse look: degrees per pixel dragged, how far the head turns (further, the eye would be in the
// headrest), and the neck it turns about (below and behind the eye, so the eye moves as well)
const float LookSpeed = glm::radians(0.18f);
const Vector2D LookMin(glm::radians(-105.0f), glm::radians(-55.0f));
const Vector2D LookMax(glm::radians(105.0f), glm::radians(65.0f));
const Vector3D Neck(0, -0.10f, 0.08f);
// how far in front of the eye the radio message is where the 3D cockpit's model has nothing (m)
const float MessageDepth = 0.6f;
// a step of an outside view's camera for every sixteenth of the window's width a finger or the
// mouse drags, so that a drag across it goes once round the boat; a step of the zoom for every
// 24th two fingers move apart or together
const double ViewDragSteps = fight::OutsideView::TurnSteps;
const double ViewPinchSteps = 24;
// the right stick moves an outside view's camera a step at a time while held, at this interval
const float ViewStickRepeat = 0.2f;
// after the drag the head turns back to the front, about two thirds of the way in this time
const float LookReturn = 0.18f;
// the head counts as in its place when turned less than this
const float LookCentred = glm::radians(1.0f);
// the head follows the right stick of a game controller, two thirds of the way in this time
const float LookFollow = 0.08f;
// the d-pad changes the speed again and again while held: after this long, then at this interval
const float RepeatDelay = 0.4f;
// the 2D cockpit's shake (HUD::cockpitShake): the panel's distance (m), the share of the head's
// jolts and rattle it shows and its enlargement
const float ShakePanel = 0.6f;
const float ShakeShare = 0.5f;
const float ShakeEnlarge = 1.02f;
const float RepeatInterval = 0.1f;

void readSettings()
{
    if (g_settingsRead)
        return;
    g_settingsRead = true;
    g_cockpitMode = util::Settings::value("cockpit/mode") == "3d" ? HUD::CockpitMode::Model : HUD::CockpitMode::Art;
    g_headMotion = util::Settings::floatValue("cockpit/shake", 1.0f);
}

// The pilot's head turned by `rotation` (boat camera frame): how points at infinity move in the
// view, as a homography of its normalized device coordinates. Applied to clip coordinates, it
// keeps HUD symbols in the window on what they mark in the world.
Matrix viewTurn(const Matrix &projection, const glm::mat3 &rotation)
{
    // camera directions to homogeneous x, y, w of the view
    glm::mat3 k;
    for (int c = 0; c < 3; c++)
    {
        k[c][0] = projection[c][0];
        k[c][1] = projection[c][1];
        k[c][2] = projection[c][3];
    }
    const glm::mat3 h = k*glm::transpose(rotation)*glm::inverse(k);
    Matrix m(1);
    for (int c = 0; c < 2; c++)
    {
        m[c][0] = h[c][0];
        m[c][1] = h[c][1];
        m[c][3] = h[c][2];
    }
    m[3][0] = h[2][0];
    m[3][1] = h[2][1];
    m[3][3] = h[2][2];
    return m;
}

}


HUD::CockpitMode HUD::cockpitMode()
{
    readSettings();
    return g_cockpitMode;
}


void HUD::setCockpitMode(CockpitMode mode, bool save)
{
    readSettings();
    g_cockpitMode = mode;
    if (save)
        util::Settings::setValue("cockpit/mode", mode == CockpitMode::Model ? "3d" : "2d");
}


float HUD::headMotion()
{
    readSettings();
    return g_headMotion;
}


void HUD::setFixedStep(float seconds)
{
    g_fixedStep = seconds;
}


void HUD::setRefreshRate(float hertz)
{
    g_refreshPeriod = hertz > 0 ? 1/hertz : 0;
}


void HUD::setLook(float yaw, float pitch)
{
    g_lookFixed = true;
    g_look = glm::clamp(Vector2D(glm::radians(yaw), glm::radians(pitch)), LookMin, LookMax);
}


void HUD::setHeadMotion(float strength, bool save)
{
    readSettings();
    g_headMotion = strength;
    if (save)
        util::Settings::setValue("cockpit/shake", strength);
}


HUD::HUD() :
    m_scenario(nullptr),
    m_debugOverlay(nullptr),
    m_debugOverlayVisible(false),
    m_menu(nullptr),
    m_pages(nullptr),
    m_paused(false),
    m_frozen(false),
    m_successShown(false),
    m_failureShown(false),
    m_deathTime(-1),
    m_focal(245.5f),
    m_looking(false),
    m_stepClock(fight::Scenario::Step),
    m_colorTable("gfx:pal/gui/border.pal"),
    m_fontGreen("gfx:fnt/cpit1ahc.fnt", m_colorTable, true, false),
    m_fontRed("gfx:fnt/cpit1bhc.fnt", m_colorTable, true, false),
    m_fontYellow("gfx:fnt/cpit1chc.fnt", m_colorTable, true, false)
{
    TouchControls::Handlers handlers;
    handlers.press = [this](const input::KeyEvent &key, int button) { pressKey(key, TouchButtons + button); };
    handlers.release = [this](const input::KeyEvent &, int button) { releaseKey(TouchButtons + button); };
    handlers.stick = [this](const Vector2D &stick) { m_touchStick = stick; updateStick(); };
    handlers.lookStart = [this](const PointD &position) { startLook(position); };
    handlers.lookMove = [this](const PointD &position) { moveLook(position); };
    handlers.lookEnd = [this]() { m_looking = false; };
    handlers.pinch = [this](double distance) { pinch(distance); };
    handlers.pinchEnd = [this]() { m_pinchStart = -1; };
    handlers.tap = [this](const PointD &position) { tapMonitor(position); };
    m_touch.reset(new TouchControls(m_fontGreen, m_fontYellow, handlers));
    gfx::Image shade(1, 1, gfx::Image::ARGB32);
    shade.setPixel(0, 0, gfx::rgba(0, 0, 0, 128));
    m_shade = gfx::Texture(shade, false);

}


HUD::~HUD()
{
}


bool HUD::showsModel() const
{
    return cockpitMode() == CockpitMode::Model && m_model && m_model->isReady();
}


Rect HUD::readRect(const txt::DesFile &file)
{
    return Rect(file.value("X1").toInt(), file.value("Y1").toInt(), file.value("Width").toInt(), file.value("Height").toInt());
}


gfx::Image HUD::getImage(const String &name)
{
    return gfx::Image::load(String("gfx:img/cockpit/%1.img").arg(name), m_colorTable);
}


void HUD::load(game::Boat *boat)
{
    m_boat = boat;
    for (const auto &child : m_children)
        child->setParentWidget(nullptr);
    m_children.clear();

    m_wide = false;
    m_cockpit.setTexture(gfx::Image::load(String("vfx:cockpit/%1/cockpit.r16").arg(boat->cockpit()), 640, 480, true));

    txt::DesFile file(String("vfx:cockpit/%1.des").arg(boat->cockpit()));

    // the camera the cockpit art was rendered with
    const Cockpit3D::Camera camera = Cockpit3D::artCamera(boat->cockpit());
    m_center = Point(int(camera.center.x), int(camera.center.y));
    m_focal = camera.focal;
    const std::string model = Cockpit3D::find(boat->cockpit());
    m_model = model.empty() ? nullptr : Cockpit3D::get(model);
    if (m_model)
        m_model->setCamera(m_focal, m_center);
    else if (cockpitMode() == CockpitMode::Model)
        std::cerr << "No 3D cockpit cockpit_" << boat->cockpit() << ".glb in "
                  << Cockpit3D::directory() << " or " << (Cockpit3D::kitDirectory().empty() ? "the program's cockpits" : Cockpit3D::kitDirectory())
                  << ", showing the 2D cockpit" << std::endl;
    m_rectGL = Rect();

    m_integerScale = true;

    file.setSection("hudshield");
    Shield *shield = new Shield(this, readRect(file));
    m_children.emplace_back(shield);

    file.setSection("hudactivesonarphase");
    ActiveSonar *activeSonar = new ActiveSonar(this, readRect(file));
    m_children.emplace_back(activeSonar);

    file.setSection("hudautopilot");
    Autopilot *autopilot = new Autopilot(this, readRect(file));
    m_children.emplace_back(autopilot);

    // status monitors: with two, the first shows a weapon and the second the armor; I switches
    // between the armor and the system state (a single one starts on a weapon; F1-F4 bring it back)
    m_slaveMonitors.clear();
    for (int i = 0; i < 2; i++)
    {
        file.setSection(String("slavemonitor%1").arg(i));
        if (!file.contains("X1"))
            continue;
        SlaveMonitor *monitor = new SlaveMonitor(this, file, i == 0 ? SlaveMonitor::Page::Weapon : SlaveMonitor::Page::Armor,
                                                 i == 0 ? fight::Scenario::Monitor::Slave0 : fight::Scenario::Monitor::Slave1);
        m_children.emplace_back(monitor);
        m_slaveMonitors.push_back(monitor);
    }

    file.setSection("hudalertblock");
    Alert *alert = new Alert(this, readRect(file));
    m_children.emplace_back(alert);

    file.setSection("hudthreatblock");
    Threat *threat = new Threat(this, readRect(file));
    m_children.emplace_back(threat);
    m_threat = threat;

    file.setSection("hudsymbolblock1");
    Symbols *symbols = new Symbols(this, readRect(file));
    m_children.emplace_back(symbols);

    file.setSection("hudpauseblock");
    Pause *pause = new Pause(this, readRect(file));
    m_children.emplace_back(pause);
    m_pause = pause;

    m_menu = new MissionMenu(this, m_center);
    m_menu->setLoadOffered(m_loadOffered);
    m_children.emplace_back(m_menu);
    m_pages = new Pages(this);
    m_children.emplace_back(m_pages);

    m_integerScale = true;

    file.setSection("hudheading");
    Heading *heading = new Heading(this, readRect(file));
    m_children.emplace_back(heading);

    file.setSection("hudbeta");
    Beta *beta = new Beta(this, readRect(file));
    m_children.emplace_back(beta);

    file.setSection("hudmeter");
    Meter *meter = new Meter(this, readRect(file), glm::ivec2(file.value("BarX1").toInt(), file.value("BarY1").toInt()), file.value("BarHeight").toInt(), false);
    m_children.emplace_back(meter);

    file.setSection("hudkmeter");
    Meter *kmeter = new Meter(this, readRect(file), glm::ivec2(file.value("BarX1").toInt(), file.value("BarY1").toInt()), file.value("BarHeight").toInt(), true);
    m_children.emplace_back(kmeter);

    file.setSection("huddigiblock1");
    DigiBlock *digiBlock = new DigiBlock(this, readRect(file));
    m_children.emplace_back(digiBlock);

    file.setSection("hudenergybar");
    EnergyBar *energyBar = new EnergyBar(this, readRect(file));
    m_children.emplace_back(energyBar);

    file.setSection("mastermonitor");
    m_menu->setScreen(readRect(file));
    MasterMonitor *masterMonitor = new MasterMonitor(this, readRect(file), Rect(file.value("ObservationX1").toInt(), file.value("ObservationY1").toInt(), file.value("ObservationWidth").toInt(), file.value("ObservationHeight").toInt()), file);
    m_children.emplace_back(masterMonitor);

    file.setSection("roundmonitor0");
    m_sonar1 = new SonarMonitor(this, file, 360, fight::Scenario::Monitor::Round0);
    m_children.emplace_back(m_sonar1);

    file.setSection("roundmonitor1");
    m_sonar2 = new SonarMonitor(this, file, 180, fight::Scenario::Monitor::Round1);
    m_children.emplace_back(m_sonar2);

    // the radio message over the monitors and their lamps (in Zorn's cockpit its line crosses
    // the master monitor's lamp)
    file.setSection("radiomessage");
    RadioMessage *radioMessage = new RadioMessage(this, Rect(file.value("X").toInt(), file.value("Y").toInt(), 640 - file.value("X").toInt()*2, 12));
    m_children.emplace_back(radioMessage);
    m_radioMessage = radioMessage;

    m_integerScale = false;

    file.setSection("masterhud");
    Master *master = new Master(this, readRect(file));
    m_children.emplace_back(master);

    Crosshair *crosshair = new Crosshair(this, m_center, &master->clipRect());
    m_children.emplace_back(crosshair);

    file.setSection("hudsynthetichorizon");
    Horizon *horizon = new Horizon(this, m_center, file);
    m_children.emplace_back(horizon);

    m_debugOverlay = new DebugOverlay(this);
    m_children.emplace_back(m_debugOverlay);
    setDebugOverlay(m_debugOverlayVisible);
}


void HUD::setDebugOverlay(bool visible)
{
    m_debugOverlayVisible = visible;
    if (!m_debugOverlay)
        return;
    if (visible)
        m_debugOverlay->show();
    else
        m_debugOverlay->hide();
}


void HUD::start(fight::Scenario *scenario)
{
    hideCursor();
    m_rectGL = Rect();
    m_scenario = scenario;
    m_scenario->setBoat(m_boat);
    m_lastFrame = std::chrono::steady_clock::now();
    m_frames = 0;
    m_stepClock.reset();
    // (not the time the mission took to load)
    m_frameRate = FrameRate();
    m_frameBegin = std::chrono::steady_clock::time_point();
    m_countFrames = 0;
    m_countLongest = 0;
    m_countWork = 0;
    m_navPoint = -1;
    // the sonar's zoom as at the start of every mission
    m_sonar1->setScale(360);
    m_sonar2->setScale(180);
    m_paused = false;
    m_frozen = false;
    m_dimming = 1;
    m_successShown = false;
    m_failureShown = false;
    m_deathTime = -1;
    m_menu->setOverView(false);
    m_menu->open(MissionMenu::Page::None);
    m_viewStickWait = -1;
    m_pinchStart = -1;
    m_wheel = 0;
    // the controller's buttons and sticks start let go: those still held as the last mission ended
    // (LB+Start for the autopilot) were let go on a screen that isn't the HUD's
    m_shoulder = false;
    m_heldKeys.clear();
    m_repeat = -1;
    m_padStick = m_lookStick = Vector2D(0);
    updateStick();
    m_pages->close();
    m_scenario->headMotion().setStrength(headMotion());
    // The mission's CD track plays as its music.
    if (m_scenario->cdTrack() > 0 && sfx::Music::isEnabled())
        playMusic(m_scenario->cdTrack());
#if defined(SDL_PLATFORM_IOS)
    // on the iPad without a keyboard and a game controller the touch controls are there at once
    if (!g_touchControlsChecked)
        g_touchControls = !SDL_HasKeyboard() && !SDL_HasGamepad();
#endif
    g_touchControlsChecked = true;
    // a finger on the screen comes back to the controls of the new mission when it is lifted
    releaseTouch();
}


// lets go of the touch controls' stick, buttons and head turning
void HUD::releaseTouch()
{
    m_touch->reset();
    m_touchStick = Vector2D(0);
    m_looking = false;
    for (auto it = m_heldKeys.begin(); it != m_heldKeys.end(); )
        it = it->first >= TouchButtons ? m_heldKeys.erase(it) : std::next(it);
    if (m_repeat >= TouchButtons)
        m_repeat = -1;
    updateStick();
}


void HUD::step(float elapsedTime)
{
    if (!m_scenario)
        return;

    // (also in a pause)
    m_touch->update(elapsedTime);
    // P fades the world into the water's dark blue in half a second, the mission going on until it
    // is dark, and back in as the mission goes on again (docs/ROADMAP.md, appendix E)
    const float pauseFade = 0.5f;
    m_dimming = glm::clamp(m_dimming + (m_paused ? -elapsedTime : elapsedTime)/pauseFade, 0.0f, 1.0f);
    m_scenario->setDimming(m_dimming);
    setFrozen((m_paused && m_dimming <= 0) || m_menu->pauses());
    m_music.update();
    if (m_frozen)
        elapsedTime = 0;
    if (m_repeat >= 0 && elapsedTime > 0)
    {
        m_repeatWait -= elapsedTime;
        while (m_repeatWait <= 0 && m_repeat >= 0)
        {
            m_repeatWait += RepeatInterval;
            input::KeyEvent key = m_heldKeys[m_repeat];
            press(&key);
        }
    }
    // the mission goes on in its fixed steps (fight::Scenario::Step), as many as the time asks for:
    // one a frame at 60 Hz, one every other frame at 120 Hz. The frame is then drawn as far past
    // the last step as its time is, so the picture moves evenly whatever the display's refresh
    for (int steps = m_stepClock.advance(elapsedTime); steps > 0; steps--)
        m_scenario->update(fight::Scenario::Step);
    m_scenario->setDrawAhead(m_stepClock.ahead());

    updateMissionState();
}


void HUD::pause()
{
    if (!m_scenario)
        return;
    m_paused = true;
    // the app interrupted: dark at once
    m_dimming = 0;
    m_scenario->setDimming(m_dimming);
    setFrozen(true);
}


void HUD::setFrozen(bool frozen)
{
    if (frozen == m_frozen)
        return;
    m_frozen = frozen;
    if (frozen)
        sfx::SoundSystem::get()->pauseAll();
    else
        sfx::SoundSystem::get()->resumeAll();
    m_music.pause(frozen);
}


void HUD::updateMissionState()
{
    auto text = [](int n) { return txt::StringTable::get(txt::StringFight(n)).trimmed(); };
    const fight::ConditionManager &conditions = m_scenario->conditionManager();
    const MissionMenu::Page page = m_menu->page();

    if (m_scenario->playerDestroyed())
    {
        if (m_deathTime < 0)
        {
            m_deathTime = m_scenario->time();
            // the touch controls are gone in the death view; only the menu takes taps
            releaseTouch();
            m_menu->setOverView(true);
            m_menu->notice({ text(13) }, 3.0f);
        }
        // the menu once the destruction sequence is over and the death view has watched the
        // wreck for eight seconds (docs/ROADMAP.md, appendix R)
        else if (m_scenario->time() >= m_deathTime + 10.0f && page != MissionMenu::Page::Died)
        {
            m_menu->open(MissionMenu::Page::Died);
            m_eventDied();
        }
        return;
    }

    if (conditions.failed() && !m_failureShown)
    {
        m_failureShown = true;
        m_menu->notice({ text(12) }, 10.0f);
    }
    if (conditions.failureEnded() && page != MissionMenu::Page::GameOver)
    {
        m_menu->open(MissionMenu::Page::GameOver);
        m_eventFailure();
    }
    if (conditions.autopilot() && !m_successShown)
    {
        m_successShown = true;
        m_menu->notice({ text(11) }, 4.0f);
    }
}


void HUD::setDestinations(const StringList &names)
{
    m_menu->setDestinations(names);
}


void HUD::setBriefing(const StringList &text, const StringList &targets, const StringList &tips)
{
    m_pages->setBriefing(text, targets, tips);
}


int HUD::destination() const
{
    return m_menu->destinations().isEmpty() ? -1 : m_menu->destination();
}


void HUD::engageAutopilot()
{
    // with one destination the original went there at once
    if (m_menu->destinations().size() <= 1)
        leave(m_eventSuccess);
    else
        m_menu->open(MissionMenu::Page::Autopilot);
}


void HUD::leave(util::event<> &event)
{
    // paused sounds would never play again
    setFrozen(false);
    m_music.stop();
    m_paused = false;
    if (m_scenario)
        m_scenario->player()->leaveMission();
    m_scenario = nullptr;
    event();
}


void HUD::setRect(const Rect &rect)
{
    m_touch->setSize(rect.width, rect.height);
    if (m_rectGL.width == rect.width && m_rectGL.height == rect.height)
        return;

    m_rectGL = rect;
    Renderer::setRect(rect);

    const RectD ortho = rectOrtho();
    if (m_wide)
        m_rectHUD = RectF(rect.x, rect.y - ortho.y/ortho.height*rect.height, rect.width, rect.height*480/ortho.height);
    else
        m_rectHUD = RectF(rect.x - ortho.x/ortho.width*rect.width, rect.y - ortho.y/ortho.height*rect.height, rect.width*640/ortho.width, rect.height*480/ortho.height);

    if (m_scenario)
    {
        Renderer::setRect(Rect(glm::round(m_rectHUD.x), glm::round(m_rectHUD.y), glm::round(m_rectHUD.width), glm::round(m_rectHUD.height)));
        m_centerNDC = Vector2D(m_projectionMatrix * Vector4D(m_center, 0, 1));
        // the world at 60° over the 480 rows in either cockpit; the 3D cockpit's model gets the
        // art's own camera in drawModel()
        m_scenario->setRect(m_rectHUD, m_centerNDC);
    }

    int w = 640;
    int h = 480;
    while (w + 640 <= rect.width && h + 480 <= rect.height)
    {
        w += 640;
        h += 480;
    }
    m_integerScaleProjectionMatrix = glm::ortho(0.0f, m_rectHUD.width*640/w, m_rectHUD.height*480/h, 0.0f);
    m_noScaleProjectionMatrix = glm::ortho(0.0f, m_rectHUD.width, m_rectHUD.height, 0.0f);
    // the monitors, the HUD and its marks on the targets and the crosshair scaled as the cockpit
    // art is, filling their screens as in the original; settings.ini HUD/fill=false brings back
    // the monitors in whole-number steps and the marks unscaled
    if (util::Settings::boolValue("HUD/fill", true) && m_rectHUD.height > 0)
        m_integerScaleProjectionMatrix = m_noScaleProjectionMatrix
            = glm::ortho(0.0f, m_rectHUD.width*480/m_rectHUD.height, 480.0f, 0.0f);
    m_integerScaleProjectionMatrixInverted = glm::inverse(m_integerScaleProjectionMatrix);
    m_noScaleProjectionMatrixInverted = glm::inverse(m_noScaleProjectionMatrix);
}


Point HUD::project(const Point &point)
{
    return glm::ivec2(glm::round(hudProjectionMatrixInverted() * (m_projectionMatrix * Vector4D(point, 0, 1))));
}


Rect HUD::projectCenter(const Rect &rect)
{
    return Rect(project(rect.center()) - glm::ivec2(rect.width/2, rect.height/2), rect.size());
}


void HUD::draw()
{
    const auto begin = std::chrono::steady_clock::now();
    drawFrame();
    countFrame(begin, std::chrono::steady_clock::now());
}


bool HUD::touchControls()
{
    return g_touchControls;
}


void HUD::countFrame(std::chrono::steady_clock::time_point begin, std::chrono::steady_clock::time_point end)
{
    // with a fixed step the screenshots repeat exactly, which the times wouldn't
    if (!m_scenario || g_fixedStep > 0)
        return;
    using Milliseconds = std::chrono::duration<double, std::milli>;
    if (m_frameBegin == std::chrono::steady_clock::time_point())
    {
        m_countBegin = begin;
    }
    else
    {
        m_countFrames++;
        m_countLongest = std::max(m_countLongest, Milliseconds(begin - m_frameBegin).count());
        m_countWork += Milliseconds(end - begin).count();
    }
    m_frameBegin = begin;
    const double counted = Milliseconds(begin - m_countBegin).count();
    if (counted >= 1000 && m_countFrames > 0)
    {
        m_frameRate = { float(m_countFrames*1000/counted), float(counted/m_countFrames), float(m_countLongest), float(m_countWork/m_countFrames) };
        m_countBegin = begin;
        m_countFrames = 0;
        m_countLongest = 0;
        m_countWork = 0;
    }
}


void HUD::drawFrame()
{
    if (!m_scenario)
    {
        setupGL(true);
        m_cockpit.doDraw();
        return;
    }

    const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    const float passed = g_fixedStep > 0 ? g_fixedStep : std::chrono::duration<float>(now - m_lastFrame).count();
    // the mission's time is the display's; it doesn't catch up with more than a quarter of a second
    // (e.g. after the window was hidden)
    const float elapsed = g_fixedStep > 0 ? g_fixedStep : std::min(fight::StepClock::displayTime(passed, g_refreshPeriod), 0.25f);
    m_frames++;
    step(elapsed);
    updateLook(passed);
    if (m_scenario)
        updateViewStick(passed);
    m_lastFrame = now;
    // a handler of the events in step() may have ended the mission
    if (!m_scenario)
    {
        setupGL(true);
        m_cockpit.doDraw();
        return;
    }

    // the GL viewport is in device pixels, the rects in logical pixels
    const double pixelRatio = window() ? window()->devicePixelRatio() : 1.0;
    if (m_scenario->outside())
    {
        drawOutsideView(pixelRatio);
        // the boat is still flown from outside, but not in the death view
        if (!m_scenario->playerDestroyed())
            drawTouchControls(pixelRatio);
        return;
    }
    // the 3D cockpit is loaded (a kit's texture painted) while the 2D one is shown; with a fixed
    // step at once, for repeatable screenshots
    if (cockpitMode() == CockpitMode::Model && m_model && m_model->isValid())
    {
        const bool ready = m_model->isReady();
        m_model->prepare(m_boat->cockpit(), g_fixedStep > 0);
        if (m_model->isReady() != ready)
            m_rectGL = Rect();      // the view angle changes with it
    }
    // (in the frame in which the cockpit changes, the view's rectangle is not set for it yet: that
    // frame shows the 2D cockpit once more, or it would show nothing)
    if (showsModel() && m_rectGL.width > 0 && drawModel(pixelRatio))
    {
        drawTouchControls(pixelRatio);
        return;
    }
    if (rect().x != m_rectGL.x || rect().y != m_rectGL.y)
        glViewport(rect().x*pixelRatio, rect().y*pixelRatio, rect().width*pixelRatio, rect().height*pixelRatio);

    m_scenario->draw();

    // the cockpit, its instruments and the radio message shake, the world and the HUD in the
    // window don't
    const Matrix shake = cockpitShake()*cockpitEnlargement();
    setupGL(false);
    gfx::Pipeline::setProjection(m_projectionMatrix*shake);
    m_cockpit.doDraw();

    m_integerScale = true;
    gfx::Pipeline::setProjection(m_integerScaleProjectionMatrix*shake);
    m_integerScaleWidget.doDraw();
    drawRadioMessage();

    m_integerScale = false;
    gfx::Pipeline::setProjection(m_noScaleProjectionMatrix);
    m_noScaleWidget.doDraw();

    m_integerScale = true;
    gfx::Pipeline::setProjection(m_integerScaleProjectionMatrix);
    m_menu->doDraw();
    m_pages->doDraw();
    m_integerScale = false;

    if (rect().x != m_rectGL.x || rect().y != m_rectGL.y)
        glViewport(m_rectGL.x*pixelRatio, m_rectGL.y*pixelRatio, m_rectGL.width*pixelRatio, m_rectGL.height*pixelRatio);
    drawTouchControls(pixelRatio);
}


void HUD::setLoadOffered(bool offered)
{
    m_loadOffered = offered;
    if (m_menu)
        m_menu->setLoadOffered(offered);
}


// The 2D cockpit's shake: its art and instruments are a panel ShakePanel in front of the eye, seen
// from the head as the jolts and the rattle move it (half as far as the 3D cockpit's), while the
// world stays. A map in the art's pixels, applied before its projection
Matrix HUD::cockpitShake() const
{
    const Matrix head = glm::inverse(m_scenario->headMotion().shakeTransform());
    const Vector2D center(m_center);
    auto seen = [&](const Vector2D &point) {
        const Vector3D panel((point.x - center.x)/m_focal*ShakePanel, -(point.y - center.y)/m_focal*ShakePanel, -ShakePanel);
        const Vector3D eye = glm::mix(panel, Vector3D(head*Vector4D(panel, 1)), ShakeShare);
        return center + Vector2D(eye.x, -eye.y)*(m_focal/-eye.z);
    };
    const Vector2D origin = seen(center);
    const Vector2D x = (seen(center + Vector2D(100, 0)) - origin)/100.0f;
    const Vector2D y = (seen(center + Vector2D(0, 100)) - origin)/100.0f;
    // u' = origin + x*(u - center) + y*(v - center), after the enlargement about (320, 240)
    Matrix shake(1);
    shake[0] = Vector4D(x, 0, 0);
    shake[1] = Vector4D(y, 0, 0);
    shake[3] = Vector4D(origin - x*center.x - y*center.y, 0, 1);
    return shake;
}


// A flat panel that is fixed in the cockpit, `distance` metres in front of the eye at rest and
// facing it, as the pilot sees it when looking around without the head's shake. The result maps
// the clip coordinates of the 640x480 view; with the look straight ahead it changes nothing.
Matrix HUD::cockpitPanel(float distance) const
{
    const Matrix projection = glm::translate(Vector3D(m_centerNDC, 0))
                            * glm::perspective(2*std::atan(240/m_focal), m_rectHUD.width/m_rectHUD.height, 0.02f, 20.0f);
    // from the view's normalized device coordinates to the point of the panel that shows there
    const float x = distance/projection[0][0], y = distance/projection[1][1];
    Matrix panel(0);
    panel[0][0] = x;
    panel[1][1] = y;
    panel[3] = Vector4D(-m_centerNDC.x*x, -m_centerNDC.y*y, -distance, 1);
    return projection*glm::inverse(lookTransform())*panel;
}


// The 2D cockpit's art and instruments are drawn ShakeEnlarge times as large about the art's
// centre, so that only hard shakes show the art's edges
Matrix HUD::cockpitEnlargement() const
{
    return glm::translate(Vector3D(320, 240, 0))*glm::scale(Vector3D(ShakeEnlarge, ShakeEnlarge, 1))*glm::translate(Vector3D(-320, -240, 0));
}


// The 2D cockpit's radio message is at the place that the cockpit's description file gives it,
// and it shakes with the cockpit (docs/KNOWLEDGE.md 9.12). It is not
// enlarged with the art: most cockpits have the line in the last rows of the picture, which the
// enlargement would move out of it. A shake moves the line no further than the picture's edge
void HUD::drawRadioMessage()
{
    const Matrix shake = cockpitShake();
    const Rect rect = m_radioMessage->rect();
    Vector2D low(0), high(0);
    for (int i = 0; i < 4; i++)
    {
        const Vector2D corner(rect.x + (i & 1 ? rect.width : 0), rect.y + (i & 2 ? rect.height : 0));
        const Vector2D moved(shake*Vector4D(corner, 0, 1));
        low = glm::max(low, -moved);
        high = glm::max(high, moved - Vector2D(640, 480));
    }
    m_integerScale = true;
    gfx::Pipeline::setProjection(m_integerScaleProjectionMatrix*glm::translate(Vector3D(low - high, 0))*shake);
    m_radioMessage->drawInPlace();
}


// The views from outside (docs/ROADMAP.md, appendices R and V): the world without the cockpit,
// black bars above and below with a grey line in rows 60 and 419 of the view, the view's name
// (FIGHTEXT 14, 18 or 19) at the bottom left, and the menu and the pages over the world. The
// death view's world is in rows 64 to 415 and columns 23 to 612, the rest of those rows in the
// water's blue; the other views' in rows 64 to 418 across the whole window, with the radio
// message in the bar below
void HUD::drawOutsideView(double pixelRatio)
{
    using Mode = fight::OutsideView::Mode;
    const fight::OutsideView &view = m_scenario->outsideView();
    const bool death = view.mode() == Mode::Death;
    const Point topLeft = death ? Point(23, 64) : Point(0, 64);
    const Point bottomRight = death ? Point(613, 416) : Point(640, 419);
    m_integerScale = true;
    const Point a = project(topLeft), b = project(bottomRight);
    // the HUD's integer scale in window pixels
    const float scale = rect().width*m_integerScaleProjectionMatrix[0][0]/2;
    const float x0 = death ? rect().x + a.x*scale : m_rectGL.x;
    const float x1 = death ? rect().x + b.x*scale : m_rectGL.x + m_rectGL.width;
    const float y0 = a.y*scale, y1 = b.y*scale;
    // window rows (from the bottom, in device pixels) of the view's rows
    auto rowGL = [&](int row) { return int(std::lround((rect().y + rect().height - project(Point(0, row)).y*scale)*pixelRatio)); };
    auto fill = [](int x, int y, int width, int height, float grey, float blue) {
        glScissor(x, y, width, height);
        glClearColor(grey, grey, grey + blue, 1);
        glClear(GL_COLOR_BUFFER_BIT);
    };
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    glEnable(GL_SCISSOR_TEST);
    const int wide = 1 << 20;
    fill(0, rowGL(61), wide, rowGL(60) - rowGL(61), 0.3f, 0);
    fill(0, rowGL(420), wide, rowGL(419) - rowGL(420), 0.3f, 0);
    if (death)
        fill(0, rowGL(bottomRight.y), wide, rowGL(topLeft.y) - rowGL(bottomRight.y), 0, 0.15f);
    const int left = int(std::lround(x0*pixelRatio)), width = int(std::lround((x1 - x0)*pixelRatio));
    glScissor(left, rowGL(bottomRight.y), width, rowGL(topLeft.y) - rowGL(bottomRight.y));
    glViewport(left, rowGL(bottomRight.y), width, rowGL(topLeft.y) - rowGL(bottomRight.y));
    // the cockpit view's scale (60° over the 480 rows), cut to the picture
    const float fovY = 2*std::atan(std::tan(glm::radians(30.0f))*(bottomRight.y - topLeft.y)/480);
    m_scenario->draw(glm::perspective(fovY, (x1 - x0)/(y1 - y0), 0.1f, 500.0f), m_scenario->viewMatrix());
    glDisable(GL_SCISSOR_TEST);

    glViewport(rect().x*pixelRatio, rect().y*pixelRatio, rect().width*pixelRatio, rect().height*pixelRatio);
    setupGL(false);
    gfx::Pipeline::setProjection(m_integerScaleProjectionMatrix);
    const int name = death ? 18 : view.mode() == Mode::Chase ? 14 : 19;
    fontGreen().draw(txt::StringTable::get(txt::StringFight(name)), project(Point(8, 405)));
    if (view.mode() == Mode::Chase && !view.watchesTarget())
        drawChaseInstruments();
    if (!death)
        m_radioMessage->drawAt(Rect(64, 460, 512, 12));
    // (where the cockpit has it)
    m_pause->doDraw();
    m_menu->doDraw();
    m_pages->doDraw();
    m_integerScale = false;

    glViewport(m_rectGL.x*pixelRatio, m_rectGL.y*pixelRatio, m_rectGL.width*pixelRatio, m_rectGL.height*pixelRatio);
}


// The instruments over the chase view of the player's boat (docs/ROADMAP.md, appendix V), where
// the original has them: the table of all weapons at the top left and the system state at the top
// right (where the cockpits' SMALL layouts have their status monitors, the right one from the
// right edge), THREAT between them and the sonar's first range in a half dark square at the
// bottom right
void HUD::drawChaseInstruments()
{
    if (!m_slaveMonitors.empty())
    {
        m_slaveMonitors.front()->drawOverviewAt(Rect(8, 72, 96, 71));
        m_slaveMonitors.front()->drawSystemsAt(Rect(536, 72, 96, 71));
    }
    m_threat->drawAt(Rect(292, 80, 56, 18));
    const Point center(601, 376);
    const int radius = 32;
    const Point a = project(center - Point(radius)), b = project(center + Point(radius));
    m_shade.draw(RectF(a.x, a.y, b.x - a.x, b.y - a.y));
    m_sonar1->drawAt(center, radius);
}


// The 3D cockpit: the instruments go into a texture that is projected onto the model, the world
// and the model are drawn in the whole window as seen from the pilot's head, and the HUD in the
// window and the menu are drawn on top. False if the model can't be shown.
bool HUD::drawModel(double pixelRatio)
{
    // the instruments (everything in the art's pixel scale) with premultiplied alpha
    const int width = int(std::lround(m_rectHUD.width*pixelRatio)), height = int(std::lround(m_rectHUD.height*pixelRatio));
    if (!m_instruments || m_instruments->width() != width || m_instruments->height() != height)
        m_instruments.reset(new gfx::Framebuffer(width, height));
    if (!m_instruments->isValid())
    {
        m_model.reset();
        m_rectGL = Rect();
        return false;
    }
    m_instruments->bind();
    glViewport(0, 0, width, height);
    setupGL(false);
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    m_integerScale = true;
    gfx::Pipeline::setProjection(m_integerScaleProjectionMatrix);
    m_integerScaleWidget.doDraw();
    m_integerScale = false;
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    m_instruments->release();

    // the whole window shows the world and the model; the 640x480 view is a part of it
    glViewport(m_rectGL.x*pixelRatio, m_rectGL.y*pixelRatio, m_rectGL.width*pixelRatio, m_rectGL.height*pixelRatio);
    const Matrix toWindow = glm::translate(Vector3D((2*(m_rectHUD.x - m_rectGL.x) + m_rectHUD.width)/m_rectGL.width - 1,
                                                    1 - (2*(m_rectHUD.y - m_rectGL.y) + m_rectHUD.height)/m_rectGL.height, 0))
                          * glm::scale(Vector3D(m_rectHUD.width/m_rectGL.width, m_rectHUD.height/m_rectGL.height, 1));
    const Matrix head = lookTransform()*m_scenario->headMotion().transform();
    const Matrix headInverse = glm::inverse(head);
    m_scenario->draw(toWindow*m_scenario->projectionMatrix(), headInverse*m_scenario->cameraMatrix());

    // the model in its own depth range, from 2 cm in front of the eye
    glClear(GL_DEPTH_BUFFER_BIT);
    const Matrix modelProjection = toWindow*glm::translate(Vector3D(m_centerNDC, 0))
                                 * glm::perspective(2*std::atan(240/m_focal), m_rectHUD.width/m_rectHUD.height, 0.02f, 20.0f);
    if (!m_model->draw(modelProjection, headInverse))
    {
        // the 2D cockpit from now on
        m_rectGL = Rect();
        return false;
    }
    m_model->drawDecal(modelProjection, headInverse, m_instruments->texture());

    // the HUD in the window is collimated: it turns with the head but doesn't shift; the menu stays put
    glViewport(rect().x*pixelRatio, rect().y*pixelRatio, rect().width*pixelRatio, rect().height*pixelRatio);
    setupGL(false);
    gfx::Pipeline::setProjection(viewTurn(m_scenario->projectionMatrix(), glm::mat3(head))*m_noScaleProjectionMatrix);
    m_noScaleWidget.doDraw();

    // The radio message is a flat strip that is fixed in the cockpit: at the place where the 2D
    // cockpit shows it, and as far from the eye as the model is there. It turns with the
    // cockpit when the pilot looks around, but the head's shake does not move it.
    const Rect message = m_radioMessage->rect();
    const float depth = m_model->depthAt(message.x, message.y, message.width, message.height);
    m_integerScale = true;
    gfx::Pipeline::setProjection(cockpitPanel(depth > 0 ? depth : MessageDepth)*m_integerScaleProjectionMatrix);
    m_radioMessage->drawInPlace();
    gfx::Pipeline::setProjection(m_integerScaleProjectionMatrix);
    m_menu->doDraw();
    m_pages->doDraw();
    m_integerScale = false;

    glViewport(m_rectGL.x*pixelRatio, m_rectGL.y*pixelRatio, m_rectGL.width*pixelRatio, m_rectGL.height*pixelRatio);
    return true;
}


// The CD's audio tracks are files of the game data, as the game data import copies them out of
// the CD image. They play at half the volume, as CD audio is mastered louder than the game's
// sounds.
void HUD::playMusic(int cdTrack)
{
    char name[32];
    std::snprintf(name, sizeof(name), "sfx:cd/track%02d.wav", cdTrack);
    m_music.play(util::DataPath::resolve(name), 0.5f);
}


// the keyboard: the touch controls go
void HUD::keyPressEvent(input::KeyEvent *e)
{
    if (e->key() != input::Key_None)
        g_touchControls = false;
    press(e);
}


void HUD::press(input::KeyEvent *e)
{
    if (!m_scenario)
        return;

    // O and Alt+A click whatever they do (sample 5)
    if (e->key() == input::Key_O || (e->key() == input::Key_A && (e->modifiers() & ~input::KeypadModifier) == input::AltModifier))
        sfx::SampleMap::get(sfx::Sample::Click).play();

    // Alt+1 to Alt+4 play the CD's audio tracks 2 to 5 and Alt+0 stops the music, with the digits
    // above the letters only and whatever menu is open; the keys do nothing while the option
    // "CD music" is off
    if (e->modifiers() == input::AltModifier && e->key() >= input::Key_0 && e->key() <= input::Key_4)
    {
        if (!sfx::Music::isEnabled())
            return;
        if (e->key() == input::Key_0)
            m_music.stop();
        else
            playMusic(e->key() - input::Key_0 + 1);
        return;
    }

    // the turret and autopilot menus only take digits, Esc and O; everything else still steers the boat
    const bool turretMenu = m_menu->page() != MissionMenu::Page::None && !m_menu->pauses();
    const bool menuKey = (e->key() >= input::Key_0 && e->key() <= input::Key_9) || e->key() == input::Key_Escape || e->key() == input::Key_O;
    if (m_menu->page() != MissionMenu::Page::None && (!turretMenu || menuKey))
    {
        menuAction(int(m_menu->keyPressEvent(e->key())));
        return;
    }

    // the help (H turns its pages), the radio log and the briefing (B or Enter turns its pages)
    // lie over the view until Esc (or M) closes them; the boat is still steered meanwhile
    if (m_pages->page() != Pages::Page::None)
    {
        if (e->key() == input::Key_Escape || (e->key() == input::Key_M && m_pages->page() == Pages::Page::Radio))
        {
            m_pages->close();
            return;
        }
        if ((e->key() == input::Key_H && m_pages->page() == Pages::Page::Help) ||
            ((e->key() == input::Key_B || e->key() == input::Key_Return || e->key() == input::Key_Enter) && m_pages->page() == Pages::Page::Briefing))
        {
            m_pages->next();
            return;
        }
    }
    // (no Esc menu while a view from outside is shown)
    if (e->key() == input::Key_Escape)
    {
        if (!m_scenario->outside())
            m_menu->open(MissionMenu::Page::Main);
        return;
    }
    if (e->key() == input::Key_H && !(e->modifiers() & ~input::KeypadModifier))
    {
        m_pages->open(Pages::Page::Help);
        return;
    }
    if (e->key() == input::Key_M && !(e->modifiers() & ~input::KeypadModifier))
    {
        m_pages->open(Pages::Page::Radio);
        return;
    }
    if (e->key() == input::Key_B && !(e->modifiers() & ~input::KeypadModifier))
    {
        m_pages->open(Pages::Page::Briefing);
        return;
    }
    // Alt+I sets the Fixer's repair priority (appendix O)
    if (e->key() == input::Key_I && (e->modifiers() & ~input::KeypadModifier) == input::AltModifier)
    {
        m_scenario->player()->cycleFixer();
        return;
    }
    if (e->key() == input::Key_O)
    {
        m_menu->setTurrets((m_scenario->player()->turret(0) ? 1 : 0) + (m_scenario->player()->turret(1) ? 1 : 0));
        m_menu->open(MissionMenu::Page::Turrets);
        return;
    }
    // Alt+V switches between the 2D and the 3D cockpit
    if (e->key() == input::Key_V && (e->modifiers() & ~input::KeypadModifier) == input::AltModifier)
    {
        setCockpit(cockpitMode() == CockpitMode::Model ? CockpitMode::Art : CockpitMode::Model);
        return;
    }
    // Ctrl+D, Cmd+D on macOS
    if (e->key() == input::Key_D && (e->modifiers() & input::ControlModifier))
    {
        setDebugOverlay(!m_debugOverlayVisible);
        return;
    }
    // debug: Ctrl+K (Cmd+K on macOS) skips the mission as if it had been accomplished
    if (e->key() == input::Key_K && (e->modifiers() & input::ControlModifier))
    {
        engageAutopilot();
        return;
    }
    if (e->key() == input::Key_P)
    {
        m_paused = !m_paused;
        return;
    }
    if (m_paused || m_scenario->playerDestroyed())
        return;
    if (e->key() == input::Key_V && !(e->modifiers() & ~input::KeypadModifier))
    {
        nextView();
        return;
    }
    // the views from outside by the number pad (docs/ROADMAP.md, appendix V): 0 the chase view of
    // the boat, 5 its look-at view, 1 and 7 the same of the target, the same key again the
    // cockpit; 9 and 3 zoom in and out, 4, 6, 8 and 2 move the look-at view's camera round the
    // boat to the left and right, up and down
    if (e->modifiers() & input::KeypadModifier)
    {
        using Mode = fight::OutsideView::Mode;
        const Mode mode = m_scenario->outsideView().mode();
        switch (e->key())
        {
        case input::Key_0: toggleView(Mode::Chase, false); return;
        case input::Key_1: toggleView(Mode::Chase, true); return;
        case input::Key_5: toggleView(Mode::LookAt, false); return;
        case input::Key_7: toggleView(Mode::LookAt, true); return;
        default: break;
        }
        if (mode != Mode::Cockpit)
            switch (e->key())
            {
            case input::Key_9: fight::OutsideView::zoom(1); return;
            case input::Key_3: fight::OutsideView::zoom(-1); return;
            default: break;
            }
        if (mode == Mode::LookAt)
            switch (e->key())
            {
            case input::Key_4: fight::OutsideView::turn(1, 0); return;
            case input::Key_6: fight::OutsideView::turn(-1, 0); return;
            case input::Key_8: fight::OutsideView::turn(0, 1); return;
            case input::Key_2: fight::OutsideView::turn(0, -1); return;
            default: break;
            }
    }
    // the commands that set something click (sample 5): the speed steps and stop, the engine, the
    // sonar and its zoom, the locks, the nav point, the armour and system page, what the radars
    // show (Alt+T, Alt+S) and the turret orders; the keys held for a while (full ahead and
    // astern, the booster, the gun) don't. Tab, Enter, F1-F4, Alt+I, O and Alt+A click where they
    // are handled
    const bool command = (e->key() >= input::Key_F5 && e->key() <= input::Key_F12) || e->key() == input::Key_S || e->key() == input::Key_X ||
                         e->key() == input::Key_C || e->key() == input::Key_QuoteLeft || e->key() == input::Key_R ||
                         e->key() == input::Key_L || e->key() == input::Key_U || e->key() == input::Key_J || e->key() == input::Key_G ||
                         e->key() == input::Key_T || e->key() == input::Key_N || e->key() == input::Key_I;
    if (command && !(e->modifiers() & input::ControlModifier))
        sfx::SampleMap::get(sfx::Sample::Click).play();
    if (e->key() == input::Key_N)
    {
        if ((e->modifiers() & ~input::KeypadModifier) == input::AltModifier)
        {
            if (m_navPoint >= 0)
            {
                m_scenario->target().lockNavPoint(m_scenario->navPoints()[m_navPoint]);
                sfx::SampleMap::get(sfx::Sample::LockOn).play();
            }
        }
        else
        {
            m_navPoint++;
            while (m_navPoint < m_scenario->navPoints().size() && !m_scenario->navPoints()[m_navPoint]->isEnabled())
                m_navPoint++;
            if (m_navPoint >= m_scenario->navPoints().size())
                m_navPoint = -1;
        }
    }
    // Alt+S shows only the enemies on the radars and the HUD, or everything again (not the next
    // speed step)
    if (e->key() == input::Key_S && (e->modifiers() & ~input::KeypadModifier) == input::AltModifier)
    {
        m_scenario->sonar().toggleOnlyEnemies();
        return;
    }
    if (e->key() == input::Key_R)
    {
        if ((e->modifiers() & ~input::KeypadModifier) == input::AltModifier)
        {
            int scale = m_sonar1->scale();
            if (scale == 90)
                scale = 360;
            else
                scale /= 2;
            m_sonar1->setScale(scale);
            m_sonar2->setScale(scale/2);
        }
        else
            m_scenario->sonar().toggle();
    }
    // a lock beeps (sample 7), a contact's whatever torpedo is loaded (a homing torpedo's lock
    // starts with it, fight::Player) and a nav point's; J, G and T go on to the next one each time
    fight::Target &target = m_scenario->target();
    const bool alt = (e->modifiers() & ~input::KeypadModifier) == input::AltModifier;
    if ((e->key() == input::Key_L && target.lockReticle()) || (e->key() == input::Key_U && target.lockNearestEnemy()) ||
        (e->key() == input::Key_J && target.lockNextAttacker()) || (e->key() == input::Key_G && target.lockNextTorpedo()) ||
        (e->key() == input::Key_T && !alt && target.lockNextObject()))
        sfx::SampleMap::get(sfx::Sample::LockOn).play();
    // Alt+T hides the friendly torpedoes on the radars and the HUD, or shows them again
    if (e->key() == input::Key_T && alt)
        m_scenario->sonar().toggleFriendlyTorpedoes();
    if (e->key() == input::Key_I && !m_slaveMonitors.empty())
    {
        SlaveMonitor *monitor = m_slaveMonitors.back();
        switch (monitor->page())
        {
        case SlaveMonitor::Page::Weapon: monitor->setPage(SlaveMonitor::Page::Armor); break;
        case SlaveMonitor::Page::Armor: monitor->setPage(SlaveMonitor::Page::Systems); break;
        case SlaveMonitor::Page::Systems: monitor->setPage(SlaveMonitor::Page::Armor); break;
        }
    }
    // F1-F4: the gun, the magazine or a turret on the weapon page, or the overview of all weapons
    if (e->key() >= input::Key_F1 && e->key() <= input::Key_F4 && !(e->modifiers() & input::AltModifier) && !m_slaveMonitors.empty())
    {
        m_slaveMonitors.front()->pressWeaponKey(SlaveMonitor::Weapon(e->key() - input::Key_F1));
        sfx::SampleMap::get(sfx::Sample::Click).play();
    }
    if (e->key() == input::Key_A)
    {
        if ((e->modifiers() & ~input::KeypadModifier) == input::AltModifier)
        {
            if (m_scenario->conditionManager().autopilot())
                engageAutopilot();
            else
                m_menu->notice({ txt::StringTable::get(txt::Fight31), txt::StringTable::get(txt::Fight32) }, 3.0f);
            // (not full ahead as A alone)
            return;
        }
    }

    m_scenario->keyPressEvent(e);
}


void HUD::toggleView(fight::OutsideView::Mode mode, bool target)
{
    fight::OutsideView &view = m_scenario->outsideView();
    if (view.mode() == mode && view.watchesTarget() == target)
        view.show(fight::OutsideView::Mode::Cockpit, false);
    else
        view.show(mode, target);
}


// V, the VIEW button and LB+Back: the cockpit, the chase and look-at views of the boat and, with a
// locked unit, of the target, and the cockpit again. The cockpit is the 2D or the 3D one, as the
// option "3D cockpit" says.
void HUD::nextView()
{
    using Mode = fight::OutsideView::Mode;
    fight::OutsideView &view = m_scenario->outsideView();
    if (view.mode() == Mode::Cockpit)
    {
        view.show(Mode::Chase, false);
        return;
    }
    const bool target = view.watchesTarget();
    if (view.mode() == Mode::Chase)
        view.show(Mode::LookAt, target);
    else if (target || !view.show(Mode::Chase, true))
        view.show(Mode::Cockpit, false);
}


void HUD::setCockpit(CockpitMode mode)
{
    setCockpitMode(mode, true);
    const bool model = cockpitMode() == CockpitMode::Model && m_model && m_model->isValid();
    if (cockpitMode() == CockpitMode::Model && !model)
        std::cerr << "No 3D cockpit for cockpit " << m_boat->cockpit() << " in "
                  << Cockpit3D::directory() << " or " << Cockpit3D::kitDirectory() << std::endl;
    m_menu->notice({ model ? "COCKPIT 3D" : "COCKPIT 2D" }, 1.5f);
    // the view angle changes with it
    m_rectGL = Rect();
}


// In the views from outside the right stick moves the camera a step at a time, again and again
// while it is held: round the boat (the look-at view's), with LB held up and down zooms
void HUD::updateViewStick(float elapsedTime)
{
    using Mode = fight::OutsideView::Mode;
    const Mode mode = m_scenario->outsideView().mode();
    const int x = m_lookStick.x > 0.5f ? 1 : m_lookStick.x < -0.5f ? -1 : 0;
    const int y = m_lookStick.y > 0.5f ? 1 : m_lookStick.y < -0.5f ? -1 : 0;
    if ((mode != Mode::Chase && mode != Mode::LookAt) || (x == 0 && y == 0))
    {
        m_viewStickWait = -1;
        return;
    }
    // the first step at once
    if (m_viewStickWait < 0)
        m_viewStickWait = RepeatDelay;
    else if ((m_viewStickWait -= elapsedTime) > 0)
        return;
    else
        m_viewStickWait += ViewStickRepeat;
    if (m_shoulder)
        fight::OutsideView::zoom(-y);
    else if (mode == Mode::LookAt)
        fight::OutsideView::turn(-x, -y);
}


void HUD::menuAction(int action)
{
    switch (MissionMenu::Action(action))
    {
    case MissionMenu::Action::None:
        break;
    // also after a pause (P, or the app interrupted on the iPad)
    case MissionMenu::Action::Continue:
        m_paused = false;
        break;
    case MissionMenu::Action::Abort:
        leave(m_eventAbort);
        break;
    case MissionMenu::Action::Restart:
        leave(m_eventRestart);
        break;
    case MissionMenu::Action::Load:
        leave(m_eventLoad);
        break;
    case MissionMenu::Action::Autopilot:
        leave(m_eventSuccess);
        break;
    case MissionMenu::Action::TurretOrder:
        {
            const fight::PlayerTurret::Order orders[4] = { fight::PlayerTurret::Order::Attack, fight::PlayerTurret::Order::Sync,
                                                           fight::PlayerTurret::Order::Search, fight::PlayerTurret::Order::Stop };
            for (int i = 0; i < 2; i++)
                if ((m_menu->turret() == i || m_menu->turret() < 0) && m_scenario->player()->turret(i))
                    m_scenario->player()->turret(i)->setOrder(orders[m_menu->turretOrder()]);
        }
        break;
    }
}


// The keys a game controller's buttons stand for in a mission, after the original's joystick
// buttons where it had them (fire, lock the target in the reticle, fire a torpedo, the next
// torpedo); LB held gives the second set. The help's last page shows them (Pages::drawController)
input::KeyEvent HUD::buttonKey(input::Button button)
{
    using namespace input;
    const bool second = m_shoulder;
    switch (button)
    {
    // the triggers full ahead and full astern while held, LB+RT the booster
    case Button_RightTrigger: return second ? KeyEvent(Key_Q) : KeyEvent(Key_A);
    case Button_LeftTrigger: return second ? KeyEvent() : KeyEvent(Key_Z);
    case Button_RightShoulder: return second ? KeyEvent(Key_N, AltModifier) : KeyEvent(Key_N);
    // the face buttons by their place: the gun on the right, a torpedo at the bottom
    case Button_East: return second ? KeyEvent(Key_J) : KeyEvent(Key_Space);
    case Button_South: return second ? KeyEvent(Key_G) : KeyEvent(Key_Tab);
    case Button_North: return second ? KeyEvent(Key_U) : KeyEvent(Key_L);
    case Button_West: return second ? KeyEvent(Key_D) : KeyEvent(Key_Return);
    // (the d-pad's up without LB steps through the weapon page, buttonPressEvent)
    case Button_Up: return second ? KeyEvent(Key_S) : KeyEvent();
    case Button_Down: return second ? KeyEvent(Key_X) : KeyEvent(Key_I);
    case Button_Left: return second ? KeyEvent(Key_QuoteLeft) : KeyEvent(Key_C);
    case Button_Right: return second ? KeyEvent(Key_R) : KeyEvent(Key_R, AltModifier);
    case Button_LeftStick: return second ? KeyEvent(Key_M) : KeyEvent(Key_H);
    case Button_RightStick: return second ? KeyEvent(Key_D, ControlModifier) : KeyEvent(Key_V);
    case Button_Start: return second ? KeyEvent(Key_A, AltModifier) : KeyEvent(Key_Escape);
    case Button_Back: return second ? KeyEvent(Key_O) : KeyEvent(Key_P);
    default: return KeyEvent();
    }
}


void HUD::buttonPressEvent(input::Button button)
{
    g_touchControls = false;
    if (!m_scenario || button == input::Button_None)
        return;
    if (button == input::Button_LeftShoulder)
    {
        m_shoulder = true;
        return;
    }

    // in the menus the d-pad picks an option, A takes it and B goes back; the turret menu leaves
    // the other buttons to the boat
    if (m_menu->page() != MissionMenu::Page::None)
    {
        const bool turretMenu = !m_menu->pauses();
        switch (button)
        {
        case input::Button_Up:
        case input::Button_Down:
            m_menu->select(button == input::Button_Up ? -1 : 1);
            return;
        case input::Button_South:
            menuAction(int(m_menu->choose()));
            return;
        case input::Button_East:
            menuAction(int(m_menu->back()));
            return;
        case input::Button_Start:
            if (!turretMenu)
            {
                menuAction(int(m_menu->back()));
                return;
            }
            break;
        case input::Button_Back:
            if (turretMenu)
            {
                input::KeyEvent key(input::Key_O);
                press(&key);
                return;
            }
            break;
        default:
            break;
        }
        if (!turretMenu)
            return;
    }

    const bool menu = m_menu->page() != MissionMenu::Page::None;
    // the d-pad's up: the weapon page's next weapon, then the overview, with the F keys' click
    if (button == input::Button_Up && !m_shoulder)
    {
        if (!m_slaveMonitors.empty() && !m_paused && !m_scenario->playerDestroyed())
        {
            m_slaveMonitors.front()->nextWeapon();
            sfx::SampleMap::get(sfx::Sample::Click).play();
        }
        return;
    }
    const input::KeyEvent key = buttonKey(button);
    // the help opened from the controller starts at the controller's page
    if (key.key() == input::Key_H && m_pages->page() == Pages::Page::None)
    {
        m_pages->openController();
        return;
    }
    pressKey(key, button);
    if (!m_scenario)
        return;
    // a menu opened by a button shows its highlight at once
    if (!menu && m_menu->page() != MissionMenu::Page::None)
        m_menu->select(0);
}


void HUD::buttonReleaseEvent(input::Button button)
{
    if (button == input::Button_None)
        return;
    if (button == input::Button_LeftShoulder)
        m_shoulder = false;
    releaseKey(button);
}


void HUD::stickEvent(input::Stick stick, const Vector2D &position)
{
    if (position != Vector2D(0))
        g_touchControls = false;
    if (stick == input::RightStick)
        m_lookStick = position;
    else
    {
        m_padStick = position;
        updateStick();
    }
}


// A key a game controller's button or a touch button stands for: held until the button is let
// go; the speed keys repeat meanwhile
void HUD::pressKey(input::KeyEvent key, int source)
{
    m_heldKeys[source] = key;
    if (key.key() == input::Key_None)
        return;
    press(&key);
    if (m_scenario && (key.key() == input::Key_S || key.key() == input::Key_X))
    {
        m_repeat = source;
        m_repeatWait = RepeatDelay;
    }
}


void HUD::releaseKey(int source)
{
    if (source == m_repeat)
        m_repeat = -1;
    const auto held = m_heldKeys.find(source);
    if (held == m_heldKeys.end())
        return;
    input::KeyEvent key = held->second;
    m_heldKeys.erase(held);
    if (key.key() != input::Key_None)
        release(&key);
}


// both sticks steer, the controller's and the one on the touch screen
void HUD::updateStick()
{
    if (m_scenario)
        m_scenario->setStick(glm::clamp(m_padStick + m_touchStick, Vector2D(-1), Vector2D(1)));
}


void HUD::touchPressEvent(input::TouchEvent *e)
{
    if (!m_scenario)
        return;
    g_touchControls = true;
    // (also without drawing, in headless runs)
    if (window())
        m_touch->setSize(window()->width(), window()->height());
    // a tap on an option of a menu takes it
    if (m_menu->page() != MissionMenu::Page::None)
    {
        const int option = menuOption(e->position());
        if (option >= 0)
        {
            menuAction(int(m_menu->choose(option)));
            return;
        }
    }
    if (m_scenario->playerDestroyed())
        return;
    m_touch->press(e->id(), e->position());
}


// a tap on a status monitor changes its page, as I or F1-F4 do; in the 3D cockpit only while the
// head is in its place, where the monitors are those of the 2D cockpit
void HUD::tapMonitor(const PointD &position)
{
    if (!m_scenario || m_scenario->outside() || m_menu->page() != MissionMenu::Page::None || m_paused)
        return;
    if (showsModel() && glm::length(m_look) > LookCentred)
        return;
    const Point point = viewPoint(position);
    m_integerScale = true;
    for (SlaveMonitor *monitor : m_slaveMonitors)
        if (monitor->contains(point))
        {
            monitor->tap(m_slaveMonitors.size() == 1);
            sfx::SampleMap::get(sfx::Sample::Click).play();
            break;
        }
    m_integerScale = false;
}


void HUD::touchMoveEvent(input::TouchEvent *e)
{
    if (m_scenario)
        m_touch->move(e->id(), e->position());
}


void HUD::touchReleaseEvent(input::TouchEvent *e)
{
    if (m_scenario)
        m_touch->release(e->id());
}


Point HUD::viewPoint(const PointD &position)
{
    // drawn in the HUD's rect, scaled by whole numbers
    const Vector4D ndc(2*(position.x - rect().x)/rect().width - 1, 1 - 2*(position.y - rect().y)/rect().height, 0, 1);
    const Vector4D point = m_integerScaleProjectionMatrixInverted*ndc;
    return Point(int(std::floor(point.x)), int(std::floor(point.y)));
}


// the option of the menu at a point of the window, or -1
int HUD::menuOption(const PointD &position)
{
    const Point point = viewPoint(position);
    m_integerScale = true;
    const int option = m_menu->optionAt(point);
    m_integerScale = false;
    return option;
}


void HUD::drawTouchControls(double pixelRatio)
{
    if (!g_touchControls || !m_scenario)
        return;
    glViewport(m_rectGL.x*pixelRatio, m_rectGL.y*pixelRatio, m_rectGL.width*pixelRatio, m_rectGL.height*pixelRatio);
    setupGL(false);
    gfx::Pipeline::setProjection(glm::ortho(0.0f, m_touch->width(), m_touch->height(), 0.0f));
    m_touch->draw();
}


void HUD::updateLook(float elapsedTime)
{
    // (in the views from outside the head turns back)
    const bool head = showsModel() && !(m_scenario && m_scenario->outside());
    if (g_lookFixed)
        m_look = g_look;
    else if (m_lookStick != Vector2D(0) && head)
    {
        // the right stick turns the head as far as it is pushed, and the head follows it smoothly
        const Vector2D to(m_lookStick.x > 0 ? m_lookStick.x*LookMin.x : -m_lookStick.x*LookMax.x,
                          m_lookStick.y > 0 ? m_lookStick.y*LookMin.y : -m_lookStick.y*LookMax.y);
        m_look += (to - m_look)*(1 - std::exp(-std::max(0.0f, elapsedTime)/LookFollow));
    }
    else if (!m_looking || !head)
        m_look *= std::exp(-std::max(0.0f, elapsedTime)/LookReturn);
}


Matrix HUD::lookTransform() const
{
    return glm::translate(Neck)*glm::rotate(m_look.x, Vector3D(0, 1, 0))*glm::rotate(m_look.y, Vector3D(1, 0, 0))*glm::translate(-Neck);
}


// (fingers come as touch events, see touchPressEvent())
void HUD::mousePressEvent(input::MouseEvent *e)
{
    if (!e->isFromTouch())
        startLook(e->position());
}


void HUD::mouseMoveEvent(input::MouseEvent *e)
{
    if (!e->isFromTouch())
        moveLook(e->position());
}


void HUD::mouseReleaseEvent(input::MouseEvent *e)
{
    if (!e->isFromTouch() && e->buttons() == input::NoButton)
        m_looking = false;
}


// a drag turns the pilot's head in the 3D cockpit, and moves the camera of a view from outside
void HUD::startLook(const PointD &position)
{
    if (!m_scenario || m_looking)
        return;
    const bool outside = m_scenario->outside() && !m_scenario->playerDestroyed();
    if (!outside && (!showsModel() || g_lookFixed))
        return;
    m_looking = true;
    m_lookStart = position;
    m_lookFrom = m_look;
    m_dragSteps = glm::ivec2(0);
}


void HUD::moveLook(const PointD &position)
{
    if (!m_looking)
        return;
    const PointD drag = position - m_lookStart;
    if (m_scenario && m_scenario->outside())
    {
        // the look-at view's boat turns with the drag, its camera going round the other way,
        // and a drag down takes the camera up
        if (m_scenario->outsideView().mode() != fight::OutsideView::Mode::LookAt || m_pinchStart >= 0)
            return;
        const double step = std::max(1.0, m_rectGL.width/ViewDragSteps);
        const glm::ivec2 steps(int(drag.x/step), int(drag.y/step));
        fight::OutsideView::turn(steps.x - m_dragSteps.x, steps.y - m_dragSteps.y);
        m_dragSteps = steps;
        return;
    }
    // drag right to look right, up to look up
    m_look = glm::clamp(m_lookFrom - LookSpeed*Vector2D(drag), LookMin, LookMax);
}


void HUD::wheelEvent(float notches)
{
    if (!m_scenario || !m_scenario->outside() || m_scenario->playerDestroyed())
        return;
    // away from the user nearer
    m_wheel += notches;
    const int steps = int(m_wheel);
    m_wheel -= steps;
    fight::OutsideView::zoom(steps);
}


// two fingers moved apart zoom a view from outside in, together out
void HUD::pinch(double distance)
{
    if (!m_scenario || !m_scenario->outside() || m_scenario->playerDestroyed())
        return;
    if (m_pinchStart < 0)
    {
        m_pinchStart = distance;
        m_pinchSteps = 0;
        return;
    }
    const double step = std::max(1.0, m_rectGL.width/ViewPinchSteps);
    const int steps = int((distance - m_pinchStart)/step);
    fight::OutsideView::zoom(steps - m_pinchSteps);
    m_pinchSteps = steps;
}


void HUD::keyReleaseEvent(input::KeyEvent *e)
{
    release(e);
}


void HUD::release(input::KeyEvent *e)
{
    if (!m_scenario)
        return;

    m_scenario->keyReleaseEvent(e);
}


} // namespace hud
