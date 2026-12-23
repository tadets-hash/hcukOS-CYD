// hcukOS CYD web chrome, settings backup/restore and web OTA.
// Upstream: HenrysCat/NerdMiner-Modded (GPL/MIT lineage of BitMaker-hub/NerdMiner_v2).
// Designed, directed, and hardware-tested by @HashChaserUK · Built with Grok Bot
#include "hcukosCyd.h"
#include <ArduinoJson.h>
#include <Preferences.h>
#include <Update.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include "drivers/storage/storage.h"
#include "drivers/storage/nvMemory.h"
#include "wManager.h"
#include "mining.h"
#include "monitor.h"
#include "mqttPublisher.h"
#include "currency.h"

extern TSettings Settings;
extern nvMemory nvMem;

volatile bool g_hcukAccentDirty = false;

// ------------------------------------------------------------------ chrome --

static const char HCUK_CSS[] PROGMEM =
":root{--bg:#070d1c;--card:#0e1830;--card2:#12203f;--line:#1f3158;--txt:#e8eefc;--mut:#8fa3c8;--acc:#f7931a;--acc2:#ffc857;--ok:#3fd68a;--bad:#ff5d6c}"
"body.t1{--bg:#05060f;--card:#0c0f22;--card2:#131733;--line:#2a2f5c;--txt:#eafcff;--mut:#8d9bd0;--acc:#22e1ff;--acc2:#ff54be;--ok:#3dffb0}"
"body.t2{--bg:#f4f6fb;--card:#ffffff;--card2:#eef2fa;--line:#d3dbea;--txt:#14203a;--mut:#5b6a88;--acc:#d97706;--acc2:#b45309;--ok:#168a4b;--bad:#c62828}"
"*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--txt);font:15px/1.45 system-ui,-apple-system,'Segoe UI',Roboto,sans-serif}"
".wrap{max-width:860px;margin:0 auto;padding:14px 14px 30px}"
"header.hc{display:flex;align-items:center;gap:10px;flex-wrap:wrap;padding:10px 0 14px;border-bottom:1px solid var(--line);margin-bottom:16px}"
".logo{display:inline-flex;align-items:center;justify-content:center;width:36px;height:36px;border-radius:10px;background:linear-gradient(135deg,var(--acc),var(--acc2));color:#0b1020;font-weight:900;font-size:20px}"
"h1{font-size:20px;margin:0;font-weight:800;letter-spacing:.3px}h1 b{color:var(--acc)}"
".badge{font-size:12px;font-weight:700;padding:3px 9px;border-radius:999px;border:1px solid var(--acc);color:var(--acc)}"
".sp{flex:1}nav a{color:var(--txt);text-decoration:none;padding:6px 11px;border-radius:8px;border:1px solid var(--line);background:var(--card);font-size:14px;margin-left:6px}"
"nav a.on{border-color:var(--acc);color:var(--acc)}"
".card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:16px 18px;margin-bottom:14px}"
"h3{margin:18px 0 4px;font-size:15px;color:var(--acc2);text-transform:uppercase;letter-spacing:.8px}h3:first-child{margin-top:0}"
".form label{display:block;margin-top:12px;font-weight:600}"
".form input[type=text],.form input[type=number],.form input[type=password],.form select,.form input[type=file]{width:100%;padding:.5em;margin-top:4px;box-sizing:border-box;background:var(--card2);color:var(--txt);border:1px solid var(--line);border-radius:8px}"
".form input[type=submit],button,.btn{margin-top:14px;padding:.6em 1.2em;border-radius:9px;border:0;background:linear-gradient(135deg,var(--acc),var(--acc2));color:#0b1020;font-weight:800;cursor:pointer;text-decoration:none;display:inline-block}"
".form small,small{display:block;color:var(--mut);font-size:13px;margin-top:4px}"
".note{background:var(--card2);border-left:3px solid var(--acc);padding:8px 10px;border-radius:6px}"
".grid2{display:grid;grid-template-columns:repeat(auto-fit,minmax(260px,1fr));gap:14px}"
"footer.hc{color:var(--mut);font-size:12.5px;text-align:center;margin-top:18px;line-height:1.7}footer.hc b{color:var(--txt)}"
"a{color:var(--acc)}progress{width:100%;height:12px}";

String hcukHeader(const char *page, int theme)
{
  String h;
  h.reserve(900);
  h += "<body class='t";
  h += String(constrain(theme, 0, 2));
  h += "'><div class='wrap'><header class='hc'><span class='logo'>&#8383;</span><h1>hcuk<b>OS</b></h1>";
  h += "<span class='badge'>";
  h += HCUKOS_BOARD_NAME;
  h += "</span><span class='badge'>" HCUKOS_CYD_VERSION "</span><span class='sp'></span><nav>";
  h += String("<a href='/'" ) + (strcmp(page, "dash") == 0 ? " class='on'" : "") + ">Dashboard</a>";
  h += String("<a href='/settings'") + (strcmp(page, "settings") == 0 ? " class='on'" : "") + ">Settings</a></nav></header>";
  // body tag is emitted here; the page opens <body> itself, so strip duplicate: see caller.
  return h;
}

String hcukFooter()
{
  String f;
  f.reserve(700);
  f += F("<footer class='hc'><b>hcukOS " HCUKOS_CYD_VERSION "</b> for " HCUKOS_BOARD_NAME "<br>"
         "Built on <a href='https://github.com/HenrysCat/NerdMiner-Modded'>NerdMiner-Modded</a> by HenrysCat, "
         "based on <a href='https://github.com/BitMaker-hub/NerdMiner_v2'>NerdMiner_v2</a> by BitMaker-hub &mdash; thank you both for the open-source work!<br>"
         HCUKOS_CREDIT "</footer></div></body>");
  return f;
}

static const esp_partition_t *nextOtaSlot()
{
  return esp_ota_get_next_update_partition(NULL);
}

String hcukToolsHtml()
{
  String p;
  p.reserve(2600);
  p += F("<div class='grid2'><main class='card'><h3>Settings backup</h3>"
         "<p><a class='btn' href='/api/backup'>Download settings JSON</a></p>"
         "<small>Includes pool passwords and the page password: keep the file private. Wi-Fi credentials are not included.</small>"
         "<form method='POST' action='/api/restore' enctype='multipart/form-data' class='form'>"
         "<label>Restore from a settings JSON file</label><input type='file' name='cfg' accept='.json,application/json'>"
         "<input type='submit' value='Restore'></form></main>");
  p += F("<main class='card'><h3>Firmware update</h3>");
  const esp_partition_t *slot = nextOtaSlot();
  if (slot)
  {
    p += "<small>Upload the <b>app update</b> .bin for <b>" HCUKOS_BOARD_ID "</b> (not the merged factory image). Spare slot: ";
    p += String((uint32_t)(slot->size / 1024));
    p += F(" KB.</small><form method='POST' action='/update' enctype='multipart/form-data' class='form' id='uf'>"
           "<input type='file' name='firmware' accept='.bin'><input type='submit' value='Upload &amp; flash'></form>"
           "<progress id='up' value='0' max='100' hidden></progress><small id='us'></small>"
           "<script>(function(){var f=document.getElementById('uf');f.onsubmit=function(e){e.preventDefault();var fi=f.firmware.files[0];if(!fi)return;"
           "var x=new XMLHttpRequest(),d=new FormData(),pr=document.getElementById('up'),st=document.getElementById('us');d.append('firmware',fi);pr.hidden=false;"
           "x.upload.onprogress=function(ev){if(ev.lengthComputable){pr.value=Math.round(ev.loaded*100/ev.total);}};"
           "x.onload=function(){st.textContent=x.responseText;if(x.status==200){setTimeout(function(){location.href='/';},8000);}};"
           "x.onerror=function(){st.textContent='Upload failed';};x.open('POST','/update');x.send(d);};})();</script>");
  }
  else
    p += F("<small>Web update is not available: this flash layout has no second app slot. Flash the merged factory image over USB.</small>");
  p += F("</main></div>");
  p += F("<main class='card'><h3>About</h3><p>hcukOS " HCUKOS_CYD_VERSION " brings the hcukOS look, a primary + backup pool with automatic failover and failback, "
         "settings backup/restore and web firmware updates to the ESP32 NerdMiner boards.</p>"
         "<p>With thanks to <b>HenrysCat</b> (NerdMiner-Modded, pipelined hardware SHA-256 mining) and <b>BitMaker-hub</b> (NerdMiner_v2). "
         "Upstream licence and copyright notices are preserved.</p><p>" HCUKOS_CREDIT "</p></main>");
  return p;
}

// -------------------------------------------------------------------- auth --

static bool hcukAuth(WebServer &s)
{
  if (!s.authenticate("admin", Settings.WebPassword.c_str()))
  {
    s.requestAuthentication();
    return false;
  }
  return true;
}

static bool hcukSameOrigin(WebServer &s)
{
  const String self = "http://" + s.hostHeader();
  const String origin = s.header("Origin");
  if (origin.length())
    return origin.equalsIgnoreCase(self);
  const String referer = s.header("Referer");
  if (referer.length())
    return referer.equalsIgnoreCase(self) || referer.startsWith(self + "/");
  return true;
}

static void reply(WebServer &s, int code, const String &msg)
{
  String p = "<!DOCTYPE html><html><head><meta charset='utf-8'><meta name='viewport' content='width=device-width, initial-scale=1'>"
             "<title>hcukOS</title><link rel='stylesheet' href='/hcukos.css'></head>";
  p += hcukHeader("settings", Settings.WebTheme);
  p += "<main class='card'><p>" + msg + "</p><p><a href='/settings'>Back to settings</a></p></main>";
  p += hcukFooter();
  p += "</html>";
  s.send(code, "text/html; charset=utf-8", p);
}

// ---------------------------------------------------------- backup/restore --

static void handleCss(WebServer &s)
{
  s.sendHeader("Cache-Control", "max-age=3600");
  s.send_P(200, "text/css; charset=utf-8", HCUK_CSS);
}

static void handleBackup(WebServer &s)
{
  if (!hcukAuth(s))
    return;
  TSettings c;
  {
    std::lock_guard<std::mutex> lock(g_settingsMutex);
    c = Settings;
  }
  readPoolSettings(c);
  DynamicJsonDocument d(3072);
  d["hcukos_backup"] = HCUKOS_CYD_VERSION;
  d["board"] = HCUKOS_BOARD_ID;
  d[JSON_SPIFFS_KEY_POOLURL] = c.PoolAddress;
  d[JSON_SPIFFS_KEY_POOLPORT] = c.PoolPort;
  d[JSON_SPIFFS_KEY_POOLPASS] = c.PoolPassword;
  d[JSON_SPIFFS_KEY_WALLETID] = c.BtcWallet;
  d[JSON_SPIFFS_KEY_BACKUPPOOLURL] = c.BackupPoolAddress;
  d[JSON_SPIFFS_KEY_BACKUPPOOLPORT] = c.BackupPoolPort;
  d[JSON_SPIFFS_KEY_BACKUPPOOLPASS] = c.BackupPoolPassword;
  d[JSON_SPIFFS_KEY_BACKUPWALLET] = c.BackupWallet;
  d[JSON_SPIFFS_KEY_SUGGESTDIFF] = c.SuggestDiff;
  d[JSON_SPIFFS_KEY_FAILBACKMIN] = c.FailbackMin;
  d[JSON_SPIFFS_KEY_WEBTHEME] = c.WebTheme;
  d[JSON_SPIFFS_KEY_TIMEZONE] = c.Timezone;
  d[JSON_SPIFFS_KEY_STATS2NV] = c.saveStats;
  d[JSON_SPIFFS_KEY_INVCOLOR] = c.invertColors;
  d[JSON_SPIFFS_KEY_BRIGHTNESS] = c.Brightness;
  d[JSON_SPIFFS_KEY_FLIPDISPLAY] = c.flipDisplay;
  d[JSON_SPIFFS_KEY_CURRENCY] = c.Currency;
  d[JSON_SPIFFS_KEY_SCREENTIMEOUT] = c.ScreenTimeout;
  d[JSON_SPIFFS_KEY_NIGHTDIM] = c.nightDim;
  d[JSON_SPIFFS_KEY_NIGHTBRIGHTNESS] = c.NightBrightness;
  d[JSON_SPIFFS_KEY_NIGHTFADE] = c.NightFade;
  d[JSON_SPIFFS_KEY_LATITUDE] = c.Latitude;
  d[JSON_SPIFFS_KEY_LONGITUDE] = c.Longitude;
  d[JSON_SPIFFS_KEY_STATUSLED] = c.statusLed;
  d[JSON_SPIFFS_KEY_LEDMODE] = c.ledMode;
  d[JSON_SPIFFS_KEY_LEDCOLOR] = c.ledColor;
  d[JSON_SPIFFS_KEY_LEDBRIGHTNESS] = c.ledBrightness;
  d[JSON_SPIFFS_KEY_LEDSCREENOFF] = c.ledScreenOff;
  d[JSON_SPIFFS_KEY_WEBPASSWORD] = c.WebPassword;
  d[JSON_SPIFFS_KEY_MQTTENABLED] = c.MqttEnabled;
  d[JSON_SPIFFS_KEY_MQTTHOST] = c.MqttHost;
  d[JSON_SPIFFS_KEY_MQTTPORT] = c.MqttPort;
  d[JSON_SPIFFS_KEY_MQTTUSER] = c.MqttUser;
  d[JSON_SPIFFS_KEY_MQTTPASS] = c.MqttPass;
  d[JSON_SPIFFS_KEY_MQTTTOPIC] = c.MqttTopic;
  String out;
  serializeJsonPretty(d, out);
  s.sendHeader("Content-Disposition", "attachment; filename=\"hcukos-cyd-settings.json\"");
  s.sendHeader("Cache-Control", "no-store");
  s.send(200, "application/json", out);
}

// Upload buffer for the restore file (small JSON, capped).
static String s_restoreBuf;
static bool s_restoreTooBig = false;
#define RESTORE_MAX 6144

// Apply a settings JSON (same keys as the backup / the SPIFFS config).
// Returns empty string on success, otherwise the problem.
static String applyBackupJson(const String &body, bool &restart)
{
  DynamicJsonDocument d(8192);
  if (deserializeJson(d, body) || !d.is<JsonObject>())
    return "That file is not valid settings JSON. Nothing was changed.";
  if (!d.containsKey(JSON_SPIFFS_KEY_POOLURL) && !d.containsKey(JSON_SPIFFS_KEY_BACKUPPOOLURL) && !d.containsKey("hcukos_backup"))
    return "That JSON does not look like an hcukOS / NerdMiner settings backup. Nothing was changed.";
  TSettings next;
  {
    std::lock_guard<std::mutex> lock(g_settingsMutex);
    next = Settings;
  }
  readPoolSettings(next);
  const bool invBefore = next.invertColors, flipBefore = next.flipDisplay;
  if (d.containsKey(JSON_SPIFFS_KEY_POOLURL)) { next.PoolAddress = d[JSON_SPIFFS_KEY_POOLURL].as<String>(); next.PoolAddress.trim(); }
  if (d.containsKey(JSON_SPIFFS_KEY_POOLPORT)) next.PoolPort = constrain(d[JSON_SPIFFS_KEY_POOLPORT].as<int>(), 1, 65535);
  if (const char *v = d[JSON_SPIFFS_KEY_POOLPASS].as<const char *>()) strlcpy(next.PoolPassword, v, sizeof(next.PoolPassword));
  if (const char *v = d[JSON_SPIFFS_KEY_WALLETID].as<const char *>()) strlcpy(next.BtcWallet, v, sizeof(next.BtcWallet));
  if (d.containsKey(JSON_SPIFFS_KEY_BACKUPPOOLURL)) { next.BackupPoolAddress = d[JSON_SPIFFS_KEY_BACKUPPOOLURL].as<String>(); next.BackupPoolAddress.trim(); }
  if (d.containsKey(JSON_SPIFFS_KEY_BACKUPPOOLPORT)) next.BackupPoolPort = constrain(d[JSON_SPIFFS_KEY_BACKUPPOOLPORT].as<int>(), 0, 65535);
  if (const char *v = d[JSON_SPIFFS_KEY_BACKUPPOOLPASS].as<const char *>()) strlcpy(next.BackupPoolPassword, v, sizeof(next.BackupPoolPassword));
  if (const char *v = d[JSON_SPIFFS_KEY_BACKUPWALLET].as<const char *>()) strlcpy(next.BackupWallet, v, sizeof(next.BackupWallet));
  if (d.containsKey(JSON_SPIFFS_KEY_SUGGESTDIFF)) {
    double v = d[JSON_SPIFFS_KEY_SUGGESTDIFF].as<double>();
    if (v >= 0.00001 && v <= 1000000.0) next.SuggestDiff = v;
  }
  if (d.containsKey(JSON_SPIFFS_KEY_FAILBACKMIN)) next.FailbackMin = constrain(d[JSON_SPIFFS_KEY_FAILBACKMIN].as<int>(), 1, 1440);
  if (d.containsKey(JSON_SPIFFS_KEY_WEBTHEME)) next.WebTheme = constrain(d[JSON_SPIFFS_KEY_WEBTHEME].as<int>(), 0, 2);
  if (d.containsKey(JSON_SPIFFS_KEY_TIMEZONE)) next.Timezone = constrain(d[JSON_SPIFFS_KEY_TIMEZONE].as<int>(), -12, 14);
  if (d.containsKey(JSON_SPIFFS_KEY_STATS2NV)) next.saveStats = d[JSON_SPIFFS_KEY_STATS2NV].as<bool>();
  if (d.containsKey(JSON_SPIFFS_KEY_INVCOLOR)) next.invertColors = d[JSON_SPIFFS_KEY_INVCOLOR].as<bool>();
  if (d.containsKey(JSON_SPIFFS_KEY_BRIGHTNESS)) next.Brightness = constrain(d[JSON_SPIFFS_KEY_BRIGHTNESS].as<int>(), 0, 255);
  if (d.containsKey(JSON_SPIFFS_KEY_FLIPDISPLAY)) next.flipDisplay = d[JSON_SPIFFS_KEY_FLIPDISPLAY].as<bool>();
  if (const char *v = d[JSON_SPIFFS_KEY_CURRENCY].as<const char *>()) next.Currency = v;
  if (d.containsKey(JSON_SPIFFS_KEY_SCREENTIMEOUT)) next.ScreenTimeout = constrain(d[JSON_SPIFFS_KEY_SCREENTIMEOUT].as<int>(), 0, 1440);
  if (d.containsKey(JSON_SPIFFS_KEY_NIGHTDIM)) next.nightDim = d[JSON_SPIFFS_KEY_NIGHTDIM].as<bool>();
  if (d.containsKey(JSON_SPIFFS_KEY_NIGHTBRIGHTNESS)) next.NightBrightness = constrain(d[JSON_SPIFFS_KEY_NIGHTBRIGHTNESS].as<int>(), 1, 255);
  if (d.containsKey(JSON_SPIFFS_KEY_NIGHTFADE)) next.NightFade = constrain(d[JSON_SPIFFS_KEY_NIGHTFADE].as<int>(), 1, 240);
  if (d.containsKey(JSON_SPIFFS_KEY_LATITUDE)) next.Latitude = constrain(d[JSON_SPIFFS_KEY_LATITUDE].as<float>(), -90.0f, 90.0f);
  if (d.containsKey(JSON_SPIFFS_KEY_LONGITUDE)) next.Longitude = constrain(d[JSON_SPIFFS_KEY_LONGITUDE].as<float>(), -180.0f, 180.0f);
  if (d.containsKey(JSON_SPIFFS_KEY_STATUSLED)) next.statusLed = d[JSON_SPIFFS_KEY_STATUSLED].as<bool>();
  if (d.containsKey(JSON_SPIFFS_KEY_LEDMODE)) next.ledMode = constrain(d[JSON_SPIFFS_KEY_LEDMODE].as<int>(), LED_MODE_OFF, LED_MODE_STEADY);
  if (d.containsKey(JSON_SPIFFS_KEY_LEDCOLOR)) next.ledColor = d[JSON_SPIFFS_KEY_LEDCOLOR].as<uint32_t>() & 0xFFFFFF;
  if (d.containsKey(JSON_SPIFFS_KEY_LEDBRIGHTNESS)) next.ledBrightness = constrain(d[JSON_SPIFFS_KEY_LEDBRIGHTNESS].as<int>(), 1, 255);
  if (d.containsKey(JSON_SPIFFS_KEY_LEDSCREENOFF)) next.ledScreenOff = d[JSON_SPIFFS_KEY_LEDSCREENOFF].as<bool>();
  if (const char *v = d[JSON_SPIFFS_KEY_WEBPASSWORD].as<const char *>()) {
    if (*v && strlen(v) <= 63) next.WebPassword = v;
  }
  if (d.containsKey(JSON_SPIFFS_KEY_MQTTENABLED)) next.MqttEnabled = d[JSON_SPIFFS_KEY_MQTTENABLED].as<bool>();
  if (const char *v = d[JSON_SPIFFS_KEY_MQTTHOST].as<const char *>()) next.MqttHost = String(v).substring(0, 64);
  if (d.containsKey(JSON_SPIFFS_KEY_MQTTPORT)) next.MqttPort = constrain(d[JSON_SPIFFS_KEY_MQTTPORT].as<int>(), 1, 65535);
  if (const char *v = d[JSON_SPIFFS_KEY_MQTTUSER].as<const char *>()) next.MqttUser = String(v).substring(0, 64);
  if (const char *v = d[JSON_SPIFFS_KEY_MQTTPASS].as<const char *>()) next.MqttPass = String(v).substring(0, 64);
  if (const char *v = d[JSON_SPIFFS_KEY_MQTTTOPIC].as<const char *>()) next.MqttTopic = String(v).substring(0, 64);
  if (next.PoolAddress.isEmpty())
    return "The backup has an empty primary pool URL. Nothing was changed.";
  if (!nvMem.saveConfig(&next))
    return "Could not write the settings to flash. Nothing was changed.";
  restart = next.invertColors != invBefore || next.flipDisplay != flipBefore;
  if (!restart)
  {
    // Live apply: pool fields go through the stratum task; the rest is copied
    // here (same task rules as the settings form).
    requestPoolChange(next);
    mqttSettingsChanged();
    // currencyFor() returns a static table entry (requestCurrencyChange keeps the pointer).
    requestCurrencyChange(currencyFor(next.Currency).code);
    std::lock_guard<std::mutex> lock(g_settingsMutex);
    Settings.WebPassword = next.WebPassword;
    Settings.WebTheme = next.WebTheme;
    Settings.Timezone = next.Timezone;
    Settings.saveStats = next.saveStats;
    Settings.Brightness = next.Brightness;
    Settings.ScreenTimeout = next.ScreenTimeout;
    Settings.nightDim = next.nightDim;
    Settings.NightBrightness = next.NightBrightness;
    Settings.NightFade = next.NightFade;
    Settings.Latitude = next.Latitude;
    Settings.Longitude = next.Longitude;
    Settings.statusLed = next.statusLed;
    Settings.ledMode = next.ledMode;
    Settings.ledColor = next.ledColor;
    Settings.ledBrightness = next.ledBrightness;
    Settings.ledScreenOff = next.ledScreenOff;
    Settings.FailbackMin = next.FailbackMin;
    Settings.MqttEnabled = next.MqttEnabled;
    Settings.MqttHost = next.MqttHost;
    Settings.MqttPort = next.MqttPort;
    Settings.MqttUser = next.MqttUser;
    Settings.MqttPass = next.MqttPass;
    Settings.MqttTopic = next.MqttTopic;
  }
  return "";
}

static void handleRestoreDone(WebServer &s)
{
  if (!hcukAuth(s))
    return;
  if (!hcukSameOrigin(s))
  {
    reply(s, 403, "Refused: the file was not sent from this miner's own settings page.");
    return;
  }
  if (s_restoreTooBig)
  {
    reply(s, 400, "That file is too large to be a settings backup. Nothing was changed.");
    return;
  }
  bool restart = false;
  const String err = applyBackupJson(s_restoreBuf, restart);
  s_restoreBuf = String();
  if (err.length())
  {
    reply(s, 400, err);
    return;
  }
  if (restart)
  {
    reply(s, 200, "Settings restored. Restarting to apply the display change&hellip;");
    delay(800);
    ESP.restart();
  }
  reply(s, 200, "Settings restored and applied. If the page password changed, log in again with the restored one.");
}

static void handleRestoreUpload(WebServer &s)
{
  HTTPUpload &u = s.upload();
  if (u.status == UPLOAD_FILE_START)
  {
    s_restoreBuf = String();
    s_restoreTooBig = false;
  }
  else if (u.status == UPLOAD_FILE_WRITE)
  {
    if (s_restoreBuf.length() + u.currentSize > RESTORE_MAX)
      s_restoreTooBig = true;
    else if (!s_restoreTooBig)
      s_restoreBuf.concat((const char *)u.buf, u.currentSize);
  }
}

// --------------------------------------------------------------------- OTA --

static bool s_otaOk = false;
static String s_otaErr;
static bool s_otaAuthed = false;

static void handleUpdateDone(WebServer &s)
{
  if (!s_otaAuthed)
  {
    s.requestAuthentication();
    return;
  }
  if (s_otaOk && !Update.hasError())
  {
    s.send(200, "text/plain", "Firmware updated. Restarting...");
    delay(800);
    ESP.restart();
  }
  s.send(400, "text/plain", s_otaErr.length() ? s_otaErr : String("Update failed: ") + Update.errorString());
}

static void handleUpdateUpload(WebServer &s)
{
  HTTPUpload &u = s.upload();
  if (u.status == UPLOAD_FILE_START)
  {
    s_otaOk = false;
    s_otaErr = "";
    s_otaAuthed = s.authenticate("admin", Settings.WebPassword.c_str());
    if (!s_otaAuthed)
      return;
    if (!hcukSameOrigin(s))
    {
      s_otaErr = "Refused: upload not started from this miner's own settings page.";
      return;
    }
    const esp_partition_t *slot = nextOtaSlot();
    if (!slot)
    {
      s_otaErr = "No second app slot on this flash layout.";
      return;
    }
    Serial.printf("[HCUKOS] OTA start: %s\n", u.filename.c_str());
    if (!Update.begin(slot->size, U_FLASH))
      s_otaErr = String("Cannot start update: ") + Update.errorString();
  }
  else if (u.status == UPLOAD_FILE_WRITE)
  {
    if (!s_otaAuthed || s_otaErr.length())
      return;
    if (Update.progress() == 0 && u.currentSize > 0)
    {
      // ESP image header: magic 0xE9, chip_id at byte 12 (0 = ESP32).
      if (u.buf[0] != 0xE9)
      {
        s_otaErr = "Not an ESP firmware image (bad magic). Use the app update .bin.";
        Update.abort();
        return;
      }
      if (u.currentSize > 14 && (u.buf[12] != 0x00 || u.buf[13] != 0x00))
      {
        s_otaErr = "This image is not built for the ESP32.";
        Update.abort();
        return;
      }
      // A merged factory image carries the bootloader at 0x1000 (0xE9 there too) and
      // would not boot if written as an app: the app image starts with the segment table.
    }
    if (Update.write(u.buf, u.currentSize) != u.currentSize)
      s_otaErr = String("Write failed: ") + Update.errorString();
  }
  else if (u.status == UPLOAD_FILE_END)
  {
    if (!s_otaAuthed || s_otaErr.length())
      return;
    s_otaOk = Update.end(true);
    if (!s_otaOk)
      s_otaErr = String("Update failed: ") + Update.errorString();
    Serial.printf("[HCUKOS] OTA end: %s (%u bytes)\n", s_otaOk ? "ok" : "failed", (unsigned)u.totalSize);
  }
  else if (u.status == UPLOAD_FILE_ABORTED)
  {
    Update.abort();
    s_otaErr = "Upload aborted.";
  }
}

void hcukRegisterRoutes(WebServer &server)
{
  server.on("/hcukos.css", HTTP_GET, [&server]() { handleCss(server); });
  server.on("/api/backup", HTTP_GET, [&server]() { handleBackup(server); });
  server.on("/api/restore", HTTP_POST, [&server]() { handleRestoreDone(server); }, [&server]() { handleRestoreUpload(server); });
  server.on("/update", HTTP_POST, [&server]() { handleUpdateDone(server); }, [&server]() { handleUpdateUpload(server); });
}

// ------------------------------------------------------------- TFT accent --

int hcukTftAccent()
{
#if defined(ESP32_2432S028R) || defined(ESP32_2432S028_2USB)
  Preferences p;
  if (!p.begin("cyd_ui", true))
    return 0;
  int a = p.getUChar("accent", 0) % 6;
  p.end();
  return a;
#else
  return 0;
#endif
}

void hcukSetTftAccent(int idx)
{
#if defined(ESP32_2432S028R) || defined(ESP32_2432S028_2USB)
  Preferences p;
  if (p.begin("cyd_ui", false))
  {
    p.putUChar("accent", (uint8_t)(idx % 6));
    p.end();
    g_hcukAccentDirty = true;
  }
#else
  (void)idx;
#endif
}
