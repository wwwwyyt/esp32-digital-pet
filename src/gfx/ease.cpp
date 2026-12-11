#include "gfx/ease.h"

#include <cmath>

namespace gfx
{
    namespace ease
    {
        namespace
        {
            inline float clamp01(float v) noexcept
            {
                return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
            }

            constexpr float kPi = 3.14159265358979323846f;
            constexpr float kHalfPi = kPi * 0.5f;
        }

        float trapezoid(float t, float ramp) noexcept
        {
            t = clamp01(t);
            if (ramp <= 0.0f)
                return t;
            if (ramp > 0.5f)
                ramp = 0.5f;
            if (ramp >= 0.5f)
            {
                return 0.5f * (1.0f - std::cos(kPi * t));
            }

            const float ramp_area = 2.0f * ramp / kPi;
            const float total = 2.0f * ramp_area + (1.0f - 2.0f * ramp);
            float pos;
            if (t < ramp)
            {
                pos = ramp_area * (1.0f - std::cos(kHalfPi * (t / ramp)));
            }
            else if (t <= 1.0f - ramp)
            {
                pos = ramp_area + (t - ramp);
            }
            else
            {
                const float remain = 1.0f - t;
                pos = total - ramp_area * (1.0f - std::cos(kHalfPi * (remain / ramp)));
            }
            return clamp01(pos / total);
        }

        float pingpong(float phase) noexcept
        {
            phase = clamp01(phase);
            return phase < 0.5f ? phase * 2.0f : (1.0f - phase) * 2.0f;
        }

        float apply(Curve c, float t) noexcept
        {
            t = clamp01(t);
            switch (c)
            {
            case Curve::linear:
                return t;
            case Curve::sine_in:
                return 1.0f - std::cos(kHalfPi * t);
            case Curve::sine_out:
                return std::sin(kHalfPi * t);
            case Curve::sine_in_out:
                return 0.5f * (1.0f - std::cos(kPi * t));
            case Curve::quad_in:
                return t * t;
            case Curve::quad_out:
                return 1.0f - (1.0f - t) * (1.0f - t);
            case Curve::quad_in_out:
                return t < 0.5f ? 2.0f * t * t
                                : 1.0f - 2.0f * (1.0f - t) * (1.0f - t);
            case Curve::cubic_in_out:
            {
                if (t < 0.5f)
                {
                    const float u = 2.0f * t;
                    return 0.5f * u * u * u;
                }
                const float u = 2.0f * (1.0f - t);
                return 1.0f - 0.5f * u * u * u;
            }
            case Curve::trapezoid:
                return trapezoid(t, kDefaultRamp);
            case Curve::step:
                return t < 1.0f ? 0.0f : 1.0f;
            }
            return t;
        }
    }
}
