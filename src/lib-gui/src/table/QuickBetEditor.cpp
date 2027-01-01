//----------------------------------------------------------------
//
// File: QuickBetEditor.cpp
//
//----------------------------------------------------------------

#include <gui/table/QuickBetEditor.h>
#include <gui/table/QuickBetItems.h>
#include <controller/automation/QuickBets.h>
#include <gen/StringUtils.h>
#include <algorithm>
#include <string_view>

using namespace Gui;
using What = TableAction::What;

namespace {

constexpr char renameKey = 'n';
constexpr char deleteKey = 'x';
constexpr char amountKey = 'a';
constexpr char removeKey = 'x';
constexpr char yesKey    = 'y';

/// One for each bet an entry can have
constexpr std::string_view betKeys = "123456789abc";
static_assert(betKeys.size() == Ctrl::QuickBets::MaxSpecsPerEntry);

} // namespace

//----------------------------------------------------------------

const ShownQuickBet*
QuickBetEditor::entry(const ShownTable& table) const
{
    const auto it = std::ranges::find(table.quickBets, entry_, &ShownQuickBet::name);
    return it == table.quickBets.end() ? nullptr : &*it;
}

//----------------------------------------------------------------

bool
QuickBetEditor::back()
{
    switch (page_)
    {
        case Page::Entries:   return false;
        case Page::Entry:     page_ = Page::Entries; break;
        case Page::Name:
        case Page::Bet:
        case Page::AskDelete: page_ = Page::Entry;   break;
        case Page::Amount:    page_ = Page::Bet;     break;
    }
    return true;
}

//----------------------------------------------------------------

Menu
QuickBetEditor::menu(const ShownTable& table) const
{
    const ShownQuickBet* about = entry(table);
    Menu menu;
    menu.width = 720.0f;
    if (page_ == Page::Entries || !about)
    {
        menu.title = "Edit QuickBets";
        addQuickBetItems(menu, table);
    }
    else if (page_ == Page::AskDelete)
    {
        menu.title = "Delete \"" + entry_ + "\"?";
        menu.items = {{ yesKey, "Yes, delete it" }, { MenuItem::escape, "No" }};
        return menu;
    }
    else if (page_ == Page::Bet && bet_ < about->each.size()) menu = betMenu(*about);
    else menu = entryMenu(*about);
    menu.items.push_back({MenuItem::escape, "Back"});
    return menu;
}

//----------------------------------------------------------------

Menu
QuickBetEditor::entryMenu(const ShownQuickBet& entry) const
{
    Menu menu;
    menu.title = entry.name;
    menu.width = 720.0f;
    for (std::size_t i = 0; i < std::min(entry.each.size(), betKeys.size()); ++i)
    {
        menu.items.push_back({betKeys[i], entry.each[i].words + "..."});
    }
    menu.items.push_back({0, "To add a bet, make it on the table and right click it."});
    menu.items.push_back({renameKey, "Rename..."});
    menu.items.push_back({deleteKey, "Delete..."});
    return menu;
}

//----------------------------------------------------------------

Menu
QuickBetEditor::betMenu(const ShownQuickBet& entry) const
{
    Menu menu;
    menu.title = entry.each[bet_].words;
    menu.width = 720.0f;
    menu.items =
    {
        { amountKey, "Change the Amount..." },
        { removeKey, "Take It Out of \"" + entry.name + "\"",
          entry.each.size() > 1 ? "" : "It is the only bet. Delete the QuickBet instead." }
    };
    return menu;
}

//----------------------------------------------------------------

TableAction
QuickBetEditor::change(TableAction::What what) const
{
    return {.what = what, .quickBet = {.entry = entry_, .index = bet_}};
}

//----------------------------------------------------------------
//
// Only for keys of the menu now, and not for its grey items or Escape.
//
TableAction
QuickBetEditor::choose(const ShownTable& table, char key)
{
    const ShownQuickBet* about = entry(table);
    if (page_ == Page::Entries || !about)
    {
        Menu entries;
        addQuickBetItems(entries, table);
        if (const auto item = entries.itemFor(key))
        {
            entry_ = entries.items[*item].words;
            page_  = Page::Entry;
        }
        return {};
    }
    switch (page_)
    {
        case Page::Entry:
            if (key == renameKey)
            {
                page_ = Page::Name;
                window_.open({.title = "Rename \"" + entry_ + "\"", .lines = {"Name:"},
                              .text = entry_,
                              .longest = Ctrl::QuickBets::MaxNameLength});
            }
            else if (key == deleteKey) page_ = Page::AskDelete;
            else if (const auto which = betKeys.find(key); which < about->each.size())
            {
                bet_  = which;
                page_ = Page::Bet;
            }
            return {};
        case Page::Bet:
            if (key == amountKey && bet_ < about->each.size())
            {
                page_ = Page::Amount;
                window_.open({.title = about->each[bet_].words,
                              .lines = {"In \"" + entry_ + "\".", "New amount, in dollars:"},
                              .text = std::to_string(about->each[bet_].amount),
                              .longest = 7, .digitsOnly = true});
                return {};
            }
            page_ = Page::Entry;
            return change(What::RemoveFromQuickBet);
        case Page::AskDelete:
            page_ = Page::Entries;
            return change(What::DeleteQuickBet);
        case Page::Entries:
        case Page::Name:
        case Page::Amount:
            break;
    }
    return {};
}

//----------------------------------------------------------------

TableAction
QuickBetEditor::answer(const ShownTable& table, EntryWindow::Answer answer)
{
    if (answer == EntryWindow::Answer::None) return {};
    if (answer == EntryWindow::Answer::Cancelled)
    {
        (void) back();
        return {};
    }
    return page_ == Page::Name ? rename(table) : setAmount();
}

//----------------------------------------------------------------
//
// Then shows the list, where the new name soon is.
//
TableAction
QuickBetEditor::rename(const ShownTable& table)
{
    const std::string name = Gen::StringUtils::trimmed(window_.text());
    const std::string why  = whyNoQuickBetName(table, name, entry_);
    if (!why.empty())
    {
        window_.refuse(why);
        return {};
    }
    page_ = Page::Entries;
    if (name == entry_) return {};
    TableAction action = change(What::RenameQuickBet);
    action.quickBet.newName = name;
    return action;
}

//----------------------------------------------------------------

TableAction
QuickBetEditor::setAmount()
{
    const Gen::Money amount = window_.text().empty()
        ? 0 : static_cast<Gen::Money>(std::stoul(window_.text()));
    if (amount == 0)
    {
        window_.refuse("Type an amount.");
        return {};
    }
    page_ = Page::Entry;
    TableAction action = change(What::SetQuickBetAmount);
    action.quickBet.amount = amount;
    return action;
}

//----------------------------------------------------------------
