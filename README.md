# ps4_temp_monitor

[Leer en Español](README_ES.md)

Lightweight, **SDK-free** PlayStation 4 temperature monitor payload written in pure C using direct FreeBSD syscalls. Designed to run cleanly in the background without hooking into graphics libraries, making it **100% compatible alongside GNM Scale**, resolution patches, and other payloads.

* **Supported Firmwares:** 5.05 – 14.04+ *(tested and verified on firmware 13.52)*

---

## Features

* **Real-Time Temperature & Thermal Status:** Reads the APU sensor directly via `/dev/sbi` and classifies temperatures automatically:
  * **Optimal:** `< 70 °C`
  * **Normal:** `70 – 75 °C`
  * **Warm:** `76 – 81 °C`
  * **Critical:** `≥ 82 °C`
* **Automatic Game Detection & Session Summary:** Detects when you launch or close a game (`CUSA` / `PL` / `PC` sandboxes), notifies you on startup, marks a **20-minute milestone**, and displays a full summary (**Max °C**, **Avg °C**, and **Session duration**) upon exiting to the dashboard.
* **ON / OFF Toggle:** Run the payload once to start monitoring; send it a second time to cleanly stop it.
* **Customizable `.ini` Intervals & Silent Mode:** Configure how often notifications appear, or set `interval=0` to track sessions silently and only receive alerts when starting/closing a game.
* **Zero Graphic Hooks (GNM Scale Friendly):** Uses native system notifications (`/dev/notification0`) instead of `libSceGnm` overlays, avoiding crashes or conflicts with GNM Scale.

---

## Installation & Usage

1. Download **`ps4_temp_monitor.bin`** from the [Releases](https://github.com) page.
2. *(Optional)* Copy **`ps4_temp_monitor.ini`** to any of the supported paths on your PS4 or USB drive.
3. Inject `ps4_temp_monitor.bin` using your preferred payload sender (GoldHEN BinLoader, NetCat, PS4 Tool, etc.).
4. Send `ps4_temp_monitor.bin` again at any time to stop the monitor.

---

## Configuration (`ps4_temp_monitor.ini`)

If no `.ini` file is found, the payload defaults to **30 seconds**. You can place `ps4_temp_monitor.ini` in any of the following locations (checked in this exact priority order):

1. `/mnt/usb0/ps4_temp_monitor.ini`
2. `/mnt/usb1/ps4_temp_monitor.ini`
3. `/data/ps4_temp_monitor/ps4_temp_monitor.ini`
4. `/data/ps4_temp_monitor/temp_monitor.ini`
5. `/data/ps4_temp_monitor.ini`

### Example `.ini` content:
```ini
# Notification interval in seconds (minimum 15)
# Set to 0 for Silent Mode (only notifies on Game Start & Session Summary)
interval=30
```

---

## Building from Source

No PS4 SDK required. You only need `clang`, `ld.lld`, and `llvm-objcopy` installed on Linux:

```bash
git clone https://github.com
cd ps4_temp_monitor
make
```

---

## Support the Project

If `ps4_temp_monitor` helps keep your console cool and safe, consider supporting future updates:

* **International (Ko-fi / PayPal):** [https://ko-fi.com](https://ko-fi.com)
* **Argentina (Mercado Pago):** Alias `sanduay.f`

---

*Created by **KoalaTrade** — Licensed under the [MIT License](LICENSE).*
