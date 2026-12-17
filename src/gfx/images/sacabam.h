/**
 * \file    sacabam.h
 * \brief   单色图案数据：Sacabam（64x64，1bpp）。
 *
 * \details
 * 由 `tools/mono2c.py` 生成，**请勿手工修改**。
 * - 源文件：`sacabam.png`（第 0 帧）
 * - 尺寸：64 x 64 像素，行跨度 stride = 8 字节，数据共 512 字节
 * - 格式：1bpp、MSB 优先、行字节对齐；位 1 = 前景，位 0 = 背景
 *
 * \see gfx::MonoImage, gfx::Pose
 * \warning 格式与 `mono2c.py` 强耦合，手改会导致位序或行跨度与解码侧不一致。
 */
#pragma once

#include <cstdint>

#include "gfx/mono_image.h"

namespace gfx::images
{
    /// \brief Sacabam 的图案数据（64x64，1bpp，PROGMEM）。
    extern const MonoImage kSacabam;

} // namespace gfx::images
