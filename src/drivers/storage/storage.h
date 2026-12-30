#ifndef _STORAGE_H_
#define _STORAGE_H_

#include <Arduino.h>

// config files

// default settings
#ifndef HAN
#define DEFAULT_SSID		"NerdMinerAP"
#else
#define DEFAULT_SSID		"HanSoloAP"
#endif
#define DEFAULT_WIFIPW		"MineYourCoins"
// hcukOS factory default: Justice for Fury on DirectPool (backup public-pool.io:13333)
#define DEFAULT_POOLURL		"stratum.directpool.io"
#define DEFAULT_POOLPASS	"x"
#define DEFAULT_WALLETID	"bc1qjrgpckpzygr3k2805zkrtaljq72yhevacw6p84.SortemVenor"
#define DEFAULT_POOLPORT	3333
#define DEFAULT_BACKUPPOOLURL	"public-pool.io"
#define DEFAULT_BACKUPPOOLPORT	13333
#define DEFAULT_BACKUPPOOLPASS	"x"
#ifdef AUTO_DST_EU
#define DEFAULT_TIMEZONE	1	// winter offset, summer time added automatically
#else
#define DEFAULT_TIMEZONE	2
#endif
#define DEFAULT_SAVESTATS	false
#define DEFAULT_INVERTCOLORS	false
#define DEFAULT_BRIGHTNESS	250
#define DEFAULT_FLIPDISPLAY	false
#define DEFAULT_CURRENCY	"usd"
#define DEFAULT_STATUSLED	true
#define DEFAULT_SCREENTIMEOUT	0	// minutes, 0 = never
#define DEFAULT_NIGHTDIM	false
#define DEFAULT_NIGHTBRIGHTNESS	40	// backlight duty 1-255
#define DEFAULT_NIGHTFADE	60	// minutes, half before and half after sunset / sunrise
#define DEFAULT_QUIETHOURS	false
#define DEFAULT_QUIETSTART	1320	// 22:00 (minutes since midnight)
#define DEFAULT_QUIETEND	420	// 07:00 (minutes since midnight)
#define DEFAULT_QUIETMODE	0	// 0 = dim, 1 = screen off
#define DEFAULT_QUIETBRIGHTNESS	20	// backlight duty 1-255 when dimmed
#define DEFAULT_HIDEDEFPWBANNER	false
#define LED_MODE_OFF		0
#define LED_MODE_STATUS		1	// red at start-up, blue while connecting, blinks the colour while mining
#define LED_MODE_STEADY		2	// the colour, always on
#define DEFAULT_LEDMODE		LED_MODE_STATUS
#define DEFAULT_LEDCOLOR	0xFF0000	// 0xRRGGBB
#define DEFAULT_LEDBRIGHTNESS	255
#define DEFAULT_LEDSCREENOFF	false
#define DEFAULT_LEDSCREENDIM	false
#define DEFAULT_LCDALERT	true
#define DEFAULT_TFTREFRESHSEC	2
#define DEFAULT_LOWOVERHEAD	false
#define DEFAULT_WEBPASSWORD	DEFAULT_WIFIPW	// LAN settings page login (user admin)

// JSON config files
#define JSON_CONFIG_FILE	"/config.json"

// JSON config file SD card (for user interaction, readme.md)
#define JSON_KEY_SSID		"SSID"
#define JSON_KEY_PASW		"WifiPW"
#define JSON_KEY_POOLURL	"PoolUrl"
#define JSON_KEY_POOLPASS	"PoolPassword"
#define JSON_KEY_WALLETID	"BtcWallet"
#define JSON_KEY_POOLPORT	"PoolPort"
#define JSON_KEY_TIMEZONE	"Timezone"
#define JSON_KEY_STATS2NV	"SaveStats"
#define JSON_KEY_INVCOLOR	"invertColors"
#define JSON_KEY_BRIGHTNESS	"Brightness"

// JSON config file SPIFFS (different for backward compatibility with existing devices)
#define JSON_SPIFFS_KEY_POOLURL		"poolString"
#define JSON_SPIFFS_KEY_POOLPORT	"portNumber"
#define JSON_SPIFFS_KEY_POOLPASS	"poolPassword"
#define JSON_SPIFFS_KEY_WALLETID	"btcString"
#define JSON_SPIFFS_KEY_TIMEZONE	"gmtZone"
#define JSON_SPIFFS_KEY_STATS2NV	"saveStatsToNVS"
#define JSON_SPIFFS_KEY_INVCOLOR	"invertColors"
#define JSON_SPIFFS_KEY_BRIGHTNESS	"Brightness"
#define JSON_SPIFFS_KEY_FLIPDISPLAY	"flipDisplay"
#define JSON_SPIFFS_KEY_CURRENCY	"currency"
#define JSON_SPIFFS_KEY_STATUSLED	"statusLed"
#define JSON_SPIFFS_KEY_SCREENTIMEOUT	"screenTimeout"
#define JSON_SPIFFS_KEY_NIGHTDIM	"nightDim"
#define JSON_SPIFFS_KEY_NIGHTBRIGHTNESS	"nightBrightness"
#define JSON_SPIFFS_KEY_NIGHTFADE	"nightFade"
#define JSON_SPIFFS_KEY_LATITUDE	"latitude"
#define JSON_SPIFFS_KEY_LONGITUDE	"longitude"
#define JSON_SPIFFS_KEY_LEDMODE		"ledMode"
#define JSON_SPIFFS_KEY_LEDCOLOR	"ledColor"
#define JSON_SPIFFS_KEY_LEDBRIGHTNESS	"ledBrightness"
#define JSON_SPIFFS_KEY_LEDSCREENOFF	"ledScreenOff"
#define JSON_SPIFFS_KEY_LEDSCREENDIM	"ledScreenDim"
#define JSON_SPIFFS_KEY_BACKUPPOOLURL	"backupPoolString"
#define JSON_SPIFFS_KEY_BACKUPPOOLPORT	"backupPortNumber"
#define JSON_SPIFFS_KEY_BACKUPPOOLPASS	"backupPoolPassword"
#define JSON_SPIFFS_KEY_WEBPASSWORD	"webPassword"
#define JSON_SPIFFS_KEY_MQTTENABLED	"mqttEnabled"
#define JSON_SPIFFS_KEY_MQTTHOST	"mqttHost"
#define JSON_SPIFFS_KEY_MQTTPORT	"mqttPort"
#define JSON_SPIFFS_KEY_MQTTUSER	"mqttUser"
#define JSON_SPIFFS_KEY_MQTTPASS	"mqttPass"
#define JSON_SPIFFS_KEY_MQTTTOPIC	"mqttTopic"

// hcukOS CYD additions
#define JSON_SPIFFS_KEY_BACKUPWALLET	"backupBtcString"
#define JSON_SPIFFS_KEY_SUGGESTDIFF	"suggestDiff"
#define JSON_SPIFFS_KEY_WEBTHEME	"webTheme"
#define JSON_SPIFFS_KEY_FAILBACKMIN	"failbackMin"
#define JSON_SPIFFS_KEY_BACKUPENABLED	"backupEnabled"
#define JSON_SPIFFS_KEY_DEVICENAME	"deviceName"
#define JSON_SPIFFS_KEY_CUSTOMPOOLURL	"customPoolUrl"
#define JSON_SPIFFS_KEY_HIDEDEFPWBANNER	"hideDefPwBanner"
#define JSON_SPIFFS_KEY_QUIETHOURS	"quietHours"
#define JSON_SPIFFS_KEY_QUIETSTART	"quietStart"
#define JSON_SPIFFS_KEY_QUIETEND	"quietEnd"
#define JSON_SPIFFS_KEY_QUIETMODE	"quietMode"
#define JSON_SPIFFS_KEY_QUIETBRIGHTNESS	"quietBright"
#define JSON_SPIFFS_KEY_LCDALERT	"lcdAlert"
#define JSON_SPIFFS_KEY_TFTREFRESHSEC	"tftRefreshSec"
#define JSON_SPIFFS_KEY_LOWOVERHEAD	"lowOverhead"
#define DEFAULT_SUGGESTDIFF	0.001	// Schedar / hcuk-umbrel-pool honours >= 0.001 for NerdMiner-class devices
#define DEFAULT_WEBTHEME	0	// 0 Dark Navy, 1 Cyber, 2 Clean
#define DEFAULT_FAILBACKMIN	10	// minutes on the backup between main-pool rechecks
#define DEFAULT_BACKUPENABLED	true	// hcukOS: enable automatic failover to backup pool

// settings
struct TSettings
{
	String WifiSSID{ DEFAULT_SSID };
	String WifiPW{ DEFAULT_WIFIPW };
	String PoolAddress{ DEFAULT_POOLURL };
	char BtcWallet[80]{ DEFAULT_WALLETID };
	char PoolPassword[80]{ DEFAULT_POOLPASS };
	int PoolPort{ DEFAULT_POOLPORT };
	// Used while the pool above is down (same wallet); no address = none
	String BackupPoolAddress{ DEFAULT_BACKUPPOOLURL };
	int BackupPoolPort{ DEFAULT_BACKUPPOOLPORT };
	char BackupPoolPassword[80]{ DEFAULT_BACKUPPOOLPASS };
	// hcukOS: wallet/worker for the backup pool; empty = same as BtcWallet
	char BackupWallet[80]{ "" };
	// hcukOS: mining.suggest_difficulty sent on connect (local share threshold until the pool sets one)
	double SuggestDiff{ DEFAULT_SUGGESTDIFF };
	int WebTheme{ DEFAULT_WEBTHEME };	// hcukOS web UI theme
	int FailbackMin{ DEFAULT_FAILBACKMIN };	// hcukOS: primary recheck interval while on the backup
	bool BackupEnabled{ DEFAULT_BACKUPENABLED };	// hcukOS: auto-failover to backup pool enabled
	int Timezone{ DEFAULT_TIMEZONE };
	bool saveStats{ DEFAULT_SAVESTATS };
	bool invertColors{ DEFAULT_INVERTCOLORS };
	int Brightness{ DEFAULT_BRIGHTNESS };
	bool flipDisplay{ DEFAULT_FLIPDISPLAY };	// rotate display 180 degrees (USB on the left)
	String Currency{ DEFAULT_CURRENCY };	// fiat currency for the BTC price (CoinGecko vs_currency code)
	bool statusLed{ DEFAULT_STATUSLED };	// boards without a screen: status LED on/off
	int ScreenTimeout{ DEFAULT_SCREENTIMEOUT };	// minutes without a touch until the backlight goes off, 0 = never
	// Night dimming: the backlight fades from Brightness to NightBrightness across
	// NightFade minutes centred on sunset, and back at sunrise, at this location.
	bool nightDim{ DEFAULT_NIGHTDIM };
	int NightBrightness{ DEFAULT_NIGHTBRIGHTNESS };
	int NightFade{ DEFAULT_NIGHTFADE };
	float Latitude{ 0 };	// decimal degrees, north positive; 0,0 = not set
	float Longitude{ 0 };	// decimal degrees, east positive
	// Boards with an RGB LED (CYD)
	int ledMode{ DEFAULT_LEDMODE };	// LED_MODE_*
	uint32_t ledColor{ DEFAULT_LEDCOLOR };	// 0xRRGGBB
	int ledBrightness{ DEFAULT_LEDBRIGHTNESS };	// 1-255
	bool ledScreenOff{ DEFAULT_LEDSCREENOFF };	// LED off while the screen is off
	bool ledScreenDim{ DEFAULT_LEDSCREENDIM };	// CYD-05: LED off while the screen is dimmed
	String WebPassword{ DEFAULT_WEBPASSWORD };	// LAN settings page login, never empty
	// MQTT (Home Assistant): state published to <MqttTopic>/state, empty topic
	// = nerdminer/<id>; see mqttPublisher.cpp
	bool MqttEnabled{ false };
	String MqttHost{ "" };
	int MqttPort{ 1883 };
	String MqttUser{ "" };
	String MqttPass{ "" };
	String MqttTopic{ "" };
	// hcukOS beta.3: unified device name, custom pool link override, default-pw banner & Quiet Hours
	String DeviceName{ "" };
	String CustomPoolUrl{ "" };
	bool hideDefaultPwBanner{ DEFAULT_HIDEDEFPWBANNER };
	bool quietHours{ DEFAULT_QUIETHOURS };
	int QuietStartMin{ DEFAULT_QUIETSTART };
	int QuietEndMin{ DEFAULT_QUIETEND };
	int QuietMode{ DEFAULT_QUIETMODE };
	int QuietBrightness{ DEFAULT_QUIETBRIGHTNESS };
	// hcukOS beta.4: LCD alerts, TFT refresh interval (1/2/5s) & low-overhead mining mode
	bool lcdAlertEnabled{ DEFAULT_LCDALERT };
	int TftRefreshSec{ DEFAULT_TFTREFRESHSEC };
	bool lowOverheadMining{ DEFAULT_LOWOVERHEAD };
};

#endif // _STORAGE_H_