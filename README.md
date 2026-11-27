# First Officer (Pilot Monitoring)

Lightweight MAVLink telemetry web cockpit & spoken voice monitor built for fixed-wing hand-flying and landings. Forward live MAVLink UDP from Mission Planner on the GCS laptop and open the HUD + voice callouts on your phone over Wi-Fi.

## Features
- **4 LXNAV-Style Circular Dials** *(tap any dial to cycle, or switch to **All 4** / **Pilot Numbers**)*:
  1. **Horizon / PFD**: Pitch, roll, indicated airspeed, relative altitude, flight mode.
  2. **LXNAV S80 Variometer**: `±5 m/s` perimeter scale (`0` at left), red pointer + green/blue dynamic slider arc, smoothed average climb, groundspeed, speaker status, battery bar, and altitude.
  3. **LX Eos Compass & Wind**: Smooth 60 FPS GPU-composited rotating compass rose (`N` red, `E/W` green), turn-rate green slider, typical aviation ownship icon, wind arrow, `HEAD`/`TAIL`, and **`XW`** crosswind (`L`/`R` direction + speed).
  4. **Battery & Efficiency**: Voltage, current, consumed `mAh`, instantaneous `Wh/km`, and instantaneous `mAh/km`.
- **Spoken Voice Callouts**: Announces `Speed`, `Alt`, mode changes, `Armed`/`Disarmed`, low-airspeed warnings, and critical `STATUSTEXT` alerts.
- **Outdoor Light Mode & Dark Mode**: High-contrast daylight toggle saved across refreshes.

## Quick Start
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
4. Connect your phone to the same Wi-Fi/hotspot as the laptop and open the printed **Phone URL** (`http://<laptop-ip>:8080`), then tap **START VOICE**.
