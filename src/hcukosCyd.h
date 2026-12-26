#pragma once
// hcukOS CYD: Tabit-style Set B web UI (gzipped PROGMEM), flash-persisted Best Shares
// + 365-day UTC daily ring, JSON config API, settings backup/restore and dual-OTA web updates.
// Designed, directed, and hardware-tested by @HashChaserUK · Built with Grok Bot
#include <Arduino.h>
#include <WebServer.h>
#include "drivers/devices/device.h"
#include "hcukosLogic.h"

#if defined(ESP32_2432S028_2USB)
#define HCUKOS_BOARD_NAME "CYD 2-USB"
#define HCUKOS_BOARD_ID "ESP32_2432S028_2USB"
#elif defined(ESP32_2432S028R)
#define HCUKOS_BOARD_NAME "CYD 1-USB"
#define HCUKOS_BOARD_ID "ESP32-2432S028R"
#elif defined(ESP32_WROOM_HEADLESS) || defined(NO_DISPLAY)
#define HCUKOS_BOARD_NAME "ESP32 Headless"
#define HCUKOS_BOARD_ID "ESP32-WROOM-Headless"
#else
#define HCUKOS_BOARD_NAME "ESP32"
#define HCUKOS_BOARD_ID "esp32"
#endif

void hcukRegisterRoutes(WebServer &server);

// Flash-persisted Best Shares (NVS namespace "hcuk_bs" + SPIFFS 365-day ring, throttled writes on Core 0).
void hcukBestSharesInit();
void hcukBestSharesTick();
void hcukRecordBestShare(double diff, bool isBlock, const char *pool, bool isBackup);
double hcukSessionBest();
double hcukAllTimeBest();
uint32_t hcukAllTimeBlocks();

// Unified Device Name -> WiFi hostname + mDNS
void hcukApplyHostname();

// Quiet Hours active state (driven by display.cpp backlightTick on Core 0)
bool hcukQuietHoursActive();

// TFT accent & live colour invert (CYD only)
int hcukTftAccent();
void hcukSetTftAccent(int idx);
extern volatile bool g_hcukAccentDirty;
extern volatile bool g_hcukInvertDirty;
