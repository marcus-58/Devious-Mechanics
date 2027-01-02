#include "Core.h"
#include "json.hpp"
#include <fstream>

namespace bss
{
struct Setting
{
    float value, low, high;
};
const std::map<std::string, Setting> defaults{
#include "settings.inc"
};
std::map<std::string, Setting> config = defaults;
const std::filesystem::path file{"Data/SKSE/Plugins/DeviousMechanics.json"};
float setting(const char *key)
{
    return config.at(key).value;
}
float GetSetting(Tag *, String key)
{
    std::lock_guard guard(lock);
    auto it = config.find(key == "StruggleStaminaCost" ? "AutoStruggleCost" : key.c_str());
    return it == config.end() ? 0 : it->second.value;
}
void assign(Setting &entry, float value)
{
    if (std::isfinite(value))
        entry.value = std::clamp(value, entry.low, entry.high);
}
void persistConfig()
{
    nlohmann::json obj = nlohmann::json::object();
    for (auto &[k, s] : config)
    {
        if (k == "OrgasmEnabled" || k == "MeterVertical" || k == "ActiveEscape")
            obj[k] = s.value != 0;
        else
            obj[k] = s.value;
    }
    // MO2 can route a newly created sibling to Overwrite. Resolve the open
    // configuration first so the replacement is on the same physical volume.
    auto destination = file;
    HANDLE current =
        CreateFileW(file.c_str(), FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                    OPEN_EXISTING, 0, nullptr);
    if (current != INVALID_HANDLE_VALUE)
    {
        std::wstring path(32768, L'\0');
        auto length =
            GetFinalPathNameByHandleW(current, path.data(), static_cast<DWORD>(path.size()), FILE_NAME_NORMALIZED);
        CloseHandle(current);
        if (length > 0 && length < path.size())
            destination = path.substr(0, length);
    }
    auto tmp = destination;
    tmp += ".tmp";
    std::ofstream stream(tmp, std::ios::trunc);
    stream << obj.dump(2) << '\n';
    stream.close();
    if (!stream || !MoveFileExW(tmp.c_str(), destination.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        spdlog::error("Could not persist settings");
}
void readConfig()
{
    std::ifstream stream(file);
    if (!stream)
        return;
    try
    {
        auto obj = nlohmann::json::parse(stream);
        // Only a missing Auto rate inherits the previous shared cost.
        auto legacy = obj.find("StruggleStaminaCost");
        if (legacy != obj.end() && legacy->is_number()) {
            for (const auto key : {"AutoStruggleCost","AutoCutCost","AutoPickCost","AutoRepairCost","AutoKeyCost"})
                if (!obj.contains(key)) assign(config.at(key),legacy->get<float>());
        }
        for (auto &[k, s] : config)
            if (obj.contains(k))
            {
                if (obj[k].is_boolean())
                    assign(s, obj[k].get<bool>() ? 1.f : 0.f);
                else if (obj[k].is_number())
                    assign(s, obj[k].get<float>());
            }
    }
    catch (const std::exception &e)
    {
        spdlog::error("Settings: {}", e.what());
    }
}
void SetSetting(Tag *, String key, float value)
{
    std::lock_guard guard(lock);
    auto it = config.find(key == "StruggleStaminaCost" ? "AutoStruggleCost" : key.c_str());
    if (it == config.end())
        return;
    assign(it->second, value);
    if (key == "ActiveEscape" || key == "EscapeKey" || key == "ResistKey" || key == "OrgasmEnabled")
        escape::resetInput();
    if (key == "ActiveEscape" && !it->second.value) {
        escape::clearSelection();
        send("BSS_Internal","forget");
    }
    if (key == "MeterX" || key == "MeterY" || key == "MeterWidth" || key == "MeterHeight" ||
        key == "MeterVertical" || key == "OrgasmEnabled")
        markHudLayoutDirty();
    persistConfig();
}
void ResetDefaults(Tag *)
{
    std::lock_guard guard(lock);
    config = defaults;
    escape::resetInput();
    markHudLayoutDirty();
    persistConfig();
}

} // namespace bss
