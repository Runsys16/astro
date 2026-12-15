#!/usr/bin/env python3
#-----------------------------------------------------------------------------------
import time
import os
import sys
import select
import socket
from curl_cffi import requests
import tty
import termios
import time
#--------------------------------------------------------------------------------------------------------------------
#
#
#--------------------------------------------------------------------------------------------------------------------
ADSB_IP = "127.0.0.1"
ADSB_PORT = 5005
# Coordonnées de ton observatoire (à adapter à ta position exacte)
OBS_LAT = 48.8566
OBS_LON = 2.3522
RADIUS_NM = 50

# LYON
OBS_LAT = 45.758
OBS_LON = 4.835659
RADIUS_NM = 80

#AIGRE
OBS_LAT = 45.8929
OBS_LON = 0.008333
RADIUS_NM = 80


S = chr(47)


URLS = [
	S.join(["https:", "", "opendata.adsb.fi", "api", "v3", "lat", str(OBS_LAT), "lon", str(OBS_LON), "dist", str(RADIUS_NM)]),
	S.join(["https:", "", "api.adsb.lol", "v2", "lat", str(OBS_LAT), "lon", str(OBS_LON), "dist", str(RADIUS_NM)]),
	S.join(["https:", "", "api.airplanes.live", "v2", "point", str(OBS_LAT), str(OBS_LON), str(RADIUS_NM)])
]


heart = " "


#--------------------------------------------------------------------------------------------------------------------
#
#
#--------------------------------------------------------------------------------------------------------------------

class ClavierLinux:
    def __init__(self):
        self.fd = sys.stdin.fileno()
        self.anciens_parametres = termios.tcgetattr(self.fd)

    def __enter__(self):
        # Passe le terminal en mode cbreak (lecture immédiate sans attendre 'Entrée')
        tty.setcbreak(self.fd)
        return self

    def __exit__(self, type, value, traceback):
        # Restaure l'état normal du terminal à la fermeture
        termios.tcsetattr(self.fd, termios.TCSADRAIN, self.anciens_parametres)

    def lire_touches(self):
        """Retourne la liste des touches pressées depuis le dernier appel."""
        touches = []
        # Tant qu'il y a des données en attente dans stdin (timeout = 0)
        while select.select([sys.stdin], [], [], 0)[0]:
            touche = sys.stdin.read(1)
            
            # Gestion basique des touches spéciales (flèches, Echap, etc.)
            if touche == '\x1b':
                if select.select([sys.stdin], [], [], 0.01)[0]:
                    touche += sys.stdin.read(2)
            
            touches.append(touche)
        return touches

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


#--------------------------------------------------------------------------------------------------------------------
#
#
#--------------------------------------------------------------------------------------------------------------------
def process_udp(sock):
	global heart
	url_index = 0
	t0 = time.time()
	url = URLS[url_index]
	try:
		r = requests.get(url, impersonate="chrome", timeout=3)
		if r.status_code == 200:
			data = r.json()
			avions = data.get("ac", [])
			envoyes = 0
			callsigns = []
			
			for ac in avions:
				lat = ac.get("lat")
				lon = ac.get("lon")
				
				# Priorité à l'altitude géométrique GPS (alt_geom), sinon barométrique
				alt_ft = ac.get("alt_geom") or ac.get("alt_baro")
				if lat is not None and lon is not None and isinstance(alt_ft, (int, float)):
					hex_id = ac.get("hex", "unknown").strip()
					callsign = ac.get("flight", hex_id).strip() or hex_id
					callsigns.append(callsign)
					alt_m = alt_ft * 0.3048  # Pieds -> Mètres
					
					gs_ms = (ac.get("gs") or 0.0) * 0.514444   # Vitesse sol en m/s
					track_deg = ac.get("track") or 0.0         # Cap vrai en degrés (0° = Nord, 90° = Est)
					vz_ms = (ac.get("geom_rate") or ac.get("baro_rate") or 0.0) * 0.00508 # Taux montée/descente en m/s
					
					trame = f"{hex_id},{callsign},{lat},{lon},{alt_m:.2f},{gs_ms:.2f},{track_deg:.2f},{vz_ms:.2f}\n"

					#trame = f"{hex_id},{callsign},{lat},{lon},{alt_m:.2f}\n"
					sock.sendto(trame.encode("utf-8"), (ADSB_IP, ADSB_PORT))
					envoyes += 1
					
			s_callsigns = ', '.join(callsigns[:9])
			
			if heart == "*":
				heart = " "
			else:
				heart = "*"
			print(f"\r{heart}[OK] {envoyes} avions : {s_callsigns} ...                             ", end="")
			trame = f"END\n"
			sock.sendto(trame.encode("utf-8"), (ADSB_IP, ADSB_PORT))
		else:
			print(f"[HTTP {r.status_code}] Bascule sur la source de secours...")
			url_index = (url_index + 1) % len(URLS)


	except Exception as e:
		print(f"[Erreur] {e} -> Bascule sur la source de secours...")
		url_index = (url_index + 1) % len(URLS)

	# Cadence stricte à ~1.1s
	elapsed = time.time() - t0
	time.sleep(max(0.0, 1.1 - elapsed))

#--------------------------------------------------------------------------------------------------------------------
#
#
#--------------------------------------------------------------------------------------------------------------------
def main():
	sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
	url_index = 0

	print(f"Relais ADS-B démarré vers {ADSB_IP}:{ADSB_PORT} (centre: {OBS_LAT}, {OBS_LON})...")
	print(f"Touch q = Quit" )

	with ClavierLinux() as clavier:
		while True:
			process_udp(sock)
			touches_presse = clavier.lire_touches()
			for key in touches_presse:
				if ( key == 'q' ):
					print( "" )
					exit(0)

	

#--------------------------------------------------------------------------------------------------------------------
#
#
#--------------------------------------------------------------------------------------------------------------------
if __name__ == "__main__":
	main()

