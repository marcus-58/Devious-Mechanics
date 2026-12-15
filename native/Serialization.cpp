#include "Core.h"

namespace bss
{
void resetTransient()
{
    action = {};
    keys.fill(false);
    cancel = false;
    meter = {};
    gate = false;
    resetHudTransient();
    previous = {};
}
void save(SKSE::SerializationInterface *s)
{
    std::lock_guard g(lock);
    if (s->OpenRecord('BSS1', 2))
    {
        s->WriteRecordData(meter.level);
        s->WriteRecordData(meter.resistTime);
        s->WriteRecordData(static_cast<std::uint8_t>(gate));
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
        if (type == 'BSS1' && ((version == 1 && size == 9) || (version == 2 && size == 33)))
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
                gate = savedGate != 0;
            }
        }
}

} // namespace bss
