#include "Core.h"

namespace bss
{
void resetTransient()
{
    closedPartnerThread = -1;
    partner = {};
    action = {};
    keys.fill(false);
    escape::reset();
    cancel = false;
    meter = {};
    resetHudTransient();
    previous = {};
}
void save(SKSE::SerializationInterface *s)
{
    std::lock_guard g(lock);
    if (partner.token)
    {
        const auto encode = [](const Meter &a) {
            auto &r = a.resistCharge;
            SavedMeter v{};
            v.zones = a.interactSensitivity;
            v.values = {a.level,a.resistTime,a.arousal,a.edgeTime,a.soundTime,a.shockCooldown,
                a.remaining,a.supplement,r.seconds,r.charged,r.suppressed,r.initial,r.last,a.deferElapsed,
                static_cast<float>(partner.lastEffect[&a == &meter])};
            v.counts = {a.finishes,a.edges,a.starts,a.pulse != 0,a.outcome,a.pulse ? a.vibStrength : 0,
                a.commanded,a.resisting,a.denial,a.orgasmDeferred,a.deferFlashed,a.lastPulse != 0};
            v.remainder = r.remainder;
            return v;
        };
        SavedPair v{};
        v.pc = encode(meter);
        v.npc = encode(partner.stats);
        const auto &e = partner.effort;
        v.work = {partner.elapsed,e.elapsed,e.rollElapsed,e.chance,e.duration,e.cost};
        v.remainder = e.staminaRemainder;
        // Keep the former recovery flag reserved in both co-save layouts.
        v.flags = {partner.session,0,partner.interrupted,partner.decayHold != 0,
            partner.holdAfterPulse != 0,static_cast<int>(e.mode),e.result,partner.effects[0],partner.effects[1],e.id != 0};
        v.actor = partner.actor;
        v.owner = partner.owner;
        if (s->OpenRecord('BSS1', 3)) s->WriteRecordData(v);
        return;
    }
    if (s->OpenRecord('BSS1', 2))
    {
        s->WriteRecordData(meter.level);
        s->WriteRecordData(meter.resistTime);
        s->WriteRecordData(std::uint8_t{0});
        s->WriteRecordData(meter.interactSensitivity);
    }
}
void load(SKSE::SerializationInterface *s)
{
    std::lock_guard g(lock);
    resetTransient();
    // Never settle a restored full meter before the alias has supplied DD
    // keywords, scene faction and animation callback registrations.
    meter.awaitingContext = true;
    std::uint32_t type, version, size;
    while (s->GetNextRecordInfo(type, version, size))
        if (type == 'BSS1' && version == 3 && size == sizeof(SavedPair))
        {
            SavedPair v{};
            auto finite = [](const auto &a) {
                return std::all_of(a.begin(),a.end(),[](auto n){return std::isfinite(n);});
            };
            auto decode = [&](const SavedMeter &a, Meter &out) {
                const auto &n = a.counts;
                const auto &f = a.values;
                if (!finite(a.zones) || !finite(f) || !std::isfinite(a.remainder) ||
                    f[0]<0 || f[0]>100 || f[1]<0 || f[6]<0 || f[6]>126 || f[7]<0 ||
                    n[0]<0 || n[1]<0 || n[2]<0 || !pulseStatus::saved(n[4]) ||
                    (n[3] && (n[5]<1 || n[5]>5 || f[6]<=0))) return false;
                for (int i : {3,6,7,8,9,10,11}) if (n[i]<0 || n[i]>1) return false;
                for (size_t i=0;i<a.zones.size();++i)
                    out.interactSensitivity[i]=std::clamp(a.zones[i],0.f,ini.zoneCaps[i]);
                out.level=f[0]; out.resistTime=f[1]; out.arousal=f[2]; out.edgeTime=f[3];
                out.soundTime=f[4]; out.shockCooldown=f[5]; out.deferElapsed=f[13];
                out.resistCharge={a.remainder,f[8],f[9],f[10],f[11],f[12]};
                out.finishes=n[0]; out.edges=n[1]; out.starts=n[2]; out.outcome=n[4];
                out.commanded=n[6]!=0; out.resisting=n[7]!=0; out.denial=n[8]!=0;
                out.orgasmDeferred=n[9]!=0; out.deferFlashed=n[10]!=0;
                if (n[11]) out.lastPulse=nextRequest();
                if (n[3]) {
                    out.stimulus=out.pulse=nextRequest();
                    out.remaining=f[6]; out.supplement=f[7]; out.vibStrength=n[5];
                }
                return true;
            };
            Partner p{};
            Meter pc{};
            auto &n=v.flags;
            auto &w=v.work;
            if (s->ReadRecordData(v)!=sizeof(v) || !finite(w) || !std::isfinite(v.remainder) ||
                n[0]<=0 || n[0]>0xffffff || !savedPartnerMode(n[5]) || !effortResult::saved(n[6]) ||
                n[7]<0 || n[8]<0 || n[7]>0xffffff || n[8]>0xffffff ||
                (n[1]&~1) || (n[2]&~1) || (n[3]&~1) || (n[4]&~1) || (n[9]&~1) ||
                (n[3] && n[4]) || (n[9] && n[5]==static_cast<int>(Effort::reserved)) || w[0]<0 || w[1]<0 || w[4]<0 || w[5]<0 ||
                !decode(v.pc,pc) || !decode(v.npc,p.stats) || (n[4] && !p.stats.pulse) ||
                !s->ResolveFormID(v.actor,p.actor) || !s->ResolveFormID(v.owner,p.owner) ||
                !p.actor || !p.owner) continue;
            p.session=n[0]; p.interrupted=n[2]!=0;
            if (n[3]) p.decayHold=nextRequest();
            if (n[4]) p.holdAfterPulse=p.stats.pulse;
            p.elapsed=w[0];
            p.effects[0]=n[7]; p.effects[1]=n[8];
            // Older v3 producers zeroed this reserved word. Older readers
            // validate it as finite and ignore it. Never infer an operation.
            const auto kind = [](const SavedMeter &a) {
                const float word = a.values[14];
                if (word >= 1 && word <= 4 && std::floor(word) == word)
                    return static_cast<EffectKind>(static_cast<int>(word));
                return EffectKind::unknown;
            };
            if (n[7]) p.lastEffect[0]=kind(v.npc);
            if (n[8]) p.lastEffect[1]=kind(v.pc);
            if (n[9]) {
                auto &e=p.effort;
                e.id=nextRequest(); e.mode=static_cast<Effort>(n[5]); e.result=n[6]; e.elapsed=w[1];
                e.rollElapsed=w[2]; e.chance=w[3]; e.duration=w[4]; e.cost=w[5];
                e.staminaRemainder=v.remainder;
            }
            do { p.token=nextRequest(); } while (p.token==p.session);
            p.restoring=true;
            pc.awaitingContext=true;
            partner=std::move(p);
            meter=std::move(pc);
        }
        else if (type == 'BSS1'  && ((version == 1 && size == 9) || (version == 2 && size == 33)))
        {
            float level{}, time{};
            std::uint8_t savedGate{};
            std::array<float, 6> zones{};
            if (s->ReadRecordData(level) == sizeof(level) && s->ReadRecordData(time) == sizeof(time) &&
                s->ReadRecordData(savedGate) == sizeof(savedGate) && savedGate <= 1 &&
                std::isfinite(level) && std::isfinite(time) &&
                (version == 1 || s->ReadRecordData(zones) == sizeof(zones)) &&
                std::all_of(zones.begin(), zones.end(), [](float v) { return std::isfinite(v); }))
            {
                meter.level = std::clamp(level, 0.f, 100.f);
                meter.resistTime = std::max(0.f, time);
                for (size_t i = 0; i < zones.size(); ++i)
                    meter.interactSensitivity[i] = std::clamp(zones[i], 0.f, ini.zoneCaps[i]);
            }
        }
}

} // namespace bss
