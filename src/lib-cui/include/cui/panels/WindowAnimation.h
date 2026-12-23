//----------------------------------------------------------------
//
// File: WindowAnimation.h
//
//----------------------------------------------------------------

#pragma once

#include <controller/core/GameEvents.h>
#include <chrono>
#include <cui/bases/PanelBase.h>
#include <cui/managers/ColorManager.h>
#include <cui/layouts/LayoutCrapsScreen.h>
#include <craps/CrapsTypes.h>
#include <gen/TimerManager.h>
#include <string>
#include <string_view>

namespace Cui
{

/// Animation window for dice rolls    
class WindowAnimation : PanelBase
{
public:
    /// @name Lifecycle
    /// @{
   ~WindowAnimation() = default;
    static WindowAnimation& instance();
    /// @}

    /// @name Modifiers
    /// @{
    void draw() override;
    bool onDiceThrowStart();   // true if the dice will be animated
    void onDiceNewValue(int d1, int d2, int rollCount);
    void onNewShooter(const Craps::PlayerId& id);
    void onTableSwitched();   // Back to the no-roll-yet display

    // The point, as the roll's results are shown. 0 is a come-out roll.
    void onPointEstablished(unsigned point);
    void onSevenOut();
    void onPassLineWinner();
    void onRosterChanged();   // Shooter may have a new name or have left

    /// The countdown to a buddy shooter's roll. See UslAutoRollTimer.
    void onAutoRollTimer(Ctrl::UslAutoRollTimer::What what, int remainingMs);
    /// @}

    /// @name Observers
    /// @{
    bool isAnimating() const { return state_ == AnimationState::Animating; }
    /// @}
    
private:
    struct Layout
    {
        using L = LayoutCrapsScreen;
        
        // Sizing and location based on LayoutCrapsScreen
        static constexpr int animationTopRow   = L::animationBorderTopRow   + 1;
        static constexpr int animationBotRow   = L::animationBorderBotRow   - 1;
        static constexpr int animationLeftCol  = L::animationBorderLeftCol  + 1;
        static constexpr int animationRightCol = L::animationBorderRightCol - 1;
        static constexpr int animationHeight   = animationBotRow   - animationTopRow  + 1;
        static constexpr int animationWidth    = animationRightCol - animationLeftCol + 1;
    };

    enum class AnimationState
    {
        ZeroRoll,
        Animating,
        ShowingRoll
    };

    enum class AnimationPhase
    {
        Falling,
        Settling,
        Done
    };

    struct DiceRoll
    {
        unsigned rollCount = 0;
        unsigned value = 0;
        unsigned d1 = 0;
        unsigned d2 = 0;
    };


    Gen::TimerManager::TimerId timerId_;

    // The countdown shown while a buddy is about to roll
    enum class CountState { None, Counting, Paused };
    Gen::TimerManager::TimerId countTimerId_;       // Redraws once a second
    CountState  countState_ = CountState::None;
    std::chrono::steady_clock::time_point countDeadline_{};
    int         countHeldMs_ = 0;                   // Shown while paused
    DiceRoll lastRoll_;
    AnimationState state_ = AnimationState::ZeroRoll;
    AnimationPhase animationPhase_ = AnimationPhase::Falling;

    std::string     shooter_;
    Craps::PlayerId shooterPlayerId_;
    PlayerColor     shooterPlayerColor_;
    unsigned        point_ = 0;       // 0: the next roll is a come-out roll
    
    std::string     prevShooter_;
    Craps::PlayerId prevShooterPlayerId_;
    PlayerColor     prevShooterPlayerColor_;

private:
    // Frame & dice drawing vars and constants
    int animationY_ = 2;
    int settleIndex_ = 0;
    
    static constexpr int DieWidth   = 7;
    static constexpr int DieHeight  = 5;
    static constexpr int DieSpacing = 4;

    static constexpr int TotalWidth = DieWidth * 2 + DieSpacing;
    static constexpr int BaseX =
        std::max(1, (Layout::animationWidth - TotalWidth) / 2);

    static constexpr int Die1X = BaseX;
    static constexpr int Die2X = BaseX + DieWidth + DieSpacing;

    static constexpr int LandingY = Layout::animationHeight - DieHeight;

private:    
    WindowAnimation();
    void drawBanner();
    void drawCountdown();
    void drawShowingShooter();
    void drawAnimationShooter();
    void drawShooter(std::string_view name, PlayerColor pc);
    void drawComingOut();
    void drawZeroRoll();
    void drawAnimation();
    void drawShowingRoll();
    void renderFallingFrame();
    void renderSettlingFrame();
    void renderFinalFrame();
    void drawDie(int top, int left, int value);
    void startAnimation();
    static bool animationEnabled();
    static std::chrono::milliseconds frameInterval();
    void stopAnimation();
    void enqueueDraw();
    int  randomDieValue();
    int  clampDieX(int j);
    int  randomJitter(int max);
    int  j2Helper(int j1);
    std::wstring middleFinishedRoll();
};

} // namespace Cui

//----------------------------------------------------------------
