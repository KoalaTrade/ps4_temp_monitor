# ps4_temp_monitor

[Read in English](README.md)

Payload ligero y **SDK-free** para monitorear la temperatura de la PlayStation 4 con **Web en Vivo** e **historial de sesiones por juego**. Controla la temperatura de tu APU desde cualquier celular o PC sin ensuciar la pantalla de tu TV, o usa las alertas automáticas en pantalla cuando estés sin internet. No utiliza hooks gráficos, por lo que convive sin problemas con cualquier overlay o parche de resolución.

* **Firmwares soportados:** 5.05 – 14.04+ *(probado en firmware 13.52)*

---

## Características

* **Temperatura en tiempo real y etiqueta de estado:** Lee el sensor de la APU y clasifica la temperatura automáticamente (cada **30 segundos** de forma predeterminada):
  * **Optimal:** `< 70 °C`
  * **Normal:** `70 – 75 °C`
  * **Warm:** `76 – 85 °C`
  * **Critical:** `> 85 °C`
* **Detección automática de juegos y resumen de sesión:** Avisa al iniciar un juego, muestra un resumen (**Max °C**, **Avg °C** y **duración de la sesión**) al salir al menú principal, e incluye un único aviso recordatorio al cumplir los primeros 20 minutos de juego.
* **Encendido / Apagado (ON/OFF):** Envía el payload una vez para iniciar el monitoreo y envíalo una segunda vez para detenerlo limpiamente.
* **Intervalos `.ini` personalizables y Modo Silencioso:** Cambia el intervalo predeterminado de 30 segundos, o pon `interval=0` para registrar sesiones en silencio y recibir avisos solo al abrir/cerrar un juego.
* **Sin hooks gráficos:** Compatible con GNM Scale y overlays similares.

---

## Instalación y Uso

1. Descarga **`ps4_temp_monitor.bin`** desde la sección [Releases](https://github.com/KoalaTrade/ps4_temp_monitor/releases).
2. Ejecuta **`ps4_temp_monitor.bin`** usando cualquiera de estos métodos:
   * **Por Red (PC / Celular):** Activa **BinLoader Server** en los ajustes de GoldHEN y envía el .bin a la IP de tu PS4 (puerto 9090) usando NetCat GUI, PS4 Payload Sender o Payload Guest.
   * **Por USB / Almacenamiento Interno (FTP):** Copia `ps4_temp_monitor.bin` en la raíz de un pendrive USB o pásalo por FTP a /data/payloads/ (crear carpeta *payloads* si no aparece), y ejecútalo directo desde **GoldHEN -> Payloads**.
   * **Por Navegador Web de PS4:** Cárgalo desde un host local o página de exploit que permita inyectar payloads .bin personalizados.
3. Vuelve a ejecutar **`ps4_temp_monitor.bin`** una segunda vez cuando quieras detener el monitor.
4. *(Opcional)* Copia **`ps4_temp_monitor.ini`** en la raíz de tu USB (/mnt/usb0/) o en el almacenamiento interno (/data/ o /data/ps4_temp_monitor/).

<img width="1080" height="1080" alt="collage" src="https://github.com/user-attachments/assets/b2cecfd2-2b6d-47cc-b4e2-99f7007bf16c" />

---

## Intervalos (ps4_temp_monitor.ini)

Si no se encuentra ningún archivo `.ini`, el payload usa **30 segundos** por defecto. Para personalizarlo, abre `ps4_temp_monitor.ini` con cualquier editor de texto, **cambia únicamente el número después de `interval=`** (mínimo 15, o 0 para Modo Silencioso) y colócalo por USB (/mnt/usb0/ o /mnt/usb1/) o en el disco interno (/data/ o /data/ps4_temp_monitor/).

---

## Compilar desde el código fuente

No requiere ningún SDK de PS4. Solo necesitas tener instalados `clang`, `ld.lld` y `llvm-objcopy` en Linux:

```bash
git clone https://github.com/KoalaTrade/ps4_temp_monitor.git
cd ps4_temp_monitor
make
```
---

## Apoyar el proyecto

Invítame al menos un caramelo. 🍬

* **Internacional (Ko-fi / PayPal):** https://ko-fi.com/koalatrade
* **Argentina (Mercado Pago):** Alias `sanduay.f`

---

*Creado por **KoalaTrade** — Bajo licencia [MIT](LICENSE).*
