#pragma once
#include <string_view>
#include <cmath>
#include <algorithm>

namespace bss::wearable {
inline bool eq(std::string_view a,std::string_view b) {
    if(a.size()!=b.size())return false;
    auto lower=[](char c){return c>='A' && c<='Z'?c+32:c;};
    for(size_t i=0;i<a.size();++i)if(lower(a[i])!=lower(b[i]))return false;
    return true;
}
// The time budget uses the same INI divisor as stamina billing.
inline int budget(float energy, float cost, float divisor, float penalty) {
    if (!std::isfinite(energy) || !std::isfinite(cost) || !std::isfinite(divisor) || !std::isfinite(penalty)
        || energy <= 0 || cost <= 0 || divisor <= 0 || penalty <= 0) return 0;
    return static_cast<int>(std::min(2147483647., std::floor(double(energy)*divisor*penalty/cost + 0.00001)));
}
struct Candidate {
    std::string_view type, method, kind;
    int depth, value;
    bool show, player, standard, generic, caller;
};
// Pure eligibility test only. No VM access or change of menu results.
inline bool eligiblePick(const Candidate& c){
    return c.depth==1 && c.value==1 && c.show && c.player && c.standard && c.generic && c.caller &&
        eq(c.type,"zadEquipScript") && eq(c.method,"DeviceMenuRemoveWithoutKey") && c.kind=="escape";
}
}
