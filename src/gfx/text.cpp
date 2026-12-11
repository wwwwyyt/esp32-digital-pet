#include "gfx/text.h"

#include "gfx/blit.h"

namespace gfx
{
    namespace
    {
        constexpr int kMissingAdvance = 4;

        std::uint16_t utf8_next(const char *&p) noexcept
        {
            const unsigned char c0 = static_cast<unsigned char>(*p);
            if (c0 == 0)
                return 0;
            if (c0 < 0x80)
            {
                ++p;
                return c0;
            }

            int extra = 0;
            std::uint32_t cp = 0;
            if ((c0 & 0xE0) == 0xC0)
            {
                extra = 1;
                cp = c0 & 0x1Fu;
            }
            else if ((c0 & 0xF0) == 0xE0)
            {
                extra = 2;
                cp = c0 & 0x0Fu;
            }
            else if ((c0 & 0xF8) == 0xF0)
            {
                extra = 3;
                cp = c0 & 0x07u;
            }
            else
            {
                ++p;
                return 0xFFFF;
            }

            ++p;
            for (int i = 0; i < extra; ++i)
            {
                const unsigned char cc = static_cast<unsigned char>(*p);
                if ((cc & 0xC0) != 0x80)
                    return 0xFFFF;
                cp = (cp << 6) | (cc & 0x3Fu);
                ++p;
            }

            return cp > 0xFFFFu ? 0xFFFF : static_cast<std::uint16_t>(cp);
        }

        const Glyph *resolve_glyph(const Font &font, std::uint16_t codepoint) noexcept
        {
            const Glyph *g = find_glyph(font, codepoint);
            if (g != nullptr)
                return g;
            if (codepoint == U'?')
                return nullptr;
            return find_glyph(font, U'?');
        }

        int line_width(const Font &font, const char *s, int scale) noexcept
        {
            int pen = 0;
            int last_ink = 0;
            const char *p = s;
            while (*p != '\0' && *p != '\n')
            {
                const std::uint16_t cp = utf8_next(p);
                if (cp == 0xFFFF)
                    continue;
                const Glyph *g = resolve_glyph(font, cp);
                if (g == nullptr)
                {
                    pen += kMissingAdvance * scale;
                    continue;
                }
                pen += g->advance * scale;
                if (cp != U' ')
                    last_ink = pen;
            }
            return last_ink;
        }
    }

    TextMetrics measure_text(const Font &font, const char *utf8, int scale) noexcept
    {
        TextMetrics m{};
        if (utf8 == nullptr || *utf8 == '\0' || font.line_height == 0)
            return m;
        if (scale < 1)
            scale = 1;
        const char *p = utf8;
        for (;;)
        {
            const int w = line_width(font, p, scale);
            if (w > m.width)
                m.width = w;
            ++m.lines;

            while (*p != '\0' && *p != '\n')
                utf8_next(p);
            if (*p == '\n')
            {
                ++p;
                if (*p == '\0')
                    break;
                continue;
            }
            break;
        }

        m.height = m.lines * font.line_height * scale;
        return m;
    }

    int draw_text(std::uint16_t *frame, int fw, int fh,
                  const Font &font, const char *utf8,
                  int x, int y, const TextParams &params) noexcept
    {
        if (frame == nullptr || utf8 == nullptr || *utf8 == '\0')
            return 0;
        if (fw <= 0 || fh <= 0 || font.line_height == 0)
            return 0;
        const int scale = params.scale < 1 ? 1 : params.scale;
        const int line_step = font.line_height * scale;
        int drawn_lines = 0;
        const char *p = utf8;

        for (;;)
        {
            const int w = line_width(font, p, scale);
            int pen = x;
            if (params.align == Align::center)
                pen = x - w / 2;
            else if (params.align == Align::right)
                pen = x - w;
            const int line_top = y + drawn_lines * line_step;
            const char *q = p;
            while (*q != '\0' && *q != '\n')
            {
                const std::uint16_t cp = utf8_next(q);
                const Glyph *g = resolve_glyph(font, cp);
                if (g == nullptr)
                {
                    pen += kMissingAdvance * scale;
                    continue;
                }

                if (g->w > 0 && g->h > 0)
                {
                    const int gx = pen + g->bearing_x * scale;
                    const int gy = line_top + g->bearing_y * scale;
                    const int stride = (g->w + 7) / 8;
                    blit_mask(frame, fw, fh, gx, gy, g->w, g->h, stride,
                              font.bits + g->offset, params.color, scale);
                }
                pen += g->advance * scale;
            }

            ++drawn_lines;

            while (*p != '\0' && *p != '\n')
                utf8_next(p);
            if (*p == '\n')
            {
                ++p;
                if (*p == '\0')
                    break;
                continue;
            }
            break;
        }

        return drawn_lines;
    }
}
