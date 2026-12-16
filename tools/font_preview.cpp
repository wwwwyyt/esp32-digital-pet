#include <cstdio>

#include "gfx/fonts/font16.h"
#include "gfx/text.h"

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
    const char *out = argc > 1 ? argv[1] : "build/font_preview.ppm";
    constexpr int width = 128;
    constexpr int height = 128;

    std::uint16_t frame[width * height]{};

    const char *lines[] = {
        "0123456789",
        "2026-12-16 19:41",
        "HP 88/100",
        "空闲 游动 时间",
        "ABCDEFGHIJ",
        "abcdefghij",
    };

    gfx::TextParams params{};
    params.color = 0xFFFF;
    params.scale = 1;

    int y = 2;
    for (const char *line : lines)
    {
        gfx::draw_text(frame, width, height, gfx::fonts::kFont16,
                       line, 2, y, params);
        y += gfx::fonts::kFont16.line_height;
    }

    write_ppm(out, frame, width, height);

    int nonblack = 0;
    for (int i = 0; i < width * height; ++i)
        if (frame[i] != 0)
            ++nonblack;

    std::printf("font preview: %d nonblack pixels\n", nonblack);
    return nonblack > 100 ? 0 : 1;
}
