#pragma once
#include "EscapeCodes.h"
#include <algorithm>
#include <cmath>

namespace bss::escape
{
// The HUD and the input sampler use the same normalized coordinates.
struct Mark
{
    float progress{};
    int direction{1};
};

struct Interval
{
    double charge{};
    int result{effortResult::running};
    bool miss{}; // Only Struggle has a miss penalty.
};

struct Round
{
    static constexpr float missCost = 10.f;
    // Independent of the travel speed. The HUD and completion use the same target.
    static constexpr double repairTarget = 3.;
    static constexpr double cutLinear = .30, cutCubic = .70;
    // Below one clock tick. Only for sums of elapsed seconds, never HUD bounds.
    static constexpr double timePrecision = 1e-10;
    Method method{};
    float lo{}, hi{}, lo2{}, hi2{};
    // Actual per-operation values are captured in BeginEscape.
    float cost{}, speed{1}, returnTime{1}, duration{1};
    double phase{}, repaired{};
    bool falling{};

    void begin(Method kind, float percent, float roll, float spread = .2f)
    {
        *this = {};
        method = kind;
        if (kind == Method::key) return;
        if (kind == Method::pick) {
            const float half = (12.f - .06f * std::clamp(percent,0.f,100.f)) * .005f;
            const float center = .35f + .50f * roll;
            lo = center - half;
            hi = center + half;
            return;
        }
        const float half = (4.f + 16.f * percent / (percent + 30.f)) * .005f;
        float center = .5f + (2 * roll - 1) * spread;
        if (kind == Method::cut) {
            const float shift = (roll - .5f) * .1f;
            center = .78f + shift;
            lo2 = .22f + shift - half;
            hi2 = .22f + shift + half;
        } else if (kind == Method::repair) {
            center = .35f + .40f * roll;
        }
        lo = center - half;
        hi = center + half;
    }

    static double curve(double u) { return u * (cutLinear + cutCubic * u * u); }
    static double inverseCurve(double p)
    {
        // Monotone over [0,1]. Only solve on a missed second cut.
        double u = p;
        for (int i = 0; i < 7; ++i)
            u -= (curve(u) - p) / (cutLinear + 3. * cutCubic * u * u);
        return std::clamp(u,0.,1.);
    }

    float progress() const
    {
        if (method == Method::struggle && phase > 1) return static_cast<float>(2 - phase);
        if (method == Method::cut && !falling) return static_cast<float>(curve(phase));
        return static_cast<float>(phase);
    }
    int direction() const { return falling || (method == Method::struggle && phase >= 1) ? -1 : 1; }
    bool inside(float p) const { return p >= lo && p <= hi; }
    bool hidden() const { return method == Method::pick && progress() < lo; }
    bool expired() const { return method == Method::pick && progress() > hi; }

    // A fast return can enter and leave the zone between two updates.
    // Split this linear travel at either boundary, including time at the top.
    bool repair(double &dt, double velocity)
    {
        const double enter = std::clamp(((falling ? hi : lo) - phase) / velocity, 0., dt);
        const double exit = std::clamp(((falling ? lo : hi) - phase) / velocity, 0., dt);
        repaired = std::max(0.,repaired - .5 * enter);
        const double remaining = repairTarget - repaired;
        const bool complete = exit > enter && exit - enter + timePrecision >= remaining;
        if (complete) {
            dt = std::min(dt,enter + remaining);
            repaired = repairTarget;
        } else {
            repaired = std::max(0.,repaired + (exit - enter) - .5 * (dt - exit));
        }
        phase = std::clamp(phase + velocity * dt,0.,1.);
        return complete;
    }

    // Advance the preceding interval, then handle the effective edge at its end.
    // Timed actions use actual elapsed time. Scored edges use the acknowledged HUD.
    Interval advance(double dt, double energy, float ratio, int edge = 0, Mark shown = {})
    {
        if (method == Method::pick) {
            // A tap is judged against the visible sample. Expiry is committed
            // with the same HUD call that removes the marker.
            if (edge > 0) return {0,inside(shown.progress) ? effortResult::succeeded : effortResult::unsuccessful};
            phase = std::min(1.,phase + dt / duration);
            return {};
        }
        const bool paid = !falling;
        const double budget = energy / cost;
        const bool exhausted = paid && dt >= budget;
        const bool affordable = energy > 0 && dt <= budget;
        if (paid) dt = std::min(dt,budget);
        const double rate = 1. + (speed - 1.) * (1. - std::clamp(ratio,0.f,1.f));
        Interval out;
        if (method == Method::struggle) {
            phase = std::fmod(phase + dt * rate / duration,2.);
            if (exhausted || edge < 0) {
                out.result = edge < 0 && affordable && inside(shown.progress) ? effortResult::succeeded : effortResult::unsuccessful;
                out.miss = out.result == effortResult::unsuccessful && !exhausted;
            }
        } else if (method == Method::cut) {
            if (!falling) {
                phase = std::min(1.,phase + dt * rate / duration);
                if (exhausted || phase >= 1) out.result = effortResult::unsuccessful;
                else if (edge < 0) {
                    if (shown.direction < 0 || !inside(shown.progress)) out.result = effortResult::unsuccessful;
                    else {
                        falling = true;
                        phase = shown.progress;
                    }
                }
            } else {
                phase = std::max(0.,phase - dt / returnTime);
                if (edge > 0 && shown.direction < 0 && shown.progress >= lo2 && shown.progress <= hi2) {
                    out.result = effortResult::succeeded;
                } else if (!phase || (edge > 0 && energy <= 0)) out.result = effortResult::unsuccessful;
                else if (edge > 0) {
                    phase = inverseCurve(phase);
                    falling = false;
                }
            }
        } else if (method == Method::key) {
            if (falling) {
                phase = std::max(0.,phase - dt / returnTime);
                if (phase <= 0) out.result = effortResult::unsuccessful;
                else if (edge > 0 && energy > 0) falling = false;
            } else {
                const double left = (1. - phase) * duration;
                if (dt + timePrecision >= left) {
                    dt = std::min(dt,left);
                    phase = 1;
                    out.result = effortResult::succeeded;
                } else {
                    phase += dt / duration;
                    if (exhausted) out.result = effortResult::unsuccessful;
                    else if (edge < 0) falling = true;
                }
            }
        } else {
            if (repair(dt,falling ? -1. / returnTime : rate / duration)) out.result = effortResult::succeeded;
            else if (exhausted || (falling && !phase)) out.result = effortResult::unsuccessful;
            else if (edge < 0) falling = true;
            else if (edge > 0 && energy > 0) falling = false;
        }
        if (paid) out.charge = std::min(energy,dt * cost);
        return out;
    }
};

struct Buttons
{
    bool h{}, g{}, fresh{};
    bool effective(bool enabled) const { return h && !(enabled && g); }

    // +1 starts, -1 releases. Suppression by G isn't a physical H release.
    int change(bool escapeKey, bool down, bool enabled)
    {
        const bool before = effective(enabled);
        if (escapeKey) {
            h = down;
            if (!h) fresh = false;
        } else {
            g = down;
        }
        const bool after = effective(enabled);
        if (before == after || fresh) return 0;
        return after ? 1 : -1;
    }
};
}
