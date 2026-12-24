# ps4_temp_monitor

[Leer en Español](README_ES.md)

Lightweight, **SDK-free** PlayStation 4 temperature monitor payload. Designed to run cleanly in the background without hooking into graphics libraries, making it **100% compatible alongside GNM Scale**, resolution patches, and other payloads.

* **Supported Firmwares:** 5.05 – 14.04+ *(tested on firmware 13.52)*

---

## Features

* **Real-Time Temperature & Thermal Status:** Reads the APU sensor and classifies temperatures automatically (every **30 seconds** by default):
  * **Optimal:** `< 70 °C`
  * **Normal:** `70 – 75 °C`
  * **Warm:** `76 – 81 °C`
  * **Critical:** `≥ 82 °C`
* **Automatic Game Detection & Session Summary:** Notifies you when a game starts, displays a full summary (**Max °C**, **Avg °C**, and **Session duration**) when closing a game, and includes a one-time reminder when you reach 20 minutes of playtime.
* **Customizable `.ini` Intervals & Silent Mode:** Change the default 30-second interval, or set interval=0 to track sessions silently and only receive alerts when starting/closing a game.
* **ON / OFF Toggle:** Run the payload once to start monitoring; send it a second time to cleanly stop it.
* **Zero Graphic Hooks:** Friendly with GNM Scale and similar overlays.

---

## Installation & Usage

1. Download **`ps4_temp_monitor.bin`** from the [Releases](https://github.com/KoalaTrade/ps4_temp_monitor/releases) page.
2. Run **`ps4_temp_monitor.bin`** using any of these methods:
   * **Via Network (PC / Mobile):** Enable **BinLoader Server** in GoldHEN settings and send the .bin to your PS4 IP (port 9090) using NetCat GUI, PS4 Payload Sender, or Payload Guest.
   * **Via USB / Internal Storage (FTP):** Copy `ps4_temp_monitor.bin` to the root of a USB drive or via FTP to /data/payloads/ (create folder *payloads* if it doesn´t exist), then launch it directly from **GoldHEN -> Payloads** (or **Payload Guest**).
   * **Via PS4 Web Browser:** Load it through a local host or web exploit page that supports custom .bin payload injection.
3. Run **`ps4_temp_monitor.bin`** a second time whenever you want to stop the monitor.
4. *(Optional)* Copy **`ps4_temp_monitor.ini`** to your USB root (/mnt/usb0/) or internal storage (/data/ or /data/ps4_temp_monitor/).

<img width="1080" height="1080" alt="collage" src="https://github.com/user-attachments/assets/b2cecfd2-2b6d-47cc-b4e2-99f7007bf16c" />

---

## Intervals (ps4_temp_monitor.ini)

If no `.ini` file is found, the payload defaults to **30 seconds**. To customize it, open ps4_temp_monitor.ini with any text editor, **change only the number after `interval=`** (minimum 15, or 0 for Silent Mode), and place it via USB (/mnt/usb0/ or /mnt/usb1/) or internal drive (/data/ or /data/ps4_temp_monitor/).


## Building from Source

No PS4 SDK required. You only need `clang`, `ld.lld`, and `llvm-objcopy` installed on Linux:

```bash
git clone https://github.com/KoalaTrade/ps4_temp_monitor.git
cd ps4_temp_monitor
make
```

---

## Support the Project

Treat me to at least one piece of candy. 🍬

* **International (Ko-fi / PayPal):** https://ko-fi.com/koalatrade
* **Argentina (Mercado Pago):** Alias `sanduay.f`

---

*Created by **KoalaTrade** — Licensed under the [MIT License](LICENSE).*
