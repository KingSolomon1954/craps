//----------------------------------------------------------------
//
// File: PlayerPages.cpp
//
//----------------------------------------------------------------

#include <gui/table/PlayerPages.h>
#include <gui/model/Roster.h>
#include <gui/table/PlayerItems.h>
#include <controller/core/PlayerManager.h>
#include <gen/StringUtils.h>

using namespace Gui;
using What = TableAction::What;

namespace {

constexpr char switchKey = 's';
constexpr char nameKey   = 'n';
constexpr char createKey = 'c';
constexpr char deleteKey = 'd';
constexpr char yesKey    = 'y';

//----------------------------------------------------------------

const ShownPlayer*
userOf(const ShownTable& table)
{
    const auto& seat = table.seats[ShownTable::userSeat];
    return seat ? &*seat : nullptr;
}

} // namespace

//----------------------------------------------------------------

bool
PlayerPages::isTyping() const
{
    return page_ == Page::Rename || page_ == Page::NewName || page_ == Page::NewAbout;
}

//----------------------------------------------------------------

bool
PlayerPages::back()
{
    switch (page_)
    {
        case Page::Main:      return false;
        case Page::AskSwitch: page_ = Page::Switch; break;
        case Page::AskDelete: page_ = Page::Delete; break;
        case Page::Switch:
        case Page::Rename:
        case Page::NewName:
        case Page::NewAbout:
        case Page::Delete:    page_ = Page::Main;   break;
    }
    return true;
}

//----------------------------------------------------------------

Menu
PlayerPages::menu(const ShownTable& table) const
{
    const ShownPlayer* user = userOf(table);
    Menu menu;
    menu.width = playerMenuWide;
    switch (page_)
    {
        case Page::Switch:
        case Page::Delete:
            menu.title = page_ == Page::Switch ? "Switch to Player" : "Delete Player";
            addPlayerItems(menu, table.others);
            menu.items.push_back({MenuItem::escape, "Back"});
            return menu;
        case Page::AskSwitch:
            menu.title = "Switch to " + who_.name + "?";
            if (user) menu.items.push_back({0, betsComeDown(*user)});
            menu.items.push_back({yesKey, "Yes, switch to " + who_.name});
            menu.items.push_back({MenuItem::escape, "No"});
            return menu;
        case Page::AskDelete:
            menu.title = "Delete " + who_.name + "?";
            menu.items =
            {
                { 0, "The money and the statistics of " + who_.name + " go too." },
                { yesKey, "Yes, delete " + who_.name },
                { MenuItem::escape, "No" }
            };
            return menu;
        case Page::Main:
        case Page::Rename:
        case Page::NewName:
        case Page::NewAbout:
            break;
    }
    menu.title = "Players";
    if (user) menu.items.push_back({0, "You play as " + user->name + "."});
    const std::string onlyOne = table.others.empty() ? "You have only one player." : "";
    menu.items.push_back({switchKey, "Switch to Player...", onlyOne});
    menu.items.push_back({nameKey,   "Rename Player..."});
    menu.items.push_back({createKey, "Create New Player..."});
    menu.items.push_back({deleteKey, "Delete Player...", onlyOne});
    menu.items.push_back({MenuItem::escape, "Back"});
    return menu;
}

//----------------------------------------------------------------

TableAction
PlayerPages::order(What what)
{
    page_ = Page::Main;
    return {.what = what, .player = who_};
}

//----------------------------------------------------------------

TableAction
PlayerPages::choose(const ShownTable& table, char key)
{
    switch (page_)
    {
        case Page::Main:
            return chooseMain(table, key);
        case Page::Switch:
        case Page::Delete:
        {
            const ShownCandidate* other = playerFor(table.others, key);
            if (!other) return {};
            who_ = {.id = other->id, .name = other->name};
            if (page_ == Page::Delete)
            {
                page_ = Page::AskDelete;
                return {};
            }
            const ShownPlayer* user = userOf(table);
            if (!user || user->numBets == 0) return order(What::SwitchPlayer);
            page_ = Page::AskSwitch;
            return {};
        }
        case Page::AskSwitch: return order(What::SwitchPlayer);
        case Page::AskDelete: return order(What::DeletePlayer);
        case Page::Rename:
        case Page::NewName:
        case Page::NewAbout:  break;
    }
    return {};
}

//----------------------------------------------------------------

TableAction
PlayerPages::chooseMain(const ShownTable& table, char key)
{
    const ShownPlayer* user = userOf(table);
    switch (key)
    {
        case switchKey:
            page_ = Page::Switch;
            break;
        case deleteKey:
            page_ = Page::Delete;
            break;
        case nameKey:
            if (!user) break;
            page_ = Page::Rename;
            who_  = {.id = user->id, .name = user->name};
            window_.open({.title = "Rename Player", .lines = {"Name:"}, .text = user->name,
                          .longest = Ctrl::PlayerManager::MaxNameLength});
            break;
        case createKey:
            page_ = Page::NewName;
            who_  = {};
            window_.open({.title = "Create New Player", .lines = {"Name:"}, .text = "",
                          .longest = Ctrl::PlayerManager::MaxNameLength});
            break;
        default:
            break;
    }
    return {};
}

//----------------------------------------------------------------

TableAction
PlayerPages::answer(const ShownTable& table, EntryWindow::Answer answer)
{
    if (answer == EntryWindow::Answer::Cancelled) (void) back();
    if (answer != EntryWindow::Answer::Done) return {};

    const std::string text = Gen::StringUtils::trimmed(window_.text());
    if (page_ == Page::NewAbout)
    {
        std::string why;
        if (Ctrl::PlayerManager::checkDescription(text, why))
        {
            who_.about = text;
            return order(What::CreatePlayer);
        }
        window_.refuse(why);
        return {};
    }
    const bool isNew = page_ == Page::NewName;
    const std::string why = isNew ? whyNotNewName(table, text) : whyNotName(table, text);
    if (!why.empty())
    {
        window_.refuse(why);
        return {};
    }
    if (isNew)
    {
        who_.name = text;
        page_     = Page::NewAbout;
        window_.open({.title = "Describe " + text,
                      .lines = {"A few words, or nothing:"}, .text = "",
                      .longest = Ctrl::PlayerManager::MaxDescriptionLength});
        return {};
    }
    if (text == who_.name)                                  // As it was
    {
        page_ = Page::Main;
        return {};
    }
    who_.name = text;
    return order(What::RenamePlayer);
}

//----------------------------------------------------------------
