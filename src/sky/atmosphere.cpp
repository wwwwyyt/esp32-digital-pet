#include "atmosphere.h"

#include <cmath>

namespace sky
{
    namespace
    {
        constexpr float kPi = 3.14159265358979f;
        constexpr float kDegToRad = kPi / 180.0f;
        constexpr float kBetaR[3] = {5.8e-6f, 13.5e-6f, 33.1e-6f};
        constexpr float kScaleHeightM = 8000.0f;
        constexpr float kMieRatio[3] = {0.81f, 1.00f, 1.25f};
        constexpr float kSunIrradiance = 20.0f;

        float air_mass(float elevation_deg) noexcept
        {
            const float e = elevation_deg > 0.0f ? elevation_deg : 0.0f;
            return 1.0f / (std::sin(e * kDegToRad) +
                           0.50572f * std::pow(e + 6.07995f, -1.6364f));
        }

        float rayleigh_phase(float cos_theta) noexcept
        {
            return (3.0f / (16.0f * kPi)) * (1.0f + cos_theta * cos_theta);
        }
    }

    Rgb radiance(float view_elevation_deg, const Atmosphere &a) noexcept
    {
        const float am_v = air_mass(view_elevation_deg);
        const float am_s = air_mass(a.sun_elevation_deg);

        const float cos_theta =
            std::cos((view_elevation_deg - a.sun_elevation_deg) * kDegToRad);
        const float phase = rayleigh_phase(cos_theta);
        const float mie = (a.turbidity > 1.0f ? a.turbidity - 1.0f : 0.0f) * 0.10f;
        float out[3];
        for (int c = 0; c < 3; ++c)
        {
            const float tau_v = kBetaR[c] * kScaleHeightM * am_v;
            const float tau_s = kBetaR[c] * kScaleHeightM * am_s;
            float i = phase * std::exp(-tau_s) * (1.0f - std::exp(-tau_v));
            i += mie * kMieRatio[c] * (1.0f - std::exp(-tau_v)) * 0.5f;
            out[c] = i * kSunIrradiance;
        }
        return Rgb{out[0], out[1], out[2]};
    }

    Rgb encode(Rgb linear, float exposure) noexcept
    {
        const auto tm = [exposure](float x) noexcept
        {
            const float y = x * exposure;
            if (y <= 0.0f)
                return 0.0f;
            if (y >= 1.0f)
                return 1.0f;
            return std::pow(y, 1.0f / 2.2f);
        };
        return Rgb{tm(linear.r), tm(linear.g), tm(linear.b)};
    }
}
