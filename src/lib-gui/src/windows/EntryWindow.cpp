//----------------------------------------------------------------
//
// File: EntryWindow.cpp
//
//----------------------------------------------------------------

#include <gui/windows/EntryWindow.h>
#include <gui/table/TableLayout.h>
#include <utility>

using namespace Gui;

namespace {

constexpr float width     = 560.0f;
constexpr float margin    = 20.0f;
constexpr float titleHigh = 56.0f;
constexpr float lineHigh  = 27.0f;
constexpr float boxHigh   = 48.0f;
constexpr float whyHigh   = 40.0f;   ///< Always there, so nothing moves
constexpr sf::Vector2f button{150.0f, 46.0f};

} // namespace

//----------------------------------------------------------------

void
EntryWindow::open(EntryForm form)
{
    form_      = std::move(form);
    untouched_ = true;
    whyNot_.clear();
}

//----------------------------------------------------------------

void
EntryWindow::type(char32_t character)
{
    if (character < U' ' || character > U'~') return;
    if (form_.digitsOnly && (character < U'0' || character > U'9')) return;
    whyNot_.clear();
    if (std::exchange(untouched_, false)) form_.text.clear();
    if (form_.text.size() < form_.longest) form_.text += static_cast<char>(character);
}

//----------------------------------------------------------------

EntryWindow::Answer
EntryWindow::key(char key)
{
    if (key == enter)  return Answer::Done;
    if (key == escape) return Answer::Cancelled;
    if (key == backspace)
    {
        whyNot_.clear();
        if (std::exchange(untouched_, false)) form_.text.clear();
        else if (!form_.text.empty())         form_.text.pop_back();
    }
    return Answer::None;
}

//----------------------------------------------------------------

EntryWindow::Answer
EntryWindow::press(sf::Vector2f corner, sf::Vector2f point) const
{
    if (okButton(corner).contains(point))     return Answer::Done;
    if (cancelButton(corner).contains(point)) return Answer::Cancelled;
    return Answer::None;
}

//----------------------------------------------------------------

sf::FloatRect
EntryWindow::area(sf::Vector2f corner) const
{
    return TableLayout::onScreen(corner,
        {width, titleHigh + lineHigh * static_cast<float>(form_.lines.size()) +
                boxHigh + whyHigh + button.y + margin});
}

//----------------------------------------------------------------

sf::FloatRect
EntryWindow::okButton(sf::Vector2f corner) const
{
    const sf::FloatRect all = area(corner);
    return {all.position + all.size - button - sf::Vector2f{margin, margin}, button};
}

//----------------------------------------------------------------

sf::FloatRect
EntryWindow::cancelButton(sf::Vector2f corner) const
{
    const sf::FloatRect ok = okButton(corner);
    return {ok.position - sf::Vector2f{button.x + 16.0f, 0.0f}, button};
}

//----------------------------------------------------------------

void
EntryWindow::draw(Canvas& canvas, const TableStyle& style, sf::Vector2f corner,
                  std::optional<sf::Vector2f> mouse) const
{
    const sf::FloatRect all    = area(corner);
    const float         inside = width - 2.0f * margin;
    canvas.box(sf::FloatRect{all.position + sf::Vector2f{5.0f, 6.0f}, all.size},
               Gradient{sf::Color{0, 0, 0, 110}}, 10.0f);
    canvas.box(all, style.bar, 10.0f);
    canvas.row({{form_.title, style.gold}},
               all.position + sf::Vector2f{margin, 36.0f},
               {Face::Heading, 24.0f, style.gold, Align::Left}, inside);

    float y = all.position.y + titleHigh;
    for (const std::string& line : form_.lines)
    {
        canvas.row({{line, style.white}}, {all.position.x + margin, y + 14.0f},
                   {Face::Text, 18.0f, style.white, Align::Left}, inside);
        y += lineHigh;
    }

    const sf::FloatRect box{{all.position.x + margin, y}, {inside, boxHigh}};
    TextLook            typed{Face::TextBold, 24.0f, style.white, Align::Left};
    const float         room = inside - 36.0f;
    if (const float full = canvas.textWidth(form_.text, typed); full > room)
    {
        typed.size *= room / full;                          // Smaller, to stay in the box
    }
    const float         wide = canvas.textWidth(form_.text, typed);
    const sf::Vector2f  at   = box.position + sf::Vector2f{14.0f, 32.0f};
    canvas.box(box, Gradient{sf::Color::Black}, 6.0f);
    canvas.frame(box, style.gold, 2.0f, 6.0f);
    if (untouched_ && !form_.text.empty())
    {
        canvas.box({at - sf::Vector2f{5.0f, 23.0f}, {wide + 10.0f, 32.0f}}, style.hot,
                   4.0f);
    }
    canvas.text(form_.text, at, typed);
    canvas.box({at + sf::Vector2f{wide + 3.0f, -21.0f}, {2.5f, 27.0f}}, style.gold);
    y += boxHigh;

    if (!whyNot_.empty())
    {
        canvas.row({{whyNot_, style.lose}}, {all.position.x + margin, y + 26.0f},
                   {Face::TextBold, 18.0f, style.lose, Align::Left}, inside);
    }

    const auto drawButton = [&](const sf::FloatRect& place, const std::string& key,
                                const std::string& words)
    {
        const bool lit = mouse && place.contains(*mouse);
        canvas.box(place, lit ? style.hot : style.feltTitle, 10.0f);
        canvas.frame(place, style.gold, 2.0f, 10.0f);
        canvas.text(key, place.position + sf::Vector2f{14.0f, 30.0f},
                    {Face::TextBold, 18.0f, style.gold, Align::Left});
        canvas.text(words, place.position + sf::Vector2f{button.x - 14.0f, 30.0f},
                    {Face::TextBold, 20.0f, style.white, Align::Right});
    };
    drawButton(cancelButton(corner), "Esc", "Cancel");
    drawButton(okButton(corner), "Enter", "OK");
    canvas.frame(all, style.gold, 2.5f, 10.0f);
}

//----------------------------------------------------------------
