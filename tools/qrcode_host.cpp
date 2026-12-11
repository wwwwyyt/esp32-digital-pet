#include "qrcode.h"

#include <cstring>

#include "ui_qr_fixture.h"

extern "C" int8_t qrcode_initText(QRCode *qrcode, uint8_t *modules, uint8_t version,
                                  uint8_t ecc, const char *data)
{
    (void)version;
    static const char expected[] = "WIFI:T:WPA;S:Pet-TEST;P:abcdefgh;;";
    if (data == nullptr || std::strcmp(data, expected) != 0)
        return -1;
    qrcode->version = 3;
    qrcode->size = 29;
    qrcode->ecc = ecc;
    qrcode->mode = MODE_BYTE;
    qrcode->mask = 0;
    qrcode->modules = modules;
    std::memcpy(modules, kQrFixture, sizeof(kQrFixture));
    return 0;
}

extern "C" bool qrcode_getModule(QRCode *qrcode, uint8_t x, uint8_t y)
{
    if (x >= qrcode->size || y >= qrcode->size)
        return false;
    const std::uint32_t offset = static_cast<std::uint32_t>(y) * qrcode->size + x;
    return (qrcode->modules[offset >> 3] & (1u << (7 - (offset & 7)))) != 0;
}
