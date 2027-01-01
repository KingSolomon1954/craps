//----------------------------------------------------------------
//
// File: HelpWindow.cpp
//
//----------------------------------------------------------------

#include <gui/core/HelpWindow.h>
#include <gui/core/HotKey.h>
#include <gui/menus/Menu.h>
#include <controller/core/DocsSite.h>
#include <controller/core/Globals.h>
#include <gen/BuildInfo.h>
#include <gen/Logger.h>
#include <SFML/Window/Clipboard.hpp>
#include <utility>

using namespace Gui;

namespace {

constexpr auto noBrowser = "No web browser could be opened from here. Copy the address instead.";

//----------------------------------------------------------------

HelpFacts
factsOf(const Gen::BuildInfo& build, const std::string& settings)
{
    namespace Site = Ctrl::DocsSite;
    const std::string base = Site::docsBaseUrl(build.describe());
    return {.version      = std::string(build.describe()),
            .built        = std::string(build.dateTime().substr(0, 10)),
            .commit       = std::string(build.commitHash().substr(0, 8)),
            .settings     = settings,
            .details      = build.fullInfo(),
            .guideAddress = base + std::string(Site::UserGuidePath),
            .docsAddress  = base + std::string(Site::DocsTopPath)};
}

} // namespace

//----------------------------------------------------------------

HelpWindow::HelpWindow(const Fonts& fonts, const TableStyle& style,
                       std::filesystem::path images, const std::string& settings)
    : style_(style)
    , images_(std::move(images))
    , facts_(factsOf(*Gbl::pBuildInfo, settings))
    , window_(fonts, style, "Help", {100, 100})
{
}

//----------------------------------------------------------------

void
HelpWindow::open(HelpPage page, sf::Vector2i game)
{
    screen_.show(page);
    if (!window_.open(game)) return;
    screen_.moveMouse(std::nullopt);
    if (!logo_) loadLogo();
}

//----------------------------------------------------------------

void
HelpWindow::loadLogo()
{
    sf::Texture picture;
    const std::filesystem::path file = images_ / "logo1.jpeg";
    std::error_code ignore;
    if (!std::filesystem::exists(file, ignore) || !picture.loadFromFile(file))
    {
        LOG_WARN("Unable to load the picture " + file.string());
        return;
    }
    picture.setSmooth(true);
    (void) picture.generateMipmap();   // It is drawn smaller. Without, it is only coarser.
    logo_ = std::move(picture);
}

//----------------------------------------------------------------

void
HelpWindow::carryOut(HelpScreen::Wants wants)
{
    using Wants = HelpScreen::Wants;
    switch (wants)
    {
        case Wants::Nothing:
            break;
        case Wants::OpenGuide:
        case Wants::OpenDocs:
            screen_.tell(browser_.open(wants == Wants::OpenGuide ? facts_.guideAddress
                                                                 : facts_.docsAddress)
                         ? "It opens in your web browser." : noBrowser);
            break;
        case Wants::CopyGuide:
            sf::Clipboard::setString(facts_.guideAddress);
            screen_.tell("The address is copied. Paste it in a web browser.");
            break;
        case Wants::CopyDetails:
            sf::Clipboard::setString(facts_.details);
            screen_.tell("The version details are copied.");
            break;
    }
}

//----------------------------------------------------------------

void
HelpWindow::handle(const sf::Event& event)
{
    if (const auto* key = event.getIf<sf::Event::KeyPressed>())
    {
        using Key = sf::Keyboard::Key;
        if (key->control || key->alt || key->system) return;
        if (key->code == Key::Up   || key->code == Key::Left)  screen_.step(-1);
        if (key->code == Key::Down || key->code == Key::Right) screen_.step(1);
        if (hotKey(key->code) == MenuItem::escape) window_.close();
    }
    else if (const auto* moved = event.getIf<sf::Event::MouseMoved>())
    {
        screen_.moveMouse(window_.toDesign(moved->position));
    }
    else if (event.is<sf::Event::MouseLeft>()) screen_.moveMouse(std::nullopt);
    else if (const auto* click = event.getIf<sf::Event::MouseButtonPressed>();
             click && click->button == sf::Mouse::Button::Left)
    {
        carryOut(screen_.press(window_.toDesign(click->position)));
    }
}

//----------------------------------------------------------------

void
HelpWindow::update(const ShownTable& table)
{
    if (browser_.failed())
    {
        screen_.tell(noBrowser);
        window_.expire();
    }
    window_.update([this](const sf::Event& event) { handle(event); },
                   [&](Canvas& canvas)
                   {
                       screen_.draw(canvas, style_, table, facts_, logo_ ? &*logo_ : nullptr);
                   });
}

//----------------------------------------------------------------
