//----------------------------------------------------------------
//
// File: BankStats.h
//
//----------------------------------------------------------------

#pragma once

#include <gen/MoneyUtils.h>
#include <gen/Timepoint.h>
#include <yaml-cpp/yaml.h>

namespace Craps {

//----------------------------------------------------------------

/// Statistics for tracking bank activity
class BankStats
{
public:
    unsigned   numDeposits            = 0;
    Gen::Money amtDeposited           = 0;
    unsigned   numWithdrawals         = 0;
    Gen::Money amtWithdrawn           = 0;
    unsigned   numRefills             = 0;
    Gen::Money amtRefilled            = 0;

    Gen::Money maxAmtDepositedSession = 0;
    Gen::Money maxAmtWithdrawnSession = 0;
    Gen::Timepoint maxAmtDepositedSessionDate;
    Gen::Timepoint maxAmtWithdrawnSessionDate;
    
    void merge(const BankStats& session);
    void reset();
    YAML::Node toYAML() const;
    void fromYAML(const YAML::Node& node);
    bool operator==(const BankStats&) const = default;  // Only generates ==
};

} // namespace Craps

//----------------------------------------------------------------
