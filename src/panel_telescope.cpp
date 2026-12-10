#include "panel_telescope.h"

//--------------------------------------------------------------------------------------------------------------------
//
// Constructeur par défaut : initialise les axes par défaut et la géométrie 3D initiale
//
//--------------------------------------------------------------------------------------------------------------------
PanelTelescope::PanelTelescope()
{
	VarManager& var			= VarManager::getInstance();
	
	double			f64_pivotY		= SIM_TRIPOD_HEIGHT + SIM_MOUNT_HEAD_H;

	f64_latitudeDeg		= SIM_DEFAULT_LATITUDE;
	f64_haDeg			= 0.0;
	f64_decDeg			= 90.0;
	f64_targetHaDeg		= 0.0;
	f64_targetDecDeg	= 90.0;
	i32_pierSide		= 1;

	// Axes par défaut définis chacun par deux points vec3 dans le repère de repos
	st_axisLatRef		= { vec3(0.0, f64_pivotY, 0.0), vec3(1.0, f64_pivotY, 0.0) };
	st_axisPolarRef		= { vec3(0.0, f64_pivotY, 0.0), vec3(0.0, f64_pivotY + 1.0, 0.0) };
	st_axisDecRef		= { vec3(0.0, f64_pivotY, 0.0), vec3(1.0, f64_pivotY, 0.0) };

	computeKinematics();
	f64_clearanceCm		= checkCollision() * 100.0;
	b_collision			= (f64_clearanceCm < (SIM_SAFETY_MARGIN * 100.0));

	loadSkin( PanelWindow::MAGENTA );
	setBorderSize( 2 );
	setBackground((char*)"images/background.tga");

	int x  = var.geti( "PanelTelescope_X" );
	int y  = var.geti( "PanelTelescope_Y" );
	int dx = var.geti( "PanelTelescope_DX" );
	int dy = var.geti( "PanelTelescope_DY" );
	
	setPosAndSize( x, y, dx, dy );
	setVisible( var.getb("bPanelTelescope") );

}

//--------------------------------------------------------------------------------------------------------------------
//
// Définit l'axe d'inclinaison en latitude par deux points vec3
//
//--------------------------------------------------------------------------------------------------------------------
void PanelTelescope::setLatitudeAxis(const vec3& st_ptA, const vec3& st_ptB)
{
	st_axisLatRef.st_ptA	= st_ptA;
	st_axisLatRef.st_ptB	= st_ptB;
}

//--------------------------------------------------------------------------------------------------------------------
//
// Définit l'axe polaire (Ascension Droite / Angle Horaire) par deux points vec3
//
//--------------------------------------------------------------------------------------------------------------------
void PanelTelescope::setPolarAxis(const vec3& st_ptA, const vec3& st_ptB)
{
	st_axisPolarRef.st_ptA	= st_ptA;
	st_axisPolarRef.st_ptB	= st_ptB;
}

//--------------------------------------------------------------------------------------------------------------------
//
// Définit l'axe de Déclinaison par deux points vec3
//
//--------------------------------------------------------------------------------------------------------------------
void PanelTelescope::setDecAxis(const vec3& st_ptA, const vec3& st_ptB)
{
	st_axisDecRef.st_ptA	= st_ptA;
	st_axisDecRef.st_ptB	= st_ptB;
}

//--------------------------------------------------------------------------------------------------------------------
//
// Met à jour directement et instantanément les angles mécaniques de la monture
//
//--------------------------------------------------------------------------------------------------------------------
//void PanelTelescope::setMountAngles(double f64_newHaDeg, double f64_newDecDeg, int i32_newPierSide)
void PanelTelescope::setMountAngles(double f64_newHaDeg, double f64_newDecDeg )// int i32_newPierSide)
{
	double f64_ha		= 0.0;
	double f64_decApp	= 0.0;

	f64_alphaJ2000Deg	= f64_newHaDeg;
	f64_deltaJ2000Deg	= f64_newDecDeg;
	f64_currentJd		= getCurrentJulianDate();
	b_j2000Active		= true;
	b_smoothSlew		= false;
	//i32_pierSide		= (i32_newPierSide >= 0) ? 1 : -1;

	convertJ2000ToApparent(f64_alphaJ2000Deg, f64_deltaJ2000Deg, f64_currentJd, f64_ha, f64_decApp);
	f64_haDeg			= f64_ha;
	f64_decDeg			= f64_decApp;
	f64_targetHaDeg		= f64_ha;
	f64_targetDecDeg	= f64_decApp;
}
/*
void PanelTelescope::setMountAngles(double f64_newHaDeg, double f64_newDecDeg, int i32_newPierSide)
{
	f64_haDeg			= f64_newHaDeg;
	f64_decDeg			= f64_newDecDeg;
	f64_targetHaDeg		= f64_newHaDeg;
	f64_targetDecDeg	= f64_newDecDeg;
	i32_pierSide		= (i32_newPierSide >= 0) ? 1 : -1;
}
*/
//--------------------------------------------------------------------------------------------------------------------
//
// Définit une cible angulaire atteinte progressivement à vitesse f64_slewSpeedDegSec dans idle(float)
//
//--------------------------------------------------------------------------------------------------------------------
void PanelTelescope::setTargetMountAngles(double f64_newTargetHaDeg, double f64_newTargetDecDeg, int i32_newPierSide)
{
	f64_targetHaDeg		= f64_newTargetHaDeg;
	f64_targetDecDeg	= f64_newTargetDecDeg;
	i32_pierSide		= (i32_newPierSide >= 0) ? 1 : -1;
	b_smoothSlew		= true;
}

//--------------------------------------------------------------------------------------------------------------------
//
// Règle la vitesse angulaire maximale des moteurs simulés (en degrés / seconde)
//
//--------------------------------------------------------------------------------------------------------------------
void PanelTelescope::setSlewSpeed(double f64_degPerSec)
{
	f64_slewSpeedDegSec	= clamp(f64_degPerSec, 0.01, 360.0);
}

//--------------------------------------------------------------------------------------------------------------------
//
// Met à jour la latitude du lieu d'observation (en degrés)
//
//--------------------------------------------------------------------------------------------------------------------
void PanelTelescope::setLatitude(double f64_newLatDeg)
{
	f64_latitudeDeg		= clamp(f64_newLatDeg, -90.0, 90.0);
}

//--------------------------------------------------------------------------------------------------------------------
//
// Configure les sens de rotation des axes (+1 ou -1) pour correspondre au câblage moteur
//
//--------------------------------------------------------------------------------------------------------------------
void PanelTelescope::setAxisDirections(int i32_newDirHa, int i32_newDirDec)
{
	i32_dirHa			= (i32_newDirHa >= 0) ? 1 : -1;
	i32_dirDec			= (i32_newDirDec >= 0) ? 1 : -1;
}


void PanelTelescope::setLongitude(double f64_newLonDeg)
{
	f64_longitudeDeg = clamp(f64_newLonDeg, -180.0, 180.0);
}

double PanelTelescope::getCurrentJulianDate() const
{
	struct timespec	st_ts;
	struct tm		st_utc;
	double			f64_sec = 0.0;

	clock_gettime(CLOCK_REALTIME, &st_ts);
	gmtime_r(&st_ts.tv_sec, &st_utc);
	f64_sec = (double)st_utc.tm_sec + (double)st_ts.tv_nsec * 1e-9;

	return to_julian_date(
		st_utc.tm_year + 1900,
		st_utc.tm_mon + 1,
		st_utc.tm_mday,
		st_utc.tm_hour,
		st_utc.tm_min,
		f64_sec);
}

void PanelTelescope::convertJ2000ToApparent(
	double		f64_alphaJ2000Deg,
	double		f64_deltaJ2000Deg,
	double		f64_jd,
	double&		f64_outHaDeg,
	double&		f64_outDecAppDeg) const
{
	st_eq	st_inJ2000	= { f64_alphaJ2000Deg, f64_deltaJ2000Deg };
	st_eq	st_outApp	= precess_coordinates(st_inJ2000, f64_jd, true);
	double	f64_lastDeg	= normalize_deg(greenwich_apparent_sidereal_time_deg(f64_jd) + f64_longitudeDeg);
	double	f64_ha		= f64_lastDeg - st_outApp.ad;

	while (f64_ha >  180.0) f64_ha -= 360.0;
	while (f64_ha < -180.0) f64_ha += 360.0;

	f64_outHaDeg		= f64_ha;
	f64_outDecAppDeg	= st_outApp.dc;
	
	//logf_thread( (char*)"f64_jd=%lf et f64_lastDeg=%lf", f64_jd, f64_lastDeg );
}

void PanelTelescope::setEquatorialJ2000(double f64_alphaJ2000Deg, double f64_deltaJ2000Deg, int i32_newPierSide)
{
	double	f64_ha		= 0.0;
	double	f64_decApp	= 0.0;

	f64_alphaJ2000Deg	= f64_alphaJ2000Deg;
	f64_deltaJ2000Deg	= f64_deltaJ2000Deg;
	f64_currentJd		= getCurrentJulianDate();
	b_j2000Active		= true;
	b_smoothSlew		= false;
	i32_pierSide		= (i32_newPierSide >= 0) ? 1 : -1;

	convertJ2000ToApparent(f64_alphaJ2000Deg, f64_deltaJ2000Deg, f64_currentJd, f64_ha, f64_decApp);
	f64_haDeg			= f64_ha;
	f64_decDeg			= f64_decApp;
	f64_targetHaDeg		= f64_ha;
	f64_targetDecDeg	= f64_decApp;
}



//--------------------------------------------------------------------------------------------------------------------
//
// Construit la matrice 4x4 de rotation d'angle f64_angleDeg autour de l'axe défini par [st_ptA, st_ptB]
//
//--------------------------------------------------------------------------------------------------------------------
mat4 PanelTelescope::buildAxisRotationMatrix(const vec3& st_ptA, const vec3& st_ptB, double f64_angleDeg) const
{
	vec3			st_axisDir		= st_ptB - st_ptA;
	mat4			st_matToOrigin	= mat4(-st_ptA);
	mat4			st_matRot		= mat4();
	mat4			st_matBack		= mat4(st_ptA);

	if (st_axisDir.length() < EPSILON)
		return mat4();

	st_axisDir.normalize();
	st_matRot.rotate(st_axisDir, f64_angleDeg);

	return st_matBack * st_matRot * st_matToOrigin;
}

//--------------------------------------------------------------------------------------------------------------------
//
// Boucle de calcul (glutIdleFunc) : intègre dt (en secondes), calcule la cinématique 3D et la collision
//
//--------------------------------------------------------------------------------------------------------------------
void PanelTelescope::idle(float f32_elapsedTime)
{
	double			f64_dt			= clamp((double)f32_elapsedTime, 0.0, 1.0);
	double			f64_maxStep		= f64_slewSpeedDegSec * f64_dt;
	double			f64_diffHa		= 0.0;
	double			f64_diffDec		= 0.0;
	double			f64_clearance	= 0.0;

	if (f64_dt > 0.0)
	{
		// Dérive sidérale continue optionnelle (360° / 86164.09s = 0.00417807 deg/s)
		if (b_siderealTracking)
		{
			f64_haDeg		+= 0.0041780746 * f64_dt;
			f64_targetHaDeg	+= 0.0041780746 * f64_dt;
		}

		// Interpolation à vitesse angulaire réaliste vers la cible (si activée)
		if (b_smoothSlew)
		{
			f64_diffHa	= f64_targetHaDeg - f64_haDeg;
			f64_diffDec	= f64_targetDecDeg - f64_decDeg;

			if (fabs(f64_diffHa) <= f64_maxStep)
				f64_haDeg = f64_targetHaDeg;
			else
				f64_haDeg += (f64_diffHa > 0.0 ? f64_maxStep : -f64_maxStep);

			if (fabs(f64_diffDec) <= f64_maxStep)
				f64_decDeg = f64_targetDecDeg;
			else
				f64_decDeg += (f64_diffDec > 0.0 ? f64_maxStep : -f64_maxStep);
		}
	}

	if (b_j2000Active && f64_dt > 0.0)
	{
		f64_currentJd += f64_dt / 86400.0;
		convertJ2000ToApparent(f64_alphaJ2000Deg, f64_deltaJ2000Deg, f64_currentJd, f64_haDeg, f64_decDeg);
	}
	// Mise à jour de la cinématique 3D et de la détection de collision
	computeKinematics();
	f64_clearance		= checkCollision();
	f64_clearanceCm		= f64_clearance * 100.0;
	b_collision			= (f64_clearance < SIM_SAFETY_MARGIN);

	// Propagation de idle() aux éventuels enfants de PanelWindow
	PanelWindow::idle(f32_elapsedTime);
	WindowsManager::getInstance().onTop( this );
}

//--------------------------------------------------------------------------------------------------------------------
//
// Distance minimale exacte entre deux segments 3D [P1, Q1] et [P2, Q2] via Dot() et length() de Mathlib
//
//--------------------------------------------------------------------------------------------------------------------
double PanelTelescope::distSegmentToSegment(const vec3& st_p1, const vec3& st_q1, const vec3& st_p2, const vec3& st_q2) const
{
	vec3			st_d1			= st_q1 - st_p1;
	vec3			st_d2			= st_q2 - st_p2;
	vec3			st_r			= st_p1 - st_p2;
	double			f64_a			= Dot(st_d1, st_d1);
	double			f64_e			= Dot(st_d2, st_d2);
	double			f64_f			= Dot(st_d2, st_r);
	double			f64_s			= 0.0;
	double			f64_t			= 0.0;
	double			f64_c			= 0.0;
	double			f64_b			= 0.0;
	double			f64_denom		= 0.0;
	vec3			st_c1			= vec3(0.0, 0.0, 0.0);
	vec3			st_c2			= vec3(0.0, 0.0, 0.0);

	if (f64_a <= EPSILON && f64_e <= EPSILON)
		return st_r.length();

	if (f64_a <= EPSILON)
	{
		f64_t = clamp(f64_f / f64_e, 0.0, 1.0);
	}
	else
	{
		f64_c = Dot(st_d1, st_r);
		if (f64_e <= EPSILON)
		{
			f64_s = clamp(-f64_c / f64_a, 0.0, 1.0);
		}
		else
		{
			f64_b		= Dot(st_d1, st_d2);
			f64_denom	= f64_a * f64_e - f64_b * f64_b;
			if (f64_denom != 0.0)
				f64_s = clamp((f64_b * f64_f - f64_c * f64_e) / f64_denom, 0.0, 1.0);

			f64_t = (f64_b * f64_s + f64_f) / f64_e;
			if (f64_t < 0.0)
			{
				f64_t = 0.0;
				f64_s = clamp(-f64_c / f64_a, 0.0, 1.0);
			}
			else if (f64_t > 1.0)
			{
				f64_t = 1.0;
				f64_s = clamp((f64_b - f64_c) / f64_a, 0.0, 1.0);
			}
		}
	}

	st_c1 = st_p1 + st_d1 * f64_s;
	st_c2 = st_p2 + st_d2 * f64_t;
	return (st_c1 - st_c2).length();
}

//--------------------------------------------------------------------------------------------------------------------
//
// Calcule les matrices hiérarchiques (Base -> Polaire -> Tube) à partir des axes définis par 2 points vec3
//
//--------------------------------------------------------------------------------------------------------------------

void PanelTelescope::computeKinematics()
{
	double pY = SIM_TRIPOD_HEIGHT + SIM_MOUNT_HEAD_H;
	double latRad = DEG2RAD(f64_latitudeDeg);
	vec3 pivot(0.0, pY, 0.0);
	vec3 dirPole(0.0, sin(latRad), -cos(latRad));		// Axe polaire (jaune) vers Nord céleste
	vec3 dirArm0(0.0, cos(latRad), sin(latRad));		// Arbre de déclinaison au repos (contrepoids en bas, tube en haut)

	st_axisPolarWorld.st_ptA = pivot;
	st_axisPolarWorld.st_ptB = pivot + dirPole;

	// HA = -90° (Est) -> arbre vertical (contrepoids en bas) | HA = 0° (Sud) -> arbre horizontal
	double ha = -(f64_haDeg + 90.0) * i32_dirHa + (i32_pierSide == 1 ? 0.0 : 180.0);
	mat4 rotHa = buildAxisRotationMatrix(st_axisPolarWorld.st_ptA, st_axisPolarWorld.st_ptB, ha);
	st_matPolar = rotHa;

	// L'axe de déclinaison (vert) EST l'arbre qui relie les contrepoids au tube !
	st_axisDecWorld.st_ptA = pivot;
	st_axisDecWorld.st_ptB = rotHa * (pivot + dirArm0);

	double decAng = -(90.0 - f64_decDeg) * i32_dirDec * (i32_pierSide == 1 ? 1.0 : -1.0);
	mat4 rotDec = buildAxisRotationMatrix(st_axisDecWorld.st_ptA, st_axisDecWorld.st_ptB, decAng);
	st_matTube = rotDec * st_matPolar;

	vec3 cHome = pivot + dirArm0 * SIM_DEC_OFFSET;
	st_tubeCenter = st_matTube * cHome;
	st_tubeFront  = st_matTube * (cHome + dirPole * SIM_TUBE_LEN_FRONT);
	st_tubeBack   = st_matTube * (cHome - dirPole * SIM_TUBE_LEN_BACK);
	st_cwEnd      = st_matPolar * (pivot - dirArm0 * (SIM_DEC_OFFSET + SIM_CW_SHAFT_LEN));
	st_focuserBase = st_matTube * (cHome + dirPole * (SIM_TUBE_LEN_FRONT - 0.11) + dirArm0 * (SIM_TUBE_RADIUS * 0.85));
	st_focuserTip  = st_matTube * (cHome + dirPole * (SIM_TUBE_LEN_FRONT - 0.11) + dirArm0 * (SIM_TUBE_RADIUS + 0.09));
}

/*
void PanelTelescope::computeKinematics()
{
	double pY = SIM_TRIPOD_HEIGHT + SIM_MOUNT_HEAD_H;
	double latRad = DEG2RAD(f64_latitudeDeg);
	vec3 pivot(0.0, pY, 0.0);
	vec3 dirPole(0.0, sin(latRad), -cos(latRad));		// Nord céleste (-Z, incliné de lat)
	vec3 dirArm0(0.0, cos(latRad), sin(latRad));		// Bras de déport tube au repos (Haut-Sud)
	vec3 dirDec0(1.0, 0.0, 0.0);						// Axe mécanique de déclinaison au repos (Est-Ouest)

	st_axisPolarWorld.st_ptA = pivot;
	st_axisPolarWorld.st_ptB = pivot + dirPole;

	//double ha = f64_haDeg * i32_dirHa + (i32_pierSide == 1 ? 0.0 : 180.0);
	double ha = -f64_haDeg * i32_dirHa + (i32_pierSide == 1 ? 0.0 : 180.0);
	mat4 rotHa = buildAxisRotationMatrix(st_axisPolarWorld.st_ptA, st_axisPolarWorld.st_ptB, ha);
	st_matPolar = rotHa;

	st_axisDecWorld.st_ptA = pivot;
	st_axisDecWorld.st_ptB = rotHa * (pivot + dirDec0);

	double decAng = (90.0 - f64_decDeg) * i32_dirDec * (i32_pierSide == 1 ? 1.0 : -1.0);
	mat4 rotDec = buildAxisRotationMatrix(st_axisDecWorld.st_ptA, st_axisDecWorld.st_ptB, decAng);
	st_matTube = rotDec * st_matPolar;

	vec3 cHome = pivot + dirArm0 * SIM_DEC_OFFSET;
	st_tubeCenter = st_matTube * cHome;
	st_tubeFront  = st_matTube * (cHome + dirPole * SIM_TUBE_LEN_FRONT);
	st_tubeBack   = st_matTube * (cHome - dirPole * SIM_TUBE_LEN_BACK);
	st_cwEnd      = st_matPolar * (pivot - dirArm0 * (SIM_DEC_OFFSET + SIM_CW_SHAFT_LEN));
	st_focuserBase = st_matTube * (cHome + dirPole * (SIM_TUBE_LEN_FRONT - 0.11) + dirArm0 * (SIM_TUBE_RADIUS * 0.85));
	st_focuserTip  = st_matTube * (cHome + dirPole * (SIM_TUBE_LEN_FRONT - 0.11) + dirArm0 * (SIM_TUBE_RADIUS + 0.09));
}
*/
/*
void PanelTelescope::computeKinematics()
{
	double pY = SIM_TRIPOD_HEIGHT + SIM_MOUNT_HEAD_H;
	double latRad = DEG2RAD(f64_latitudeDeg);
	vec3 pivot(0.0, pY, 0.0);
	vec3 dirPole(0.0, sin(latRad), -cos(latRad));
	vec3 dirDec0(0.0, cos(latRad), sin(latRad));

	st_axisPolarWorld.st_ptA = pivot;
	st_axisPolarWorld.st_ptB = pivot + dirPole;

	double ha     = f64_haDeg * i32_dirHa + (i32_pierSide == 1 ? 90.0 : -90.0);
	mat4 rotHa    = buildAxisRotationMatrix(st_axisPolarWorld.st_ptA, st_axisPolarWorld.st_ptB, ha);
	st_matPolar   = rotHa;

	st_axisDecWorld.st_ptA = pivot;
	st_axisDecWorld.st_ptB = rotHa * (pivot + dirDec0);

	double decAng = (90.0 - f64_decDeg) * i32_dirDec * (i32_pierSide == 1 ? 1.0 : -1.0);

	mat4 rotDec = buildAxisRotationMatrix(st_axisDecWorld.st_ptA, st_axisDecWorld.st_ptB, decAng);
	st_matTube = rotDec * st_matPolar;

	vec3 cHome = pivot + dirDec0 * SIM_DEC_OFFSET;
	st_tubeCenter = st_matTube * cHome;
	st_tubeFront  = st_matTube * (cHome + dirPole * SIM_TUBE_LEN_FRONT);
	st_tubeBack   = st_matTube * (cHome - dirPole * SIM_TUBE_LEN_BACK);
	st_cwEnd      = st_matPolar * (pivot - dirDec0 * (SIM_DEC_OFFSET + SIM_CW_SHAFT_LEN));
	st_focuserBase = st_matTube * (cHome + dirPole * (SIM_TUBE_LEN_FRONT - 0.11) + dirDec0 * (SIM_TUBE_RADIUS * 0.85));
	st_focuserTip  = st_matTube * (cHome + dirPole * (SIM_TUBE_LEN_FRONT - 0.11) + dirDec0 * (SIM_TUBE_RADIUS + 0.09));
	
	logf_thread( (char*)"Ha=%lf decAng=%lf", ha, decAng );
}
*/
/*

void PanelTelescope::computeKinematics()
{
	double			f64_pivotY		= SIM_TRIPOD_HEIGHT + SIM_MOUNT_HEAD_H;
	double			f64_tiltNorth	= 90.0 - f64_latitudeDeg;
	double			f64_effHa		= f64_haDeg * (double)i32_dirHa + (i32_pierSide == 1 ? 90.0 : -90.0);
	double			f64_effDec		= 90.0 + (f64_decDeg - 90.0) * (double)i32_dirDec;
	double			f64_decAngle	= (90.0 - f64_effDec) * (i32_pierSide == 1 ? 1.0 : -1.0);
	mat4			st_rotLat		= mat4();
	mat4			st_rotPolar		= mat4();
	mat4			st_rotDec		= mat4();

	// 1. Matrice Base fixe (trépied)
	st_matBase.identity();

	// 2. Rotation autour de l'axe de Latitude (2 points vec3)
	st_rotLat		= buildAxisRotationMatrix(st_axisLatRef.st_ptA, st_axisLatRef.st_ptB, f64_tiltNorth);

	// 3. Transformation de l'axe Polaire dans le repère incliné puis rotation Angle Horaire
	st_axisPolarWorld.st_ptA	= st_rotLat * st_axisPolarRef.st_ptA;
	st_axisPolarWorld.st_ptB	= st_rotLat * st_axisPolarRef.st_ptB;
	st_rotPolar					= buildAxisRotationMatrix(st_axisPolarWorld.st_ptA, st_axisPolarWorld.st_ptB, f64_effHa);

	// Matrice globale du bloc Polaire / Contrepoids (applicable directement au .obj polaire)
	st_matPolar					= st_rotPolar * st_rotLat;

	// 4. Transformation de l'axe de Déclinaison par le bloc Polaire puis rotation Déclinaison
	st_axisDecWorld.st_ptA		= st_matPolar * st_axisDecRef.st_ptA;
	st_axisDecWorld.st_ptB		= st_matPolar * st_axisDecRef.st_ptB;
	st_rotDec					= buildAxisRotationMatrix(st_axisDecWorld.st_ptA, st_axisDecWorld.st_ptB, f64_decAngle);

	// Matrice globale du Tube optique (applicable directement au .obj du Bellatrix 200/1000)
	st_matTube					= st_rotDec * st_matPolar;

	// 5. Points de contrôle du modèle filaire / cylindres (définis au repos puis transformés)
	st_tubeCenter	= st_matTube * vec3(SIM_DEC_OFFSET, f64_pivotY,  0.0);
	st_tubeFront	= st_matTube * vec3(SIM_DEC_OFFSET, f64_pivotY, -SIM_TUBE_LEN_FRONT);
	st_tubeBack		= st_matTube * vec3(SIM_DEC_OFFSET, f64_pivotY,  SIM_TUBE_LEN_BACK);
	st_focuserBase	= st_matTube * vec3(SIM_DEC_OFFSET, f64_pivotY + SIM_TUBE_RADIUS * 0.85, -SIM_TUBE_LEN_FRONT + 0.11);
	st_focuserTip	= st_matTube * vec3(SIM_DEC_OFFSET, f64_pivotY + SIM_TUBE_RADIUS + 0.09, -SIM_TUBE_LEN_FRONT + 0.11);

	st_cwEnd		= st_matPolar * vec3(-SIM_DEC_OFFSET - SIM_CW_SHAFT_LEN, f64_pivotY, 0.0);
}
*/
//--------------------------------------------------------------------------------------------------------------------
//
// Calcule la distance minimale libre (en mètres) entre le tube optique et les 3 pieds du trépied
//
//--------------------------------------------------------------------------------------------------------------------
double PanelTelescope::checkCollision() const
{
	vec3			st_top			= vec3(0.0, SIM_TRIPOD_HEIGHT, 0.0);
	vec3			st_foot			= vec3(0.0, 0.0, 0.0);
	double			f64_minClear	= 999.0;
	double			f64_angRad		= 0.0;
	double			f64_d			= 0.0;
	double			f64_clear		= 0.0;
	int				i32_i			= 0;

	for (i32_i = 0; i32_i < 3; ++i32_i)
	{
		f64_angRad	= DEG2RAD(i32_i * 120.0);
		st_foot		= vec3(SIM_TRIPOD_SPREAD_RAD * sin(f64_angRad), 0.0, -SIM_TRIPOD_SPREAD_RAD * cos(f64_angRad));
		f64_d		= distSegmentToSegment(st_tubeBack, st_tubeFront, st_top, st_foot);
		f64_clear	= f64_d - (SIM_TUBE_RADIUS + SIM_TRIPOD_LEG_RADIUS);
		if (f64_clear < f64_minClear)
			f64_minClear = f64_clear;
	}
	return f64_minClear;
}

//--------------------------------------------------------------------------------------------------------------------
//
// Dessine un cylindre 3D orienté entre deux points vec3 avec couleur vec3(r, g, b)
//
//--------------------------------------------------------------------------------------------------------------------
void PanelTelescope::drawCylinder(
	const vec3&		st_a,
	const vec3&		st_b,
	double			f64_radius,
	const vec3&		st_color,
	bool			b_capStart,
	bool			b_capEnd) const
{
	vec3			st_d			= st_b - st_a;
	double			f64_len			= st_d.length();
	double			f64_ax			= 0.0;
	double			f64_ay			= 0.0;
	double			f64_angleDeg	= 0.0;
	GLUquadric*		pst_quad		= nullptr;

	if (f64_len < EPSILON)
		return;

	glPushMatrix();
	glTranslated(st_a.x, st_a.y, st_a.z);

	f64_ax			= -st_d.y / f64_len;
	f64_ay			=  st_d.x / f64_len;
	f64_angleDeg	= RAD2DEG(acos(clamp(st_d.z / f64_len, -1.0, 1.0)));

	if (fabs(st_d.x) < EPSILON && fabs(st_d.y) < EPSILON)
	{
		if (st_d.z < 0.0)
			glRotated(180.0, 1.0, 0.0, 0.0);
	}
	else
	{
		glRotated(f64_angleDeg, f64_ax, f64_ay, 0.0);
	}

	glColor3dv(st_color);
	pst_quad = gluNewQuadric();
	gluCylinder(pst_quad, f64_radius, f64_radius, f64_len, 24, 1);

	if (b_capStart)
	{
		gluQuadricOrientation(pst_quad, GLU_INSIDE);
		gluDisk(pst_quad, 0.0, f64_radius, 24, 1);
		gluQuadricOrientation(pst_quad, GLU_OUTSIDE);
	}
	if (b_capEnd)
	{
		glTranslated(0.0, 0.0, f64_len);
		gluDisk(pst_quad, 0.0, f64_radius, 24, 1);
	}

	gluDeleteQuadric(pst_quad);
	glPopMatrix();
}

//--------------------------------------------------------------------------------------------------------------------
//
// Dessine la scène 3D (primitives provisoires, axes 2 points et hooks .obj avec matrices Mathlib)
//
//--------------------------------------------------------------------------------------------------------------------
void PanelTelescope::renderScene3D() const
{
	double			f64_gridStep	= 0.0;
	vec3			st_top			= vec3(0.0, SIM_TRIPOD_HEIGHT, 0.0);
	vec3			st_foot			= vec3(0.0, 0.0, 0.0);
	vec3			st_mountPivot	= vec3(0.0, SIM_TRIPOD_HEIGHT + SIM_MOUNT_HEAD_H, 0.0);
	vec3			st_axisDir		= vec3(0.0, 0.0, 0.0);
	vec3			st_rearCapEnd	= vec3(0.0, 0.0, 0.0);
	vec3			st_frontRingSt	= vec3(0.0, 0.0, 0.0);
	vec3			st_cwPos1		= vec3(0.0, 0.0, 0.0);
	vec3			st_cwPos2		= vec3(0.0, 0.0, 0.0);
	double			f64_angRad		= 0.0;
	int				i32_i			= 0;

	// Grille au sol et axe Nord (ligne cyan)
	glDisable(GL_LIGHTING);
	glBegin(GL_LINES);
	glColor3d(0.25, 0.28, 0.35);
	for (f64_gridStep = -1.5; f64_gridStep <= 1.51; f64_gridStep += 0.3)
	{
		glVertex3d(f64_gridStep, 0.0, -1.5);
		glVertex3d(f64_gridStep, 0.0,  1.5);
		glVertex3d(-1.5, 0.0, f64_gridStep);
		glVertex3d( 1.5, 0.0, f64_gridStep);
	}
	glColor3d(0.0, 0.8, 1.0);
	glVertex3d(0.0, 0.005,  0.0);
	glVertex3d(0.0, 0.005, -1.5);

	// Visualisation optionnelle des deux axes mécaniques (segments [ptA, ptB])
	if (b_drawAxesDebug)
	{
		// Axe Polaire en jaune
		glColor3d(1.0, 0.85, 0.1);
		glVertex3dv(st_axisPolarWorld.st_ptA);
		glVertex3dv(st_axisPolarWorld.st_ptB);

		// Axe Déclinaison en vert
		glColor3d(0.2, 0.95, 0.3);
		glVertex3dv(st_axisDecWorld.st_ptA);
		glVertex3dv(st_axisDecWorld.st_ptB);
	}
	glEnd();
	glEnable(GL_LIGHTING);

	// 1. Appel des hooks .obj utilisateur avec leurs matrices 4x4 respectives
	glPushMatrix();
	glMultMatrixd(st_matBase);
	renderObjBase();
	glPopMatrix();

	glPushMatrix();
	glMultMatrixd(st_matPolar);
	renderObjPolar();
	glPopMatrix();

	glPushMatrix();
	glMultMatrixd(st_matTube);
	renderObjTube();
	glPopMatrix();

	// 2. Rendu des cylindres provisoires (désactivable via setDrawPrimitives(false))
	if (!b_drawPrimitives)
		return;

	// Trépied (pied 0 au Nord en bleu-acier)
	for (i32_i = 0; i32_i < 3; ++i32_i)
	{
		f64_angRad	= DEG2RAD(i32_i * 120.0);
		st_foot		= vec3(SIM_TRIPOD_SPREAD_RAD * sin(f64_angRad), 0.0, -SIM_TRIPOD_SPREAD_RAD * cos(f64_angRad));
		if (i32_i == 0)
			drawCylinder(st_foot, st_top, SIM_TRIPOD_LEG_RADIUS, vec3(0.25, 0.55, 0.85), true, true);
		else
			drawCylinder(st_foot, st_top, SIM_TRIPOD_LEG_RADIUS, vec3(0.65, 0.68, 0.72), true, true);
	}

	// Embase monture
	drawCylinder(st_top, st_mountPivot, 0.06, vec3(0.25, 0.25, 0.28), true, true);

	// Barre et disques de contrepoids
	drawCylinder(st_mountPivot, st_cwEnd, 0.012, vec3(0.80, 0.80, 0.85), false, true);
	st_cwPos1 = st_mountPivot + (st_cwEnd - st_mountPivot) * 0.65;
	st_cwPos2 = st_mountPivot + (st_cwEnd - st_mountPivot) * 0.85;
	drawCylinder(st_cwPos1, st_cwPos2, 0.075, vec3(0.18, 0.18, 0.20), true, true);

	// Axe de déclinaison
	drawCylinder(st_mountPivot, st_tubeCenter, 0.045, vec3(0.30, 0.30, 0.35), true, true);

	// Tube optique Perl Bellatrix 200/1000 en 3 tronçons sans chevauchement
	st_axisDir = st_tubeFront - st_tubeBack;
	st_axisDir.normalize();
	st_rearCapEnd	= st_tubeBack + st_axisDir * 0.04;
	st_frontRingSt	= st_tubeFront - st_axisDir * 0.03;

	drawCylinder(st_tubeBack, st_rearCapEnd, SIM_TUBE_RADIUS, vec3(0.15, 0.15, 0.18), true, false);
	if (b_collision)
		drawCylinder(st_rearCapEnd, st_frontRingSt, SIM_TUBE_RADIUS, vec3(0.95, 0.15, 0.15), false, false);
	else
		drawCylinder(st_rearCapEnd, st_frontRingSt, SIM_TUBE_RADIUS, vec3(0.92, 0.93, 0.96), false, false);
	drawCylinder(st_frontRingSt, st_tubeFront, SIM_TUBE_RADIUS, vec3(0.12, 0.14, 0.18), false, true);

	// Porte-oculaire
	drawCylinder(st_focuserBase, st_focuserTip, 0.025, vec3(0.15, 0.15, 0.18), false, true);
}

//--------------------------------------------------------------------------------------------------------------------
//
// Rendu OpenGL pur appelé par glutDisplayFunc -> PanelWindow::displayGL(float)
//
//--------------------------------------------------------------------------------------------------------------------
void PanelTelescope::displayGL()
{
	if ( !getVisible() )	return;
	
	displayGLBackground();
	PanelWindow::displayGLBordure();
	
	double			f64_aspect		= 1.0;
	double			f64_radY		= 0.0;
	double			f64_radP		= 0.0;
	vec3			st_camPos		= vec3(0.0, 0.0, 0.0);
	vec3			st_target		= vec3(0.0, 0.85, 0.0);
	vec3			st_up			= vec3(0.0, 1.0, 0.0);
	vcf4			st_lightPos		= vcf4(2.0f, 4.0f, 3.0f, 1.0f);
	mat4			st_matProj		= mat4();
	mat4			st_matView		= mat4();

	// 1. Sauvegarde complète de l'état OpenGL 2D de lib-wmcgl
	glPushAttrib(GL_ALL_ATTRIB_BITS);


	int				i32_screenH		= glutGet(GLUT_WINDOW_HEIGHT);
	int				i32_glY			= i32_screenH - getY() - getDY();

	glViewport((GLint)getX(), (GLint)i32_glY, (GLsizei)getDX(), (GLsizei)getDY());
	glEnable(GL_SCISSOR_TEST);
	glScissor((GLint)getX(), (GLint)i32_glY, (GLsizei)getDX(), (GLsizei)getDY());

	// Nettoie uniquement le tampon de profondeur (préserve le reste de l'écran 2D)
	glClear(GL_DEPTH_BUFFER_BIT);

	// Activation du pipeline 3D
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LEQUAL);
	glEnable(GL_LIGHTING);
	glEnable(GL_LIGHT0);
	glEnable(GL_COLOR_MATERIAL);
	glLightfv(GL_LIGHT0, GL_POSITION, st_lightPos);

	// Empilage matrice PROJECTION (mat4::perspective de Mathlib)
	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	f64_aspect = (getDY() > 0) ? ((double)getDX() / (double)getDY()) : 1.0;
	st_matProj.perspective(45.0, f64_aspect, 0.1, 20.0);
	glLoadMatrixd(st_matProj);

	// Empilage matrice MODELVIEW (mat4::look_at de Mathlib)
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	f64_radY	= DEG2RAD(f64_camYaw);
	f64_radP	= DEG2RAD(f64_camPitch);
	st_camPos	= vec3(
		f64_camDist * cos(f64_radP) * sin(f64_radY),
		0.85 + f64_camDist * sin(f64_radP),
		f64_camDist * cos(f64_radP) * cos(f64_radY));
	st_matView.look_at(st_camPos, st_target, st_up);
	glLoadMatrixd(st_matView);

	renderScene3D();

	// 2. Restauration des matrices MODELVIEW puis PROJECTION pour le retour en 2D
	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	glMatrixMode(GL_PROJECTION);
	glPopMatrix();

	// 3. Restauration complète de l'état OpenGL 2D (désactive Depth/Lighting/Scissor, restaure Viewport)
	glPopAttrib();

	// 4. Appel du rendu de la classe mère pour vos propres fenêtres enfants 2D (PanelText, etc.)
	Panel::displayGL();
}

//--------------------------------------------------------------------------------------------------------------------
//
// Clic gauche souris : début de rotation orbitale 3D
//
//--------------------------------------------------------------------------------------------------------------------
void PanelTelescope::clickLeft(int i32_x, int i32_y)
{
	b_leftPressed	= true;
	st_lastMouse	= ivec2(i32_x, i32_y);
}

//--------------------------------------------------------------------------------------------------------------------
//
// Déplacement souris bouton gauche enfoncé : rotation orbitale 3D (Yaw / Pitch)
//
//--------------------------------------------------------------------------------------------------------------------
void PanelTelescope::motionLeft(int i32_x, int i32_y)
{
	if (!b_leftPressed)
		return;

	f64_camYaw		+= (double)(i32_x - st_lastMouse.x) * 0.45;
	f64_camPitch	= clamp(f64_camPitch + (double)(i32_y - st_lastMouse.y) * 0.45, 5.0, 85.0);
	st_lastMouse	= ivec2(i32_x, i32_y);
}

//--------------------------------------------------------------------------------------------------------------------
//
// Relâchement bouton gauche souris
//
//--------------------------------------------------------------------------------------------------------------------
void PanelTelescope::releaseLeft(int i32_x, int i32_y)
{
	(void)i32_x;
	(void)i32_y;
	b_leftPressed	= false;
}
//--------------------------------------------------------------------------------------------------------------------
//
// Clic milieu souris : réinitialisation de l'angle de vue 3D par défaut
//
//--------------------------------------------------------------------------------------------------------------------
void PanelTelescope::clickMiddle(int i32_x, int i32_y)
{
	(void)i32_x;
	(void)i32_y;
	/*
	f64_camYaw		= 35.0;
	f64_camPitch	= 22.0;
	f64_camDist		= 2.60;
	*/
	b_rightPressed	= true;
	st_lastMouse	= ivec2(i32_x, i32_y);
}
//--------------------------------------------------------------------------------------------------------------------
//
// Déplacement souris bouton milieu enfoncé : zoom avant / arrière
//
//--------------------------------------------------------------------------------------------------------------------
void PanelTelescope::motionMiddle(int i32_x, int i32_y)
{
	if (!b_rightPressed)
		return;

	f64_camDist		= clamp(f64_camDist + (double)(i32_y - st_lastMouse.y) * 0.01, 1.0, 8.0);
	st_lastMouse	= ivec2(i32_x, i32_y);
}
//--------------------------------------------------------------------------------------------------------------------
//
// Relâchement bouton milieu souris
//
//--------------------------------------------------------------------------------------------------------------------
void PanelTelescope::releaseMiddle(int i32_x, int i32_y)
{
	(void)i32_x;
	(void)i32_y;
	b_rightPressed	= false;
}
//--------------------------------------------------------------------------------------------------------------------
//
// Callback clavier lib-wmcgl avec gestion des modificateurs GLUT (iGlutModifier)
//
//--------------------------------------------------------------------------------------------------------------------
bool PanelTelescope::keyboard(unsigned char u8_key)
{
	double			f64_step		= 2.0;

	if ((iGlutModifier & GLUT_ACTIVE_SHIFT) != 0)
		f64_step = 0.2;
	else if ((iGlutModifier & GLUT_ACTIVE_CTRL) != 0)
		f64_step = 10.0;

	// Alt + a / Alt + d : inversion du sens de rotation des axes
	if ((iGlutModifier & GLUT_ACTIVE_ALT) != 0)
	{
		if (u8_key == 'a' || u8_key == 'A')
			i32_dirHa *= -1;
		else if (u8_key == 'd' || u8_key == 'D')
			i32_dirDec *= -1;
		return true;
	}

	switch (u8_key)
	{
		case 'q':
		case 'Q':
			b_smoothSlew	= false;
			f64_haDeg		-= f64_step;
			f64_targetHaDeg	= f64_haDeg;
			return true;
			break;
		case 'd':
		case 'D':
			b_smoothSlew	= false;
			f64_haDeg		+= f64_step;
			f64_targetHaDeg	= f64_haDeg;
			return true;
			break;
		case 'z':
		case 'Z':
			b_smoothSlew		= false;
			f64_decDeg			= clamp(f64_decDeg + f64_step, -180.0, 180.0);
			f64_targetDecDeg	= f64_decDeg;
			return true;
			break;
		case 'w':
		case 'W':
			b_smoothSlew		= false;
			f64_decDeg			= clamp(f64_decDeg - f64_step, -180.0, 180.0);
			f64_targetDecDeg	= f64_decDeg;
			return true;
			break;
		case 't':
		case 'T':
			//b_siderealTracking = !b_siderealTracking;
			i32_pierSide++;
			i32_pierSide = i32_pierSide % 2;
			return true;
			break;
		case 'f':
		case 'F':
			i32_pierSide *= -1;
			return true;
			break;
		case 'r':
		case 'R':
			b_smoothSlew		= false;
			f64_haDeg			= 0.0;
			f64_decDeg			= 0.0;
			f64_targetHaDeg		= 0.0;
			f64_targetDecDeg	= 90.0;
			i32_pierSide		= 1;
			f64_camYaw			= 35.0;
			f64_camPitch		= 22.0;
			f64_camDist			= 2.60;
			return true;
			break;
		case '+':
			f64_camDist = clamp(f64_camDist - 0.25, 1.0, 8.0);
			return true;
			break;
		case '-':
			f64_camDist = clamp(f64_camDist + 0.25, 1.0, 8.0);
			return true;
			break;
		default:
			break;
	}
	return false;
}
