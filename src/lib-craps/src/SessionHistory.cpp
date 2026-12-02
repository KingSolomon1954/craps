//----------------------------------------------------------------
//
// File: SessionHistory.cpp
//
//----------------------------------------------------------------

#include <craps/SessionHistory.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <gen/Debug.h>
#include <gen/Logger.h>

using namespace Craps;

//----------------------------------------------------------------

void
SessionHistory::setMaxSessions(size_t maxSessions)
{
    maxSessions_ = maxSessions;
}

//----------------------------------------------------------------

size_t
SessionHistory::getMaxSessions() const
{
    return maxSessions_;
}

//----------------------------------------------------------------

size_t
SessionHistory::getSessionCount() const
{
    return sessions_.size();
}

//----------------------------------------------------------------

unsigned
SessionHistory::getNumSessionsAlltime() const
{
    return numSessionsAlltime_;
}

//----------------------------------------------------------------

Gen::Timepoint
SessionHistory::getCurSessionStartTime() const
{
    return curSessionStartTime_;
}

//----------------------------------------------------------------

Gen::Timepoint
SessionHistory::getFirstSessionDate() const
{
    return firstSessionDate_;
}

//----------------------------------------------------------------

Gen::Timepoint::Duration
SessionHistory::getLongestSessionAlltime() const
{
    return longestSessionAlltime_;
}

//----------------------------------------------------------------

const SessionHistory::Sessions&
SessionHistory::getSessions() const
{
    return sessions_;
}

//----------------------------------------------------------------

const SessionHistory::NetSession&
SessionHistory::getBestNetSession() const
{
    return bestNet_;
}

//----------------------------------------------------------------

const SessionHistory::NetSession&
SessionHistory::getWorstNetSession() const
{
    return worstNet_;
}

//-----------------------------------------------------------------
//
// Starts the next session within the same run, e.g. a player who
// switched out and later switched back in. The current session is
// counted in toYAML(), so the count moves up by one here, and the
// session clock restarts.
//
void
SessionHistory::beginNextSession()
{
    ++numSessionsAlltime_;
    curSessionStartTime_ = Gen::Timepoint();   // now
}

//-----------------------------------------------------------------
//
// Creates and writes new entry for current session.
//
// Call this before saving to file as program is known to be exiting.
//
void
SessionHistory::addSessionSummary(
    unsigned numPlayers,
    unsigned numBets,
    Gen::Money amtDeposited,
    Gen::Money amtWithdrawn)
{
    Summary sum;
    sum.numPlayers = numPlayers;
    sum.numBets    = numBets;
    sum.amtIntake  = amtDeposited;
    sum.amtPayout  = amtWithdrawn;
    sum.date       = curSessionStartTime_;
    sum.duration   = curSessionStartTime_.sinceNow();

    longestSessionAlltime_ = std::max(sum.duration, longestSessionAlltime_);
    noteNet(sum);
    sessions_.push_back(std::move(sum));
    trimToMaxSessions();
}

//-----------------------------------------------------------------
//
// Remember the session if it is the best or worst so far. Ties keep the
// earlier session.
//
void
SessionHistory::noteNet(const Summary& sum)
{
    const long long net = static_cast<long long>(sum.amtPayout) -
                          static_cast<long long>(sum.amtIntake);
    if (!bestNet_.valid || net > bestNet_.net)
        bestNet_ = {true, net, sum.date};
    if (!worstNet_.valid || net < worstNet_.net)
        worstNet_ = {true, net, sum.date};
}

//-----------------------------------------------------------------

YAML::Node 
SessionHistory::Summary::toYAML() const
{
    YAML::Node node;
    node["numBets"]    = numBets;
    node["amtIntake"]  = amtIntake;
    node["amtPayout"]  = amtPayout;
    node["numPlayers"] = numPlayers;
    node["date"]       = date.toString(); // As ISO date/time
    node["duration"]   = Gen::Timepoint::formatDurationWithDays(duration);
    return node;
}

//-----------------------------------------------------------------

void
SessionHistory::Summary::fromYAML(const YAML::Node& node)
{
    date        = Gen::Timepoint(node["date"].as<std::string>());
    duration    = Gen::Timepoint::parseDurationWithDays(node["duration"].as<std::string>());
    numBets     = node["numBets"].as<unsigned>();
    numPlayers  = node["numPlayers"].as<unsigned>();
    amtIntake   = node["amtIntake"].as<Gen::Money>();
    amtPayout   = node["amtPayout"].as<Gen::Money>();
}

//-----------------------------------------------------------------

void
SessionHistory::fromYAML(const YAML::Node& node)
{
    sessions_.clear();

    numSessionsAlltime_     = node["numSessionsAlltime"].as<unsigned>();
    firstSessionDate_       = Gen::Timepoint(node["firstSessionDate"].as<std::string>());
    longestSessionAlltime_  = Gen::Timepoint::parseDurationWithDays(node["longestSessionAlltime"].as<std::string>());

    const YAML::Node& hist = node["history"];
    if (hist && hist.IsSequence())
    {
        for (const auto& entry : hist)
        {
            Summary s;
            s.fromYAML(entry);
            sessions_.push_back(std::move(s));
        }
    }
    trimToMaxSessions();

    // Files saved before the best and worst session were kept do not have
    // them. The sessions still listed are the best that can be done.
    bestNet_  = {};
    worstNet_ = {};
    const auto readNet = [](const YAML::Node& n, NetSession& out)
    {
        if (!n || !n.IsMap())
            return false;
        out.valid = true;
        out.net   = n["net"].as<long long>();
        out.date  = Gen::Timepoint(n["date"].as<std::string>());
        return true;
    };
    const bool haveBest  = readNet(node["bestNetSession"],  bestNet_);
    const bool haveWorst = readNet(node["worstNetSession"], worstNet_);
    if (!haveBest || !haveWorst)
    {
        SessionHistory derived;
        for (const auto& s : sessions_)
            derived.noteNet(s);
        if (!haveBest)  bestNet_  = derived.bestNet_;
        if (!haveWorst) worstNet_ = derived.worstNet_;
    }
}

//-----------------------------------------------------------------

YAML::Node
SessionHistory::toYAML() const
{
    YAML::Node node;

    node["numSessionsAlltime"]    = numSessionsAlltime_ + 1;
    node["firstSessionDate"]      = firstSessionDate_.toString();
    node["longestSessionAlltime"] = Gen::Timepoint::formatDurationWithDays(longestSessionAlltime_);

    YAML::Node hist;
    for (const auto& s : sessions_)
    {
        hist.push_back(s.toYAML());
    }

    node["history"] = hist;

    const auto writeNet = [](const NetSession& n)
    {
        YAML::Node out;
        out["net"]  = n.net;
        out["date"] = n.date.toString();
        return out;
    };
    if (bestNet_.valid)  node["bestNetSession"]  = writeNet(bestNet_);
    if (worstNet_.valid) node["worstNetSession"] = writeNet(worstNet_);
    return node;
}

//-----------------------------------------------------------------

void
SessionHistory::trimToMaxSessions()
{
    if (sessions_.size() > maxSessions_)
    {
        const size_t surplus = sessions_.size() - maxSessions_;
        sessions_.erase(sessions_.begin(), sessions_.begin() + surplus);
    }
}

//-----------------------------------------------------------------
