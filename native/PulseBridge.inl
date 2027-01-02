// Included in PapyrusAPI.cpp. The existing M lock serializes these non-tasklet
// calls with tick, cancellation, release and co-save reset. Never call Papyrus.
// Runtime handles belong to Partner and disappear with it. Only the DD witness
// survives in a library-owned array. No saved handle or ID is executable.
// Papyrus owns this private array. CommonLib copies back the reference argument
// before returning to the VM. No lookup or mutation of VM fields by name.
using RankRecords = RE::reference_array<float>;

int ddRank(RE::Actor *who, RE::TESFaction *faction)
{
    return who && faction && who->IsInFaction(faction) ?
        who->GetFactionRank(faction,who == RE::PlayerCharacter::GetSingleton()) : -1;
}
void pulseEvent(RE::TESQuest *library, const Partner::Presentation &p, bool start)
{
    SKSE::ModCallbackEvent event{start ? "DeviceVibrateEffectStart" : "DeviceVibrateEffectStop",
        p.name,p.signal,library};
    SKSE::GetModCallbackEventSource()->SendEvent(&event);
}
void playPulse(Partner::Presentation &p, RE::Actor *who, RE::TESSound *clip, float volume)
{
    auto manager = RE::BSAudioManager::GetSingleton();
    auto node = who->Get3D();
    if (!manager || !node || !clip || !clip->descriptor ||
        !manager->GetSoundHandle(p.sound,clip->descriptor)) return;
    p.sound.SetPosition(who->GetPosition());
    p.sound.SetObjectToFollow(node);
    p.sound.SetVolume(volume);
    p.sound.Play();
}

// stopPulse has already retired exactly this request. Detach before notification.
void retirePresentation(Meter &s)
{
    const bool pc = &s == &meter;
    auto &live = partner.presentation[pc];
    if (!live.request || live.request != s.lastPulse) return;
    auto p = std::exchange(live,Partner::Presentation{});
    if (p.sound.IsValid()) p.sound.Stop();
    auto who = pc ? RE::PlayerCharacter::GetSingleton() : TrackedPartner(nullptr);
    auto faction = RE::TESForm::LookupByID<RE::TESFaction>(p.faction);
    if (p.rank > 0 && ddRank(who,faction) == p.rank) who->RemoveFromFaction(faction);
    auto quest = RE::TESForm::LookupByID<RE::TESQuest>(p.library);
    pulseEvent(quest,p,false);
}

// Adopt a saved DD rank only during the existing restore handshake. A legacy
// provisional write can be retired even though it never reached the co-save.
void reconcileRank(RE::TESQuest *quest, RE::Actor *who, RE::TESFaction *faction, Meter &s,
                   RankRecords &saved, String name)
{
    const bool pc = &s == &meter;
    auto &p = partner.presentation[pc];
    if (!partner.restoring || p.request || !quest || !faction || saved.size() != 6) return;
    if (saved[4+pc] && saved[4+pc] != partner.session) return;
    float value = saved[pc];
    if (!std::isfinite(value) || std::abs(value) > 126 || !value) return;
    const int rank = int(std::abs(value));
    if (!s.pulse) {
        if (value < 0 && ddRank(who,faction) == rank) who->RemoveFromFaction(faction);
        saved[pc] = 0;
        return;
    }
    const float signal = value < 0 ? s.vibStrength * vibratorMultiplier(s) : saved[2+pc];
    p = {s.pulse,rank,quest->GetFormID(),faction->GetFormID(),signal,name};
}

bool PresentPulse(Tag *, RE::TESQuest *quest, int token, RE::Actor *who, int request,
                  RE::TESFaction *faction, RE::TESSound *clip, float volume, String name,
                  bool restoring, RankRecords saved)
{
    std::lock_guard g(lock);
    auto s = resolve(token,who);
    if (!s || restoring != partner.restoring) return false;
    const bool pc = s == &meter;
    auto &pending = partner.reserved[pc];
    auto &p = partner.presentation[pc];
    if (restoring ? s->pulse != request : (!request || pending.request != request)) return false;
    if (p.request) return restoring && p.request == request;
    const auto refuse = [&] {
        if (restoring) stopPulse(*s,pulseStatus::interrupted);
        else pending = {};
        return false;
    };
    if (!quest || !faction || saved.size() != 6) return refuse();
    const int current = ddRank(who,faction);
    if (restoring) {
        reconcileRank(quest,who,faction,*s,saved,name);
        if (!request) return false;
        if (current >= 0 && (!p.request || current != p.rank)) return refuse();
    } else if (current >= 0 || !acceptsWork()) return refuse();

    const int rank = restoring ? int(std::ceil(s->remaining)) : int(pending.seconds);
    if (rank <= 0 || rank > 126) return refuse();
    // Add only on verified vacancy. Never assume AddToFaction can modify rank.
    if (current != rank) {
        if (current >= 0) who->RemoveFromFaction(faction);
        if (!who->IsInFaction(faction)) who->AddToFaction(faction,static_cast<std::int8_t>(rank));
    }
    if (ddRank(who,faction) != rank) return refuse();
    if (!restoring && !ConfirmPulse(nullptr,token,who,request)) {
        if (ddRank(who,faction) == rank) who->RemoveFromFaction(faction);
        return false;
    }
    const float signal = p.request ? p.signal : s->vibStrength * vibratorMultiplier(*s);
    p = {request,rank,quest->GetFormID(),faction->GetFormID(),signal,name};
    saved[pc] = float(rank);
    saved[2+pc] = signal;
    saved[4+pc] = float(partner.session);
    playPulse(p,who,clip,volume);
    if (!restoring) pulseEvent(quest,p,true);
    return true;
}

void EndPulse(Tag *, RE::Actor *who, int request, bool replaced)
{
    std::lock_guard g(lock);
    auto s = resolve(partner.token,who);
    if (!s || !request || partner.restoring) return;
    auto &p = partner.presentation[s == &meter];
    if (replaced && p.request == request) p.rank = 0;
    PulseStatus(nullptr,request,who,true);
}

void CancelPairPulses(Tag *, RE::TESQuest *quest, int token, RE::Actor *who, RE::TESFaction *faction, RankRecords saved)
{
    std::lock_guard g(lock);
    if (!who || who != TrackedPartner(nullptr) || !token || token != partner.token) return;
    for (auto s : {&partner.stats,&meter}) {
        const bool pc = s == &meter;
        auto actor = pc ? RE::PlayerCharacter::GetSingleton() : who;
        if (partner.restoring && actor) {
            auto base = actor->GetActorBase();
            reconcileRank(quest,actor,faction,*s,saved,base ? base->GetName() : "");
        }
        partner.reserved[pc] = {};
        stopPulse(*s,pulseStatus::interrupted);
    }
}

// DD must not leave an empty slot for a new pulse between this call and
// Parent.Stop/Set. Unbound actors and already occupied, non-paired DD sets
// retain the original parent path. Zero stops an explicit pulse, but is a
// real DD rank for the ordinary signal to an existing vibrating actor.
bool ReplacePulse(Tag *, RE::TESQuest *quest, RE::Actor *who, RE::TESFaction *faction,
                  bool stopping, int duration, RankRecords saved)
{
    std::lock_guard g(lock);
    auto s = resolve(partner.token,who);
    if (!s || !faction) return false;
    const bool pc = s == &meter;
    partner.reserved[pc] = {};
    auto &p = partner.presentation[pc];
    if (partner.restoring) {
        auto base = who->GetActorBase();
        reconcileRank(quest,who,faction,*s,saved,base ? base->GetName() : "");
        if (saved.size() == 6) saved[pc] = 0;
    }
    const bool explicitPulse = p.request || (partner.restoring && s->pulse);

    const int current = ddRank(who,faction);
    if (stopping || (explicitPulse && !duration)) {
        if (current >= 0) who->RemoveFromFaction(faction);
    } else {
        const int rank = duration < 0 ? 1 : std::min(duration,126);
        if (current >= 0 && !explicitPulse) return false;
        if (current != rank) {
            if (current >= 0) who->RemoveFromFaction(faction);
            if (!who->IsInFaction(faction)) who->AddToFaction(faction,static_cast<std::int8_t>(rank));
        }
    }
    // The incoming DD action owns the result, even at exactly the same rank.
    p.rank = 0;
    if (explicitPulse) stopPulse(*s,pulseStatus::interrupted);
    return true;
}

void CheckPulseRanks(Tag *)
{
    std::lock_guard g(lock);
    if (!partner.token || partner.restoring) return;
    for (auto s : {&partner.stats,&meter}) {
        auto &p = partner.presentation[s == &meter];
        if (!p.request) continue;
        auto who = s == &meter ? RE::PlayerCharacter::GetSingleton() : TrackedPartner(nullptr);
        auto faction = RE::TESForm::LookupByID<RE::TESFaction>(p.faction);
        if (who && ddRank(who,faction) != p.rank) stopPulse(*s,pulseStatus::interrupted);
    }
}
