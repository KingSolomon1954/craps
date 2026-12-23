//----------------------------------------------------------------
//
// File: WindowAnimation.cpp
//
//----------------------------------------------------------------

#include <cui/panels/WindowAnimation.h>
#include <cui/layouts/LayoutCrapsScreen.h>
#include <cui/CuiMain.h>
#include <cui/core/CuiThread.h>
#include <cui/core/CuiUtils.h>
#include <cui/core/WorkOrder.h>
#include <controller/core/CrapsReaders.h>
#include <gen/ErrorPass.h>
#include <wchar.h>

using namespace Cui;

//----------------------------------------------------------------

WindowAnimation::WindowAnimation()
    : PanelBase("WindowAnimation")
{
    newWindow(Layout::animationHeight,           // In base class
              Layout::animationWidth,
              Layout::animationTopRow,
              Layout::animationLeftCol);

    // Timer callback to render animation frames
    timerId_ = Gen::TimerManager::instance().createTimer(
            [&]
            {
                enqueueDraw();
            }
        ); // Not armed yet
    
    // Redraws once a second while a countdown is showing
    countTimerId_ = Gen::TimerManager::instance().createTimer(
            [&]
            {
                enqueueDraw();
            }
        ); // Not armed yet

    std::srand((unsigned)std::time(nullptr));


    Gen::ErrorPass ep;
    Craps::TableId tid;
    (void) Ctrl::CrapsReaders::getActiveCrapsTable(tid, ep);

    Craps::PlayerId pid;
    (void) Ctrl::CrapsReaders::readTableCurrentShooter(tid, pid, ep);
    
    (void) Ctrl::CrapsReaders::readPlayerName(pid, shooter_, ep);
    shooterPlayerId_ = pid;
    if (const auto pColor = ColorManager::instance().getPlayerColor(pid))
    {
        shooterPlayerColor_ = *pColor;
    }
}

//----------------------------------------------------------------

WindowAnimation&
WindowAnimation::instance()
{
    static WindowAnimation wa;
    return wa;
}

//----------------------------------------------------------------

//
// Animation Speed setting (Control -> Configuration). Read at each throw.
// Off means no animation: results show at once and nothing is held back.
// Otherwise the speed sets the time between frames.
//
bool
WindowAnimation::animationEnabled()
{
    return Ctrl::CrapsReaders::readAnimationSpeed() != Ctrl::AnimationSpeed::Off;
}

//----------------------------------------------------------------

std::chrono::milliseconds
WindowAnimation::frameInterval()
{
    using Ctrl::AnimationSpeed;
    switch (Ctrl::CrapsReaders::readAnimationSpeed())
    {
    case AnimationSpeed::Fast: return std::chrono::milliseconds(45);
    case AnimationSpeed::Slow: return std::chrono::milliseconds(135);
    default:                   return std::chrono::milliseconds(90);
    }
}

//----------------------------------------------------------------
//
// Returns true if the dice are animated. The dispatcher then holds the
// roll's results until the animation calls stopAnimation().
//
bool
WindowAnimation::onDiceThrowStart()
{
    prevShooter_            = shooter_;
    prevShooterPlayerId_    = shooterPlayerId_;
    prevShooterPlayerColor_ = shooterPlayerColor_;

    if (!animationEnabled())
    {
        state_ = AnimationState::ShowingRoll;   // onDiceNewValue() redraws
        return false;
    }

    state_          = AnimationState::Animating;
    animationPhase_ = AnimationPhase::Falling;
    startAnimation();
    return true;
}

//----------------------------------------------------------------

void
WindowAnimation::onNewShooter(const Craps::PlayerId& id)
{
    // Shooter ID
    shooterPlayerId_ = id;
    
    // Shooter Name
    Gen::ErrorPass ep;
    (void) Ctrl::CrapsReaders::readPlayerName(id, shooter_, ep);

    // Shooter Color
    const auto pColor = ColorManager::instance().getPlayerColor(id);
    assert(pColor.has_value());
    shooterPlayerColor_ = *pColor;
}

//----------------------------------------------------------------
//
// Players were renamed, left or joined. Learn who the shooter is now
// and what he is called. The color assignments are already up to date.
//
void
WindowAnimation::onRosterChanged()
{
    Gen::ErrorPass ep;
    Craps::TableId tid;
    Craps::PlayerId pid;
    if (Ctrl::CrapsReaders::getActiveCrapsTable(tid, ep) ==
            Gen::ReturnCode::Fail ||
        Ctrl::CrapsReaders::readTableCurrentShooter(tid, pid, ep) ==
            Gen::ReturnCode::Fail)
    {
        return;               // No shooter right now; keep what is shown
    }

    std::string name;
    if (Ctrl::CrapsReaders::readPlayerName(pid, name, ep) ==
        Gen::ReturnCode::Fail)
    {
        return;
    }
    const auto pColor = ColorManager::instance().getPlayerColor(pid);
    if (!pColor.has_value())
    {
        return;
    }

    shooterPlayerId_    = pid;
    shooter_            = name;
    shooterPlayerColor_ = *pColor;

    // The dice may be mid-throw, showing the shooter who threw them.
    if (prevShooterPlayerId_ == pid)
    {
        prevShooter_            = name;
        prevShooterPlayerColor_ = *pColor;
    }
}

//----------------------------------------------------------------

void
WindowAnimation::startAnimation()
{
    // Start the animation timer, repeats every "n" mils.
    Gen::TimerManager::instance().armTimer(
        timerId_, frameInterval(), true);
    animationY_ = 2;
}

//----------------------------------------------------------------

void
WindowAnimation::onTableSwitched()
{
    // Betting was open, so no animation is running. A new table has had
    // no rolls yet. onRosterChanged() follows and finds the shooter.
    Gen::TimerManager::instance().cancelTimer(timerId_);
    lastRoll_ = DiceRoll{};
    state_    = AnimationState::ZeroRoll;
    point_    = 0;
}

//----------------------------------------------------------------

void
WindowAnimation::onPointEstablished(unsigned point)
{
    point_ = point;
}

//----------------------------------------------------------------

void
WindowAnimation::onSevenOut()
{
    point_ = 0;
}

//----------------------------------------------------------------

void
WindowAnimation::onPassLineWinner()
{
    point_ = 0;
}

//----------------------------------------------------------------
//
// Called by animation rendering when dice finally lands at
// final resting spot.
//
void
WindowAnimation::stopAnimation()
{
    Gen::TimerManager::instance().cancelTimer(timerId_);
    state_ = AnimationState::ShowingRoll;

    // The dice have landed: reveal what the roll did to the table
    WorkOrderSurface release{.type = SurfaceType::ReleaseHeldEvents};
    CuiThread::instance().enqueueWork(release);

    WorkOrderSurface wo{.type = SurfaceType::Draw};
    CuiThread::instance().enqueueWork(wo);
}

//----------------------------------------------------------------

void
WindowAnimation::onDiceNewValue(int d1, int d2, int rollCount)
{
    lastRoll_.d1 = d1;
    lastRoll_.d2 = d2;
    lastRoll_.value = d1 + d2;
    lastRoll_.rollCount = rollCount;

    // These values will be used later when the animation finishes.
    // Without animation there is no later: show them now.
    if (state_ == AnimationState::ShowingRoll)
    {
        enqueueDraw();
    }
}

//----------------------------------------------------------------

void
WindowAnimation::enqueueDraw()
{
    WorkOrderSurface wo{.type = SurfaceType::Draw, .pSurface = this};
    CuiThread::instance().enqueueWork(wo);
}

//----------------------------------------------------------------

void
WindowAnimation::draw()
{
    werase(pWin_);
    
    switch(state_)
    {
    case AnimationState::ZeroRoll:    drawZeroRoll();    break;
    case AnimationState::Animating:   drawAnimation();   break;
    case AnimationState::ShowingRoll: drawShowingRoll(); break;
    }

    CuiUtils::transfer(pWin_);
}

//----------------------------------------------------------------
//
// Display this on top line of animation window:  🎲 Rolling... 🎲
// 
void
WindowAnimation::drawBanner()
{
    std::wstring left  = L"\U0001F3B2 ";
    std::wstring right = L" \U0001F3B2";
    std::wstring middle;

    if (state_ == AnimationState::ZeroRoll)
    {
        middle = L"Roll Waiting";
    }

    if (state_ == AnimationState::Animating)
    {
        if (animationPhase_ == AnimationPhase::Done)
        {
            middle = middleFinishedRoll();
        }
        else
        {
            middle = L"Rolling ...";
        }
    }

    if (state_ == AnimationState::ShowingRoll)
    {
        middle = middleFinishedRoll();
    }

    std::wstring msg = left + middle + right;

    int msgW = 0;
    for (wchar_t ch : msg)
    {
        int w = wcwidth(ch);
        if (w > 0) msgW += w;
    }
    mvwaddwstr(pWin_, 1, (Layout::animationWidth - msgW) / 2, msg.c_str());
}

//----------------------------------------------------------------
//
// Display name of shooter
//
void
WindowAnimation::drawShowingShooter()
{
    drawShooter(shooter_, shooterPlayerColor_);
}

//----------------------------------------------------------------

void
WindowAnimation::drawAnimationShooter()
{
    drawShooter(prevShooter_, prevShooterPlayerColor_);
}

//----------------------------------------------------------------

void
WindowAnimation::drawShooter(std::string_view name, PlayerColor pc)
{
    std::string label = "Shooter: ";
    int len = label.size() + name.size();

    int startPos = (Layout::animationWidth - len) / 2;
    
    mvwaddstr(pWin_, 0, startPos, label.c_str());

    wattron(pWin_, COLOR_PAIR(ColorManager::instance().pair(pc)));
    mvwaddstr(pWin_, 0, startPos + label.size(), name.data()); 
    wattroff(pWin_, COLOR_PAIR(ColorManager::instance().pair(pc)));
}

//----------------------------------------------------------------

std::wstring
WindowAnimation::middleFinishedRoll()
{
    return L"Rolled: " + std::to_wstring(lastRoll_.value) +
           L"("        + std::to_wstring(lastRoll_.d1)    +
           L","        + std::to_wstring(lastRoll_.d2)    +
           L")";
}

//----------------------------------------------------------------

void
WindowAnimation::drawZeroRoll()
{
    // Initial state. There's no dice to show.
    drawShowingShooter();
    drawBanner();
    drawComingOut();
    drawCountdown();
}

//----------------------------------------------------------------
//
// "Coming Out" in the middle of the space above the dice, one blank row above
// the countdown, while the next
// roll is a come-out roll. It is not drawn while the dice are rolling, and
// it follows the point as the roll's results are shown, so it does not
// give the roll away.
//
void
WindowAnimation::drawComingOut()
{
    if (point_ != 0) return;

    const std::string text = "Coming Out";
    const int row = std::max(0, LandingY / 2 - 2);
    const int col = std::max(0, (Layout::animationWidth -
                                 static_cast<int>(text.size())) / 2);
    const attr_t attrs = A_BOLD |
        COLOR_PAIR(ColorManager::instance().pair(Color::Point));
    wattron(pWin_, attrs);
    mvwaddstr(pWin_, row, col, text.c_str());
    wattroff(pWin_, attrs);
}

//----------------------------------------------------------------
//
// The seconds until a buddy shooter rolls, in the middle of the space
// above the dice. Whole seconds, rounded up, so the last one is 1.
//
void
WindowAnimation::drawCountdown()
{
    if (countState_ == CountState::None)
    {
        return;
    }

    int ms = countHeldMs_;
    if (countState_ == CountState::Counting)
    {
        ms = static_cast<int>(
            std::chrono::duration_cast<std::chrono::milliseconds>(
                countDeadline_ - std::chrono::steady_clock::now()).count());
    }
    const int seconds = std::max(1, (std::max(ms, 0) + 999) / 1000);

    std::string text = "Next roll in " + std::to_string(seconds);
    if (countState_ == CountState::Paused)
    {
        text += " (paused)";
    }
    const int row = LandingY / 2;
    const int col = std::max(0, (Layout::animationWidth -
                                 static_cast<int>(text.size())) / 2);
    wattron(pWin_, A_BOLD);
    mvwaddstr(pWin_, row, col, text.c_str());
    wattroff(pWin_, A_BOLD);
}

//----------------------------------------------------------------

void
WindowAnimation::onAutoRollTimer(Ctrl::UslAutoRollTimer::What what,
                                 int remainingMs)
{
    using What = Ctrl::UslAutoRollTimer::What;
    auto& timers = Gen::TimerManager::instance();

    switch (what)
    {
    case What::Started:
    case What::Resumed:
        countState_    = CountState::Counting;
        countDeadline_ = std::chrono::steady_clock::now() +
                         std::chrono::milliseconds(remainingMs);
        timers.armTimer(countTimerId_, std::chrono::milliseconds(1000), true);
        break;

    case What::Paused:
        countState_  = CountState::Paused;
        countHeldMs_ = remainingMs;
        timers.cancelTimer(countTimerId_);
        break;

    case What::Cancelled:
        countState_ = CountState::None;
        timers.cancelTimer(countTimerId_);
        break;
    }
}

//----------------------------------------------------------------

void
WindowAnimation::drawShowingRoll()
{
    drawShowingShooter();
    drawBanner();
    drawComingOut();
    drawCountdown();
    drawDie(LandingY, Die1X, lastRoll_.d1);
    drawDie(LandingY, Die2X, lastRoll_.d2);
}

//----------------------------------------------------------------
//
// Draws one animation frame.
//
// When the animation frame timer triggers, it enqueues a
// draw workorder to the CuiThread, which the SurfaceManager
// fields and forwards to here.
//
void
WindowAnimation::drawAnimation()
{
    drawAnimationShooter();
    drawBanner();
    
    switch (animationPhase_)
    {
    case AnimationPhase::Falling:
        renderFallingFrame();
        break;

    case AnimationPhase::Settling:
        renderSettlingFrame();
        break;

    case AnimationPhase::Done:
        renderFinalFrame();
        stopAnimation();
        break;
    }
}

//----------------------------------------------------------------

void
WindowAnimation::renderFallingFrame()
{
    int j1 = clampDieX(Die1X + randomJitter(6));
    int j2 = j2Helper(j1);
    
    int v1 = randomDieValue();
    int v2 = randomDieValue();

    drawDie(animationY_, j1, v1);
    drawDie(animationY_, j2, v2);

    ++animationY_;

    if (animationY_ > LandingY)
    {
        animationPhase_ = AnimationPhase::Settling;
        settleIndex_ = 0;
    }
}

//----------------------------------------------------------------

int
WindowAnimation::j2Helper(int j1)
{
    int j2;
    do
    {
        j2 = clampDieX(Die2X + randomJitter(6));
    }
    while (j2 < j1 + DieWidth);
    
    return j2;
}

//----------------------------------------------------------------

void
WindowAnimation::renderSettlingFrame()
{
    static constexpr std::array<int, 4> SettleAmplitudes{2, 1, 1, 0};

    int amplitude = SettleAmplitudes[settleIndex_];

    int j1 = clampDieX(Die1X + randomJitter(amplitude));
    int j2 = clampDieX(Die2X + randomJitter(amplitude));

    drawDie(LandingY, j1, lastRoll_.d1);
    drawDie(LandingY, j2, lastRoll_.d2);

    ++settleIndex_;

    if (settleIndex_ >= SettleAmplitudes.size())
    {
        animationPhase_ = AnimationPhase::Done;
    }
}

//----------------------------------------------------------------

void
WindowAnimation::renderFinalFrame()
{
    drawDie(LandingY, Die1X, lastRoll_.d1);
    drawDie(LandingY, Die2X, lastRoll_.d2);
}

//----------------------------------------------------------------

int
WindowAnimation::randomJitter(int max)
{
    return (std::rand() % (2 * max + 1)) - max;
}

//----------------------------------------------------------------

int
WindowAnimation::randomDieValue()
{
    return (std::rand() % 6) + 1;
}

//----------------------------------------------------------------
//
// Clamp so dice stay inside but can butt the borders
//
int
WindowAnimation::clampDieX(int j)
{
    if (j < 1) j = 1;
    if (j + DieWidth > Layout::animationWidth - 1)
    {
        j = (Layout::animationWidth - 1) - DieWidth;
    }
    return j;
}

//----------------------------------------------------------------

void
WindowAnimation::drawDie(int top, int left, int value)
{
    // corners
    mvwaddch(pWin_, top + 0, left + 0, ACS_ULCORNER);
    mvwaddch(pWin_, top + 0, left + 6, ACS_URCORNER);
    mvwaddch(pWin_, top + 4, left + 0, ACS_LLCORNER);
    mvwaddch(pWin_, top + 4, left + 6, ACS_LRCORNER);

    // horizontals
    mvwhline(pWin_, top + 0, left + 1, ACS_HLINE, 5);
    mvwhline(pWin_, top + 4, left + 1, ACS_HLINE, 5);

    // verticals
    mvwvline(pWin_, top + 1, left + 0, ACS_VLINE, 3);
    mvwvline(pWin_, top + 1, left + 6, ACS_VLINE, 3);

    for (int r = 1; r <= 3; ++r) {
        mvwhline(pWin_, top + r, left + 1, ' ', 5);
    }

    // interior coordinates
    int rTop = top  + 1, rMid = top  + 2, rBot = top  + 3;
    int cL   = left + 2, cM   = left + 3, cR   = left + 4;

    auto pip = [&](int y, int x)
    {
        if (CuiMain::instance().useUnicodePips())
        {
            mvwaddwstr(pWin_, y, x, L"●");
        }
        else
        {
            mvwaddch(pWin_, y, x, '*');
        }
    };

    wattron(pWin_, A_BOLD);
    switch (value)
    {
        case 1: pip(rMid, cM); break;
        case 2: pip(rTop, cL); pip(rBot, cR); break;
        case 3: pip(rTop, cL); pip(rMid, cM); pip(rBot, cR); break;
        case 4: pip(rTop, cL); pip(rTop, cR); pip(rBot, cL); pip(rBot, cR); break;
        case 5: pip(rTop, cL); pip(rTop, cR); pip(rMid, cM); pip(rBot, cL); pip(rBot, cR); break;
        case 6: pip(rTop, cL); pip(rTop, cR); pip(rMid, cL); pip(rMid, cR); pip(rBot, cL); pip(rBot, cR); break;
        default: break;
    }
    wattroff(pWin_, A_BOLD);
}

//----------------------------------------------------------------
