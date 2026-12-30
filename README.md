# hcukOS CYD / ESP32

**An hcukOS build of NerdMiner for the 2-USB CYD, classic ESP32, and ESP32-S3, by [HashChaserUK](https://x.com/HashChaserUK).**

hcukOS brings a consistent web interface and mining features to the NerdMiner firmware. It is based on [HenrysCat/NerdMiner-Modded](https://github.com/HenrysCat/NerdMiner-Modded), which is itself based on [BitMaker-hub/NerdMiner_v2](https://github.com/BitMaker-hub/NerdMiner_v2). Please report hcukOS issues [here](https://github.com/tadets-hash/hcukOS-CYD/issues), not to the upstream authors.

> [!WARNING]
> This is beta firmware, released as a pre-release.

## Current release: v0.1.0-beta.4

Download [hcukOS CYD / ESP32 v0.1.0-beta.4 (pre-release)](https://github.com/tadets-hash/hcukOS-CYD/releases/tag/v0.1.0-beta.4) or get [the complete zip bundle](https://github.com/tadets-hash/hcukOS-CYD/releases/download/v0.1.0-beta.4/hcukos-cyd-v0.1.0-beta.4.zip).

- Matching Tabit-style hcukOS banner and colours on the web interface and the CYD screen.
- 15 Best Shares windows, including All-Time Best, and a log of the top 25 shares.
- Swarm auto-discovery with Cards and List views.
- Optional LED-off behaviour when the screen is dimmed, and screen alerts for a new best share or a possible block.
- Memory and hashrate optimisations, a new ESP32-S3 headless build, and a corrected GitHub update checker.

![hcukOS CYD dashboard with demonstration data](docs/screenshots/v0.1.0-beta.4/01-dashboard.png)

## Downloads

| Board | PlatformIO environment | Web OTA update | USB factory image |
| --- | --- | --- | --- |
| CYD 2-USB (2.8-inch) | `ESP32_2432S028_2USB` | [hcukos-cyd-2usb-v0.1.0-beta.4-app-update.bin](https://github.com/tadets-hash/hcukOS-CYD/releases/download/v0.1.0-beta.4/hcukos-cyd-2usb-v0.1.0-beta.4-app-update.bin) | [hcukos-cyd-2usb-v0.1.0-beta.4-factory.bin](https://github.com/tadets-hash/hcukOS-CYD/releases/download/v0.1.0-beta.4/hcukos-cyd-2usb-v0.1.0-beta.4-factory.bin) |
| Classic ESP32 headless | `ESP32-WROOM-Headless` | [hcukos-esp32-headless-v0.1.0-beta.4-app-update.bin](https://github.com/tadets-hash/hcukOS-CYD/releases/download/v0.1.0-beta.4/hcukos-esp32-headless-v0.1.0-beta.4-app-update.bin) | [hcukos-esp32-headless-v0.1.0-beta.4-factory.bin](https://github.com/tadets-hash/hcukOS-CYD/releases/download/v0.1.0-beta.4/hcukos-esp32-headless-v0.1.0-beta.4-factory.bin) |
| ESP32-S3 headless | `ESP32-S3-Headless` | [hcukos-esp32-s3-headless-v0.1.0-beta.4-app-update.bin](https://github.com/tadets-hash/hcukOS-CYD/releases/download/v0.1.0-beta.4/hcukos-esp32-s3-headless-v0.1.0-beta.4-app-update.bin) | [hcukos-esp32-s3-headless-v0.1.0-beta.4-factory.bin](https://github.com/tadets-hash/hcukOS-CYD/releases/download/v0.1.0-beta.4/hcukos-esp32-s3-headless-v0.1.0-beta.4-factory.bin) |

## Installation

Back up your settings before flashing. Use the file built for your board. The CYD build is for the **2.8-inch, 2-USB CYD**; it is not intended for the 1-USB CYD.

### CYD 2-USB: update over the air from beta.3

**Your settings are kept**, including Wi-Fi, pools, and Best Shares history. Existing Best Shares migrate automatically.

1. Download [hcukos-cyd-2usb-v0.1.0-beta.4-app-update.bin](https://github.com/tadets-hash/hcukOS-CYD/releases/download/v0.1.0-beta.4/hcukos-cyd-2usb-v0.1.0-beta.4-app-update.bin).
2. Open the miner's web interface and go to **System > OTA Firmware Update** (shown as **OTA Firmware Update & Power**).
3. Select `hcukos-cyd-2usb-v0.1.0-beta.4-app-update.bin` and click **Upload & Flash**.
4. Wait for the miner to reboot, then refresh the page.

The same OTA steps work from beta.1 and beta.2. Classic ESP32 and ESP32-S3 boards already running an hcukOS build with OTA support can use their own matching `*-app-update.bin` files. **Never upload a `*-factory.bin` file through the web interface.**

### First installation over USB

Each merged factory image contains the bootloader, partition table, and firmware, and is written at **`0x0`**. Back up anything you want to keep before a factory flash.

Install esptool with `pip install esptool`, connect the board with a USB data cable, and replace `<PORT>` with its serial port (for example `/dev/ttyUSB0` or `COM3`).

**CYD 2-USB** — [hcukos-cyd-2usb-v0.1.0-beta.4-factory.bin](https://github.com/tadets-hash/hcukOS-CYD/releases/download/v0.1.0-beta.4/hcukos-cyd-2usb-v0.1.0-beta.4-factory.bin)

```bash
esptool --chip esp32 --port <PORT> --baud 460800 write_flash 0x0 hcukos-cyd-2usb-v0.1.0-beta.4-factory.bin
```

**Classic ESP32 headless** — [hcukos-esp32-headless-v0.1.0-beta.4-factory.bin](https://github.com/tadets-hash/hcukOS-CYD/releases/download/v0.1.0-beta.4/hcukos-esp32-headless-v0.1.0-beta.4-factory.bin)

```bash
esptool --chip esp32 --port <PORT> --baud 460800 write_flash 0x0 hcukos-esp32-headless-v0.1.0-beta.4-factory.bin
```

**ESP32-S3 headless** — [hcukos-esp32-s3-headless-v0.1.0-beta.4-factory.bin](https://github.com/tadets-hash/hcukOS-CYD/releases/download/v0.1.0-beta.4/hcukos-esp32-s3-headless-v0.1.0-beta.4-factory.bin)

```bash
esptool --chip esp32s3 --port <PORT> --baud 460800 write_flash 0x0 hcukos-esp32-s3-headless-v0.1.0-beta.4-factory.bin
```

On newer esptool versions the command may be written as `write-flash`. If your system provides `esptool.py` instead of `esptool`, use that command name.

### First-time setup on headless boards

On first boot with no saved Wi-Fi, the board opens a setup access point:

- **SSID:** `NerdMinerAP`
- **Password:** `MineYourCoins`
- **Address:** `http://192.168.4.1/`

Connect and configure Wi-Fi and your pool. The board then joins your network as `http://hcukos-esp32.local/` (classic ESP32) or `http://hcukos-esp32s3.local/` (ESP32-S3).

The System page and other configuration pages require a web login. The default username is `admin` and the default password is `MineYourCoins`; change it on the System tab.

## Checking for future updates

From v0.1.0-beta.4, open **System > OTA Firmware Update & Power**, tick **Pre-releases** if you want beta versions (it is ticked by default), and click **Check for Updates**. Download the offered app-update file and upload it in the same section. Devices on beta.3 or earlier should install beta.4 manually using the steps above.

## Measured hashrate (v0.1.0-beta.4)

Measured on hardware running v0.1.0-beta.4:

| Board | Measured hashrate | Notes |
| --- | --- | --- |
| CYD 2-USB (2.8-inch) | ~0.99–1.02 MH/s | Classic ESP32 pipelined hardware SHA + Core 0 SW miner |
| Classic ESP32 headless | ~1.00 MH/s | Classic ESP32 pipelined hardware SHA + Core 0 SW miner |
| ESP32-S3 headless | ~355–365 kH/s | Hardware-limited S3 SHA engine and APB bus (comparable to stock NerdMiner ~355 kH/s) |

## Known limitations

- **Stratum V2:** SV2 is not available on the classic ESP32 because there is not enough RAM to run it alongside Wi-Fi, the web interface, and the display. All three builds mine with Stratum V1. The ESP32-S3 has room for a future SV2 port, but this firmware does not yet include an SV2 client.

## Building from source

With [PlatformIO](https://platformio.org/) installed, run one of:

```bash
pio run -e ESP32_2432S028_2USB
pio run -e ESP32-WROOM-Headless
pio run -e ESP32-S3-Headless
```

The original NerdMiner-Modded documentation is preserved in [README-upstream.md](README-upstream.md).

## Thanks to the upstream creators

A huge, warm thank-you to **[BitMaker-hub](https://github.com/BitMaker-hub)** for creating and sharing [NerdMiner_v2](https://github.com/BitMaker-hub/NerdMiner_v2), which made it so much fun to learn about Bitcoin mining with a small ESP32 board. This project would not exist without your work.

An equally warm thank-you to **[HenrysCat](https://github.com/HenrysCat)** for [NerdMiner-Modded](https://github.com/HenrysCat/NerdMiner-Modded), the direct foundation of this build. Thank you for the pipelined hardware SHA-256 mining code, the CYD support, and all the care that went into it.

Thank you also to **[zotas238](https://github.com/zotas238)** for [NerdMiner-UARTurbo](https://github.com/zotas238/NerdMiner-UARTurbo) (MIT), whose ESP32-S3 batched hardware SHA-256d + 128-bit PIE transfer technique inspired the S3 hardware hashing path in v0.1.0-beta.5.

Thank you also to **Valerio Vaccaro**, whose [HAN Miner](https://github.com/valerio-vaccaro/HAN) started this line of firmware, and to everyone who has contributed to NerdMiner, NerdMiner-Modded, and HAN. We are grateful to **Bodmer** and the contributors to [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI), to **shufps** and the **NerdOS** contributors whose work informs the hcukOS interface, and to all the other open-source contributors whose code and libraries are part of this firmware.

hcukOS is an independent community project and is not affiliated with or endorsed by these projects or by any hardware manufacturer. Product names belong to their respective owners.

## Licence

hcukOS CYD / ESP32 is distributed under the upstream **MIT licence**. The original [LICENSE](LICENSE) and all upstream copyright notices are preserved, including those of Bitmaker (2023), HenrysCat (2026), zotas238 / NerdMiner-UARTurbo (2026), and Valerio Vaccaro's HAN Miner (2022). Bundled third-party libraries retain their own licences. The complete source for each release is available at its release tag.

Designed, directed, and hardware-tested by @HashChaserUK · Built with Grok Bot
