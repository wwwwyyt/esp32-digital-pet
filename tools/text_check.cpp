#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

#include "gfx/blit.h"
#include "gfx/font.h"
#include "gfx/fonts/font16.h"
#include "gfx/text.h"

namespace
{
    constexpr int kW = 160, kH = 128;
    int fails = 0;

    void expect(bool ok, const char *what)
    {
        if (!ok)
        {
            ++fails;
            std::printf("  FAIL: %s\n", what);
        }
    }

    void write_ppm(const char *path, const std::uint16_t *frame, int w, int h)
    {
        FILE *f = std::fopen(path, "wb");
        if (!f)
            return;
        std::fprintf(f, "P6\n%d %d\n255\n", w, h);
        std::vector<unsigned char> rgb(static_cast<std::size_t>(w) * h * 3);
        for (int i = 0; i < w * h; ++i)
        {
            const std::uint16_t c = frame[i];
            rgb[i * 3 + 0] = static_cast<unsigned char>(((c >> 11) & 0x1F) * 255 / 31);
            rgb[i * 3 + 1] = static_cast<unsigned char>(((c >> 5) & 0x3F) * 255 / 63);
            rgb[i * 3 + 2] = static_cast<unsigned char>((c & 0x1F) * 255 / 31);
        }
        std::fwrite(rgb.data(), 1, rgb.size(), f);
        std::fclose(f);
    }

    void clear(std::vector<std::uint16_t> &f)
    {
        std::fill(f.begin(), f.end(), 0);
    }
}

int main(int argc, char **argv)
{
    const char *outdir = argc > 1 ? argv[1] : ".";
    const gfx::Font &font = gfx::fonts::kFont16;
    std::printf("字库：%u 个字形，行高 %u px\n", font.count, font.line_height);
    expect(gfx::find_glyph(font, 'A') != nullptr, "应能找到 'A'");
    expect(gfx::find_glyph(font, 0x9F98) == nullptr, "未收录的码位应返回 nullptr");
    const auto m_q = gfx::measure_text(font, "?");
    const auto m_missing = gfx::measure_text(font, "\xE9\xBE\x98");
    std::printf("缺字回退：?=%d  未收录=%d\n", m_q.width, m_missing.width);
    expect(m_q.width > 0, "字库应包含 '?'");
    expect(m_missing.width == m_q.width, "缺字应按 '?' 占位");
    const auto m_empty = gfx::measure_text(font, "");
    expect(m_empty.width == 0 && m_empty.lines == 0, "空串测量应为 0");
    const auto m_A = gfx::measure_text(font, "A");
    const auto m_iii = gfx::measure_text(font, "iii");
    const auto m_MMM = gfx::measure_text(font, "MMM");
    std::printf("测量：A=%d  iii=%d  MMM=%d  空闲=%d\n",
                m_A.width, m_iii.width, m_MMM.width,
                gfx::measure_text(font, "空闲").width);
    expect(m_A.width < font.line_height, "半角字符应使用比例步进（小于格子宽）");
    expect(m_iii.width == m_MMM.width, "Unibit 半角字符应为固定 8px 步进");
    const auto m_nl = gfx::measure_text(font, "A\nB");
    std::printf("换行：lines=%d height=%d\n", m_nl.lines, m_nl.height);
    expect(m_nl.lines == 2, "含一个换行应为 2 行");
    expect(m_nl.height == 2 * font.line_height, "两行高度应为 2 倍行高");
    const auto m_cjk = gfx::measure_text(font, "空闲");
    expect(m_cjk.width == 32, "两个全角汉字应为 32 px");
    const auto m_2x = gfx::measure_text(font, "A", 2);
    expect(m_2x.height == 2 * font.line_height, "2 倍缩放高度应翻倍");
    std::vector<std::uint16_t> frame(static_cast<std::size_t>(kW) * kH);
    clear(frame);
    const int lines = gfx::draw_text(frame.data(), kW, kH, font, "A\nB", 0, 0);
    expect(lines == 2, "绘制两行应返回 2");
    clear(frame);
    gfx::draw_text(frame.data(), kW, kH, font, "XYZ", -50, -50);
    gfx::draw_text(frame.data(), kW, kH, font, "XYZ", kW - 2, kH - 2);
    clear(frame);
    gfx::draw_text(frame.data(), kW, kH, font, "\xE4\xB8\x80\xE4\xBA\x8C", 0, 0);
    clear(frame);
    gfx::draw_text(frame.data(), kW, kH, font, "空闲 100", 4, 4, {0xFFFF});
    gfx::draw_text(frame.data(), kW, kH, font, "游动中...", 4, 24, {0x07E0});
    gfx::draw_text(frame.data(), kW, kH, font, "HP 88/100", 4, 44, {0xF800});
    gfx::draw_text(frame.data(), kW, kH, font, "2x", 4, 64, {0xFFFF, 2});
    gfx::draw_text(frame.data(), kW, kH, font, "缺字", 40, 64, {0x7BEF});
    gfx::draw_text(frame.data(), kW, kH, font, "右对齐", kW - 4, 92, {0xFFE0, 1, gfx::Align::right});
    gfx::draw_text(frame.data(), kW, kH, font, "居中", kW / 2, 110, {0x07FF, 1, gfx::Align::center});
    char path[512];
    std::snprintf(path, sizeof(path), "%s/text_demo.ppm", outdir);
    write_ppm(path, frame.data(), kW, kH);
    std::printf("输出：%s\n", path);
    std::printf("\n%s\n", fails == 0 ? "全部通过" : "存在失败");
    return fails == 0 ? 0 : 1;
}
