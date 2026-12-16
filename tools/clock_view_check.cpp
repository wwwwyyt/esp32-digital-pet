#include <cstdio>
#include <vector>

#include "clock/clock_view.h"
#include "clock/date_time.h"
#include "entity/fish.h"
#include "entity/stage.h"
#include "gfx/images/fish.h"
#include "hud/hud.h"

namespace
{
    void write_ppm(const char *path, const std::uint16_t *frame, int width, int height)
    {
        std::FILE *file = std::fopen(path, "wb");
        if (file == nullptr)
            return;

        std::fprintf(file, "P6\n%d %d\n255\n", width, height);
        for (int i = 0; i < width * height; ++i)
        {
            const std::uint16_t pixel = frame[i];
            const unsigned char rgb[3] = {
                static_cast<unsigned char>(((pixel >> 11) & 0x1Fu) * 255 / 31),
                static_cast<unsigned char>(((pixel >> 5) & 0x3Fu) * 255 / 63),
                static_cast<unsigned char>((pixel & 0x1Fu) * 255 / 31),
            };
            std::fwrite(rgb, 1, 3, file);
        }
        std::fclose(file);
    }
}

int main(int argc, char **argv)
{
    const char *out = argc > 1 ? argv[1] : "build/clock_pet.ppm";

    constexpr int width = 128;
    constexpr int height = 128;
    constexpr int side = 128;

    entity::Stage stage;
    stage.begin(side, side);

    entity::Fish pet;
    pet.set_bounds(side, side);
    pet.set_image(gfx::images::kFish);
    pet.set_color(0x471F);
    pet.set_background(0x0000);
    pet.set_center(side / 2, side / 2);
    pet.set_scale(0.55f);
    stage.activate(&pet);
    stage.update(0);
    stage.draw();

    timekeeper::DateTime now;
    now.year = 2026;
    now.month = 12;
    now.day = 16;
    now.hour = 19;
    now.minute = 41;
    now.weekday = 3;
    now.valid = true;

    timekeeper::draw_clock(stage.mutable_frame(), width, height, now);

    hud::Hud &hud = hud::instance();
    hud.set_position(4, height - 20);
    hud.set_color(0xFFFF);
    hud.set_text("空闲");
    hud.draw(stage.mutable_frame(), width, height);

    write_ppm(out, stage.frame(), width, height);

    int nonblack = 0;
    for (int i = 0; i < width * height; ++i)
        if (stage.frame()[i] != 0)
            ++nonblack;

    std::printf("clock view check: %d nonblack pixels\n", nonblack);
    return nonblack > 100 ? 0 : 1;
}
