#include <sstream>
#include <thread>
#include <poll.h>

#include "panel_telescope.h"
#include "panel_list.h"
#include "MathAstro.h"
#include "serveur_mgr.h"
#include "var_mgr.h"
#include "adsb.h"
//--------------------------------------------------------------------------------------------------------------------
//
//
//--------------------------------------------------------------------------------------------------------------------
using namespace std;
//--------------------------------------------------------------------------------------------------------------------
//
//
//--------------------------------------------------------------------------------------------------------------------
Adsb::Adsb()
{
	VarManager&	var = VarManager::getInstance();
	if ( !var.existe( "sADSB_IP" ) )			var.set( "sADSB_IP",   (string)"127.0.0.1" );
	if ( !var.existe( "iADSB_PORT" ) )		var.set( "iADSB_PORT", 5005 );
	
	sADSB_IP		= *(var.gets( "sADSB_IP" ));
	iADSB_PORT	= var.geti( "iADSB_PORT" );
}
//--------------------------------------------------------------------------------------------------------------------
//
//
//--------------------------------------------------------------------------------------------------------------------
void Adsb::computePlaneSkyPos(const st_obs& obs, double obs_alt_m, struct plane* p)
{
	const double R_EARTH = 6371000.0; // Rayon terrestre en mètres
	double lat1 = DEG2RAD(obs.lat_deg);
	double lon1 = DEG2RAD(obs.lon_deg);
	double lat2 = DEG2RAD(p->lat);
	double lon2 = DEG2RAD(p->lon);

	double dlat = lat2 - lat1;
	double dlon = lon2 - lon1;

	// Distance angulaire (Haversine)
	double a = sin(dlat * 0.5) * sin(dlat * 0.5) +
			   cos(lat1) * cos(lat2) * sin(dlon * 0.5) * sin(dlon * 0.5);
	double c = 2.0 * atan2(sqrt(a), sqrt(1.0 - a));

	double dist_sol_m = R_EARTH * c;
	p->dist_km = dist_sol_m / 1000.0;

	// Azimut (0° = Nord, 90° = Est, 180° = Sud, 270° = Ouest)
	double y = sin(dlon) * cos(lat2);
	double x = cos(lat1) * sin(lat2) - sin(lat1) * cos(lat2) * cos(dlon);
	double az = RAD2DEG(atan2(y, x));
	if (az < 0.0) az += 360.0;
	p->azim_deg = az;

	// Élévation géométrique (avec prise en compte de la courbure terrestre)
	double r1 = R_EARTH + obs_alt_m;
	double r2 = R_EARTH + p->alt_m;
	double elev_rad = atan2(r2 * cos(c) - r1, r2 * sin(c));
	p->elev_deg = RAD2DEG(elev_rad);
}
//--------------------------------------------------------------------------------------------------------------------
//
//
//--------------------------------------------------------------------------------------------------------------------
void Adsb::loop()
{
	logf_thread( (char*)"loop_adsb" );

	VarManager& 	var = VarManager::getInstance();
	st_obs			obs;
	st_az			azim;
	
	const double OBS_LAT = 48.8566;
	const double OBS_LON = 2.3522;
	const double OBS_ALT = 50.0;
	//-------------------------------------------------
	obs.temp_c = 10.0;
	obs.pressure_hpa = 1013.0;
	
	// Lyon
	obs.lat_deg = (double)	48.8566;
	obs.lon_deg = (double) 2.3522;
	// Aigre
	obs.lat_deg = (double)var.getf( "dLatloc" );
	obs.lon_deg = (double)var.getf( "dLonloc" );


	// 1. Création de la socket UDP (SOCK_DGRAM)
	int sock = socket(AF_INET, SOCK_DGRAM, 0);
	if (sock < 0) {
		log_thread( (char*)"ADS-B Erreur création socket UDP" );
		return;
	}
	logf_thread( (char*)"Socket creer" );

	sockaddr_in addr{};
	addr.sin_family = AF_INET;
	addr.sin_port = htons( iADSB_PORT );
	addr.sin_addr.s_addr = inet_addr( (char*)sADSB_IP.c_str() );

	int enable = 1;
	if (setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(int)) < 0)
	{
		logf_thread((char*)"[ ERREUR ] setsockopt(SO_REUSEADDR) : %s", strerror(errno));
		close(sock);
		return;
	}
	// 2. Écoute sur le port UDP 5005
	if (bind(sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
		logf_thread( (char*)"[ ERREUR ] bind sur le port UDP 5005" );
		close(sock);
		return;
	}

	logf_thread( (char*)"ADS-B Ecoute du relais Python sur UDP %s:%d...", sADSB_IP.c_str(), iADSB_PORT );

	string target_hex = "";
	

	// 3. Réception des trames envoyées par relais_adsb.py
	char buf[512];
	int oldNb = listPlanes.size();
	
	sCurrent = "";// mapPlanes.begin();
	
	struct pollfd pfd = { sock, POLLIN, 0 };

	while (bThread_adsb)
	{
		// Attend au maximum 200 ms qu'une trame UDP arrive (0% CPU au repos)
		int ret = poll(&pfd, 1, 200);
		if (ret <= 0 || !(pfd.revents & POLLIN)) {
			continue; // Revérifie while (bThread_adsb) toutes les 200 ms
		}

		ssize_t n = recvfrom(sock, buf, sizeof(buf) - 1, 0, nullptr, nullptr);
		if (n <= 0) continue;

		buf[n] = '\0';
		stringstream ss(buf);
		string hex, callsign, lat_s, lon_s, alt_s, gs_s, track_s, vz_s;

		//log( (char*)buf );
		// Format envoyé par relais_adsb.py : hex,callsign,lat,lon,alt_m
		if (getline(ss, hex, ',') &&
			getline(ss, callsign, ',') &&
			getline(ss, lat_s, ',') &&
			getline(ss, lon_s, ',') &&
			getline(ss, alt_s, ',') &&
			getline(ss, gs_s, ',') &&
			getline(ss, track_s, ',') &&
			getline(ss, vz_s))
		{
			{
				lock_guard<mutex> lock(mtxPlanes);
				struct plane p;

				//if ( !mapPlanes.contains( callsign ) )
				if ( mapPlanes.find( callsign ) == mapPlanes.end() )
				{
					mapPlanes[callsign] = new plane;
				}

				mapPlanes[callsign]->callsign	= callsign;
				mapPlanes[callsign]->lat		= stod(lat_s);
				mapPlanes[callsign]->lon		= stod(lon_s);
				mapPlanes[callsign]->alt_m		= stod(alt_s);
				mapPlanes[callsign]->v_kmh		= stod(gs_s) * 3.6;
				mapPlanes[callsign]->vz_ms		= stod(vz_s);
				mapPlanes[callsign]->cap		= stod(track_s);
				mapPlanes[callsign]->update	= true;
				
				p = *(mapPlanes[callsign]);
				computePlaneSkyPos( obs, OBS_ALT, mapPlanes[callsign] );
			}
		}
		// reception de END (fin de liste)
		else
		{
			st_eq			eq;
			bool			bSelect = false;
			{
				lock_guard<mutex> lock(mtxPlanes);
				
				struct plane p;

				// Efface les avions avec update == false
				for (auto it = mapPlanes.begin(); it != mapPlanes.end();)
				{
					if ( it->second->update == false )
					{
						string s = it->second->callsign;
						
						logf_thread( (char*)"Efface : %s ", s.c_str()  );
						delete it->second;
						it = mapPlanes.erase( it );
					}
					else
					{
						++it;
					}
				}        
				
				if ( oldNb != mapPlanes.size() )
				{
					listPlanes.clear();
					for( auto i=mapPlanes.begin(); i!=mapPlanes.end(); i++ )
					{
						struct plane* p = i->second;
						buildString( p, buf, sizeof(buf) );
						listPlanes.push_back( string(buf) );
					}
				}
				else
				{
					int ii=0;
					for( auto i=mapPlanes.begin(); i!=mapPlanes.end(); i++, ii++ )
					{
						struct plane* p = i->second;
						buildString( p, buf, sizeof(buf) );
						listPlanes[ii] =  string(buf);
					}
				}
				panelTelescope->updateList( &listPlanes );
				oldNb = mapPlanes.size();

				// Calcul la position ad, dc ^pôur l'invoyer a stellarium
				for (auto it = mapPlanes.begin(); it != mapPlanes.end(); it++)
					it->second->update = false;
				
				
				if ( mapPlanes.size() != 0 )
				{			
					if ( sCurrent == "" )		    	sCurrent = mapPlanes.begin()->second->callsign;

					if ( mapPlanes.size() == 1 || mapPlanes.find(sCurrent) != mapPlanes.end() )
					{
						struct plane p;

						if (mapPlanes.size() == 1 )		p = *( mapPlanes.begin()->second );
						else							p = *( mapPlanes[sCurrent] );

						st_gps			gps_avion	= { p.lat, p.lon, p.alt_m }; 
						double			jd			= julian_now();

						eq =  gpsToEquatorial(obs, 60.0, gps_avion, jd);
						
						bSelect = true;
						
					}
					else
					{
						sCurrent = "";
					}
				}
				else 
				{
					sCurrent = "";
				}
			} // mutex mtxPlanes

			if (  bSelect )
			{
				changeADstatus( eq.ad );
				changeDCstatus( eq.dc );
				Serveur_mgr::getInstance().writeStellarium( eq.ad, eq.dc );
				
				auto it = mapPlanes.find(sCurrent);

				if (it != mapPlanes.end()) {
					int indice = distance(mapPlanes.begin(), it);
					plane* p = it->second;
					buildString( p, buf, sizeof(buf) );
					string str = string(buf);
					panelTelescope->setCurrentList( indice );
					panelTelescope->setCurrent( str );
				}
        				
			}
		}
		
	}

	close(sock);
	logf_thread( (char*)"Fin du thread ADSB" );
	return;
}
//--------------------------------------------------------------------------------------------------------------------
//
//
//--------------------------------------------------------------------------------------------------------------------
void Adsb::start()
{
	bThread_adsb = true;
	
	log_thread( (char*)"Lancement ADS-B" );
	thAdsb = thread( &Adsb::loop, this );
	thAdsb.detach();
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Adsb::stop()
{
	bThread_adsb = false;
	panelTelescope->updateList( NULL );
	panelTelescope->setCurrentList( -1 );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
bool Adsb::status()
{
	return bThread_adsb;
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Adsb::next()
{
	logf( (char*)"Adsb::next() ADS-B %d avions ", mapPlanes.size() );
	if ( mapPlanes.size() == 0 )			return;
	
	lock_guard<mutex> lock(mtxPlanes);

	if ( sCurrent == "" )		    	sCurrent = mapPlanes.begin()->second->callsign;
	else
	{
		auto it = mapPlanes.find( sCurrent );
		if ( it != mapPlanes.end() )
		{
			++it;
			if ( it == mapPlanes.end() )	it = mapPlanes.begin();

			sCurrent = it->second->callsign;
			struct plane * p = mapPlanes[sCurrent];
			
			logf( (char*)"|  avion : %s   lat: %lf  lon: %lf", sCurrent.c_str(), p->lat, p->lon );

			st_obs			obs;
			
			// Aigre
			obs.lat_deg = (double)VarManager::getInstance().getf( "dLatloc" );
			obs.lon_deg = (double)VarManager::getInstance().getf( "dLonloc" );
			
			
			st_eq			eq;
			double			jd			= julian_now();
			double			alt_m		= 60.0;
			st_gps			gps_avion	= { p->lat, p->lon, p->alt_m }; 

			eq =  gpsToEquatorial(obs, 60.0, gps_avion, jd);

			changeADstatus( eq.ad );
			changeDCstatus( eq.dc );
			Serveur_mgr::getInstance().writeStellarium( eq.ad, eq.dc );
			
		}        
		
	}
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Adsb::print_List()
{
	lock_guard<mutex> lock(mtxPlanes);

	if ( sCurrent.empty() || mapPlanes.find(sCurrent) == mapPlanes.end() ) {
		logf_thread((char*)"Adsb::print_List() liste vide aucun ou courant inconnu");
		return;
	}
	logf_thread( (char*)"Adsb::print_List() ADS-B %d avion(s)", mapPlanes.size() );
	
	for( auto it=mapPlanes.begin(); it!= mapPlanes.end(); it++ )
	{
		struct plane * p = it->second;
		logf_thread( (char*)"%s   \t-> lat: %0.3lf\tlon: %0.3lf\tHt:%0.3lf\tDst:%0.3lf", 
									p->callsign.c_str(), p->lat, p->lon, p->elev_deg, p->dist_km );
	}        
		
	logf_thread( (char*)"Avion courant : %s", mapPlanes[sCurrent]->callsign.c_str() );
	
}
//--------------------------------------------------------------------------------------------------------------------
//
// Recherche et sélectionne l'avion le plus haut dans le ciel (sans verrouiller mtxPlanes).
// Précondition : l'appelant doit déjà détenir le verrou sur `mtxPlanes`.
//
//--------------------------------------------------------------------------------------------------------------------
void Adsb::selectHighestUnlocked()
{
	// Si aucun avion n'est suivi actuellement, on réinitialise la cible courante
	if ( mapPlanes.empty() ) {
		sCurrent = "";
		return;
	}

	double max_elev = -999.0;       // Élévation maximale trouvée jusqu'ici (en degrés)
	string best_callsign = ""; // Indicatif de l'avion correspondant

	// Parcours de tous les avions actifs pour trouver celui qui a la plus grande hauteur au-dessus de l'horizon
	for ( const auto& [nom, pl] : mapPlanes ) {
		if ( pl->elev_deg > max_elev ) {
			max_elev = pl->elev_deg;
			best_callsign = nom;
		}
	}

	// Mise à jour de la cible courante et affichage des coordonnées horizontales dans le log
	if ( !best_callsign.empty() ) {
		sCurrent = best_callsign;
		struct plane* p = mapPlanes[sCurrent];
		logf_thread( (char*)"[ADS-B] Cible la plus haute : %s (El: %.1f deg, Az: %.1f deg, Dist: %.1f km)",
					 p->callsign.c_str(), p->elev_deg, p->azim_deg, p->dist_km );
	}
}

//--------------------------------------------------------------------------------------------------------------------
//
// Sélectionne l'avion le plus haut dans le ciel (version thread-safe).
// Peut être appelée directement depuis l'interface graphique ou un raccourci clavier.
//
//--------------------------------------------------------------------------------------------------------------------
void Adsb::selectHighest()
{
	// Verrouillage du mutex le temps de parcourir la map `mapPlanes` et de modifier `sCurrent`
	lock_guard<mutex> lock(mtxPlanes);
	selectHighestUnlocked();
}
//--------------------------------------------------------------------------------------------------------------------
//
// Fabrique la chaine de caracte
// avec toute les donnees 
//
//--------------------------------------------------------------------------------------------------------------------
void Adsb::buildString( plane* p, char* pStr, int nStr )
{
	snprintf( pStr, nStr, "%s   \t-> lat: %0.2lf  \tlon: %0.2lf  \tHt: %0.2lf\tDst: %0.1lfkm", 
					p->callsign.c_str(), p->lat, p->lon, p->elev_deg, p->dist_km );
}
//--------------------------------------------------------------------------------------------------------------------
//
//
//--------------------------------------------------------------------------------------------------------------------
void Adsb::select( int n )
{
	lock_guard<mutex> lock(mtxPlanes);
	int i = 0;
	for( auto it=mapPlanes.begin(); it!=mapPlanes.end(); it++ )
	{
		if ( n == i )
		{
			struct plane * p = it->second;
			
			logf( (char*)"|  avion : %s   lat: %lf  lon: %lf", p->callsign.c_str(), p->lat, p->lon );

			st_obs			obs;
			
			// Aigre
			obs.lat_deg = (double)VarManager::getInstance().getf( "dLatloc" );
			obs.lon_deg = (double)VarManager::getInstance().getf( "dLonloc" );
			
			
			st_eq			eq;
			double			jd			= julian_now();
			double			alt_m		= 60.0;
			st_gps			gps_avion	= { p->lat, p->lon, p->alt_m }; 

			eq =  gpsToEquatorial(obs, 60.0, gps_avion, jd);

			changeADstatus( eq.ad );
			changeDCstatus( eq.dc );
			Serveur_mgr::getInstance().writeStellarium( eq.ad, eq.dc );
			sCurrent = p->callsign;
			break;
		}
		i++;
	}
}


/*

//--------------------------------------------------------------------------------------------------------------------
// Envoie les corrections iso-angulaires (en minutes d'arc) au script Python relais_iss.py via UDP 5006
//--------------------------------------------------------------------------------------------------------------------
void Adsb::send_iss_offsets(double along_arcmin, double cross_arcmin)
{
	int s = socket(AF_INET, SOCK_DGRAM, 0);
	if (s < 0) return;

	sockaddr_in dest{};
	dest.sin_family = AF_INET;
	dest.sin_port = htons(5006); // Port de commande du relais ISS
	dest.sin_addr.s_addr = inet_addr(ADSB_IP.c_str());

	char msg[64];
	snprintf(msg, sizeof(msg), "OFFSET=%.2f,%.2f\n", along_arcmin, cross_arcmin);

	sendto(s, msg, strlen(msg), 0, (struct sockaddr*)&dest, sizeof(dest));
	close(s);
}





*/












/*



#include <cmath>

// --- VARIABLES GLOBALES DE CORRECTION EN DIRECT ---
// Modifiables à tout moment via votre clavier / interface C++
double g_lead_time_sec = 0.12;   // Avance en secondes (ex: +0.02s par appui)
double g_cross_track_m = 0.0;    // Décalage latéral en mètres (droite +, gauche -)

struct PredictedTarget {
    double lat;
    double lon;
    double alt_m;
};
*/
/**
 * Extrapole la position de l'ISS à partir de la dernière trame UDP reçue,
 * en tenant compte :
 *  - du temps écoulé depuis la réception du paquet (dt_since_packet)
 *  - de l'avance souhaitée (g_lead_time_sec)
 *  - du décalage latéral (g_cross_track_m)
 */
/*
PredictedTarget computeAnticipatedISS(
    double lat_deg, double lon_deg, double alt_m,
    double gs_ms, double track_deg, double vz_ms,
    double dt_since_packet // Temps écoulé depuis la réception UDP (0.0 si calcul immédiat)
) {
    const double DEG2RAD = M_PI / 180.0;
    const double RAD2DEG = 180.0 / M_PI;
    // Rayon terrestre + altitude courante de l'ISS
    const double R_orbit = 6371000.0 + alt_m;

    // 1. Temps total d'anticipation (âge du paquet + avance de compensation)
    double total_dt = dt_since_packet + g_lead_time_sec;

    // 2. Distance parcourue le long de la trajectoire (mètres)
    double dist_along = gs_ms * total_dt;

    // 3. Déplacement combiné (longitudinal + latéral) sur la sphère
    double lat1 = lat_deg * DEG2RAD;
    double lon1 = lon_deg * DEG2RAD;
    double bearing = track_deg * DEG2RAD;

    // Avancée le long du cap (along-track)
    double ang_along = dist_along / R_orbit;
    double lat_mid = std::asin(
        std::sin(lat1) * std::cos(ang_along) +
        std::cos(lat1) * std::sin(ang_along) * std::cos(bearing)
    );
    double lon_mid = lon1 + std::atan2(
        std::sin(bearing) * std::sin(ang_along) * std::cos(lat1),
        std::cos(ang_along) - std::sin(lat1) * std::sin(lat_mid)
    );

    // Décalage perpendiculaire à la trajectoire (cross-track : +90° vers la droite)
    double final_lat = lat_mid;
    double final_lon = lon_mid;
    if (std::abs(g_cross_track_m) > 0.1) {
        double bearing_perp = bearing + (M_PI / 2.0);
        double ang_cross = g_cross_track_m / R_orbit;
        final_lat = std::asin(
            std::sin(lat_mid) * std::cos(ang_cross) +
            std::cos(lat_mid) * std::sin(ang_cross) * std::cos(bearing_perp)
        );
        final_lon = lon_mid + std::atan2(
            std::sin(bearing_perp) * std::sin(ang_cross) * std::cos(lat_mid),
            std::cos(ang_cross) - std::sin(lat_mid) * std::sin(final_lat)
        );
    }

    // 4. Altitude extrapolée
    double final_alt = alt_m + (vz_ms * total_dt);

    return {
        final_lat * RAD2DEG,
        final_lon * RAD2DEG,
        final_alt
    };
}
*/






