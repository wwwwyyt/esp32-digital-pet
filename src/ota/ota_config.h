#pragma once

#ifndef PET_FW_VERSION
#define PET_FW_VERSION "0.1.0"
#endif

namespace ota
{
    inline constexpr const char *kFirmwareVersion = PET_FW_VERSION;
    inline constexpr const char *kManifestUrl =
        "https://api.gitcode.com/api/v5/repos/wwwwyyt/esp32-digital-pet/raw/ota/manifest.json?ref=main";
    inline constexpr const char *kSignatureUrl =
        "https://api.gitcode.com/api/v5/repos/wwwwyyt/esp32-digital-pet/raw/ota/manifest.sig?ref=main";
}
