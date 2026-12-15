#ifndef PANEL_STATUS_H
#define PANEL_STATUS_H
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
#include <GL/glew.h>
#include <GL/freeglut.h>
#include "MathAstro.h"
#include <WindowsManager.h>
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------

class PanelButtonAsservissement : public PanelButton
{
	public:
		virtual void		wheelUp(int, int);
		virtual void		wheelDown(int, int);
};


#ifdef PANEL_STATUS_CPP
/*
	PanelCheckBox *     pButtonSerial;
	PanelCheckBox *     pButtonStdOut;
	PanelCheckBox *     pButtonControl;
	PanelCheckBox *     pButtonResultat;
	PanelCheckBox *     pButtonCourbe;
	PanelCheckBox *     pButtonHelp;
	PanelCheckBox *     pButtonAsc;
	PanelCheckBox *     pButtonDec;
	PanelCheckBox *     pButtonJoy;
	PanelCheckBox *     pButtonSui;
	PanelCheckBox *     pButtonRet;
	PanelCheckBox *     pButtonMode;
	PanelCheckBox *     pButtonSon;
	PanelCheckBox *     pButtonPause;
	PanelCheckBox *     pButtonDeplac;
	PanelSpinEditText*  pCercleAsserv;
	PanelSpinEditText*  pCercleErr;
	PanelSpinEditText*  pCercleSuivi1;
	PanelSpinEditText*  pCercleTemps;

	PanelButtonAsservissement *       pFlecheHaut;
	PanelButtonAsservissement *       pFlecheBas;

	PanelButtonAsservissement *       pUrgentUp;
	PanelButtonAsservissement *       pUrgentDown;


	PanelCheckBox *     pButtonAsserv;

	//--------------------------------------------------------------------------------------------------------------------
	double  oldPas = -1.0;
	double  old;
	float   err_old = -1.0;
	float   urg_old = -1.0;
	bool    bFirstStatus = true;
	int		xAsserv, yAsserv;
	*/
//--------------------------------------------------------------------------------------------------------------------
#else
	extern PanelCheckBox *     pButtonSerial;
	extern PanelCheckBox *     pButtonStdOut;
	extern PanelCheckBox *     pButtonControl;
	extern PanelCheckBox *     pButtonResultat;
	extern PanelCheckBox *     pButtonCourbe;
	extern PanelCheckBox *     pButtonHelp;
	extern PanelCheckBox *     pButtonAsc;
	extern PanelCheckBox *     pButtonDec;
	extern PanelCheckBox *     pButtonJoy;
	extern PanelCheckBox *     pButtonSui;
	extern PanelCheckBox *     pButtonRet;
	extern PanelCheckBox *     pButtonMode;
	extern PanelCheckBox *     pButtonSon;
	extern PanelCheckBox *     pButtonPause;
	extern PanelCheckBox *     pButtonDeplac;
	extern PanelSpinEditText*  pCercleAsserv;
	extern PanelSpinEditText*  pCercleErr;
	extern PanelSpinEditText*  pCercleSuivi1;
	extern PanelSpinEditText*  pCercleTemps;

	extern PanelButtonAsservissement *       pFlecheHaut;
	extern PanelButtonAsservissement *       pFlecheBas;

	extern PanelButtonAsservissement *       pUrgentUp;
	extern PanelButtonAsservissement *       pUrgentDown;

	extern PanelCheckBox *     pButtonAsserv;

	//--------------------------------------------------------------------------------------------------------------------
	extern double  oldPas0;
	extern double  old;
	extern float   err_old0;
	extern float   urg_old;
	extern bool    bFirstStatus;
	extern int xAsserv, yAsserv;
//--------------------------------------------------------------------------------------------------------------------
#endif//
//--------------------------------------------------------------------------------------------------------------------
void			inverse_texture(PanelButton *, bool, string);
void			logf( char *, ...);
void			set_courbe(void);
void			setAsservissement(void);
void			set_mode(bool b);
void			call_back_over(PanelButton* pPanel);
void			inverse_texture(PanelButton * pButton, bool b, string tex );
void			setPanelCourbeErr( float e );
//void			PanelButtonAsservissement::wheelUp( int, int);
//void			PanelButtonAsservissement::wheelDown( int, int);
void			cb_fleche(PanelButton* pPanel);
void			call_back_up(PanelButton* pPanel);
void			call_back_down(PanelButton* pPanel);
void			cb_rotationCheck(PanelCheckBox* p);
PanelCheckBox*	create_window_check_box( string tex, int dx);
PanelCheckBox*	create_window_check_box( int i, string tex);
PanelButton*	create_window_button( int i, string tex);
void			create_fleches( int x, char* up, char* down, PanelButtonAsservissement* &pUp, PanelButtonAsservissement* &pDown );
void			release_left_cercle_asserv( int xm, int ym );
void			cb_motion(int,int);
void			click_left_cercle_err( int xm, int ym );
void			release_left_cercle_err( int xm, int ym );
void			click_left_cercle_suivi1( int xm, int ym ); 
void			release_left_cercle_suivi1( int xm, int ym ); 
void			release_left_cercle_temps( int xm, int ym );
void			cb_motion( int xm, int ym );
void			change_perr( double* pDouble );
void			create_windows_button();
void			idleStatus();
void			status_nuit(unsigned long color );
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------

#endif
