# ps4_temp_monitor

[Read in English](README.md)

Payload ligero y **SDK-free** para monitorear la temperatura de la PlayStation 4 con **Web en Vivo** e **historial de sesiones por juego**. Controla la temperatura de tu APU desde cualquier celular o PC sin ensuciar la pantalla de tu TV, o usa las alertas automáticas en pantalla cuando estés sin internet. No utiliza hooks gráficos, por lo que convive sin problemas con cualquier overlay o parche de resolución.

* **Firmwares soportados:** 5.05 – 14.04+ *(probado en firmware 13.52)*

---

## Características

* **Temperatura en tiempo real:** Lee el sensor de la APU:
  * **Optimal:** `< 70 °C`
  * **Normal:** `70 – 75 °C`
  * **Warm:** `76 – 85 °C`
  * **Critical:** `> 85 °C`
* **Panel Web en Vivo y Modo Offline:** Muestra una dirección local (`http://<IP_PS4>:8080`) para abrir en cualquier navegador con monitoreo en vivo e historial de juegos (sin alertas periódicas en pantalla), o cambia automáticamente a alertas cada 30s si estás sin internet.
* **Detección de juegos y resumen de sesión:** Avisa al iniciar un juego, muestra **Max °C**, **Avg °C** y **duración** al salir, e incluye un único aviso de sesión a los 20 minutos.
* **Intervalos `.ini` personalizables:** Usa `interval=auto` por defecto, o define `interval=0` / cualquier número (mínimo `15`) para ajustar las alertas.
* **Encendido / Apagado:** Envía el payload una vez para iniciar y otra vez para detenerlo.
* **Sin hooks gráficos:** Se ejecuta limpiamente en segundo plano sin interferir con overlays ni parches de resolución.

---

## Instalación y Uso

1. Descarga **`ps4_temp_monitor.bin`** desde la sección [Releases](https://github.com/KoalaTrade/ps4_temp_monitor/releases).
2. Ejecuta **`ps4_temp_monitor.bin`** usando cualquiera de estos métodos:
   * **Por Red (PC / Celular):** Activa **BinLoader Server** en los ajustes de GoldHEN y envía el .bin a la IP de tu PS4 (puerto 9090) usando NetCat GUI, PS4 Payload Sender o Payload Guest.
   * **Por USB / Almacenamiento Interno (FTP):** Copia `ps4_temp_monitor.bin` en la raíz de un pendrive USB o pásalo por FTP a /data/payloads/ (crear carpeta *payloads* si no aparece), y ejecútalo directo desde **GoldHEN -> Payloads**.
   * **Por Navegador Web de PS4:** Cárgalo desde un host local o página de exploit que permita inyectar payloads .bin personalizados.
3. Vuelve a ejecutar **`ps4_temp_monitor.bin`** una segunda vez cuando quieras detener el monitor.
4. *(Opcional)* Copia **`ps4_temp_monitor.ini`** en la raíz de tu USB (/mnt/usb0/) o en el almacenamiento interno (/data/ o /data/ps4_temp_monitor/).

<img width="1024" height="1024" alt="collage" src="https://github.com/user-attachments/assets/4189a8da-2f20-4c8c-af37-7d95270a91ed" />

---

## Intervalos (`ps4_temp_monitor.ini`)

Si no se encuentra ningún archivo `.ini`, el payload usa **`interval=auto`** por defecto (Web en Vivo sin alertas periódicas en pantalla cuando hay red, o alertas cada 30 segundos cuando está sin red). Para personalizarlo, abre `ps4_temp_monitor.ini` con cualquier editor de texto, cambia únicamente el valor después de `interval=` (`auto`, `0` para Modo Silencioso, o `15` en adelante para alertas periódicas) y colócalo por USB (/mnt/usb0/ o /mnt/usb1/) o en el disco interno (/data/ o /data/ps4_temp_monitor/).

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
