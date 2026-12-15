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
#--------------------------------------------------------------------------------------------------------------------
#
#
#--------------------------------------------------------------------------------------------------------------------

if os.name != "nt":
  import termios
  import tty

#--------------------------------------------------------------------------------------------------------------------
#
#
#--------------------------------------------------------------------------------------------------------------------
UDP_IP = "127.0.0.1"
UDP_PORT = 5005

# --- COORDONNÉES DE L'OBSERVATOIRE (Aigre / Charente) ---
OBS_LAT = 45.893  # Degrés Nord
OBS_LON = 0.011   # Degrés Est
OBS_ALT = 80.0    # Altitude en mètres

# --- PARAMÈTRES D'ANTICIPATION ET DE DÉCALAGE EN MINUTES D'ARC ---
# Chaque pas de 1.0 correspond à exactement 1 minute d'arc sur le ciel,
# quelle que soit l'élévation de l'ISS.
ALONG_TRACK_ARCMIN = 0.0   # Décalage le long de la trajectoire (avance/retard)
CROSS_TRACK_ARCMIN = 0.0   # Décalage perpendiculaire au vecteur vitesse (droite/gauche)
SEND_INTERVAL_SEC = 0.2

#--------------------------------------------------------------------------------------------------------------------
#
#
#--------------------------------------------------------------------------------------------------------------------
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

FALLBACK_TLE = (
    "1 25544U 98067A   26342.50000000  .00016717  00000-0  30152-3 0  9990",
    "2 25544  51.6400 210.0000 0005000  90.0000 270.0000 15.50000000480000",
)


#--------------------------------------------------------------------------------------------------------------------
#
#
#--------------------------------------------------------------------------------------------------------------------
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


#--------------------------------------------------------------------------------------------------------------------
#
#
#--------------------------------------------------------------------------------------------------------------------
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


#--------------------------------------------------------------------------------------------------------------------
#
#
#--------------------------------------------------------------------------------------------------------------------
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


#--------------------------------------------------------------------------------------------------------------------
#
#
#--------------------------------------------------------------------------------------------------------------------
def compute_slant_range_m(obs_lat, obs_lon, obs_alt_m, sat_lat, sat_lon, sat_alt_m):
  """Calcule la distance oblique 3D (slant range) en mètres entre l'observateur et l'ISS."""
  R = 6371000.0
  lat1, lon1 = math.radians(obs_lat), math.radians(obs_lon)
  lat2, lon2 = math.radians(sat_lat), math.radians(sat_lon)

  r1 = R + obs_alt_m
  r2 = R + sat_alt_m

  x1 = r1 * math.cos(lat1) * math.cos(lon1)
  y1 = r1 * math.cos(lat1) * math.sin(lon1)
  z1 = r1 * math.sin(lat1)

  x2 = r2 * math.cos(lat2) * math.cos(lon2)
  y2 = r2 * math.cos(lat2) * math.sin(lon2)
  z2 = r2 * math.sin(lat2)

  return math.sqrt((x2 - x1) ** 2 + (y2 - y1) ** 2 + (z2 - z1) ** 2)


#--------------------------------------------------------------------------------------------------------------------
#
#
#--------------------------------------------------------------------------------------------------------------------
def geodetic_to_ecef(lat_deg, lon_deg, alt_m):
  """Convertit (lat, lon, alt_m) en coordonnées cartésiennes 3D ECEF (mètres)."""
  R = 6371000.0 + alt_m
  lat = math.radians(lat_deg)
  lon = math.radians(lon_deg)
  x = R * math.cos(lat) * math.cos(lon)
  y = R * math.cos(lat) * math.sin(lon)
  z = R * math.sin(lat)
  return x, y, z


#--------------------------------------------------------------------------------------------------------------------
#
#
#--------------------------------------------------------------------------------------------------------------------
def ecef_to_geodetic(x, y, z):
  """Convertit des coordonnées cartésiennes 3D ECEF (mètres) en (lat_deg, lon_deg, alt_m)."""
  r = math.sqrt(x * x + y * y + z * z)
  lat_deg = math.degrees(math.asin(z / r))
  lon_deg = math.degrees(math.atan2(y, x))
  alt_m = r - 6371000.0
  return lat_deg, lon_deg, alt_m


#--------------------------------------------------------------------------------------------------------------------
#
#
#--------------------------------------------------------------------------------------------------------------------
def predict_iss(tle, along_arcmin, cross_arcmin):
  """Calcule la position anticipée avec décalages longitudinal et latéral strictement à 90° dans le ciel."""
  dt_step = 0.1
  t_now = datetime.now(timezone.utc).timestamp()

  # Position 3D de l'observateur
  ox, oy, oz = geodetic_to_ecef(OBS_LAT, OBS_LON, OBS_ALT)

  # 1. Position instantanée à t_now pour connaître la distance oblique réelle
  lat0, lon0, alt_km0, vel_kmh0 = propagate_iss_at(tle, t_now)
  sx0, sy0, sz0 = geodetic_to_ecef(lat0, lon0, alt_km0 * 1000.0)
  slant_range_m = math.hypot(sx0 - ox, sy0 - oy, sz0 - oz)

  # 2. Conversion du décalage longitudinal (minutes d'arc) en avance temporelle (secondes)
  gs_ms = vel_kmh0 / 3.6
  along_offset_m = along_arcmin * (math.pi / (180.0 * 60.0)) * slant_range_m
  lead_sec = along_offset_m / gs_ms if gs_ms > 0 else 0.0

  # 3. Propagation à t_now + lead_sec et t + dt_step
  t_target = t_now + lead_sec
  lat1, lon1, alt_km1, vel_kmh1 = propagate_iss_at(tle, t_target)
  lat2, lon2, alt_km2, _ = propagate_iss_at(tle, t_target + dt_step)

  # Cap géographique pour l'affichage / trame ADS-B
  dlon = math.radians(lon2 - lon1)
  y_c = math.sin(dlon) * math.cos(math.radians(lat2))
  x_c = math.cos(math.radians(lat1)) * math.sin(math.radians(lat2)) - math.sin(
      math.radians(lat1)
  ) * math.cos(math.radians(lat2)) * math.cos(dlon)
  track_deg = (math.degrees(math.atan2(y_c, x_c)) + 360.0) % 360.0
  vz_ms = ((alt_km2 - alt_km1) * 1000.0) / dt_step

  # 4. Décalage perpendiculaire 3D strictement orthogonal à la ligne de visée ET à la trajectoire
  sx1, sy1, sz1 = geodetic_to_ecef(lat1, lon1, alt_km1 * 1000.0)
  sx2, sy2, sz2 = geodetic_to_ecef(lat2, lon2, alt_km2 * 1000.0)

  # Vecteur ligne de visée (Observateur -> ISS)
  los_x, los_y, los_z = sx1 - ox, sy1 - oy, sz1 - oz
  # Vecteur déplacement de l'ISS
  vel_x, vel_y, vel_z = sx2 - sx1, sy2 - sy1, sz2 - sz1

  # Produit vectoriel : u_perp = los x vel (strictement perpendiculaire dans le plan du ciel)
  px = los_y * vel_z - los_z * vel_y
  py = los_z * vel_x - los_x * vel_z
  pz = los_x * vel_y - los_y * vel_x
  norm_p = math.hypot(px, py, pz)

  cross_offset_m = cross_arcmin * (math.pi / (180.0 * 60.0)) * slant_range_m
  if norm_p > 0.0 and cross_offset_m != 0.0:
    sx1 += (px / norm_p) * cross_offset_m
    sy1 += (py / norm_p) * cross_offset_m
    sz1 += (pz / norm_p) * cross_offset_m

  lat_out, lon_out, alt_out_m = ecef_to_geodetic(sx1, sy1, sz1)

  return (
      lat_out,
      lon_out,
      alt_out_m,
      vel_kmh1 / 3.6,
      track_deg,
      vz_ms,
      lead_sec,
      cross_offset_m,
  )




#--------------------------------------------------------------------------------------------------------------------
#
#
#--------------------------------------------------------------------------------------------------------------------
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

UDP_CMD_PORT = 5006  # Port UDP d'écoute des consignes envoyées par astropilot

def process_udp_commands(cmd_sock):
  """Lit les commandes UDP envoyées par les PanelSpinEditText d'astropilot (non-bloquant)."""
  global ALONG_TRACK_ARCMIN, CROSS_TRACK_ARCMIN
  while True:
    try:
      data, _ = cmd_sock.recvfrom(256)
      msg = data.decode("utf-8", errors="ignore").strip()
      if msg.startswith("LONG="):
        ALONG_TRACK_ARCMIN = round(float(msg.split("=", 1)[1]), 2)
      elif msg.startswith("CROSS="):
        CROSS_TRACK_ARCMIN = round(float(msg.split("=", 1)[1]), 2)
      elif msg.startswith("OFFSET="):
        # Format combiné "OFFSET=long_arcmin,cross_arcmin"
        parts = msg.split("=", 1)[1].split(",")
        if len(parts) == 2:
          ALONG_TRACK_ARCMIN = round(float(parts[0]), 2)
          CROSS_TRACK_ARCMIN = round(float(parts[1]), 2)
      elif msg == "RESET":
        ALONG_TRACK_ARCMIN = 0.0
        CROSS_TRACK_ARCMIN = 0.0
    except BlockingIOError:
      break  # Plus aucun paquet en attente
    except Exception:
      break


#--------------------------------------------------------------------------------------------------------------------
#
#
#--------------------------------------------------------------------------------------------------------------------
def main():
  global ALONG_TRACK_ARCMIN, CROSS_TRACK_ARCMIN
  sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
  tle = load_tle()
  last_reload = time.time()
  
  cmd_sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
  cmd_sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
  cmd_sock.bind((UDP_IP, UDP_CMD_PORT))
  cmd_sock.setblocking(False)  

  print(f"Relais ISS iso-angulaire démarré vers {UDP_IP}:{UDP_PORT}")
  print(
      "Clavier : [+/-] Avance +/-1' | [d/g] Latéral +/-1' | [D/G] Latéral +/-10' | [r] Reset | [q] Quitter"
  )

  old_settings = None
  if os.name != "nt" and sys.stdin.isatty():
    old_settings = termios.tcgetattr(sys.stdin)
    tty.setcbreak(sys.stdin.fileno())

  try:
    while True:
      process_udp_commands(cmd_sock)    
      
      key = get_key_nonblocking()
      if key == "+":
        ALONG_TRACK_ARCMIN = round(ALONG_TRACK_ARCMIN + 1.0, 1)
      elif key == "-":
        ALONG_TRACK_ARCMIN = round(ALONG_TRACK_ARCMIN - 1.0, 1)
      elif key == "d":
        CROSS_TRACK_ARCMIN = round(CROSS_TRACK_ARCMIN + 1.0, 1)
      elif key == "g":
        CROSS_TRACK_ARCMIN = round(CROSS_TRACK_ARCMIN - 1.0, 1)
      elif key == "D":
        CROSS_TRACK_ARCMIN = round(CROSS_TRACK_ARCMIN + 10.0, 1)
      elif key == "G":
        CROSS_TRACK_ARCMIN = round(CROSS_TRACK_ARCMIN - 10.0, 1)
      elif key == "r":
        ALONG_TRACK_ARCMIN = 0.0
        CROSS_TRACK_ARCMIN = 0.0
      elif key == "q":
        break

      if (time.time() - last_reload) > 3600:
        tle = load_tle()
        last_reload = time.time()

      lat, lon, alt_m, gs_ms, track_deg, vz_ms, lead_sec, cross_m = predict_iss(
          tle, ALONG_TRACK_ARCMIN, CROSS_TRACK_ARCMIN
      )

      trame = f"25544,ISS,{lat},{lon},{alt_m:.2f},{gs_ms:.2f},{track_deg:.2f},{vz_ms:.2f}\n"
      sock.sendto(trame.encode("utf-8"), (UDP_IP, UDP_PORT))
      sock.sendto(b"END\n", (UDP_IP, UDP_PORT))

      sys.stdout.write(
          f"\rLong: {ALONG_TRACK_ARCMIN:+.1f}' ({lead_sec:+.2f}s) | "
          f"Lat: {CROSS_TRACK_ARCMIN:+.1f}' ({cross_m:+.0f}m) | "
          f"Cap: {track_deg:.1f}°   "
      )
      sys.stdout.flush()

      time.sleep(SEND_INTERVAL_SEC)
  finally:
    if old_settings:
      termios.tcsetattr(sys.stdin, termios.TCSADRAIN, old_settings)
    print("\nArrêt du relais ISS.")


if __name__ == "__main__":
  main()

