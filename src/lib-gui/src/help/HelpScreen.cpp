//----------------------------------------------------------------
//
// File: HelpScreen.cpp
//
//----------------------------------------------------------------

#include <gui/help/HelpScreen.h>
#include <gui/table/TableLayout.h>
#include <array>

using namespace Gui;

namespace {

struct Entry { HelpPage page; const char* words; float top; };
constexpr std::array<Entry, 6> entries
{{
    { HelpPage::Round,        "The Game",       150.0f },
    { HelpPage::Rules,        "Basic Rules",    218.0f },
    { HelpPage::FirstBet,     "Your First Bet", 286.0f },
    { HelpPage::WorthKnowing, "Worth Knowing",  354.0f },
    { HelpPage::UserGuide,    "User Guide",     484.0f },
    { HelpPage::About,        "About",          552.0f }
}};

constexpr float     railWide = 312.0f;
constexpr sf::Color rail{9, 16, 48};

} // namespace

//----------------------------------------------------------------

sf::FloatRect
HelpScreen::area(HelpPage page)
{
    return {{15.0f, entries[static_cast<std::size_t>(page)].top}, {282.0f, 60.0f}};
}

//----------------------------------------------------------------

void
HelpScreen::step(int by)
{
    constexpr int count = static_cast<int>(entries.size());
    show(entries[static_cast<std::size_t>(
        ((static_cast<int>(page_) + by) % count + count) % count)].page);
}

//----------------------------------------------------------------

HelpScreen::Wants
HelpScreen::press(sf::Vector2f point)
{
    for (const Entry& entry : entries)
    {
        if (area(entry.page).contains(point)) show(entry.page);
    }
    if (page_ == HelpPage::UserGuide)
    {
        if (HelpPages::openButton.contains(point)) return Wants::OpenGuide;
        if (HelpPages::copyButton.contains(point)) return Wants::CopyGuide;
    }
    if (page_ == HelpPage::About)
    {
        if (HelpPages::docsButton.contains(point))    return Wants::OpenDocs;
        if (HelpPages::detailsButton.contains(point)) return Wants::CopyDetails;
    }
    return Wants::Nothing;
}

//----------------------------------------------------------------

void
HelpScreen::draw(Canvas& canvas, const TableStyle& style, const ShownTable& table,
                 const HelpFacts& facts, const sf::Texture* picture) const
{
    canvas.box({{0.0f, 0.0f}, {railWide, TableLayout::screen.y}}, Gradient{rail});
    canvas.text("Help", {railWide / 2.0f, 66.0f}, {Face::Heading, 36.0f, style.gold});
    const TextLook small{Face::Text, 19.0f, style.off, Align::Left};
    canvas.text("Quick Start", {28.0f, 134.0f}, small);
    canvas.text("Reference",   {28.0f, 468.0f}, small);
    for (const Entry& entry : entries)
    {
        const sf::FloatRect where = area(entry.page);
        const bool          on    = entry.page == page_;
        if (on || (mouse_ && where.contains(*mouse_)))
        {
            canvas.box(where, on ? style.hot : style.bar, 9.0f);
        }
        if (on) canvas.frame(where, style.gold, 2.0f, 9.0f);
        canvas.text(entry.words, {40.0f, where.getCenter().y + 8.0f},
                    {on ? Face::TextBold : Face::Text, 24.0f, style.white, Align::Left});
    }
    canvas.text("Up, Down: the page", {28.0f, 1022.0f}, small);
    canvas.text("Esc: close",         {28.0f, 1050.0f}, small);

    switch (page_)
    {
        case HelpPage::Round:        HelpPages::drawRound(canvas, style, table);           break;
        case HelpPage::Rules:        HelpPages::drawRules(canvas, style);                  break;
        case HelpPage::FirstBet:     HelpPages::drawFirstBet(canvas, style);               break;
        case HelpPage::WorthKnowing: HelpPages::drawWorthKnowing(canvas, style);           break;
        case HelpPage::UserGuide:    HelpPages::drawUserGuide(canvas, style, facts, mouse_); break;
        case HelpPage::About:        HelpPages::drawAbout(canvas, style, facts, picture, mouse_);
                                     break;
    }
    if (!notice_.empty())
    {
        canvas.text(notice_, {HelpPages::body.position.x + 4.0f, 1060.0f},
                    {Face::TextBold, 22.0f, style.gold, Align::Left});
    }
}

//----------------------------------------------------------------
