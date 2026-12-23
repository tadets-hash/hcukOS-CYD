#pragma once
// hcukOS CYD: shared web UI chrome (theme CSS, header, footer, backup/restore
// and firmware-update cards), settings JSON backup/restore and web OTA.
// Designed, directed, and hardware-tested by @HashChaserUK · Built with Grok Bot
#include <Arduino.h>
#include <WebServer.h>
#include "drivers/devices/device.h"

#define HCUKOS_CYD_VERSION "v0.1.0-beta.1"
#define HCUKOS_CREDIT "Designed, directed, and hardware-tested by @HashChaserUK \xC2\xB7 Built with Grok Bot"

#if defined(ESP32_2432S028_2USB)
#define HCUKOS_BOARD_NAME "CYD 2-USB"
#define HCUKOS_BOARD_ID "ESP32_2432S028_2USB"
#elif defined(ESP32_2432S028R)
#define HCUKOS_BOARD_NAME "CYD 1-USB"
#define HCUKOS_BOARD_ID "ESP32-2432S028R"
#elif defined(NO_DISPLAY)
#define HCUKOS_BOARD_NAME "ESP32 Headless"
#define HCUKOS_BOARD_ID "ESP32-WROOM-Headless"
#else
#define HCUKOS_BOARD_NAME "ESP32"
#define HCUKOS_BOARD_ID "esp32"
#endif

String hcukHeader(const char *page, int theme);
String hcukFooter();
String hcukToolsHtml();
void hcukRegisterRoutes(WebServer &server);

// TFT accent (CYD only): stored in the display driver's own NVS namespace.
int hcukTftAccent();
void hcukSetTftAccent(int idx);
// Set by the web server when the accent changed; the display task applies it.
extern volatile bool g_hcukAccentDirty;
