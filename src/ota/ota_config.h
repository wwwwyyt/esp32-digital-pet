#pragma once

#ifndef PET_FW_VERSION
#define PET_FW_VERSION "0.1.0"
#endif

namespace ota
{
    inline constexpr const char *kFirmwareVersion = PET_FW_VERSION;
    inline constexpr const char *kManifestUrl =
        "https://gitcode.com/wwwwyyt/esp32-digital-pet/releases/download/ota/manifest.json";
    inline constexpr const char *kSignatureUrl =
        "https://gitcode.com/wwwwyyt/esp32-digital-pet/releases/download/ota/manifest.sig";
}
