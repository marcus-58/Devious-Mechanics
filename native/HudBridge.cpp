#include "Core.h"

namespace bss
{
namespace
{
struct HudSnapshot
{
    bool applyLayout{false};
    float x{38.f};
    float y{540.f};
    float width{160.f};
    float height{18.f};
    bool vertical{true};
    bool applyAlpha{false};
    float targetAlpha{0.f};
    bool applyPercent{false};
    float percent{0.f};
    bool applyFlash{false};
};

bool uiTaskQueued{false};

bool isMenuHidingHud(RE::UI *ui)
{
    if (!ui || !ui->IsShowingMenus())
        return true;
    for (const auto &name : ini.hiddenMenus)
        if (ui->IsMenuOpen(name.c_str()))
            return true;
    return false;
}

// Observe raw changes independently of the threshold used for Scaleform redraws.
bool wantsMeter(bool enabled, Clock::time_point now)
{
    const bool changed = meter.level != hudState.observedLevel;
    hudState.observedLevel = meter.level;
    const int mode = static_cast<int>(setting("MeterDisplayMode"));
    if (!enabled || mode != 2)
    {
        hudState.visibleUntil = {};
        return enabled && mode == 1;
    }
    if (changed)
        hudState.visibleUntil = now + std::chrono::seconds(3);
    return now < hudState.visibleUntil;
}

bool hudNeedsUpdateLocked(RE::UI *ui)
{
    if (hudState.root.empty())
        return false;
    const bool enabled = setting("OrgasmEnabled") != 0.f;
    const bool visible = wantsMeter(enabled, Clock::now()) && !isMenuHidingHud(ui);
    const float targetAlpha = visible ? 100.f : 0.f;
    if (!visible) hudState.flashPending = false;
    if (hudState.layoutDirty || targetAlpha != hudState.lastAlpha || hudState.flashPending)
        return true;
    if (!visible) return false;
    const float percent = std::clamp(meter.level * 0.01f, 0.f, 1.f);
    const bool boundary =
        (percent <= 0.f && hudState.lastPercent > 0.f) || (percent >= 1.f && hudState.lastPercent < 1.f);
    return hudState.lastPercent < 0.f || boundary || std::abs(percent - hudState.lastPercent) >= ini.hudUpdateEpsilon;
}

void applyHudOnUIThread()
{
    std::string root;
    {
        std::lock_guard g(lock);
        uiTaskQueued = false;
        root = hudState.root;
    }
    if (root.empty())
        return;

    auto *ui = RE::UI::GetSingleton();
    if (!ui)
        return;
    auto menu = ui->GetMenu(RE::HUDMenu::MENU_NAME);
    if (!menu || !menu->uiMovie)
        return;
    auto *movie = menu->uiMovie.get();

    RE::GFxValue widgetVal;
    if (!movie->GetVariable(&widgetVal, root.c_str()) || !widgetVal.IsObject())
        return;

    HudSnapshot snap;
    {
        std::lock_guard g(lock);
        if (hudState.root != root)
            return;

        const bool enabled = setting("OrgasmEnabled") != 0.f;
        const bool visible = wantsMeter(enabled, Clock::now()) && !isMenuHidingHud(ui);
        const float targetAlpha = visible ? 100.f : 0.f;
        const float percent = enabled ? std::clamp(meter.level * 0.01f, 0.f, 1.f) : 0.f;

        if (hudState.layoutDirty)
        {
            snap.applyLayout = true;
            snap.x = setting("MeterX");
            snap.y = setting("MeterY");
            snap.width = setting("MeterWidth");
            snap.height = setting("MeterHeight");
            snap.vertical = setting("MeterVertical") != 0.f;
            hudState.layoutDirty = false;
        }
        if (targetAlpha != hudState.lastAlpha)
        {
            snap.applyAlpha = true;
            snap.targetAlpha = targetAlpha;
            hudState.lastAlpha = targetAlpha;
        }
        const bool boundary =
            (percent <= 0.f && hudState.lastPercent > 0.f) || (percent >= 1.f && hudState.lastPercent < 1.f);
        if (visible && (hudState.lastPercent < 0.f || boundary || snap.applyAlpha ||
            std::abs(percent - hudState.lastPercent) >= ini.hudUpdateEpsilon))
        {
            snap.applyPercent = true;
            snap.percent = percent;
            hudState.lastPercent = percent;
        }
        if (hudState.flashPending)
        {
            hudState.flashPending = false;
            if (visible)
                snap.applyFlash = true;
        }
    }

    if (snap.applyLayout)
    {
        RE::GFxValue sizeArgs[2];
        sizeArgs[0].SetNumber(static_cast<double>(snap.width));
        sizeArgs[1].SetNumber(static_cast<double>(snap.height));
        widgetVal.Invoke("setSize", nullptr, sizeArgs, 2);

        RE::GFxValue meterVal;
        if (widgetVal.GetMember("meter", &meterVal) && meterVal.IsDisplayObject())
        {
            RE::GFxValue::DisplayInfo meterInfo;
            meterInfo.SetPosition(-static_cast<double>(snap.width) * 0.5, -static_cast<double>(snap.height) * 0.5);
            meterVal.SetDisplayInfo(meterInfo);
        }

        RE::GFxValue::DisplayInfo widgetInfo;
        widgetInfo.SetRotation(snap.vertical ? -90.0 : 0.0);
        widgetVal.SetDisplayInfo(widgetInfo);

        RE::GFxValue posArg(static_cast<double>(snap.x));
        widgetVal.Invoke("setPositionX", nullptr, &posArg, 1);
        posArg.SetNumber(static_cast<double>(snap.y));
        widgetVal.Invoke("setPositionY", nullptr, &posArg, 1);
    }
    if (snap.applyAlpha)
    {
        RE::GFxValue arg(static_cast<double>(snap.targetAlpha));
        widgetVal.Invoke("setAlpha", nullptr, &arg, 1);
    }
    if (snap.applyPercent)
    {
        RE::GFxValue args[2];
        args[0].SetNumber(static_cast<double>(snap.percent));
        args[1].SetBoolean(true);
        widgetVal.Invoke("setPercent", nullptr, args, 2);
    }
    if (snap.applyFlash)
    {
        RE::GFxValue arg(true);
        widgetVal.Invoke("startFlash", nullptr, &arg, 1);
    }
}
} // namespace

void setHudWidgetRoot(const std::string &root)
{
    hudState.root = root;
    hudState.observedLevel = meter.level;
    hudState.visibleUntil = {};
    hudState.lastPercent = -1.f;
    hudState.lastAlpha = -1.f;
    hudState.layoutDirty = true;
    spdlog::info("SkyUI meter widget registered: {}", hudState.root);
}

void markHudLayoutDirty()
{
    hudState.layoutDirty = true;
}

void flashHud()
{
    hudState.flashPending = true;
}

void resetHudTransient()
{
    hudState = {};
}

void updateHud(RE::UI *ui)
{
    if (uiTaskQueued || !hudNeedsUpdateLocked(ui))
        return;
    auto *tasks = SKSE::GetTaskInterface();
    if (!tasks)
        return;
    uiTaskQueued = true;
    tasks->AddUITask([] { applyHudOnUIThread(); });
}


// The escape widget has no dependency on the orgasm meter, its update epsilon or
// display options. Acquire the latest frame on the UI thread, never retain a GFx
// object beyond the task, and start the round clock only after the first draw.
namespace escape
{
namespace
{
std::string widget;
bool queued{};
int shown{};

bool draw(const std::string &root, const Frame &frame)
{
    auto ui = RE::UI::GetSingleton();
    if (!ui) return false;
    auto hud = ui->GetMenu(RE::HUDMenu::MENU_NAME);
    RE::GFxValue view, result, args[14];
    if (!hud || !hud->uiMovie || !hud->uiMovie->GetVariable(&view,root.c_str()) || !view.IsObject())
        return false;
    args[0].SetNumber(frame.style);
    args[1].SetNumber(frame.id && !frame.expired ? 1.0 : 0.0);
    args[2].SetNumber(frame.progress);
    args[3].SetNumber(frame.direction);
    args[4].SetNumber(frame.lo);
    args[5].SetNumber(frame.hi);
    args[6].SetNumber(static_cast<int>(frame.method));
    args[7].SetNumber(frame.lo2);
    args[8].SetNumber(frame.hi2);
    args[9].SetNumber(frame.repair);
    args[10].SetNumber(frame.layout.x);
    args[11].SetNumber(frame.layout.y);
    args[12].SetNumber(frame.layout.scale);
    args[13].SetNumber(frame.layout.opacity);
    return view.Invoke("setEscape",&result,args,14) && result.IsBool() && result.GetBool();
}
}

void setRoot(Tag *, String root)
{
    std::lock_guard g(lock);
    widget = root.c_str();
    shown = 0;
}

void resetHud()
{
    widget.clear();
    shown = 0;
}

void refreshHud(RE::UI *ui)
{
    const auto id = snapshot().id;
    if (queued || (!id && !shown)) return;
    auto tasks = SKSE::GetTaskInterface();
    if (!tasks || !ui || widget.empty()) {
        if (id) interrupt();
        return;
    }
    queued = true;
    tasks->AddUITask([] {
        std::string root;
        Frame frame;
        {
            std::lock_guard g(lock);
            root = widget;
            frame = snapshot();
        }
        const bool visible = !root.empty() && draw(root,frame);
        std::lock_guard g(lock);
        queued = false;
        if (root == widget) {
            shown = frame.id;
            presented(frame,visible);
        }
    });
}
} // namespace escape
} // namespace bss
