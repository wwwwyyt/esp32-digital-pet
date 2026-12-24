#include <cstdio>

#include "screen/viewport.h"

namespace
{
    int fails = 0;

    void expect(bool ok, const char *what)
    {
        if (!ok)
        {
            ++fails;
            std::printf("  FAIL: %s\n", what);
        }
    }
}

int main()
{
    {
        const screen::ViewPosition p = screen::centered_view_position(160, 128, 128, 128);
        expect(p.x == 16 && p.y == 0, "160x128 view is centered at 16,0");
    }
    {
        const screen::ViewPosition p = screen::centered_view_position(128, 160, 128, 128);
        expect(p.x == 0 && p.y == 16, "128x160 view is centered at 0,16");
    }
    {
        const screen::ViewPosition p = screen::clamped_view_position(-10, 20, 160, 128, 128, 128);
        expect(p.x == 0 && p.y == 0, "negative and vertical overflow clamp to zero");
    }
    {
        const screen::ViewPosition p = screen::clamped_view_position(99, -4, 160, 128, 128, 128);
        expect(p.x == 32 && p.y == 0, "horizontal overflow clamps to max offset");
    }
    {
        const screen::ViewPosition p = screen::clamped_view_position(5, 7, 160, 128, 128, 128);
        expect(p.x == 5 && p.y == 0, "valid x keeps value and y clamps");
    }
    {
        const screen::ViewPosition p = screen::clamped_view_position(5, 7, 100, 100, 128, 128);
        expect(p.x == 0 && p.y == 0, "view larger than screen falls back to zero");
    }

    std::printf("%s\n", fails == 0 ? "viewport tests passed" : "viewport tests failed");
    return fails == 0 ? 0 : 1;
}
