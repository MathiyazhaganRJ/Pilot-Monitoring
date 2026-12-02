# First Officer (Pilot Monitoring)

Lightweight MAVLink telemetry web cockpit & spoken voice monitor built for fixed-wing hand-flying, landings, and wireless FC maintenance. Works either via a **PC Python server** (`first_officer.py`) or a **standalone ESP32-S3 DevKitC-1 N8R8 / N16R8 AP + bridge** (`esp32s3_fc_bridge`) with the same web HUD.

## Features
- **4 LXNAV-Style Circular Dials** *(tap any dial to cycle, or switch to **All 4** / **Pilot Numbers**)*:
  1. **Horizon / PFD**: Pitch, roll, indicated airspeed, relative altitude, flight mode.
  2. **LXNAV S80 Variometer**: `±5 m/s` perimeter scale (`0` at left), red pointer + green/blue dynamic slider arc, smoothed average climb, groundspeed, speaker status, battery bar, and altitude.
  3. **LX Eos Compass & Wind**: Smooth 60 FPS GPU-composited rotating compass rose (`N` red, `E/W` green), turn-rate green slider, aircraft symbol, wind arrow, `HEAD`/`TAIL`, and **`XW`** crosswind (`L`/`R` direction + speed).
  4. **Battery & Efficiency**: Voltage, current, consumed `mAh`, instantaneous `Wh/km`, and instantaneous `mAh/km`.
- **Full-Screen Messages Tab & GPS Status**: Live scrolling `STATUSTEXT` alerts, link/mode/arm/GPS transitions, `HDOP`, `LAT`/`LON`, and a top-bar **GPS Fix & Satellites pill**.
- **Spoken Voice Callouts**: Announces `Speed`, `Alt`, mode changes, `Armed`/`Disarmed`, low-airspeed warnings, and critical `STATUSTEXT` alerts.
- **Outdoor Light Mode & Dark Mode**: High-contrast daylight toggle saved across refreshes.

---

## Mode 1: PC Python Server (`first_officer.py`)
Use this when your GCS laptop shares Wi-Fi/hotspot with your phone and forwards telemetry over UDP.

1. Install dependency:
   ```bash
   pip install -r requirements.txt
   ```
2. In **Mission Planner**, press `Ctrl+F` -> **Mavlink** -> forward telemetry via **UDP** to `127.0.0.1:14560`.
3. Run First Officer:
   ```bash
   python first_officer.py
   ```
   *(Optional flags: `--mav udpin:0.0.0.0:14560 --http-port 8080`)*
4. Open the printed **Phone URL** (`http://<laptop-ip>:8080`) on your phone and tap **START VOICE**.

---

## Mode 2: ESP32-S3 Single Unified Firmware ([esp32s3_fc_bridge](esp32s3_fc_bridge/README.md))
One firmware (`FirstOfficer-ESP`, password `12345678`, HUD at `http://192.168.4.1/`, settings at `http://192.168.4.1/bridge`) supports **both** wiring modes automatically without re-flashing:

- **FC Mode (Onboard Aircraft UART Bridge — Wireless Log Download + HUD):**
  - Wire **FC TX $\rightarrow$ GPIO 18 (`RX`)**, **FC RX $\rightarrow$ GPIO 17 (`TX`)**, **GND $\leftrightarrow$ GND**, **5V**.
  - Set `SERIALx_PROTOCOL = 2` (MAVLink2). Supports auto-baud probing (`921600`, `115200`, `57600`, `460800`, `230400`, `1500000`) with X.25 CRC validation (`SERIALx_BAUD = 921` recommended for fast log downloads).
  - Connect Mission Planner over `FirstOfficer-ESP` Wi-Fi using **`TCP` `192.168.4.1:5760`** (or `UDP 14550`) for DataFlash log downloads & parameters, while monitoring HUD + Messages on `http://192.168.4.1/`.
- **PC Mode (Laptop USB Offline Ground Transmission + Phone HUD):**
  - Plug a USB-C cable into the DevKit's **`UART`** USB-C port *(not the native `USB` port)*, e.g., `COM7` (CH343).
  - In Mission Planner press `Ctrl+F` -> **Mavlink** -> select that **`COM` port** @ **`115200`** -> **Connect**.
  - Connect your phone to Wi-Fi **`FirstOfficer-ESP`** (`12345678`) -> open `http://192.168.4.1/` *(armed Wi-Fi sleep is automatically bypassed in PC USB mode)*.

See [esp32s3_fc_bridge/README.md](esp32s3_fc_bridge/README.md) for wiring details, RGB LED status codes, `/bridge` diagnostics, and flash instructions.
