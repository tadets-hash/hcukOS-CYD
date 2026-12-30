#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <esp_timer.h>
#include <Update.h>
#include <Preferences.h>
#include "hcukosCyd.h"
#include "webConfig.h"
#include "version.h"
#include "wManager.h"
#include "mining.h"
#include "monitor.h"
#include "mqttPublisher.h"
#include "drivers/devices/device.h"
#include "drivers/displays/display.h"
#include "drivers/storage/storage.h"
#include "currency.h"
#include "cities.h"
#ifdef M5STICK_C_PLUS2
#include "m5stickPlus2Hw.h"
#endif

extern TSettings Settings;

// Basic HTTP auth for the LAN settings page. The password starts as the setup
// AP's (DEFAULT_WIFIPW, "MineYourCoins") and can be changed on the page
// (Settings.WebPassword). Meant as a gate against casual access from others
// on the same network, not strong security (plain HTTP, no rate limiting).
static const char *WEBCFG_USER = "admin";
#define WEBCFG_PASS_MAX 63

static WebServer webCfgServer(80);
static bool webCfgStarted = false;

static bool checkAuth()
{
  // Settings.WebPassword is only written by handleSave, on this same task
  if (!webCfgServer.authenticate(WEBCFG_USER, Settings.WebPassword.c_str()))
  {
    webCfgServer.requestAuthentication();
    return false;
  }
  return true;
}

// A form posted from another site still carries the Basic auth the browser
// has cached for this page, so /save only takes requests whose Origin (or,
// without one, Referer) is this device. Browsers send Origin with every POST;
// a request with neither header (curl, scripts) is let through.
static bool sameOrigin()
{
  const String self = "http://" + webCfgServer.hostHeader();
  const String origin = webCfgServer.header("Origin");
  if (origin.length())
    return origin.equalsIgnoreCase(self);
  const String referer = webCfgServer.header("Referer");
  if (referer.length())
    return referer.equalsIgnoreCase(self) || referer.startsWith(self + "/");
  return true;
}

static TSettings currentSettings()
{
  TSettings s;
  {
    std::lock_guard<std::mutex> lock(g_settingsMutex);
    s = Settings;
  }
  readPoolSettings(s);
  s.Currency = currencySetting();
  return s;
}

static void handleSave()
{
  if (!checkAuth())
    return;
  if (!sameOrigin())
  {
    webCfgServer.send(403, "text/plain", "Refused: the form was not sent from this miner's own settings page.");
    return;
  }

  // The form goes into a copy. Most of it is then applied live, each part by
  // the task that reads it; only invert/flip still need a restart (they are
  // set when the display starts).
  const TSettings before = currentSettings();
  TSettings next = before;

  // New page password: checked first, so a typo saves nothing at all.
  const String webPass = webCfgServer.arg("webpass");
  if (!webPass.isEmpty() || !webCfgServer.arg("webpass2").isEmpty())
  {
    const char *problem = webPass != webCfgServer.arg("webpass2") ? "The two new passwords are not the same."
                          : webPass.length() > WEBCFG_PASS_MAX   ? "The new password is longer than 63 characters."
                                                                  : nullptr;
    if (problem)
    {
      webCfgServer.send(400, "text/html",
                        String("<!DOCTYPE html><html><head><meta charset='utf-8'>"
                               "<meta name='viewport' content='width=device-width, initial-scale=1'></head>"
                               "<body style='font-family:sans-serif'><p>") + problem +
                            " Nothing was saved.</p><p><a href='/settings'>Back to settings</a></p></body></html>");
      return;
    }
    next.WebPassword = webPass;
  }

  if (webCfgServer.hasArg("pool"))
  {
    next.PoolAddress = webCfgServer.arg("pool");
    next.PoolAddress.trim(); // a pasted address often ends with a space or a newline
  }
  if (webCfgServer.hasArg("port"))
    next.PoolPort = constrain(webCfgServer.arg("port").toInt(), 0, 65535); // like bport
  if (webCfgServer.hasArg("poolpass"))
    strlcpy(next.PoolPassword, webCfgServer.arg("poolpass").c_str(), sizeof(next.PoolPassword));
  if (webCfgServer.hasArg("wallet"))
  {
    String wallet = webCfgServer.arg("wallet");
    wallet.trim();
    strlcpy(next.BtcWallet, wallet.c_str(), sizeof(next.BtcWallet));
  }
  if (webCfgServer.hasArg("bpool"))
  {
    next.BackupPoolAddress = webCfgServer.arg("bpool");
    next.BackupPoolAddress.trim();
  }
  if (webCfgServer.hasArg("bport"))
    next.BackupPoolPort = constrain(webCfgServer.arg("bport").toInt(), 0, 65535);
  if (webCfgServer.hasArg("bpoolpass"))
    strlcpy(next.BackupPoolPassword, webCfgServer.arg("bpoolpass").c_str(), sizeof(next.BackupPoolPassword));
  if (webCfgServer.hasArg("bwallet"))
  {
    String w = webCfgServer.arg("bwallet");
    w.trim();
    strlcpy(next.BackupWallet, w.c_str(), sizeof(next.BackupWallet));
  }
  if (webCfgServer.hasArg("failback"))
    next.FailbackMin = constrain(webCfgServer.arg("failback").toInt(), 1, 1440);
  if (webCfgServer.hasArg("sugdiff"))
  {
    const double d = webCfgServer.arg("sugdiff").toDouble();
    if (d >= 0.00001 && d <= 1000000.0)
      next.SuggestDiff = d;
  }
  if (webCfgServer.hasArg("theme"))
    next.WebTheme = constrain(webCfgServer.arg("theme").toInt(), 0, 2);
#ifndef NO_MQTT
  next.MqttEnabled = webCfgServer.hasArg("mqtt");
  if (webCfgServer.hasArg("mqport"))
    next.MqttPort = constrain(webCfgServer.arg("mqport").toInt(), 1, 65535);
  if (webCfgServer.hasArg("mqhost")) // after the port: "host:1884" overrides it
    next.MqttHost = mqttCleanHost(webCfgServer.arg("mqhost").substring(0, 64), next.MqttPort);
  if (webCfgServer.hasArg("mquser"))
    next.MqttUser = webCfgServer.arg("mquser").substring(0, 64);
  if (webCfgServer.hasArg("mqpassclear"))
    next.MqttPass = "";
  else if (webCfgServer.arg("mqpass").length()) // empty: keep the saved one
    next.MqttPass = webCfgServer.arg("mqpass").substring(0, 64);
  if (webCfgServer.hasArg("mqtopic"))
  {
    next.MqttTopic = webCfgServer.arg("mqtopic").substring(0, 64);
    next.MqttTopic.trim();
  }
#endif
  if (webCfgServer.hasArg("tz"))
    next.Timezone = constrain(webCfgServer.arg("tz").toInt(), -12, 14);
  if (webCfgServer.hasArg("currency"))
    next.Currency = currencyFor(webCfgServer.arg("currency")).code;
  next.saveStats = webCfgServer.hasArg("savestats");
#if defined(ESP32_2432S028R) || defined(ESP32_2432S028_2USB) || defined(ES3C35P) || defined(ESP32_4IN_ST7796)
  next.invertColors = webCfgServer.hasArg("invert");
  next.flipDisplay = webCfgServer.hasArg("flip");
  if (webCfgServer.hasArg("brightness"))
    next.Brightness = constrain(webCfgServer.arg("brightness").toInt(), 0, 255);
#endif
#ifdef TDISPLAY_PULSE
  next.flipDisplay = webCfgServer.hasArg("flip");
  if (webCfgServer.hasArg("brightness"))
    next.Brightness = constrain(webCfgServer.arg("brightness").toInt(), 0, 255);
#endif
#if defined(M5STICK_C_PLUS2) && PLUS2_BACKLIGHT_PWM && !defined(TDISPLAY_PULSE)
  if (webCfgServer.hasArg("brightness"))
    next.Brightness = constrain(webCfgServer.arg("brightness").toInt(), 0, 255);
#endif
#ifdef HAS_BACKLIGHT_CONTROL
  if (webCfgServer.hasArg("screenoff"))
    next.ScreenTimeout = constrain(webCfgServer.arg("screenoff").toInt(), 0, 1440);
  next.nightDim = webCfgServer.hasArg("nightdim");
  if (webCfgServer.hasArg("nightbright"))
    next.NightBrightness = constrain(webCfgServer.arg("nightbright").toInt(), 1, 255);
  if (webCfgServer.hasArg("nightfade"))
    next.NightFade = constrain(webCfgServer.arg("nightfade").toInt(), 1, 240);
  // A selected city is "lat,lon"; Custom is empty and the two fields count.
  const String city = webCfgServer.arg("city");
  const int comma = city.indexOf(',');
  const String lat = comma > 0 ? city.substring(0, comma) : webCfgServer.arg("lat");
  const String lon = comma > 0 ? city.substring(comma + 1) : webCfgServer.arg("lon");
  if (comma > 0 || webCfgServer.hasArg("lat"))
    next.Latitude = constrain(lat.toFloat(), -90.0f, 90.0f);
  if (comma > 0 || webCfgServer.hasArg("lon"))
    next.Longitude = constrain(lon.toFloat(), -180.0f, 180.0f);
#endif
#ifdef NO_DISPLAY
  next.statusLed = webCfgServer.hasArg("led");
#endif
#ifdef HAS_RGB_LED
  if (webCfgServer.hasArg("ledmode"))
    next.ledMode = constrain(webCfgServer.arg("ledmode").toInt(), LED_MODE_OFF, LED_MODE_STEADY);
  const String ledColor = webCfgServer.arg("ledcolor"); // "#rrggbb"
  if (ledColor.length() == 7 && ledColor[0] == '#')
    next.ledColor = strtoul(ledColor.c_str() + 1, NULL, 16) & 0xFFFFFF;
  if (webCfgServer.hasArg("ledbright"))
    next.ledBrightness = constrain(webCfgServer.arg("ledbright").toInt(), 1, 255);
  next.ledScreenOff = webCfgServer.hasArg("ledscreen");
#endif

  saveSettingsToFlash(&next);
#if defined(ESP32_2432S028R) || defined(ESP32_2432S028_2USB)
  if (webCfgServer.hasArg("tftaccent"))
    hcukSetTftAccent(constrain(webCfgServer.arg("tftaccent").toInt(), 0, 5));
#endif

  const bool restart = next.flipDisplay != before.flipDisplay;
  if (!restart)
  {
    const bool poolChanged = next.PoolAddress != before.PoolAddress || next.PoolPort != before.PoolPort ||
                             strcmp(next.BtcWallet, before.BtcWallet) != 0 ||
                             strcmp(next.PoolPassword, before.PoolPassword) != 0;
    const bool backupChanged = next.BackupPoolAddress != before.BackupPoolAddress ||
                               next.BackupPoolPort != before.BackupPoolPort ||
                               strcmp(next.BackupPoolPassword, before.BackupPoolPassword) != 0 ||
                               strcmp(next.BackupWallet, before.BackupWallet) != 0 ||
                               next.SuggestDiff != before.SuggestDiff;
    if (poolChanged || backupChanged)
      requestPoolChange(next); // stratum task reconnects if the pool in use changed
    const bool passChanged = next.WebPassword != before.WebPassword;
    Settings.WebPassword = next.WebPassword; // this task is the only reader
    if (next.MqttEnabled != before.MqttEnabled || next.MqttHost != before.MqttHost || next.MqttPort != before.MqttPort ||
        next.MqttUser != before.MqttUser || next.MqttPass != before.MqttPass || next.MqttTopic != before.MqttTopic)
    {
      // read by mqttProcess() on this same task (Arduino loop)
      Settings.MqttEnabled = next.MqttEnabled;
      Settings.MqttHost = next.MqttHost;
      Settings.MqttPort = next.MqttPort;
      Settings.MqttUser = next.MqttUser;
      Settings.MqttPass = next.MqttPass;
      Settings.MqttTopic = next.MqttTopic;
      mqttSettingsChanged();
    }
    if (!next.Currency.equalsIgnoreCase(before.Currency))
      requestCurrencyChange(currencyFor(next.Currency).code); // monitor task
    Settings.Timezone = next.Timezone; // monitor task moves the clock
    Settings.saveStats = next.saveStats;
    Settings.WebTheme = next.WebTheme;
    Settings.FailbackMin = next.FailbackMin; // read by the stratum task (plain int)
#ifdef HAS_BACKLIGHT_CONTROL
    // backlightTick() on the monitor task sets the backlight from these
    // within a second.
    Settings.Brightness = next.Brightness;
    Settings.nightDim = next.nightDim;
    Settings.NightBrightness = next.NightBrightness;
    Settings.NightFade = next.NightFade;
    Settings.Latitude = next.Latitude;
    Settings.Longitude = next.Longitude;
    if (next.ScreenTimeout != before.ScreenTimeout)
    {
      Settings.ScreenTimeout = next.ScreenTimeout;
      wakeScreen(); // back on if it had timed out; the new timeout counts from now
    }
#endif
#ifdef NO_DISPLAY
    Settings.statusLed = next.statusLed;
#endif
#ifdef HAS_RGB_LED
    // rgbLedTick() on the monitor task picks these up on its next pass.
    Settings.ledMode = next.ledMode;
    Settings.ledColor = next.ledColor;
    Settings.ledBrightness = next.ledBrightness;
    Settings.ledScreenOff = next.ledScreenOff;
#endif

    String msg = poolChanged ? F("<p>Saved. Reconnecting to the pool with the new settings...</p>")
                             : F("<p>Saved and applied.</p>");
    if (passChanged)
      msg += F("<p>Password changed: log in again with the new one (user admin).</p>");
    webCfgServer.send(200, "text/html",
                      "<!DOCTYPE html><html><head><meta charset='utf-8'>"
                      "<meta name='viewport' content='width=device-width, initial-scale=1'>"
                      "<meta http-equiv='refresh' content='3;url=/settings'></head>"
                      "<body style='font-family:sans-serif'>" + msg +
                      "<p><a href='/settings'>Back to settings</a></p></body></html>");
    return;
  }

  // The page polls until the device is back up, then returns to the settings
  // page so the browser isn't left sitting on /save.
  webCfgServer.send(200, "text/html",
                     "<!DOCTYPE html><html><head><meta charset='utf-8'>"
                     "<meta name='viewport' content='width=device-width, initial-scale=1'></head>"
                     "<body style='font-family:sans-serif'>"
                     "<p>Saved. Restarting device...</p>"
                     "<p><a href='/settings'>Back to settings</a></p>"
                     "<script>function p(){fetch('/settings',{cache:'no-store'})"
                     ".then(function(r){if(r.ok||r.status==401)location.replace('/settings');else setTimeout(p,1500)})"
                     ".catch(function(){setTimeout(p,1500)})}setTimeout(p,4000);</script>"
                     "</body></html>");

  saveStat(); // stats mined since the last periodic save
  delay(1000);
  ESP.restart();
}

// Miner state as JSON for Home Assistant, scripts and dashboards. No login:
// it is read-only and holds nothing the screen doesn't show, and no wallet
// address or passwords. No CORS header either: Home Assistant and scripts
// don't need one, and with it any web page open on a computer of the network
// could read the SSID, the local IP and the pool.
extern uint32_t templates;
extern uint64_t upTime;
extern volatile uint32_t shares, valids;
extern double best_diff;
extern monitor_data mMonitor;

// The miner's state as /api/status serves it; also the MQTT state message
// (mqttPublisher.cpp). Cheap: cached values only.
void fillMinerStatusJson(JsonDocument &doc)
{
  const MinerStatus m = getMinerStatus();
  doc["version"] = CURRENT_VERSION;
  doc["uptime_s"] = (uint32_t)(esp_timer_get_time() / 1000000ULL); // 64-bit clock: millis() wraps after 49.7 days
  doc["state"] = mMonitor.NerdStatus == NM_hashing ? "mining" : mMonitor.NerdStatus == NM_Connecting ? "connecting" : "starting";
  doc["hashrate_khs"] = round(m.hashrateKHs * 10.0) / 10.0;
  doc["hashrate_avg_khs"] = round(m.avgHashrateKHs * 10.0) / 10.0; // since boot
  doc["core0_sw_khs"] = round(m.core0SwKHs * 10.0) / 10.0;
  doc["core1_hw_khs"] = round(m.core1HwKHs * 10.0) / 10.0;
  doc["hw_sha_mode"] = m.hwShaMode ? m.hwShaMode : "hw";
  doc["total_mhashes"] = (uint32_t)(getTotalHashes() / 1000000); // also kept across restarts when stats are saved
  doc["mining_time_s"] = (uint32_t)upTime;
  doc["templates"] = templates;
  doc["best_diff"] = getBestDiff();
  doc["shares_32bit"] = shares;                    // accepted by the pool
  doc["shares_32bit_rejected"] = shares32Rejected; // refused by the pool
  doc["blocks_found"] = valids;
  doc["shares_accepted"] = m.accepted; // since boot
  doc["shares_rejected"] = m.rejected;
  JsonObject pool = doc.createNestedObject("pool");
  {
    // The stratum task swaps a new pool into Settings under this mutex
    // (takePoolChange); this runs on the other core, so copy it under it too.
    std::lock_guard<std::mutex> lock(g_settingsMutex);
    pool["address"] = activePoolAddress();
    pool["port"] = activePoolPort();
  }
  pool["backup"] = onBackupPool();
  pool["subscribed"] = m.subscribed;
  if (m.authorized >= 0)
    pool["authorized"] = m.authorized == 1; // missing: no answer yet
  pool["difficulty"] = m.poolDifficulty;
  JsonObject wifi = doc.createNestedObject("wifi");
  wifi["ssid"] = WiFi.SSID();
  wifi["rssi"] = WiFi.RSSI();
  wifi["ip"] = WiFi.localIP().toString();
  doc["free_heap"] = ESP.getFreeHeap();
  // hcukOS additions
  doc["hcukos"] = HCUKOS_CYD_VERSION;
  doc["stratum_ua"] = HCUKOS_STRATUM_UA;
  doc["github_repo"] = HCUKOS_GITHUB_REPO;
  doc["lcd_alert_active"] = hcukLcdAlertActive();
  doc["board"] = HCUKOS_BOARD_NAME;
  doc["board_id"] = HCUKOS_BOARD_ID;
  doc["theme"] = Settings.WebTheme;
#ifdef NO_DISPLAY
  doc["headless"] = true;
#else
  doc["headless"] = false;
#endif
  {
    const uint32_t tot = m.accepted + m.rejected;
    doc["reject_pct"] = tot ? round(1000.0 * m.rejected / tot) / 10.0 : 0.0;
  }
  doc["backup_configured"] = false;
  {
    TSettings ps;
    readPoolSettings(ps);
    doc["backup_enabled"] = ps.BackupEnabled;
    doc["backup_configured"] = !ps.BackupPoolAddress.isEmpty() && ps.BackupPoolPort > 0;
    doc["failback_min"] = ps.FailbackMin;
    doc["jff_default"] = hcukIsFactoryDefault(ps.PoolAddress.c_str(), ps.PoolPort, ps.BtcWallet);
    doc["device_name"] = ps.DeviceName;
    {
      char hostBuf[40];
      hcukSanitizeHostname(ps.DeviceName.c_str(), hostBuf, sizeof(hostBuf));
      doc["hostname"] = hostBuf;
    }
    doc["default_password"] = (Settings.WebPassword == DEFAULT_WEBPASSWORD);
    doc["hide_def_pw_banner"] = Settings.hideDefaultPwBanner;
    doc["custom_pool_url"] = Settings.CustomPoolUrl;
    doc["quiet_hours_active"] = hcukQuietHoursActive();
#ifdef NO_DISPLAY
    doc["led_enabled"] = Settings.statusLed;
#elif defined(HAS_RGB_LED)
    doc["led_enabled"] = (Settings.ledMode != LED_MODE_OFF);
#else
    doc["led_enabled"] = true;
#endif
    {
      char wBuf[128];
      activePoolWalletCopy(wBuf, sizeof(wBuf));
      pool["wallet"] = wBuf;
    }
    doc["session_best"] = hcukSessionBest();
    doc["all_time_best"] = hcukAllTimeBest();
    doc["all_time_blocks"] = hcukAllTimeBlocks();
  }
  doc["min_free_heap"] = ESP.getMinFreeHeap();

  // Cached values only: nothing here may start an HTTPS fetch or an NTP
  // request (those run on the monitor task and pause the miner).
  JsonObject clock = doc.createNestedObject("clock");
  int hh, mi, ss, dd, mo, yy;
  if (getLocalClock(hh, mi, ss, dd, mo, yy)) {
    char buf[16];
    clock["synced"] = true;
    snprintf(buf, sizeof(buf), "%02d:%02d:%02d", hh, mi, ss);
    clock["time"] = buf;
    snprintf(buf, sizeof(buf), "%02d/%02d/%04d", dd, mo, yy);
    clock["date"] = buf;
  } else {
    clock["synced"] = false;
  }
  JsonObject btc = doc.createNestedObject("btc");
  btc["price"] = getBTCpriceValue();                         // 0 = not fetched yet
  btc["prefix"] = currencyFor(currencySetting()).prefix;
  btc["block_height"] = getBlockHeightValue();               // 0 = not fetched yet
#if defined(M5STICK_C_PLUS2) && defined(PIN_BATTERY_ADC)
  const int batMv = plus2BatteryCachedMillivolts();
  if (batMv > 0) {
    JsonObject bat = doc.createNestedObject("battery");
    bat["mv"] = batMv;
    bat["percent"] = plus2BatteryPercent(batMv);
  }
#endif
}

static void handleStatus()
{
  noteWebMonitorPoll(); // the live monitor (or a script) is watching
  DynamicJsonDocument doc(3072);
  fillMinerStatusJson(doc);
  String out;
  serializeJson(doc, out);
  webCfgServer.sendHeader("Access-Control-Allow-Origin", "*");
  webCfgServer.sendHeader("Cache-Control", "no-store");
  webCfgServer.send(200, "application/json", out);
}

// --------------------------------------------------------------------------
// Live monitor (webMonitorPage.h) and its hashrate history: one sample every
// 30 s, the last hour, kept here in RAM (240 bytes).
// --------------------------------------------------------------------------
#define HISTORY_LEN 120
#define HISTORY_PERIOD_ms 30000
static uint16_t s_history[HISTORY_LEN]; // KH/s x 10
static uint8_t s_historyCount = 0, s_historyHead = 0;
static uint32_t s_historyLast = 0;

static void historyTick()
{
  if (millis() - s_historyLast < HISTORY_PERIOD_ms)
    return;
  s_historyLast = millis();
  uint32_t v = (uint32_t)(getMinerStatus().hashrateKHs * 10.0f + 0.5f);
  if (v > 65535) v = 65535;
  s_history[s_historyHead] = (uint16_t)v;
  s_historyHead = (s_historyHead + 1) % HISTORY_LEN;
  if (s_historyCount < HISTORY_LEN) s_historyCount++;
}

static void handleHistory()
{
  String out;
  out.reserve(16 + s_historyCount * 7);
  out = F("{\"interval_s\":");
  out += HISTORY_PERIOD_ms / 1000;
  out += F(",\"khs\":[");
  for (uint8_t i = 0; i < s_historyCount; i++) {
    const uint16_t v = s_history[(s_historyHead + HISTORY_LEN - s_historyCount + i) % HISTORY_LEN];
    if (i) out += ',';
    out += v / 10;
    out += '.';
    out += v % 10;
  }
  out += F("]}");
  webCfgServer.sendHeader("Cache-Control", "no-store");
  webCfgServer.send(200, "application/json", out);
}

void setup_webConfig(void)
{
  if (webCfgStarted)
    return;

  static const char *kHeaders[] = {"Origin", "Referer"}; // read by sameOrigin()
  webCfgServer.collectHeaders(kHeaders, 2);
  hcukBestSharesInit();
  webCfgServer.on("/save", HTTP_POST, handleSave);
  webCfgServer.on("/api/status", HTTP_GET, handleStatus);
#ifdef TDISPLAY_UI_SCREENSHOT
  // Dev builds: the screens rendered at boot (tDisplayPulseDriver.cpp),
  // run-length encoded; tools/tdisplay_shots.py turns them into PNGs.
  webCfgServer.on("/shot", HTTP_GET, []()
  {
    extern bool tDisplayShot(int i, const char **name, const uint8_t **data, size_t *len);
    const char *name;
    const uint8_t *data;
    size_t len;
    if (!tDisplayShot(webCfgServer.arg("i").toInt(), &name, &data, &len))
    {
      webCfgServer.send(404, "text/plain", "no such shot");
      return;
    }
    webCfgServer.sendHeader("X-Shot-Name", name);
    webCfgServer.send_P(200, "application/octet-stream", (PGM_P)data, len);
  });
#endif
  webCfgServer.on("/api/history", HTTP_GET, handleHistory);
  // Browsers ask for it on every visit; without this it fell to onNotFound,
  // which redirected to "/" and sent the whole 11 KB page again.
  hcukRegisterRoutes(webCfgServer);
  webCfgServer.on("/favicon.ico", HTTP_GET, []() { webCfgServer.send(204); });
  webCfgServer.onNotFound([]()
  {
    webCfgServer.sendHeader("Location", "/");
    webCfgServer.send(302, "text/plain", "");
  });
  webCfgServer.begin();
  webCfgStarted = true;

  Serial.print("[WEBCFG] Monitor at http://");
  Serial.print(WiFi.localIP());
  Serial.println("/  (settings: /settings)");
}

void webConfigProcess(void)
{
  historyTick(); // also before the server is up, so the graph has the full hour
  hcukBestSharesTick();
  if (webCfgStarted)
    webCfgServer.handleClient();
}
