#ifndef ADSB_H
#define ADSB_H 1

#include <mutex>

#include "Singleton.h"
#include "main.h"

using namespace std;



SINGLETON_BEGIN( Adsb )

public:
//--------------  	Structure
	struct plane
	{
		string			callsign;
		double			lon;
		double			lat;
		double			alt_m;
		double			v_kmh;
		double			vz_ms;
		double			cap;
		double			dist_km = 0.0; // Distance sol par rapport à l'observatoire (km)
		double			elev_deg = 0.0; // Hauteur au-dessus de l'horizon (degrés)
		double			azim_deg = 0.0; // Azimut (degrés, 0° = Nord, 90° = Est)
		bool			update;
	 };
	 
//--------------  Fonctions prototypes

	void				computePlaneSkyPos(const st_obs&, double, struct plane*);
	void				loop();
	void				start();
	void				stop();
	bool				status();
	
	void				next();
	void				print_List();
	void				selectHighestUnlocked();
	void				selectHighest();
	void				select( int i );

//--------------  DATA
protected:
						Adsb();
//						~Adsb()							{ DestroyInstance(); }
		
	thread				thAdsb;
	bool				bThread_adsb					= false;
	map<string, plane*>	mapPlanes;
	string 				sCurrent							= "";
	string				sADSB_IP;
	int					iADSB_PORT;
	mutex				mtxPlanes;
	vector<string>		listPlanes;
	void				buildString( plane*, char*, int );


SINGLETON_END()

#endif


