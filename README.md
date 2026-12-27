# ps4_temp_monitor

[Leer en Español](README_ES.md)

Lightweight, **SDK-free** PlayStation 4 temperature monitor payload featuring a **Live Web Dashboard** and **per-game session tracking**. Monitor your APU temperature from any phone or PC browser without cluttering your TV screen or use automatic on-screen alerts when offline. It uses zero graphic hooks, making it compatible with any overlay or resolution patch.

* **Supported Firmwares:** 5.05 – 14.04+ *(tested on firmware 13.52)*

---

## Features

* **Real-Time Temperature & Thermal Status:** Reads the APU sensor:
  * **Optimal:** `< 70 °C`
  * **Normal:** `70 – 75 °C`
  * **Warm:** `76 – 85 °C`
  * **Critical:** `> 85 °C`
* **Live Web Dashboard & Offline Mode:** Shows a local URL (`http://<PS4_IP>:8080`) to open in any browser for live monitoring and game history (without periodic screen alerts), or automatically switches to 30s on-screen alerts if offline.
* **Game Detection & Session Summary:** Notifies when a game starts, shows **Max °C**, **Avg °C**, and **Session duration** when closing it, plus a one-time 20-minute reminder.
* **Customizable `.ini` Intervals & Silent Mode:** Uses `interval=auto` by default, or set `interval=0` / any number (`>= 15`) to control screen alerts.
* **ON / OFF Toggle:** Run the payload once to start and run it again to stop.
* **Zero Graphic Hooks:** Runs cleanly in the background without interfering with overlays or resolution patches.

---

## Installation & Usage

1. Download **`ps4_temp_monitor.bin`** from the [Releases](https://github.com/KoalaTrade/ps4_temp_monitor/releases) page.
2. Run **`ps4_temp_monitor.bin`** using any of these methods:
   * **Via Network (PC / Mobile):** Enable **BinLoader Server** in GoldHEN settings and send the .bin to your PS4 IP (port 9090) using NetCat GUI, PS4 Payload Sender, or Payload Guest.
   * **Via USB / Internal Storage (FTP):** Copy `ps4_temp_monitor.bin` to the root of a USB drive or via FTP to /data/payloads/ (create folder *payloads* if it doesn´t exist), then launch it directly from **GoldHEN -> Payloads** (or **Payload Guest**).
   * **Via PS4 Web Browser:** Load it through a local host or web exploit page that supports custom .bin payload injection.
3. Run **`ps4_temp_monitor.bin`** a second time whenever you want to stop the monitor.
4. *(Optional)* Copy **`ps4_temp_monitor.ini`** to your USB root (/mnt/usb0/) or internal storage (/data/ or /data/ps4_temp_monitor/).

<img width="1024" height="1024" alt="collage" src="https://github.com/user-attachments/assets/4189a8da-2f20-4c8c-af37-7d95270a91ed" />

---

## Intervals (ps4_temp_monitor.ini)

If no `.ini` file is found, the payload defaults to **interval=auto**. To customize it, open ps4_temp_monitor.ini with any text editor, **change only the value after `interval=`** (minimum 15, or 0 for Silent Mode), and place it via USB (/mnt/usb0/ or /mnt/usb1/) or internal drive (/data/ or /data/ps4_temp_monitor/).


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
