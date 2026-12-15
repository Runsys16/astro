#ifndef PANEL_TELESCOPE_H
#define PANEL_TELESCOPE_H

#include "main.h"



using namespace std;

extern int			iGlutModifier;
class PanelList;

//--------------------------------------------------------------------------------------------------------------------
//
// Dimensions physiques du Perl Bellatrix 200/1000 sur monture équatoriale EQ5 et trépied (en mètres)
//
//--------------------------------------------------------------------------------------------------------------------
#define SIM_TRIPOD_HEIGHT			0.85		// Hauteur tête de trépied
#define SIM_TRIPOD_SPREAD_RAD		0.65		// Écartement des pieds au sol (rayon)
#define SIM_TRIPOD_LEG_RADIUS		0.025		// Rayon d'un tube de pied de trépied
#define SIM_MOUNT_HEAD_H			0.18		// Hauteur embase équatoriale
#define SIM_DEC_OFFSET				0.22		// Distance axe polaire -> centre tube optique
//#define SIM_CW_SHAFT_LEN			0.42		// Longueur barre de contrepoids
#define SIM_CW_SHAFT_LEN			0.42		// Longueur barre de contrepoids
#define SIM_TUBE_RADIUS				0.115		// Rayon extérieur tube 200mm (diamètre 230mm)
#define SIM_TUBE_LEN_FRONT			0.48		// Distance queue d'aronde -> ouverture avant
#define SIM_TUBE_LEN_BACK			0.45		// Distance queue d'aronde -> barillet arrière
#define SIM_SAFETY_MARGIN			0.02		// Marge de sécurité collision (4 cm)

//--------------------------------------------------------------------------------------------------------------------
//
// Définition d'un axe mécanique 3D par deux points vec3 (pour calage sur maillages .obj)
//
//--------------------------------------------------------------------------------------------------------------------
struct SimAxis3D
{
	vec3			st_ptA					= vec3(0.0, 0.0, 0.0);
	vec3			st_ptB					= vec3(0.0, 1.0, 0.0);
};

//--------------------------------------------------------------------------------------------------------------------
//
// Fenêtre 3D de simulation mécanique du télescope intégrée à lib-wmcgl (hérite de PanelWindow)
// Sépare strictement la logique/cinématique dans idle(float) et le rendu OpenGL dans displayGL(float)
//
//--------------------------------------------------------------------------------------------------------------------
class PanelTelescope : public PanelWindow
{
private:
	// État cinématique de la monture (double précision Mathlib)
	double			f64_latitudeDeg			= 45.0;
	double			f64_haDeg				= 0.0;		// Angle horaire mécanique courant (0° = méridien)
	double			f64_decDeg				= 90.0;		// Déclinaison mécanique courante (90° = Pôle Nord)
	double			f64_targetHaDeg			= 0.0;		// Angle horaire cible pour interpolation fluide
	double			f64_targetDecDeg		= 90.0;		// Déclinaison cible pour interpolation fluide
	double			f64_slewSpeedDegSec		= 45.0;		// Vitesse angulaire max de suivi/slew en deg/s
	bool			b_smoothSlew			= false;	// Active le lissage temporel dans idle(float)
	bool			b_siderealTracking		= false;	// Active la dérive sidérale continue (15.041 deg/h)
	int				i32_pierSide			= 1;		// 1 = Ouest (normal), -1 = Est (retourné)
	int				i32_dirHa				= 1;		// Sens de rotation axe horaire (+1 / -1)
	int				i32_dirDec				= 1;		// Sens de rotation axe déclinaison (+1 / -1)

	// Axes mécaniques définis par deux points vec3 dans le repère de repos
	SimAxis3D		st_axisLatRef			= { vec3(0.0, SIM_TRIPOD_HEIGHT + SIM_MOUNT_HEAD_H, 0.0), vec3(1.0, SIM_TRIPOD_HEIGHT + SIM_MOUNT_HEAD_H, 0.0) };
	SimAxis3D		st_axisPolarRef			= { vec3(0.0, SIM_TRIPOD_HEIGHT + SIM_MOUNT_HEAD_H, 0.0), vec3(0.0, SIM_TRIPOD_HEIGHT + SIM_MOUNT_HEAD_H + 1.0, 0.0) };
	SimAxis3D		st_axisDecRef			= { vec3(0.0, SIM_TRIPOD_HEIGHT + SIM_MOUNT_HEAD_H, 0.0), vec3(1.0, SIM_TRIPOD_HEIGHT + SIM_MOUNT_HEAD_H, 0.0) };

	// Axes transformés dans le repère monde (pour visualisation et vérification de calage .obj)
	SimAxis3D		st_axisPolarWorld		= { vec3(0.0, 0.0, 0.0), vec3(0.0, 1.0, 0.0) };
	SimAxis3D		st_axisDecWorld			= { vec3(0.0, 0.0, 0.0), vec3(1.0, 0.0, 0.0) };
	
	vec3			vTrTripod				= vec3( 0.0, 0.0, 0.0 ); // Vecteur de translation du trepid  (st_mountPivot inchange)

	// Matrices de transformation hiérarchiques prêtes pour glMultMatrixd() sur vos fichiers .obj
	mat4			st_matBase				= mat4();
	mat4			st_matPolar				= mat4();
	mat4			st_matTube				= mat4();
	//bool			b_drawPrimitives		= true;		// Affiche les cylindres provisoires si true
	bool			b_drawAxesDebug			= false;		// Affiche les segments d'axes 3D si true

	// Géométrie calculée dans idle(float) et consommée par displayGL(float)
	vec3			st_tubeFront			= vec3(0.0, 0.0, 0.0);
	vec3			st_tubeBack				= vec3(0.0, 0.0, 0.0);
	vec3			st_tubeCenter			= vec3(0.0, 0.0, 0.0);
	vec3			st_cwEnd				= vec3(0.0, 0.0, 0.0);
	vec3			st_focuserBase			= vec3(0.0, 0.0, 0.0);
	vec3			st_focuserTip			= vec3(0.0, 0.0, 0.0);
	double			f64_clearanceCm			= 40.0;		// Marge minimale tube <-> trépied (cm)
	bool			b_collision				= false;	// Alerte collision active

	// État caméra 3D et gestion souris
	double			f64_camYaw				= 90.0;
	double			f64_camPitch			= 22.0;
	double			f64_camDist				= 2.60;
	ivec2			st_lastMouse			= ivec2(0, 0);
	bool			b_leftPressed			= false;
	bool			b_rightPressed			= false;


	double			f64_longitudeDeg		= 0.00;
	double			f64_alphaJ2000Deg		= 0.0;
	double			f64_deltaJ2000Deg		= 90.0;
	double			f64_currentJd			= 2451545.0;
	bool			b_j2000Active			= false;
	
	vec3			vColor;
	double			dTimeSpin;
	ivec2			vOldMouse;
	
	PanelList*		panelList;
	PanelText*		panelCurrent;


//---------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------
public:
		PanelTelescope();
		virtual ~PanelTelescope();

		// Configuration des axes mécaniques par deux points vec3 (pour calage sur maillages .obj)
		//void			setLatitudeAxis(const vec3& st_ptA, const vec3& st_ptB);
		void			setPolarAxis(const vec3& st_ptA, const vec3& st_ptB);
		void			setDecAxis(const vec3& st_ptA, const vec3& st_ptB);

		// Mise à jour directe instantanée depuis votre moteur astro / eq5-drive
		void			setMountAngles(double f64_newHaDeg, double f64_newDecDeg );//, int i32_newPierSide = 1);

		// Mise à jour avec interpolation fluide cadencée par idle(float f32_elapsedTime)
		void			setTargetMountAngles(double f64_newTargetHaDeg, double f64_newTargetDecDeg, int i32_newPierSide = 1);
		void			setSlewSpeed(double f64_degPerSec);
inline	void			setSmoothSlew(bool b_enable)				{ b_smoothSlew = b_enable; }
inline	void			setSiderealTracking(bool b_enable)			{ b_siderealTracking = b_enable; }

		void			setAxisDirections(int i32_newDirHa, int i32_newDirDec);

		// Convertion Pour J2000
		void			convertJ2000ToApparent(double f64_alphaJ2000Deg, double f64_deltaJ2000Deg, double f64_jd, double& f64_outHaDeg, double& f64_outDecAppDeg) const;
		void			setEquatorialJ2000(double f64_alphaJ2000Deg, double f64_deltaJ2000Deg, int i32_newPierSide = 1);
		
		// Accesseurs de matrices 4x4 pour piloter vos objets 3D externes
inline	const mat4&		getBaseMatrix() const		{ return st_matBase; }
inline	const mat4&		getPolarMatrix() const		{ return st_matPolar; }
inline	const mat4&		getTubeMatrix() const		{ return st_matTube; }

		// Accesseurs d'état pour vos propres PanelText externes
inline	double			getHaDeg() const			{ return f64_haDeg; }
inline	double			getDecDeg() const			{ return f64_decDeg; }
inline	int				getPierSide() const			{ return i32_pierSide; }
inline	int				getDirHa() const			{ return i32_dirHa; }
inline	int				getDirDec() const			{ return i32_dirDec; }
inline	double			getClearanceCm() const		{ return f64_clearanceCm; }
inline	bool			isCollision() const			{ return b_collision; }
inline	bool			isSiderealTracking() const	{ return b_siderealTracking; }

//--------------------  Display
	// Outils cinématiques et rendu 3D internes basés sur Mathlib
		mat4			buildAxisRotationMatrix(const vec3& st_ptA, const vec3& st_ptB, double f64_angleDeg) const;
		double			distSegmentToSegment(const vec3& st_p1, const vec3& st_q1, const vec3& st_p2, const vec3& st_q2) const;
		void			computeKinematics();
		double			checkCollision() const;

		void			animation( float );

		void			displayCylinder(const vec3& st_a, const vec3& st_b, double f64_radius, const vec3& st_color, bool b_capStart, bool b_capEnd) const;
		void			displayCone(const vec3&, const vec3&, double, double, const vec3&, bool, bool) const;
		void			displayScene3D() const;
	// Rendu OpenGL pur appelé par glutDisplayFunc -> PanelWindow::displayGL(float)
virtual void			displayGL();

// Calculs cinématiques et détection de collision appelés par glutIdleFunc -> PanelWindow::idle(float)
virtual	Panel *			isMouseOver( int, int );
virtual void			idle(float f32_elapsedTime);
virtual void			updatePos();
		void			setColor(long);

// Callbacks souris PanelWindow / lib-wmcgl
virtual void			clickLeft(int i32_x, int i32_y);
virtual void			motionLeft(int i32_x, int i32_y);
virtual void			releaseLeft(int i32_x, int i32_y);
virtual void			clickMiddle(int i32_x, int i32_y);
virtual void			motionMiddle(int i32_x, int i32_y);//		{ (void)i32_x; (void)i32_y; }
virtual void			releaseMiddle(int i32_x, int i32_y);//		{ (void)i32_x; (void)i32_y; }
virtual void			wheelUp(int i32_x, int i32_y);
virtual void			wheelDown(int i32_x, int i32_y);

// Callbacks clavier PanelWindow / lib-wmcgl
		bool			keyboard(unsigned char u8_key);

//----------------------------
// Gestion liste
		void			updateList( vector<string>* p );
		void			setCurrentList( int );
		void			setCurrent( string& );







};

#endif
