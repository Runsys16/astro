#!/usr/bin/env python3
# -----------------------------------------------------------------------------------
from datetime import datetime, timezone
import math
import socket
import time
import urllib.request

UDP_IP = "127.0.0.1"
UDP_PORT = 5005

# Coordonnées de ton observatoire (Aigre)
OBS_LAT = 45.8929
OBS_LON = 0.008333
MAX_DIST_KM = (
	2500  # Mettre 25000 pour voir l'ISS en permanence sur toute la Terre
)

# Sources TLE officielles (texte brut)
TLE_URLS = [
	"https://celestrak.org",
	"https://ariss.org",
]


def haversine_km(lat1, lon1, lat2, lon2):
	R = 6371.0
	phi1, phi2 = math.radians(lat1), math.radians(lat2)
	dphi = math.radians(lat2 - lat1)
	dlambda = math.radians(lon2 - lon1)
	a = (
		math.sin(dphi / 2) ** 2
		+ math.cos(phi1) * math.cos(phi2) * math.sin(dlambda / 2) ** 2
	)
	return 2 * R * math.atan2(math.sqrt(a), math.sqrt(1 - a))


def fetch_tle():
	"""Récupère les paramètres orbitaux (TLE) avec la bibliothèque standard urllib."""
	for url in TLE_URLS:
		try:
			req = urllib.request.Request(
				url, headers={"User-Agent": "Python-ISS-Tracker/1.0"}
			)
			with urllib.request.urlopen(req, timeout=10) as response:
				text = response.read().decode("utf-8")
				if "25544" in text:
					lines = [
						l.strip() for l in text.strip().splitlines() if l.strip()
					]
					for i in range(len(lines) - 1):
						if lines[i].startswith("1 25544") and lines[
							i + 1
						].startswith("2 25544"):
							return parse_tle(lines[i], lines[i + 1])
		except Exception as e:
			print(f"Erreur TLE sur {url}: {e}")
	return None


def parse_tle(line1, line2):
	"""Extrait les éléments orbitaux depuis les 2 lignes TLE."""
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


def propagate_iss(tle):
	"""Calcule la position (Lat, Lon, Alt km, Vitesse km/h) à l'instant présent."""
	now_ts = datetime.now(timezone.utc).timestamp()
	dt = now_ts - tle["epoch_ts"]

	mu = 398600.4418
	re = 6378.137
	j2 = 1.08262668e-3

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

	jd = now_ts / 86400.0 + 2440587.5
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


def main():
	sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
	print(f"Relais ISS (0 dépendance) démarré vers {UDP_IP}:{UDP_PORT}...")

	tle = fetch_tle()
	last_tle_fetch = time.time()
	prev_lat, prev_lon = None, None

	while True:
		if tle is None or (time.time() - last_tle_fetch) > 7200:
			tle = fetch_tle()
			last_tle_fetch = time.time()
			if tle:
				print("Paramètres orbitaux (TLE) de l'ISS mis à jour.")

		if tle:
			lat, lon, alt_km, vel_kmh = propagate_iss(tle)
			dist_km = haversine_km(OBS_LAT, OBS_LON, lat, lon)

			if dist_km <= MAX_DIST_KM:
				alt_m = alt_km * 1000.0
				gs_ms = vel_kmh / 3.6

				track_deg = 0.0
				if prev_lat is not None and prev_lon is not None:
					dlon = math.radians(lon - prev_lon)
					y = math.sin(dlon) * math.cos(math.radians(lat))
					x = math.cos(math.radians(prev_lat)) * math.sin(
						math.radians(lat)
					) - math.sin(math.radians(prev_lat)) * math.cos(
						math.radians(lat)
					) * math.cos(
						dlon
					)
					track_deg = (math.degrees(math.atan2(y, x)) + 360) % 360

				prev_lat, prev_lon = lat, lon

				msg = f"ISS25544,ISS,{lat:.6f},{lon:.6f},{alt_m:.1f},{gs_ms:.1f},{track_deg:.1f},0.0\n"
				sock.sendto(msg.encode("utf-8"), (UDP_IP, UDP_PORT))
				print(
					f"ISS envoyée | Dist: {dist_km:.0f} km | Lat: {lat:.2f}, Lon: {lon:.2f} | Alt: {alt_km:.1f} km"
				)
			else:
				print(
					f"ISS hors de portée ({dist_km:.0f} km > {MAX_DIST_KM} km) | Lat: {lat:.2f}, Lon: {lon:.2f}"
				)
		else:
			print("Échec de récupération du TLE, nouvelle tentative dans 10s...")
			time.sleep(8)

		time.sleep(2)


if __name__ == "__main__":
	main()

