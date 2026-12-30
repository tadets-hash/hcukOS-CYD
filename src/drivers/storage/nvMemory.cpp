#include "nvMemory.h"

#ifdef NVMEM_SPIFFS

#include <SPIFFS.h>
#include <FS.h>
#include <ArduinoJson.h>

#include "../devices/device.h"
#include "storage.h"

nvMemory::nvMemory() : Initialized_(false){};

// Written first, then renamed over JSON_CONFIG_FILE once complete: opening the
// config itself with "w" emptied it at once, so a power cut during a save left
// no settings at all (the miner came back in its setup portal, then mined to
// the default address).
#define JSON_CONFIG_TMP JSON_CONFIG_FILE ".tmp"

// The config as JSON on the serial log, without the passwords in it.
// CYD-08: Avoid allocating a second ~4.5 KB DynamicJsonDocument just for serial logging.
static void printConfig(const JsonDocument &json)
{
    Serial.printf("SPIFS: Config loaded (%u bytes JSON)\n", (unsigned)json.memoryUsage());
}

nvMemory::~nvMemory()
{
    if (Initialized_)
        SPIFFS.end();
};

/// @brief Save settings to config file on SPIFFS
/// @param TSettings* Settings to be saved.
/// @return true on success
bool nvMemory::saveConfig(TSettings* Settings)
{
    if (init())
    {
        // Save Config in JSON format
        Serial.println(F("SPIFS: Saving configuration."));

        // Create a JSON document (on the heap: it has outgrown a small stack)
        DynamicJsonDocument json(4096); // room for the MQTT fields too
        json[JSON_SPIFFS_KEY_POOLURL] = Settings->PoolAddress;
        json[JSON_SPIFFS_KEY_POOLPORT] = Settings->PoolPort;
        json[JSON_SPIFFS_KEY_POOLPASS] = Settings->PoolPassword;
        json[JSON_SPIFFS_KEY_WALLETID] = Settings->BtcWallet;
        json[JSON_SPIFFS_KEY_BACKUPPOOLURL] = Settings->BackupPoolAddress;
        json[JSON_SPIFFS_KEY_BACKUPPOOLPORT] = Settings->BackupPoolPort;
        json[JSON_SPIFFS_KEY_BACKUPPOOLPASS] = Settings->BackupPoolPassword;
        json[JSON_SPIFFS_KEY_BACKUPWALLET] = Settings->BackupWallet;
        json[JSON_SPIFFS_KEY_SUGGESTDIFF] = Settings->SuggestDiff;
        json[JSON_SPIFFS_KEY_WEBTHEME] = Settings->WebTheme;
        json[JSON_SPIFFS_KEY_FAILBACKMIN] = Settings->FailbackMin;
        json[JSON_SPIFFS_KEY_BACKUPENABLED] = Settings->BackupEnabled;
        json[JSON_SPIFFS_KEY_DEVICENAME] = Settings->DeviceName;
        json[JSON_SPIFFS_KEY_CUSTOMPOOLURL] = Settings->CustomPoolUrl;
        json[JSON_SPIFFS_KEY_HIDEDEFPWBANNER] = Settings->hideDefaultPwBanner;
        json[JSON_SPIFFS_KEY_QUIETHOURS] = Settings->quietHours;
        json[JSON_SPIFFS_KEY_QUIETSTART] = Settings->QuietStartMin;
        json[JSON_SPIFFS_KEY_QUIETEND] = Settings->QuietEndMin;
        json[JSON_SPIFFS_KEY_QUIETMODE] = Settings->QuietMode;
        json[JSON_SPIFFS_KEY_QUIETBRIGHTNESS] = Settings->QuietBrightness;
        json[JSON_SPIFFS_KEY_LCDALERT] = Settings->lcdAlertEnabled;
        json[JSON_SPIFFS_KEY_TFTREFRESHSEC] = Settings->TftRefreshSec;
        json[JSON_SPIFFS_KEY_LOWOVERHEAD] = Settings->lowOverheadMining;
        json[JSON_SPIFFS_KEY_WEBPASSWORD] = Settings->WebPassword;
        json[JSON_SPIFFS_KEY_MQTTENABLED] = Settings->MqttEnabled;
        json[JSON_SPIFFS_KEY_MQTTHOST] = Settings->MqttHost;
        json[JSON_SPIFFS_KEY_MQTTPORT] = Settings->MqttPort;
        json[JSON_SPIFFS_KEY_MQTTUSER] = Settings->MqttUser;
        json[JSON_SPIFFS_KEY_MQTTPASS] = Settings->MqttPass;
        json[JSON_SPIFFS_KEY_MQTTTOPIC] = Settings->MqttTopic;
        json[JSON_SPIFFS_KEY_TIMEZONE] = Settings->Timezone;
        json[JSON_SPIFFS_KEY_STATS2NV] = Settings->saveStats;
        json[JSON_SPIFFS_KEY_INVCOLOR] = Settings->invertColors;
        json[JSON_SPIFFS_KEY_BRIGHTNESS] = Settings->Brightness;
        json[JSON_SPIFFS_KEY_FLIPDISPLAY] = Settings->flipDisplay;
        json[JSON_SPIFFS_KEY_CURRENCY] = Settings->Currency;
        json[JSON_SPIFFS_KEY_SCREENTIMEOUT] = Settings->ScreenTimeout;
        json[JSON_SPIFFS_KEY_NIGHTDIM] = Settings->nightDim;
        json[JSON_SPIFFS_KEY_NIGHTBRIGHTNESS] = Settings->NightBrightness;
        json[JSON_SPIFFS_KEY_NIGHTFADE] = Settings->NightFade;
        json[JSON_SPIFFS_KEY_LATITUDE] = Settings->Latitude;
        json[JSON_SPIFFS_KEY_LONGITUDE] = Settings->Longitude;
#ifdef NO_DISPLAY
        json[JSON_SPIFFS_KEY_STATUSLED] = Settings->statusLed;
#endif
#ifdef HAS_RGB_LED
        json[JSON_SPIFFS_KEY_LEDMODE] = Settings->ledMode;
        json[JSON_SPIFFS_KEY_LEDCOLOR] = Settings->ledColor;
        json[JSON_SPIFFS_KEY_LEDBRIGHTNESS] = Settings->ledBrightness;
        json[JSON_SPIFFS_KEY_LEDSCREENOFF] = Settings->ledScreenOff;
        json[JSON_SPIFFS_KEY_LEDSCREENDIM] = Settings->ledScreenDim;
#endif

        printConfig(json);

        // Into the temporary file first
        File configFile = SPIFFS.open(JSON_CONFIG_TMP, "w");
        if (!configFile)
        {
            // Error, file did not open
            Serial.println("SPIFS: Failed to open config file for writing");
            return false;
        }
        const size_t expected = measureJson(json);
        const size_t written = serializeJson(json, configFile);
        configFile.close();
        if (written == 0 || written != expected)
        {
            // Error writing file (full?): the saved config stays as it was
            Serial.printf("SPIFS: Failed to write to file (%u of %u bytes)\n", (unsigned)written, (unsigned)expected);
            SPIFFS.remove(JSON_CONFIG_TMP);
            return false;
        }
        // ...then in place of the old one. SPIFFS can't rename over an
        // existing file; a power cut between the two steps leaves only the
        // complete temporary file, which loadConfig() picks up.
        if (SPIFFS.exists(JSON_CONFIG_FILE) && !SPIFFS.remove(JSON_CONFIG_FILE))
        {
            Serial.println("SPIFS: Failed to replace the config file");
            return false;
        }
        if (!SPIFFS.rename(JSON_CONFIG_TMP, JSON_CONFIG_FILE))
        {
            Serial.println("SPIFS: Failed to rename the new config file");
            return false;
        }
        return true;
    };
    return false;
}

/// @brief Load settings from config file located in SPIFFS.
/// @param TSettings* Struct to update with new settings.
/// @return true on success
bool nvMemory::loadConfig(TSettings* Settings)
{
    // Uncomment if we need to format filesystem
    // SPIFFS.format();

    // Load existing configuration file
    // Read configuration from FS json

    if (init())
    {
        if (!SPIFFS.exists(JSON_CONFIG_FILE) && SPIFFS.exists(JSON_CONFIG_TMP))
        {
            // Power cut between the two steps of saveConfig(): the temporary
            // file is complete (it is only renamed after a full write)
            Serial.println("SPIFS: Restoring the config saved just before a power cut");
            SPIFFS.rename(JSON_CONFIG_TMP, JSON_CONFIG_FILE);
        }
        if (SPIFFS.exists(JSON_CONFIG_FILE))
        {
            // The file exists, reading and loading
            File configFile = SPIFFS.open(JSON_CONFIG_FILE, "r");
            if (configFile)
            {
                Serial.println("SPIFS: Loading config file");
                DynamicJsonDocument json(4096); // room for MQTT + hcukOS beta.3 fields
                DeserializationError error = deserializeJson(json, configFile);
                configFile.close();
                printConfig(json);
                if (!error)
                {
                    Settings->PoolAddress = json[JSON_SPIFFS_KEY_POOLURL] | Settings->PoolAddress;
                    // bounded copies, and none at all when the key is missing (the stock
                    // strcpy then copied the field onto itself)
                    if (const char *v = json[JSON_SPIFFS_KEY_POOLPASS].as<const char *>())
                        strlcpy(Settings->PoolPassword, v, sizeof(Settings->PoolPassword));
                    if (const char *v = json[JSON_SPIFFS_KEY_WALLETID].as<const char *>())
                        strlcpy(Settings->BtcWallet, v, sizeof(Settings->BtcWallet));
                    if (json.containsKey(JSON_SPIFFS_KEY_POOLPORT))
                        Settings->PoolPort = json[JSON_SPIFFS_KEY_POOLPORT].as<int>();
                    Settings->BackupPoolAddress = json[JSON_SPIFFS_KEY_BACKUPPOOLURL] | Settings->BackupPoolAddress;
                    Settings->BackupPoolPort = json[JSON_SPIFFS_KEY_BACKUPPOOLPORT] | Settings->BackupPoolPort;
                    strlcpy(Settings->BackupPoolPassword, json[JSON_SPIFFS_KEY_BACKUPPOOLPASS] | Settings->BackupPoolPassword, sizeof(Settings->BackupPoolPassword));
                    if (const char *v = json[JSON_SPIFFS_KEY_BACKUPWALLET].as<const char *>())
                        strlcpy(Settings->BackupWallet, v, sizeof(Settings->BackupWallet));
                    if (json.containsKey(JSON_SPIFFS_KEY_SUGGESTDIFF)) {
                        double d = json[JSON_SPIFFS_KEY_SUGGESTDIFF].as<double>();
                        Settings->SuggestDiff = (d >= 0.00001 && d <= 1000000.0) ? d : DEFAULT_SUGGESTDIFF;
                    }
                    Settings->WebTheme = constrain(json[JSON_SPIFFS_KEY_WEBTHEME] | DEFAULT_WEBTHEME, 0, 2);
                    Settings->FailbackMin = constrain(json[JSON_SPIFFS_KEY_FAILBACKMIN] | DEFAULT_FAILBACKMIN, 1, 1440);
                    Settings->BackupEnabled = json.containsKey(JSON_SPIFFS_KEY_BACKUPENABLED) ? json[JSON_SPIFFS_KEY_BACKUPENABLED].as<bool>() : DEFAULT_BACKUPENABLED;
                    Settings->DeviceName = json[JSON_SPIFFS_KEY_DEVICENAME] | Settings->DeviceName;
                    Settings->CustomPoolUrl = json[JSON_SPIFFS_KEY_CUSTOMPOOLURL] | Settings->CustomPoolUrl;
                    Settings->hideDefaultPwBanner = json[JSON_SPIFFS_KEY_HIDEDEFPWBANNER] | DEFAULT_HIDEDEFPWBANNER;
                    Settings->quietHours = json[JSON_SPIFFS_KEY_QUIETHOURS] | DEFAULT_QUIETHOURS;
                    Settings->QuietStartMin = constrain(json[JSON_SPIFFS_KEY_QUIETSTART] | DEFAULT_QUIETSTART, 0, 1439);
                    Settings->QuietEndMin = constrain(json[JSON_SPIFFS_KEY_QUIETEND] | DEFAULT_QUIETEND, 0, 1439);
                    Settings->QuietMode = constrain(json[JSON_SPIFFS_KEY_QUIETMODE] | DEFAULT_QUIETMODE, 0, 1);
                    Settings->QuietBrightness = constrain(json[JSON_SPIFFS_KEY_QUIETBRIGHTNESS] | DEFAULT_QUIETBRIGHTNESS, 1, 255);
                    Settings->lcdAlertEnabled = json.containsKey(JSON_SPIFFS_KEY_LCDALERT) ? json[JSON_SPIFFS_KEY_LCDALERT].as<bool>() : DEFAULT_LCDALERT;
                    Settings->TftRefreshSec = constrain(json[JSON_SPIFFS_KEY_TFTREFRESHSEC] | DEFAULT_TFTREFRESHSEC, 1, 5);
                    Settings->lowOverheadMining = json[JSON_SPIFFS_KEY_LOWOVERHEAD] | DEFAULT_LOWOVERHEAD;
                    Settings->WebPassword = json[JSON_SPIFFS_KEY_WEBPASSWORD] | DEFAULT_WEBPASSWORD;
                    if (Settings->WebPassword.isEmpty())
                        Settings->WebPassword = DEFAULT_WEBPASSWORD;
                    Settings->MqttEnabled = json[JSON_SPIFFS_KEY_MQTTENABLED] | Settings->MqttEnabled;
                    Settings->MqttHost = json[JSON_SPIFFS_KEY_MQTTHOST] | Settings->MqttHost;
                    Settings->MqttPort = json[JSON_SPIFFS_KEY_MQTTPORT] | Settings->MqttPort;
                    Settings->MqttUser = json[JSON_SPIFFS_KEY_MQTTUSER] | Settings->MqttUser;
                    Settings->MqttPass = json[JSON_SPIFFS_KEY_MQTTPASS] | Settings->MqttPass;
                    Settings->MqttTopic = json[JSON_SPIFFS_KEY_MQTTTOPIC] | Settings->MqttTopic;
                    if (json.containsKey(JSON_SPIFFS_KEY_TIMEZONE))
                        Settings->Timezone = json[JSON_SPIFFS_KEY_TIMEZONE].as<int>();
                    if (json.containsKey(JSON_SPIFFS_KEY_STATS2NV))
                        Settings->saveStats = json[JSON_SPIFFS_KEY_STATS2NV].as<bool>();
                    if (json.containsKey(JSON_SPIFFS_KEY_INVCOLOR)) {
                        Settings->invertColors = json[JSON_SPIFFS_KEY_INVCOLOR].as<bool>();
                    } else {
                        Settings->invertColors = false;
                    }
                    if (json.containsKey(JSON_SPIFFS_KEY_BRIGHTNESS)) {
                        Settings->Brightness = json[JSON_SPIFFS_KEY_BRIGHTNESS].as<int>();
                    } else {
                        Settings->Brightness = 250;
                    }
                    Settings->flipDisplay = json[JSON_SPIFFS_KEY_FLIPDISPLAY] | false;
                    Settings->Currency = json[JSON_SPIFFS_KEY_CURRENCY] | DEFAULT_CURRENCY;
                    Settings->ScreenTimeout = json[JSON_SPIFFS_KEY_SCREENTIMEOUT] | DEFAULT_SCREENTIMEOUT;
                    Settings->nightDim = json[JSON_SPIFFS_KEY_NIGHTDIM] | DEFAULT_NIGHTDIM;
                    Settings->NightBrightness = json[JSON_SPIFFS_KEY_NIGHTBRIGHTNESS] | DEFAULT_NIGHTBRIGHTNESS;
                    Settings->NightFade = json[JSON_SPIFFS_KEY_NIGHTFADE] | DEFAULT_NIGHTFADE;
                    Settings->Latitude = json[JSON_SPIFFS_KEY_LATITUDE] | 0.0f;
                    Settings->Longitude = json[JSON_SPIFFS_KEY_LONGITUDE] | 0.0f;
#ifdef NO_DISPLAY
                    Settings->statusLed = json[JSON_SPIFFS_KEY_STATUSLED] | DEFAULT_STATUSLED;
#endif
#ifdef HAS_RGB_LED
                    Settings->ledMode = json[JSON_SPIFFS_KEY_LEDMODE] | DEFAULT_LEDMODE;
                    Settings->ledColor = json[JSON_SPIFFS_KEY_LEDCOLOR] | (uint32_t)DEFAULT_LEDCOLOR;
                    Settings->ledBrightness = json[JSON_SPIFFS_KEY_LEDBRIGHTNESS] | DEFAULT_LEDBRIGHTNESS;
                    Settings->ledScreenOff = json[JSON_SPIFFS_KEY_LEDSCREENOFF] | DEFAULT_LEDSCREENOFF;
                    Settings->ledScreenDim = json[JSON_SPIFFS_KEY_LEDSCREENDIM] | DEFAULT_LEDSCREENDIM;
#endif
                    return true;
                }
                else
                {
                    // Error loading JSON data
                    Serial.println("SPIFS: Error parsing config file!");
                }
            }
            else
            {
                Serial.println("SPIFS: Error opening config file!");
            }
        }
        else
        {
            Serial.println("SPIFS: No config file available!");
        }
    }
    return false;
}

/// @brief Delete config file from SPIFFS
/// @return true on successs
bool nvMemory::deleteConfig()
{
    Serial.println("SPIFS: Erasing config file..");
    SPIFFS.remove(JSON_CONFIG_TMP);
    return SPIFFS.remove(JSON_CONFIG_FILE); //Borramos fichero
}

/// @brief Prepare and mount SPIFFS
/// @return true on success
bool nvMemory::init()
{
    if (!Initialized_)
    {
        Serial.println("SPIFS: Mounting File System...");
        // May need to make it begin(true) first time you are using SPIFFS
        Initialized_ = SPIFFS.begin(false) || SPIFFS.begin(true);
        Initialized_ ? Serial.println("SPIFS: Mounted") : Serial.println("SPIFS: Mounting failed.");
    }
    else
    {
        Serial.println("SPIFS: Already Mounted");
    }
    return Initialized_;
};

#else

nvMemory::nvMemory() {}
nvMemory::~nvMemory() {}
bool nvMemory::saveConfig(TSettings* Settings) { return false; }
bool nvMemory::loadConfig(TSettings* Settings) { return false; }
bool nvMemory::deleteConfig() { return false; }
bool nvMemory::init() { return false; }


#endif //NVMEM_TYPE