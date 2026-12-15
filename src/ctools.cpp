#define CTOOLS_CPP

#include <sys/time.h>
#include <time.h>
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
#include "main.h"
#include "var_mgr.h"
#include "connexion_mgr.h"
#include "serveur_mgr.h"
#include "lx200.h"
#ifndef TARGET_ARM
	#include "synscan.h"
#endif
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void testCreerDir( char* pathname )
{
	struct stat 	buf;

	if ( mkdir( pathname, 0755 ) != 0 )
	{
		switch( errno ) {
		case EEXIST:
			logf( (char*)"Le dossier \"%s\" existe", pathname );
			break;
		default:
			logf( (char*)"[ ERREUR ] Probleme avec le dosier \"%s\"", pathname );
			break;
		}
	}
	else
		logf( (char*)"Le dossier \"%s\" a ete cree", pathname );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
bool test_dir( char* pathname )
{
	struct stat 	buf;

	if ( stat( pathname, &buf ) != 0 )
	{
		logf( (char*)"Le dossier \"%s\" n'existe pas", pathname );
		return false;
	}
	logf( (char*)"Le dossier \"%s\" existe", pathname );
	return true;
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
string get_basename( string s)
{
	int pos = -1;
	string r = string(s);
	while( pos=r.find("/") != string::npos )
	{
		r  = r.substr(pos);
		pos = -1;
	}
	if ( pos == -1|| r.length() == 0 )  return s;
	return r;
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
unsigned int get_color( vcf4 v )
{
	unsigned int r = v.x *255.0;
	unsigned int g = v.y *255.0;
	unsigned int b = v.z *255.0;
	unsigned int a = v.w *255.0;

	return r<<24 | g<<16 | b<<8 | a;
}
//-------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
bool fexists(const char *sFilename)
{
  ifstream ifile(sFilename);
  return (bool)ifile;
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
vector<string> split (string s, string delimiter)
{
	size_t pos_start = 0, pos_end, delim_len = delimiter.length();
	string token;
	vector<string> res;

	while ((pos_end = s.find (delimiter, pos_start)) != string::npos) {
		token = s.substr (pos_start, pos_end - pos_start);
		pos_start = pos_end + delim_len;
		if ( token.size() != 0 )
			res.push_back (token);
	}

	res.push_back (s.substr (pos_start));
	return res;
}
//--------------------------------------------------------------------------------------------------------------------
//
// Force le lancement de la commande 'g' sur arduino 
// voir idleGL()
//
//--------------------------------------------------------------------------------------------------------------------
void get_info_arduino()
{
	fTimerArduino = 9.0;
	logf_thread ( (char*)"main.c::get_info_arduino() fTimer = %0.2f", fTimerArduino );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
double hms2rad(struct hms& HMS)
{
	return (HMS.h + HMS.m/60.0 + HMS.s/3600.0) / 12.0*M_PI;
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
double dms2rad(struct dms& DMS)
{
	double signe = 1.0;
	if ( DMS.d < 0.0 )		signe = -1.0;		
	return signe*(abs(DMS.d) + DMS.m/60.0 + DMS.s/3600.0) / 180.0*M_PI;
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void rad2hms(double r, struct hms& HMS)
{
	double sign = 1.0;
	double hDouze = 0.0;
	if ( r<0.0 )
	{
		sign = -1.0;
		//r *=-1.0;
		hDouze = 24.0;
	}
	double h = hDouze + (r / M_PI * 12.0);
	int H = h;
	HMS.h = H;
	
	double m = (h-H) * 60.0;
	//if ( h < 0.0 )  m *= -1.0;
	int M = m;
	HMS.m = M;
	
	double s = (m-M) * 60.0;
	HMS.s = s;
	
	//HMS.h *= sign;
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void rad2dms(double v, struct dms& DMS)
{
	double sign = 1.0;

	if ( v<0.0 )        sign = -1.0;

	double d = abs(v) / M_PI * 180.0;
	int D = d;
	DMS.d = D;
	
	double m = (d-D) * 60.0;
	//if ( d < 0.0 )  m *= -1.0;
	int M = m;
	DMS.m = M;
	
	double s = (m-M) * 60.0;
	DMS.s = s;

	DMS.d *= sign;
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
char* deg2str_hms(double r, char* str, int len)
{
	struct hms 			HMS;
	
	if ( r<0.0 )	r = 360.0 + r;
	
	double h = (r / 360.0 * 24.0);
	int H = h;
	HMS.h = H;
	
	double m = (h-H) * 60.0;
	int M = m;
	HMS.m = M;
	
	double s = (m-M) * 60.0;
	HMS.s = s;
	
	int is = floor(s);
	int cs = floor( (s-(double)is)*100.0);

	snprintf( (char*)str, len, "%02.0lfh%02.0lfm%02d.%02ds", HMS.h, HMS.m, is, cs );

	return str;
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
char* deg2str_dms(double d, char* str, int len)
{
	 struct dms 			DMS;
	 
	double sign = 1.0;

	if ( d<0.0 )
	{
		sign = -1.0;
		d *=-1.0;
	}

	int D = d;
	DMS.d = D;
	
	double m = (d-D) * 60.0;
	//if ( d < 0.0 )  m *= -1.0;
	int M = m;
	DMS.m = M;
	
	double s = (m-M) * 60.0;
	DMS.s = s;

	DMS.d *= sign;
	
	int is = (int)floor(s);
	int cs = (int)floor( (s-(double)is)*100.0);

	snprintf( (char*)str, len, "%02.0lf°%02.0lf'%02d.%02d\"", DMS.d, DMS.m, is, cs );
	return str;
}

//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void deg2dms(double v, struct dms& DMS)
{
	rad2dms( DEG2RAD(v), DMS );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void deg2hms(double v, struct hms& HMS)
{
	rad2hms( DEG2RAD(v), HMS );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void exit_handler()
{
	Serveur_mgr::getInstance().closeAll();
	LX200::getInstance().closeAll();

	#ifndef TARGET_ARM
		SYNSCAN::getInstance().closeAll();
		WindowsManager& wm= WindowsManager::getInstance();
		cout << "Nb Fenetre(s) ouverte(s) : " << wm.getChilds().size() << std::endl;
	#endif

	cout <<"exit_handler()"<< endl;
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
#ifdef TARGET_ARM
void idle()
{
	Serial&			serial			= Serial::getInstance();
	struct timeval 	tv;
	struct tm *		tm;
	double			fOld			= 0.0;
	double			fNew;
	double			fElapsedTime;

	while( 1 )
	{
		
		gettimeofday( &tv, NULL );
		fNew  = (double)tv.tv_usec / 1000000.0;
		fNew += (double)tv.tv_sec;

		fElapsedTime = ( fNew - fOld );
		fOld = fNew;
		fTimeSecond += fElapsedTime;
		fTimeMili += fElapsedTime * 1000.0;



		//logf( (char*)"Time : %.4lf  %0.4lf", fTimeSecond, fElapsedTime );

		serial.idle( fElapsedTime );
		usleep( 20 *1000 );			// 50 Hz
	}
	
}
#endif
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------

