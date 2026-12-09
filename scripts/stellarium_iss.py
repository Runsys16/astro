#!/usr/bin/env python3
# -----------------------------------------------------------------------------------
from datetime import datetime, timezone
import json
import math
import os
import select
import socket
import sys
import time

if os.name != "nt":
  import termios
  import tty

UDP_IP = "127.0.0.1"
UDP_IP = "192.168.1.220"
UDP_PORT = 5005

# --- PARAMÈTRES D'ANTICIPATION ---
# Pré-réglé à 0.12s pour compenser les ~5 minutes d'arc de retard constatées.
# 0.02s correspond à environ 1 minute d'arc au zénith.
LEAD_TIME_SEC = 0.25
SEND_INTERVAL_SEC = 0.2

STELLARIUM_PATHS = [
    os.path.expanduser("~/.stellarium/modules/Satellites/satellites.json"),
    os.path.expanduser(
        "~/snap/stellarium-daily/current/.stellarium/modules/Satellites/satellites.json"
    ),
    os.path.expanduser(
        "~/snap/stellarium/current/.stellarium/modules/Satellites/satellites.json"
    ),
    os.path.expanduser(
        "~/.var/app/org.stellarium.Stellarium/data/Stellarium/modules/Satellites/satellites.json"
    ),
]

# TLE de secours (si Stellarium est installé ailleurs)
FALLBACK_TLE = (
    "1 25544U 98067A   26342.50000000  .00016717  00000-0  30152-3 0  9990",
    "2 25544  51.6400 210.0000 0005000  90.0000 270.0000 15.50000000480000",
)


def load_tle():
  for path in STELLARIUM_PATHS:
    if os.path.exists(path):
      try:
        with open(path, "r", encoding="utf-8") as f:
          data = json.load(f)
        iss = data.get("satellites", {}).get("25544")
        if iss and "tle1" in iss and "tle2" in iss:
          print(f"\nTLE ISS chargé depuis Stellarium ({path})")
          return parse_tle(iss["tle1"], iss["tle2"])
      except Exception as e:
        print(f"\nErreur lecture {path}: {e}")
  print("\nFichier Stellarium non trouvé, utilisation du TLE de secours.")
  return parse_tle(FALLBACK_TLE[0], FALLBACK_TLE[1])


def parse_tle(line1, line2):
  epoch_year = int(line1[18:20])
  epoch_year += 2000 if epoch_year < 57 else 1900
  epoch_day = float(line1[20:32])

  inc = math.radians(float(line2[8:16]))
  raan = math.radians(float(line2[17:25]))
  ecc = float("0." + line2[26:33])
  argp = math.radians(float(line2[34:42]))
  m0 = math.radians(float(line2[43:51]))
  n_rev_day = float(line2[52:63])

  jan1 = datetime(epoch_year, 1, 1, tzinfo=timezone.utc).timestamp()
  epoch_ts = jan1 + (epoch_day - 1.0) * 86400.0

  return {
      "epoch_ts": epoch_ts,
      "inc": inc,
      "raan0": raan,
      "ecc": ecc,
      "argp0": argp,
      "m0": m0,
      "n": n_rev_day * 2.0 * math.pi / 86400.0,
  }


def propagate_iss_at(tle, target_ts):
  """Calcule la position exacte de l'ISS à un timestamp UTC précis."""
  dt = target_ts - tle["epoch_ts"]
  mu, re, j2 = 398600.4418, 6378.137, 1.08262668e-3

  a = (mu / (tle["n"] ** 2)) ** (1.0 / 3.0)
  p = a * (1.0 - tle["ecc"] ** 2)

  raan_rate = -1.5 * tle["n"] * j2 * ((re / p) ** 2) * math.cos(tle["inc"])
  argp_rate = (
      0.75
      * tle["n"]
      * j2
      * ((re / p) ** 2)
      * (4.0 - 5.0 * (math.sin(tle["inc"]) ** 2))
  )

  raan = tle["raan0"] + raan_rate * dt
  argp = tle["argp0"] + argp_rate * dt
  m = (tle["m0"] + tle["n"] * dt) % (2.0 * math.pi)

  E = m
  for _ in range(5):
    E = m + tle["ecc"] * math.sin(E)

  nu = 2.0 * math.atan2(
      math.sqrt(1.0 + tle["ecc"]) * math.sin(E / 2.0),
      math.sqrt(1.0 - tle["ecc"]) * math.cos(E / 2.0),
  )
  r = a * (1.0 - tle["ecc"] * math.cos(E))
  u = argp + nu

  x_eci = r * (
      math.cos(raan) * math.cos(u)
      - math.sin(raan) * math.sin(u) * math.cos(tle["inc"])
  )
  y_eci = r * (
      math.sin(raan) * math.cos(u)
      + math.cos(raan) * math.sin(u) * math.cos(tle["inc"])
  )
  z_eci = r * (math.sin(u) * math.sin(tle["inc"]))

  jd = target_ts / 86400.0 + 2440587.5
  gmst = (
      math.radians(280.46061837 + 360.98564736629 * (jd - 2451545.0))
  ) % (2.0 * math.pi)

  x_ecef = x_eci * math.cos(gmst) + y_eci * math.sin(gmst)
  y_ecef = -x_eci * math.sin(gmst) + y_eci * math.cos(gmst)
  z_ecef = z_eci

  lon = math.degrees(math.atan2(y_ecef, x_ecef))
  lat = math.degrees(math.atan2(z_ecef, math.hypot(x_ecef, y_ecef)))
  alt_km = r - 6371.0
  vel_kmh = math.sqrt(mu * (2.0 / r - 1.0 / a)) * 3600.0

  return lat, lon, alt_km, vel_kmh


def predict_iss(tle, lead_sec):
  """Calcule la position anticipée à t + lead_sec ainsi que le vecteur vitesse futur."""
  dt_step = 0.1
  t_target = datetime.now(timezone.utc).timestamp() + lead_sec

  lat1, lon1, alt_km1, vel_kmh1 = propagate_iss_at(tle, t_target)
  lat2, lon2, alt_km2, _ = propagate_iss_at(tle, t_target + dt_step)

  dlon = math.radians(lon2 - lon1)
  y = math.sin(dlon) * math.cos(math.radians(lat2))
  x = math.cos(math.radians(lat1)) * math.sin(math.radians(lat2)) - math.sin(
      math.radians(lat1)
  ) * math.cos(math.radians(lat2)) * math.cos(dlon)
  track_deg = (math.degrees(math.atan2(y, x)) + 360.0) % 360.0
  vz_ms = ((alt_km2 - alt_km1) * 1000.0) / dt_step

  return lat1, lon1, alt_km1 * 1000.0, vel_kmh1 / 3.6, track_deg, vz_ms


def get_key_nonblocking():
  if os.name == "nt":
    import msvcrt

    if msvcrt.kbhit():
      return msvcrt.getch().decode("utf-8", errors="ignore")
    return None
  else:
    dr, _, _ = select.select([sys.stdin], [], [], 0)
    if dr:
      return sys.stdin.read(1)
    return None


def main():
  global LEAD_TIME_SEC
  sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
  tle = load_tle()
  last_reload = time.time()

  print(f"Relais ISS anticipé démarré vers {UDP_IP}:{UDP_PORT}")
  print("Commandes clavier : [+] +0.02s (~1' d'arc) | [-] -0.02s | [q] Quitter")

  old_settings = None
  if os.name != "nt" and sys.stdin.isatty():
    old_settings = termios.tcgetattr(sys.stdin)
    tty.setcbreak(sys.stdin.fileno())

  try:
    while True:
      key = get_key_nonblocking()
      if key == "+":
        LEAD_TIME_SEC = round(LEAD_TIME_SEC + 0.02, 3)
      elif key == "-":
        LEAD_TIME_SEC = round(LEAD_TIME_SEC - 0.02, 3)
      elif key == "q":
        break

      if (time.time() - last_reload) > 3600:
        tle = load_tle()
        last_reload = time.time()

      lat, lon, alt_m, gs_ms, track_deg, vz_ms = predict_iss(tle, LEAD_TIME_SEC)

      trame = f"25544,ISS,{lat},{lon},{alt_m:.2f},{gs_ms:.2f},{track_deg:.2f},{vz_ms:.2f}\n"
      sock.sendto(trame.encode("utf-8"), (UDP_IP, UDP_PORT))
      sock.sendto(b"END\n", (UDP_IP, UDP_PORT))

      sys.stdout.write(
          f"\rAvance : {LEAD_TIME_SEC:+.2f}s | Lat: {lat:.4f} Lon: {lon:.4f}"
          f" Cap: {track_deg:.1f}°   "
      )
      sys.stdout.flush()

      time.sleep(SEND_INTERVAL_SEC)
  finally:
    if old_settings:
      termios.tcsetattr(sys.stdin, termios.TCSADRAIN, old_settings)
    print("\nArrêt du relais ISS.")


if __name__ == "__main__":
  main()

