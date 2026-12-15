#ifndef MAIN_H
#define MAIN_H



#include <GL/glew.h>
#include <GL/freeglut.h>

#include <stdio.h>
#include <stdarg.h>

#include <fstream>
#include <iostream>
#include <string>
#include <getopt.h>
#include <thread>
#include <time.h>
#include <atomic>

#include "MathAstro.h"
#include <WindowsManager.h>
#include "button_callback.h"


class AlertBox;
class PanelEnregistre;
class PanelTelescope;
class PanelCourbe;
class Catalog;
class PanelCapture;
class PanelStdOut;
class Pleiade;



#define BOOL2STR(b) b?(char*)"true":(char*)"false"


#define GLUT_ACTIVE_CTRL_ALT		(GLUT_ACTIVE_CTRL|GLUT_ACTIVE_ALT)
#define GLUT_ACTIVE_SHIFT_CTRL_ALT	(GLUT_ACTIVE_SHIFT|GLUT_ACTIVE_CTRL|GLUT_ACTIVE_ALT)

//--------------------------------------------------------------------------------------------------------------------
#define INIT_VARF( __var__, __val__ )		if ( !var.existe(#__var__) )		var.set( #__var__, (float)__val__ );
#define INIT_VARI( __var__, __val__ )		if ( !var.existe(#__var__) )		var.set( #__var__, (int)__val__ );
#define INIT_VARB( __var__, __val__ )		if ( !var.existe(#__var__) )		var.set( #__var__, (bool)__val__ ); 
//------------------------------------------------------------
//  !!!!!   ATTENTION   !!!!!!!!!!
// Pour une string val ne peut etre qu'une variable
//------------------------------------------------------------
#define INIT_VARS( __var__, __val__ )		if ( !var.existe(#__var__) )		var.set( #__var__, (string&)__val__ ); 

#define CHRG_VARF( __var )				__var =	var.getf( #__var );
#define CHRG_VARI( __var )				__var =	var.geti( #__var );
#define CHRG_VARB( __var )				__var =	var.getb( #__var );
#define CHRG_VARS( __var )				__var =	*var.gets( #__var );

#define LOAD_VARF( __VAR, __VAL )		if ( !var.existe( #__VAR ) )	var.set( #__VAR, (float)__VAL );  \
										__VAR =	var.getf( #__VAR );
#define LOAD_VARI( __var, __val )		if ( !var.existe( #__var) )		var.set( #__var, (int)__val ); \
										__var =	var.geti( #__var );
#define LOAD_VARB( __var, __val )		if ( !var.existe( #__var) )		var.set( #__var, (bool)__val ); \
										__var =	var.getb( #__var );
#define LOAD_VARS( __var, __val )		if ( !var.existe( #__var) )		var.set( #__var, (string&)__val ); \
										__var =	*var.gets( #__var );

//-----------------------------------------------------------------
#define COLOR_GREY			0x404040FF
#define COLOR_WHITE			0xFFFFFFFF

#ifdef MAIN_CPP
	vcf4 cNoir		= vcf4( 0.0, 0.0, 0.0, 1.0);
	vcf4 cBlanc		= vcf4( 1.0, 1.0, 1.0, 1.0);

	vcf4 cGrisF		= vcf4( 0.2, 0.2, 0.2, 1.0);
	vcf4 cGris		= vcf4( 0.5, 0.5, 0.5, 1.0);
	vcf4 cGrisC		= vcf4( 0.8, 0.8, 0.8, 1.0);

	vcf4 cRougeF	= vcf4( 0.6, 0.0, 0.0, 1.0);
	vcf4 cRouge		= vcf4( 1.0, 0.0, 0.0, 1.0);
	vcf4 cRougeC	= vcf4( 0.4, 0.0, 0.0, 1.0);

	vcf4 cVertF		= vcf4( 0.0, 0.6, 0.0, 1.0);
	vcf4 cVert		= vcf4( 0.0, 1.0, 0.0, 1.0);
	vcf4 cVertC		= vcf4( 0.5, 1.0, 0.5, 1.0);

	vcf4 cBleuF		= vcf4( 0.0, 0.0, 0.6, 1.0);
	vcf4 cBleu		= vcf4( 0.0, 0.0, 1.0, 1.0);
	vcf4 cBleuC		= vcf4( 0.4, 0.6, 1.0, 1.0);

	vcf4 cOrangeF	= vcf4( 0.5, 0.2, 0.0, 0.8);
	vcf4 cOrange	= vcf4( 1.0, 0.5, 0.0, 0.8);
	vcf4 cOrangeC	= vcf4( 1.0, 0.7, 0.0, 0.8);

	vcf4 cJauneF	= vcf4( 0.6, 0.6, 0.0, 1.0);
	vcf4 cJaune		= vcf4( 1.0, 1.0, 0.0, 1.0);
	vcf4 cJauneC	= vcf4( 1.0, 1.0, 0.4, 1.0);

	vcf4 cMagentaF	= vcf4( 0.5, 0.0, 0.45, 1.0);
	vcf4 cMagenta	= vcf4( 1.0, 0.0, 0.85, 1.0);
	vcf4 cMagentaC	= vcf4( 1.0, 0.5, 0.92, 1.0);
	vcf4 cMagentaCC	= vcf4( 1.0, 0.7, 0.98, 1.0);

	vcf4 cWhite		= vcf4( 1.0, 1.0, 1.0, 1.0);
#else
	extern	vcf4 cNoir;
	extern	vcf4 cBlanc;

	extern	vcf4 cGrisF;
	extern	vcf4 cGris;
	extern	vcf4 cGrisC;

	extern	vcf4 cRougeF;
	extern	vcf4 cRouge;
	extern	vcf4 cRougeC;

	extern	vcf4 cVertF;
	extern	vcf4 cVert;
	extern	vcf4 cVertC;

	extern	vcf4 cBleuF;
	extern	vcf4 cBleu;
	extern	vcf4 cBleuC;

	extern	vcf4 cOrangeF;
	extern	vcf4 cOrange;
	extern	vcf4 cOrangeC;

	extern	vcf4 cJauneF;
	extern	vcf4 cJaune;
	extern	vcf4 cJauneC;

	extern	vcf4 cMagentaF;
	extern	vcf4 cMagenta;
	extern	vcf4 cMagentaC;
	extern	vcf4 cMagentaCC;

	extern	vcf4 cWhite;
#endif




using namespace std;

struct hms
{
	double   h;
	double   m;
	double   s;
};

struct dms
{
	double   d;
	double   m;
	double   s;
};

struct etoile
{
	struct hms  ad;
	struct dms  dec;
};

struct sky_point
{
	double   xAverage;
	double   yAverage;
	double   ponderation;
	double   x;
	double   y;
	bool     found;
};

struct readBackground
{
	atomic<bool>            bReadError;
	atomic<unsigned int>    w;
	atomic<unsigned int>    h;
	atomic<unsigned int>    d;
	atomic<GLubyte*>        ptr;
};
typedef struct readBackground       rb_t;

#ifndef MAIN_CPP

	extern int						widthScreen;
	extern int						heightScreen;

	extern bool						bPng;
	extern bool						bFull;
	extern bool						bSuivi;
	extern bool						bModeManuel;
	extern bool						bNuit;
	extern bool						bDebug;
	extern bool						bArretUrgence;



	extern bool						bPanelHelp;
	extern bool						bPanelResultat;
	extern bool						bPanelCourbe;
	extern bool						bPanelStdOut;
	extern bool						bPanelSerial;
	extern bool						bPanelEnregistre;
	extern bool						bAfficheVec;
	extern bool						bMouseDeplace;
	extern bool						bMouseDeplaceVers;
	extern bool						bFileBrowser;
	extern bool						bStellarium;
	extern bool						bArduino;
	extern bool						bPleiade;
	extern bool						bSauve;
	extern atomic<bool>             bOneFrame;
	extern atomic<bool>             bPause;
	extern bool                     bSimu;
	extern bool                     bAffCentre;
	extern bool                     bAffSuivi;
	extern bool                     bSound;
	extern bool                     bAsservissement;
	extern bool                     bCentrageSuivi;
	extern bool                     bDesactiveLog;
	extern bool						bAffColimation;
	extern bool						bAffFindStar;
	extern bool						bGmagChange;
	extern bool						bAffIconeCapture;
	extern bool						bPleiadeVizier;
	extern bool						bCoordHoriz;
	extern bool						bAffFitsCorrection;
	
	extern vcf4						cBleu;
	extern vcf4						cRouge;
	extern vcf4						cVert;
	extern vcf4						cOrange;
	extern vcf4						cGris;
	extern vcf4						cRougeC;

	
	extern int                      width;
	extern int                      height;

	extern double					xSuivi;
	extern double					ySuivi;
	extern double					xSuivi0;
	extern double					ySuivi0;
	extern double					xSuivi1;
	extern double					ySuivi1;
	extern double					xSuiviSvg;
	extern double					ySuiviSvg;
		
	extern int                      xClick;
	extern int                      yClick;
		
	extern vector<vector<vec2> * >  t_vTrace;
	extern bool                     bAffTrace;
	extern bool                     bRecTrace;
	extern vcf4                     colorTraces[];

	extern bool                     bInverseCouleur;
	extern double					fLimitCorrection0;
	extern double					fLimitCorrection1;
	extern double					fTimeCorrection;

	extern double					fTimeMili;
	
	extern Pleiade*					pPleiade;
	extern PanelWindow *			panelHelp;
	extern PanelTelescope *			panelTelescope;
	extern PanelCourbe *			panelCourbe;
	extern PanelText*				pCamFilename;
	extern PanelText*				pRef;
	extern PanelText*				pEtoile;
	extern PanelText*				pEcart;
	extern PanelText*				pCoordSuivi;
	extern PanelText*				pSuivi;
	extern PanelText*				pArduino;
	extern PanelText*				pStellarium;
	extern PanelText*				pPas;
	extern PanelText*				pDeplacement;
	extern PanelText*				pRacket;
	extern PanelText*				pAD;
	extern PanelText*				pDC;
	extern PanelText*				pAsservi;
	extern PanelText*				pFramesCapture;
	
	extern PanelText*				pHertz;
	extern PanelText*				pFPS;

	extern PanelText *				pAlpha;
	extern PanelText *				pDelta;
	extern PanelText *				pAzi;
	extern PanelText *				pHau;
	
	
	extern PanelEnregistre*			panelEnregistre;
	#ifndef PANELCOURBE_CPP
	extern PanelCourbe*             panelCourbe;
	extern PanelWindow*             panelResultat;
	#endif
	extern PanelSimple *       		panelStatus;
	
	#ifndef PANEL_STDOUT_CPP
	extern PanelStdOut*				panelStdOut;
	#endif
	
	extern PanelText*				pCoordSuivi;
	extern PanelText*				pFramesCapture;


	extern int						posStatusX;
	
	extern ivec2					vMouse;
	extern vec3                     vecAD[2];
	extern vec3                     vecDC[2];
	extern vec3                     vDepl[2];

	extern double                   dPasSideral;
	extern bool                     bSauve;
	extern string                   filenameSauve;

	extern int                      iDisplayfft;
	extern bool                     bDisplayfftX;
	extern bool                     bDisplayfftY;

	extern int                      iDisplayCourbe;
	extern bool                     bDisplayCourbeX;
	extern bool                     bDisplayCourbeY;
	extern double                   dErr;

	extern double                   filtre;

	extern double                   Xref;
	extern double                   Yref;
	extern double                   ZrefX;
	extern double                   ZrefY;
	extern double                   Wref;
	extern bool                     bAffCatalog;
	extern bool                     bAffStar;
	extern Catalog                  vizier;
	
	extern bool						bArduino;
	extern int						iGlutModifier;
	
	extern st_eq					pos_telescope;
	extern double					fTimerArduino;
	extern double					fTimeCpt;
	
	extern mat3						mChange;

	extern vector<AlertBox*>		tAlert;

	
	extern string					sHome;
	extern string					workDirCaptures;
	extern string					workDirSauveCourbe;
	extern string					workDirFileBrowser;
	extern string					filenameSauve;
	extern string					workDirFits;

	extern double					dLatloc;
	extern double					dLonloc;
	
#endif

//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
class Capture;
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
class CallbackSauveGuidage : public ButtonCallBack
{
public :
	virtual     void    callback( bool, int, char* );
};
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
class CallbackChargeGuidage : public ButtonCallBack
{
public :
	virtual     void    callback( bool, int, char* );
};
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
class CallbackFileBrowser : public ButtonCallBack
{
public :
	virtual     void    callback( bool, int, char* );
};
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
class CallbackFits : public ButtonCallBack
{
public :
	virtual     void    callback( bool, int, char* );
};
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
//--------------------------------------------------------------------------------------------------------------------
extern CallbackSauveGuidage    cb_sguidage;
extern CallbackChargeGuidage   cb_cguidage;
extern CallbackFileBrowser     cb_file_browser;
extern CallbackFits            cb_fits;
//--------------------------------------------------------------------------------------------------------
void				arret_urgence();
void				sound_alert();
void				commandePolaris();
void				commandeStellarium();
void				commandeAsiStudio();
void				commande_magnitude( string );
void				testCreerDir( char* );

void                vizierLoadStars( string, double, double );
void                vizierLoadStars( string );
void                vizierLoadStars( Catalog*, string, double, double );
void                vizierLoadStars( Catalog*, string );
void				vizier_capture_load_stars( Catalog*, string, PanelCapture* );

void 				get_info_arduino();
string              get_basename(string);
unsigned int        get_color(vcf4);
bool                fexists(const char *sFilename);
bool                isPleiade();

void                callback_enregistre(bool, int, char*);
void                callback_enregistre_cam(char*);
void                callback_charge_cam(char*);

vector<string>      split (string s, string delimiter);

void                captureOnTop(Capture*);

void                ferme_file_browser();
void                updatePanelPause();
void                updatePanelPause(bool);

string              getCurrentDirectory();
void                setCurrentDirectory(string);
void                charge_image( string, string );

void                alertBox( string mes );
void                alertBoxQuit();

int                 getScreenDX();
int                 getScreenDY();

int                 getWidth();
int                 getHeight();

vector<string>&     getExclude();
double				hms2rad( struct hms& );
char*				deg2str_hms(double, char*, int);
double				dms2rad( struct dms& );
char*				deg2str_dms(double, char*, int);

void				rad2hms( double, struct hms& );
void				rad2dms( double, struct dms& );
void				deg2hms( double, struct hms& );
void				deg2dms( double, struct dms& );

void                glVecAD();
void                glVecDC();
void                glCercle(int x, int y, int rayon);
void                glCarre( int x,  int y,  int dx,  int dy );
void                glCroix( int x,  int y,  int dx,  int dy );
void                displayGLCourbe(void);
void                displayGLCamera_cb(void);
void                glEchelle();

void                displayGLTrace();
void                displayGLnuit_CB();
void                displayResultat_CB(void);
void                displayCourbe(void);

int                 getOffset( int x, int y, int width );
void                screen2tex( int& x, int& y );
void                tex2screen( int& x, int& y);

double				getSkyPointColorR(int offset);
double				getSkyPointColorG(int offset);
double				getSkyPointColorB(int offset);
double				getSkyPointColorL(int offset);
void                updatePanelResultat(double x, double y, double mag);
void				getSkyPointLine(struct sky_point* point, int x, int y, int size);
double				getLumMax(int offset, double max );
double				getLum(int offset );
void				findSkyPoint(struct sky_point* point, int X, int Y, int size);
void				rechercheSkyPoint( int x, int y);

void				getSkyPoint(struct sky_point*, int, int, int);



void				status_nuit(unsigned long color );

void                change_fov( void );
void				displayGL(void);
void				reshapeGL(int newWidth, int newHeight);

void                reset_camera(void);
void                write_image(void);
void                son(string);

void                changeHertzStatus(double);
void                arduinoOnline(bool);
void                changeJoy(int, int);
void                changeJoy(double, double);
void                changeADstatus(double);
void                changeDCstatus(double);
void                computeMatrix();

void                sauve(void);
void                charge_guidage(string);
void                sauve_traces(void);
void                charge_traces(void);
void                suivi(void);
void                charge_fits(string);

void                getSuiviParameter();

void				idleGL(void);
void				print_all_panels(void);
void				quit(void);
void				initGL(int argc, char **argv);
void				rotateVisible();

void				glutMouseFunc(int button, int state, int x, int y);
void				glutMotionFunc(int x, int y);
void				glutPassiveMotionFunc(int x, int y);

void                onTop();
void                resizeHelp  (int width, int height);
void                resizeControl(int width, int height);
void                resizeCourbe(int width, int height);
void                setColor();

void				CreateResultat();
void				createControlID(PanelSimple * p, int x, int y, char* str);
void				createControlIDbyID(PanelSimple * p, int x, int y, char* str, int id);
void				CreateHelp();
void				CreateStatus();
void				CreateStdOut();
void				CreateAllWindows();

void				usage(FILE *fp, int argc, char **argv);

void                displayGL(void);

void                changeDec(bool);
void                changeAsc(bool);
void                changeSui(bool);
void                changeJoy(bool);
bool                getJoy();
void                changeRetourPos(bool);

void                log_tab( bool );
void                log( char *);
void                logf( char *, ...);
void                log_thread( char *);
void                logf_thread( char *, ...);
void				log_thread_aff();
void                parse_option( int argc, char**argv );
void                parse_option_size( int argc, char**argv );
int                 main(int argc, char **argv);


//
//  satatus.cpp
//
void setAsservissement(void);
void set_mode(bool);
void inverse_texture(PanelButton *, bool, string);
void set_courbe();

void idleStatus();

#endif
