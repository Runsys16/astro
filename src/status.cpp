#define PANEL_STATUS_CPP

#include "status.h"
#include "main.h"
#include "pos_status.h"
#include "var_mgr.h"
#include "camera_mgr.h"
#include "synscan.h"
#include "lx200.h"

#include "panel_courbe.h"
#include "panel_stdout.h"
#include "panel_enregistre.h"



//PanelCheckBox *     pButtonMode;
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
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void inverse_texture(PanelButton *, bool, string);
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void                logf( char *, ...);
void set_courbe(void)
{
    //inverse_texture( pButtonCourbe,  bPanelCourbe,       "courbe" );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void setAsservissement(void)
{
	unsigned long 		color_light, color;
	logf( (char*)"status::setAsservissement()" );
	
    VarManager::getInstance().set("bAsservissement", bAsservissement);
    fTimeCpt = 0.0; 

    VarManager::getInstance().set("vOrigine.x", panelCourbe->get_vOrigine().x);
    VarManager::getInstance().set("vOrigine.y", panelCourbe->get_vOrigine().y);

    pButtonAsserv->setVal(bAsservissement);
    
	if ( bNuit )
	{
		color_light	= VCF4_2_COLOR32(cRougeF);
		color		= VCF4_2_COLOR32(cRouge);
	}
	else
	{
		color_light	= VCF4_2_COLOR32(cGris);//COLOR32(128, 0, 0, 255);
		color		= VCF4_2_COLOR32(cJaune);
	}

    if (bAsservissement)                				pAsservi->setColor(color);
    else                            					pAsservi->setColor(color_light);
    
	Camera_mgr& cams = Camera_mgr::getInstance();
	if ( bAsservissement )		cams.setAsserv( cams.getCurrent() );
	else						cams.setAsserv( NULL );
    

    logf( (char*)"status::setAsservissement() bAsservissement = %s", BOOL2STR(bAsservissement) );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void set_mode(bool b)
{
    VarManager::getInstance().set("bModeManuel", b);
    bModeManuel = b;

    if (!bModeManuel)               bMouseDeplace = false;
   
    pButtonMode->setVal(bModeManuel);
    
    logf( (char*)"status::set_mode() bModeManuel = %s", BOOL2STR(bModeManuel) );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void call_back_over(PanelButton* pPanel)	{
	//cout << "Button CallBack Over()" << endl;
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void inverse_texture(PanelButton * pButton, bool b, string tex )
{
    
    if ( tex.length() == 0 )    tex = "window";
        
    string down = "images/" + tex + "_down.tga";
    string over = "images/" + tex + "_over.tga";
    
    //logf( (char*)"inverse_texture() , %d \"%s\"", (int) b, tex.c_str() );
    if ( b )
    {
        pButton->setUp(   (char*)down.c_str() );
        pButton->setDown( (char*)down.c_str() );
        pButton->setOver( (char*)down.c_str() );
    }
    else
    {
        pButton->setUp(   (char*)over.c_str() );
        pButton->setDown( (char*)over.c_str() );
        pButton->setOver( (char*)over.c_str() );
    }
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void setPanelCourbeErr( float e )
{
    //logf( (char*) "setPanelCourbeErr( %0.2f )", (float)e );

    char s[20];

    panelCourbe->set_err( e );

    sprintf( s, "+%0.2f", e );
    panelCourbe->get_pXMax()->changeText( (char*)s );
    panelCourbe->get_pYMax()->changeText( (char*)s );

    sprintf( s, "-%0.2f", e );
    panelCourbe->get_pXMin()->changeText( (char*)s );
    panelCourbe->get_pYMin()->changeText( (char*)s );

}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void PanelButtonAsservissement::wheelUp( int, int)
{
    char s[20];
    float err = panelCourbe->get_err();
    if ( this == pUrgentUp || this == pUrgentDown )
    {
	    fLimitCorrection0 /= 0.9f;
        VarManager::getInstance().set("fLimitCorrection0", (float)fLimitCorrection0);
        logf( (char*) "PanelButtonAsservissement::wheelUp() fLimitCorrection0 = %0.2f", (float)fLimitCorrection0 );
        sprintf( s, "%0.0f", fLimitCorrection0 );
    }
    else if ( this == pFlecheHaut || this == pFlecheBas)
    {
        err /= 0.9;
        logf( (char*) "PanelButtonAsservissement::wheelUp() err = %0.2f", (float)err );
        VarManager::getInstance().set( "err", err );

		setPanelCourbeErr(err);

        sprintf( s, "%0.2f", err );
        pCercleErr->set_val( err );
    }
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void PanelButtonAsservissement::wheelDown( int, int)
{
    char s[20];
    float err = panelCourbe->get_err();
    if ( this == pUrgentUp || this == pUrgentDown )
    {
	    fLimitCorrection0 *= 0.9f;
        VarManager::getInstance().set("fLimitCorrection0", (float)fLimitCorrection0);
        logf( (char*) "PanelButtonAsservissement::wheelDown() fLimitCorrection0 = %0.2f", (float)fLimitCorrection0 );
        sprintf( s, "%0.0f", fLimitCorrection0 );
    }
    else if ( this == pFlecheHaut || this == pFlecheBas)
    {
        err *= 0.9;
        logf( (char*) "PanelButtonAsservissement::wheelDown() err = %0.2f", (float)err );
        VarManager::getInstance().set( "err", err );

		setPanelCourbeErr(err);

        sprintf( s, "%0.2f", err );
        pCercleErr->set_val( err );
    }
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void cb_fleche(PanelButton* pPanel)
{
    log( (char*) "cb_fleche()" );

    char s[20];
    float err = panelCourbe->get_err();
    
    if ( pPanel == pFlecheHaut )
    {
        err /= 0.9;
        VarManager::getInstance().set( "err", err );
		setPanelCourbeErr(err);
    }
    else
    if ( pPanel == pFlecheBas )
    {
        err *= 0.9;
        VarManager::getInstance().set( "err", err );
		setPanelCourbeErr(err);
    }
    else
    if ( pPanel == pUrgentUp )
    {
		fLimitCorrection0 *= 1.1f;
        VarManager::getInstance().set("fLimitCorrection0", (float)fLimitCorrection0);
        logf( (char*) "fLimitCorrection0 = %0.2f", (float)fLimitCorrection0 );

    }
    else
    if ( pPanel == pUrgentDown )
    {
		fLimitCorrection0 *= 0.9f;
        VarManager::getInstance().set("fLimitCorrection0", (float)fLimitCorrection0);
        logf( (char*) "fLimitCorrection0 = %0.2f", (float)fLimitCorrection0 );
    }

}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void call_back_up(PanelButton* pPanel)
{
	logf( (char*) "Button CallBack up()" );
	/*
	if ( pPanel == pButtonSerial )
	{
        bPanelSerial = !bPanelSerial;
        VarManager::getInstance().set("bPanelSerial", bPanelSerial);
        ConsoleSerial::getInstance().setVisible( bPanelSerial );
        logf( (char*)"Toggle serial !!!" );

        inverse_texture( pPanel, bPanelSerial, "arduino" );
	}
	else
	if ( pPanel == pButtonStdOut )
	{    float err = panelCourbe->get_err();

        bPanelStdOut = !bPanelStdOut;
        VarManager::getInstance().set("bPanelStdOut", bPanelStdOut);
        panelStdOut->setVisible(bPanelStdOut);
        logf( (char*)"Toggle panelStdOut !!!" );

        inverse_texture( pPanel, bPanelStdOut, "" );
	}
	else
	if ( pPanel == pButtonControl )
	{
        Camera_mgr::getInstance().togglePanel();
        log( (char*)"Toggle panelCamera !!!" );

        Camera * p = Camera_mgr::getInstance().getCurrent();
        if ( p )
        {
            bool b = p->getControlVisible();
            inverse_texture( pButtonControl, b, "camera" );
        }
	}
	else
	if ( pPanel == pButtonResultat )
	{
        bPanelResultat = !bPanelResultat;
        VarManager::getInstance().set("bPanelResultat", bPanelResultat);
        panelResultat->setVisible(bPanelResultat);
        log( (char*)"Toggle panelResultat !!!" );

        inverse_texture( pPanel, bPanelResultat, "cible" );
	}
	else
	if ( pPanel == pButtonCourbe )
	{
        bPanelCourbe = !bPanelCourbe;
        VarManager::getInstance().set("bPanelCourbe", bPanelCourbe);
        panelCourbe->setVisible(bPanelCourbe);
        log( (char*)"Toggle panelCourbe !!!" );

        inverse_texture( pPanel, bPanelCourbe, "courbe" );
	}
	*/
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void call_back_down(PanelButton* pPanel)	{
	//cout << "Button CallBack down()" << endl;
	//pCheck->setVal( !pCheck->getVal() );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void cb_rotationCheck(PanelCheckBox* p)	{
    if (  p == pButtonAsc )
    {
        char cmd[255];
        sprintf( cmd, "sa;g" );
        Serial::getInstance().write_string(cmd);
    }
    else if (  p == pButtonDec )
    {
        char cmd[255];
        sprintf( cmd, "sd;g" );
        Serial::getInstance().write_string(cmd);
    }
    else if (  p == pButtonJoy )
    {
        char cmd[255];
        sprintf( cmd, "j;x0;y0;g" );
        Serial::getInstance().write_string(cmd);
    }
    else if (  p == pButtonSui )
    {
        char cmd[255];
        sprintf( cmd, "S;g" );
        Serial::getInstance().write_string(cmd);
    }
    else if (  p == pButtonRet )
    {
        char cmd[255];
        sprintf( cmd, "p;g" );
        Serial::getInstance().write_string(cmd);
    }
	else
	if ( p == pButtonAsserv )
	{
        bAsservissement = p->getVal(); 
        logf( (char*)"Appui sur cadena !! %s %s", BOOL2STR(bAsservissement), BOOL2STR(pButtonAsserv->getVal())  );
        setAsservissement();
    }
	else
	if ( p == pButtonMode )
	{
    	bModeManuel = !bModeManuel;
        VarManager::getInstance().set("bModeManuel", bModeManuel);
        set_mode(bModeManuel);
	}
	else
	if ( p == pButtonHelp )
	{
        bPanelHelp = !bPanelHelp;
        VarManager::getInstance().set("bPanelHelp", bPanelHelp);
        panelHelp->setVisible(bPanelHelp);
        log( (char*)"Toggle panelHelp !!!" );
	}
	else
	if ( p == pButtonSerial )
	{
        bPanelSerial = !bPanelSerial;
        VarManager::getInstance().set("bPanelSerial", bPanelSerial);
        ConsoleSerial::getInstance().setVisible( bPanelSerial );
        logf( (char*)"Toggle serial !!!" );
	}
	else
	if ( p == pButtonStdOut )
	{
        bPanelStdOut = !bPanelStdOut;
        VarManager::getInstance().set("bPanelStdOut", bPanelStdOut);
        panelStdOut->setVisible(bPanelStdOut);
        logf( (char*)"Toggle panelStdOut !!!" );
	}
	else
	if ( p == pButtonControl )
	{
        log( (char*)"status::cb_rotationCheck() Enregistre un image !!!" );

        Camera * p = Camera_mgr::getInstance().getCurrent();
        if ( p )
        {
			p->setDirname(  panelEnregistre->getDirname()  );
			p->setFilename( panelEnregistre->getFilename() );
			p->enregistre();
        }
	}
	else
	if ( p == pButtonResultat )
	{
        bPanelResultat = !bPanelResultat;
        VarManager::getInstance().set("bPanelResultat", bPanelResultat);
        panelResultat->setVisible(bPanelResultat);
        log( (char*)"Toggle panelResultat !!!" );

        //inverse_texture( pPanel, bPanelResultat, "cible" );
	}
	else
	if ( p == pButtonCourbe )
	{
        bPanelCourbe = !bPanelCourbe;
        VarManager::getInstance().set("bPanelCourbe", bPanelCourbe);
        panelCourbe->setVisible(bPanelCourbe);
        log( (char*)"Toggle panelCourbe !!!" );
	}
	else
	if ( p == pButtonSon )
	{
        bSound = !bSound;
        VarManager::getInstance().set("bSound", bSound);
        pButtonSon->setVal(bSound);
        logf((char*)"Bouton son Active/sDesactive le son : %s", BOOL2STR(bSound) );
	}
	else
	if ( p == pButtonPause )
	{
        bPause = !bPause;
        VarManager::getInstance().set("bPause", bPause);
        pButtonPause->setVal(bPause);
        logf((char*)"Bouton Pause : %s", BOOL2STR(bPause) );
	}
	else
	if ( p == pButtonDeplac )
	{
        if ( !bModeManuel )				bModeManuel = true;
        bMouseDeplace = !bMouseDeplace;
        VarManager::getInstance().set("bMouseDeplace", bMouseDeplace);
        pButtonDeplac->setVal(bMouseDeplace);
        logf((char*)"bMouseDeplace : %s", BOOL2STR(bMouseDeplace) );
	}
	/*
	*/
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
PanelCheckBox* create_window_check_box( string tex, int dx)
{
    if ( tex.length() == 0 )    return NULL;
        
    string strue = "images/" + tex + "_down.tga";
    string sfalse = "images/" + tex + "_over.tga";

    PanelCheckBox* pCheckBox = new PanelCheckBox();
    pCheckBox->setTrue( (char*)strue.c_str() );
    pCheckBox->setFalse( (char*)sfalse.c_str() );

    pCheckBox->setCallBackMouse( cb_rotationCheck );

    pCheckBox->setBackground( (char*)NULL );
    pCheckBox->setPosAndSize( dx, 2, 16, 16 );

    panelStatus->add(pCheckBox);
    return pCheckBox;
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
PanelCheckBox* create_window_check_box( int i, string tex)
{
    return create_window_check_box(tex, X_CHECK_BOX+ i*DX_ICON_STATUS);
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
PanelButton* create_window_button( int i, string tex)
{
    PanelButton * pButton = new PanelButton();
    panelStatus->add(pButton);
    
    pButton->setPosAndSize( 450+ i*DX_ICON_STATUS, 2, 16, 16 );
    
    
    if ( tex.length() == 0 )    tex = "window";
        
    string down = "images/" + tex + "_down.tga";
    string over = "images/" + tex + "_over.tga";

    pButton->setUp(   (char*)down.c_str() );
    pButton->setDown( (char*)over.c_str() );
    pButton->setOver( (char*)over.c_str() );

	pButton->setCallBackOver( call_back_over );
	pButton->setCallBackUp( call_back_up );
	pButton->setCallBackDown( call_back_down );
	
	return pButton;
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void create_fleches( int x, char* up, char* down, PanelButtonAsservissement* &pUp, PanelButtonAsservissement* &pDown )
{
    pUp = new PanelButtonAsservissement();
    panelStatus->add(pUp);
    
    pUp->setPosAndSize( x, 2, 10, 8 );

    pUp->setUp(   up );
    pUp->setDown( up );
    pUp->setOver( up );

	pUp->setCallBackUp(   cb_fleche );


    pDown = new PanelButtonAsservissement();
    panelStatus->add(pDown);

    pDown->setPosAndSize( x, 2+8, 10, 8 );

    pDown->setUp(   down );
    pDown->setDown( down );
    pDown->setOver( down );

	pDown->setCallBackUp(   cb_fleche );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
int xAsserv, yAsserv;
void click_left_cercle_asserv( int xm, int ym ) 
{
    logf((char*)"click_left_cercle_asserv( %d, %d)", xm, ym );
    //pCercleAsserv->setPosAndSize( 200, -200, 180, 20 );
    xAsserv =     pCercleAsserv->getPosX();
    yAsserv =     pCercleAsserv->getPosY();
    //pCercleAsserv->setPos( xAsserv, yAsserv-100-8 );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void release_left_cercle_asserv( int xm, int ym ) 
{
    logf((char*)"release_left_cercle_asserv( %d, %d)  val = %0.2f", xm, ym, (float)fLimitCorrection0 );
    //logf((char*)"val = %lf",  fLimitCorrection0 );
    VarManager::getInstance().set( "fLimitCorrection0", fLimitCorrection0 );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void cb_motion(int,int);
void click_left_cercle_err( int xm, int ym ) 
{
    logf((char*)"click_left_cercle_err( %d, %d)", xm, ym );
    //pCercleAsserv->setPosAndSize( 200, -200, 180, 20 );
    xAsserv =     pCercleErr->getPosX();
    yAsserv =     pCercleErr->getPosY();
    pCercleErr->setMotion( cb_motion );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void release_left_cercle_err( int xm, int ym ) 
{
	dErr = pCercleErr->get_val();
	
	panelCourbe->set_err( dErr );
	panelCourbe->update_err();
	
    logf((char*)"release_left_cercle_err( %d, %d)  val = %0.2f", xm, ym, (float)dErr );
    VarManager::getInstance().set( "err", (float)dErr );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void click_left_cercle_suivi1( int xm, int ym ) 
{
    logf((char*)"click_left_cercle_err( %d, %d)", xm, ym );
    //pCercleAsserv->setPosAndSize( 200, -200, 180, 20 );
    xAsserv =     pCercleErr->getPosX();
    yAsserv =     pCercleErr->getPosY();
    //pCercleErr->setPos( xAsserv, yAsserv-100-8 );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void release_left_cercle_suivi1( int xm, int ym ) 
{
    logf((char*)"release_left_cercle_suivi1( %d, %d)  val = %0.2f", xm, ym, (float)fLimitCorrection1 );
    VarManager::getInstance().set( "fLimitCorrection1", (float)fLimitCorrection1 );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void release_left_cercle_temps( int xm, int ym ) 
{
    logf((char*)"release_left_cercle_temps( %d, %d)  val = %0.2f", xm, ym, (float)fTimeCorrection );
    VarManager::getInstance().set( "fTimeCorrection", (float)fTimeCorrection );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void cb_motion( int xm, int ym ) 
{
    logf((char*)"cb_motion( %d, %d)", xm, ym );
    if ( panelCourbe == NULL )			return;
	char s[20];
    
    
    if ( panelCourbe )		dErr = panelCourbe->get_err();
    dErr = pCercleErr->get_val();			// callback sur deplacement de la souris

    snprintf( s, sizeof(s), "%0.2f", (float)dErr );
    pCercleErr->changeText( s );
	setPanelCourbeErr(dErr);
	VarManager::getInstance().set( "err", (float)dErr );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void change_perr( double* pDouble ) 
{
	pCercleErr->set_pVal( pDouble );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void create_windows_button()
{
	logf((char*)"status::create_windows_button()" );
    char s[55];
	int pos = 0;
	
    pButtonHelp     = create_window_check_box( pos++, "help" );		pButtonHelp->setExtraString( string("Button Help") );
    pButtonControl  = create_window_check_box( pos++, "camera" );	pButtonControl->setExtraString( string("Button Camera") );
    pButtonResultat = create_window_check_box( pos++, "cible" );	pButtonResultat->setExtraString( string("Button Resultat") );
    pButtonCourbe   = create_window_check_box( pos++, "courbe" );	pButtonCourbe->setExtraString( string("Button Courbe") );
    pButtonStdOut   = create_window_check_box( pos++, "console" );	pButtonStdOut->setExtraString( string("Button StdOut") );
    pButtonSerial   = create_window_check_box( pos++, "arduino" );	pButtonSerial->setExtraString( string("Button Serial") );

	pos++;

    pButtonMode     = create_window_check_box( pos++, "mode" );		pButtonMode->setExtraString( string("Button Mode") );
    pButtonDeplac   = create_window_check_box( pos++, "pas" );		pButtonDeplac->setExtraString( string("Button Deplacement") );
    pButtonAsserv   = create_window_check_box( pos++, "cadena" );	pButtonAsserv->setExtraString( string("Button Asservissement") );
    pButtonSon      = create_window_check_box( pos++, "son" );		pButtonSon->setExtraString( string("Button Son") );

	pos++;

    pButtonAsc      = create_window_check_box( pos++, "asc" );		pButtonAsc->setExtraString( string("Button Asc Droite") );
    pButtonDec      = create_window_check_box( pos++, "dec" );		pButtonDec->setExtraString( string("Button Declinaison") );
    pButtonJoy      = create_window_check_box( pos++, "joy" );		pButtonJoy->setExtraString( string("Button Joystick") );
    pButtonSui      = create_window_check_box( pos++, "terre" );	pButtonSui->setExtraString( string("Button Suivi rotation terre") );
    pButtonRet      = create_window_check_box( pos++, "retour" );	pButtonRet->setExtraString( string("Button Retour arduino") );
    
    pButtonPause    = create_window_check_box( "pause", 10 );		pButtonPause->setExtraString( string("Button Pause") );


	//--------------------------------------------------------
	int X = ++pos*DX_ICON_STATUS + X_CHECK_BOX;
    create_fleches( X, (char*)"images/fleche_haut.tga", (char*)"images/fleche_bas.tga", pFlecheHaut, pFlecheBas);
	//--------------------------------------------------------
	//			pCercleErr
	//--------------------------------------------------------
	pCercleErr = new PanelSpinEditText();
	X += 12;    pCercleErr->setPosAndSize( X, 2, 40, 20 );
	

    //sprintf( s,"%0.2f", VarManager::getInstance().getf("dErr")  );
    pCercleErr->changeText( "0.0" );

    pCercleErr->set( 0.0, 5.0, 2, 4 );
    pCercleErr->set_ndecimal( 2 );
    pCercleErr->set_val( 0.0 );					// initialisation à zero l'objet panelCourbe n'est pas encore créé
    
    pCercleErr->setClickLeft( click_left_cercle_err );
    pCercleErr->setReleaseLeft( release_left_cercle_err );
    pCercleErr->setMotion( (motion_cb_t) cb_motion );			// callback sur deplacement de la souris

    panelStatus->add( pCercleErr );
    pCercleErr->setExtraString( string("STATUS::Err") );
	//--------------------------------------------------------
	//     pCercleAsserv
	//--------------------------------------------------------
    X += 35;
    create_fleches( X, (char*)"images/fleche_haut.tga", (char*)"images/fleche_bas.tga", pUrgentUp, pUrgentDown);

	pCercleAsserv = new PanelSpinEditText();
	X += 12;    pCercleAsserv->setPosAndSize( X, 2, 40, 20 );
	
    //pCercleAsserv->setClickLeft( click_left_cercle_asserv );
    pCercleAsserv->setReleaseLeft( release_left_cercle_asserv );

    sprintf( s,"%0.0f", fLimitCorrection0 );
    pCercleAsserv->changeText( s );

    //  Valeur de l'edition dimension de la
    pCercleAsserv->set( 1, 600, 760, 4 );
    pCercleAsserv->set_delta( 20, -100 );
    //pCercleAsserv->set_nb( 2 );
    pCercleAsserv->set_val( fLimitCorrection0 );
    pCercleAsserv->set_pVal( &fLimitCorrection0 );

    panelStatus->add( pCercleAsserv );
    pCercleAsserv->setExtraString( string("STATUS::Asservi") );
	//--------------------------------------------------------
	//		pCercleSuivi1
	//--------------------------------------------------------
	pCercleSuivi1 = new PanelSpinEditText();
	X += 35;    pCercleSuivi1->setPosAndSize( X, 2, 40, 20 );
	
    //pCercleSuivi1->setClickLeft( click_left_cercle_suivi1 );
    pCercleSuivi1->setReleaseLeft( release_left_cercle_suivi1 );

    sprintf( s,"%0.0f", fLimitCorrection1 );
    pCercleSuivi1->changeText( s );

    //  Valeur de l'edition dimension de la
    pCercleSuivi1->set( 1, 600, 760, 4 );
    pCercleSuivi1->set_delta( 20, -100 );
    //pCercleAsserv->set_nb( 2 );
    pCercleSuivi1->set_val( fLimitCorrection1 );
    pCercleSuivi1->set_pVal( &fLimitCorrection1 );

    panelStatus->add( pCercleSuivi1 );
    pCercleSuivi1->setExtraString( string("STATUS::fLimitCorrection1") );
	//--------------------------------------------------------
	//		pCercleTemps
	//--------------------------------------------------------
	pCercleTemps = new PanelSpinEditText();
	X += 35;    pCercleTemps->setPosAndSize( X, 2, 40, 20 );
	
    //pCercleTemps->setClickLeft( click_left_cercle_suivi1 );
    pCercleTemps->setReleaseLeft( release_left_cercle_temps );

    sprintf( s,"%0.2f", (float)(fTimeCorrection)  );
    pCercleTemps->changeText( s );

    //  Valeur de l'edition dimension de la
    pCercleTemps->set( 0.0, 20.0, 4, 4 );
    pCercleTemps->set_ndecimal( 2 );

    pCercleTemps->set_val( fTimeCorrection );
    pCercleTemps->set_pVal( &fTimeCorrection );

    panelStatus->add( pCercleTemps );
    pCercleTemps->setExtraString( string("STATUS::fTimeCorrection") );
	//--------------------------------------------------------
    posStatusX = X+35;
	//--------------------------------------------------------
	//#define POLICE "usr/share/fonts/truetype/liberation/LiberationMono-Bold.ttf",
	//#define POLICE "usr/share/fonts/truetype/ubuntu/Ubuntu-B.ttf",
	//#define POLICE "fonts/IFAOGrecBold.ttf" ,
	//WindowsManager::getInstance().add( pAlpha );
	//WindowsManager::getInstance().add( pDelta );
	if ( bNuit )		status_nuit( VCF4_2_COLOR32(cRouge) );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void idleStatus()
{
	static bool old_bNuit = !bNuit;
    //-----------------------------------------------------------------------
    // Gestion des connexions logiciel /dev/:
    // arduino et stellarium
    //-----------------------------------------------------------------------
    if ( dPasSideral != oldPas )
    {
        char str[255];
        sprintf( str, "pas:%0.4f", dPasSideral );
        pPas->changeText( (char*)str );
        oldPas = dPasSideral;
    }
    //-----------------------------------------------------------------------
    // Gestion de la pause
    //-----------------------------------------------------------------------
    //if (!bPause || bOneFrame )    {
        Camera_mgr::getInstance().change_background_camera();
        if (bOneFrame)      { updatePanelPause(true); }
    //}


    bool b;
    Camera * p = Camera_mgr::getInstance().getCurrent();
    if ( p )      b = p->getControlVisible();
    pButtonControl->setVal( b );

    pButtonSerial->setVal( bPanelSerial );
    pButtonStdOut->setVal( bPanelStdOut );
    pButtonResultat->setVal( bPanelResultat );
    pButtonCourbe->setVal( bPanelCourbe );
    pButtonHelp->setVal( bPanelHelp );
    pButtonSon->setVal( bSound );
    pButtonPause->setVal( bPause );
    pButtonDeplac->setVal( bMouseDeplace );

	//-----------------------------------------------------------------------
    if ( old_bNuit != bNuit )
    {
		if ( !bNuit )		status_nuit( COLOR_WHITE );
		else				status_nuit( COLOR32(255, 0, 0, 255) );
		
		if ( bAsservissement != pButtonAsserv->getVal() )   setAsservissement();
		
		old_bNuit = bNuit;
	}

    /*
    if ( bFirstStatus )
    {
        logf( (char*)"[WARNING ] Change mode manuel : %s", BOOL2STR(bModeManuel) );
        set_mode(bModeManuel);
        setAsservissement();
    }
    */

    bFirstStatus = false;
    if ( bModeManuel != pButtonMode->getVal() )     set_mode(bModeManuel);
    

    

	if ( panelCourbe!= NULL && pCercleErr->get_pVal()==NULL )
	{
		double* pErr = panelCourbe->get_perr();
		logf( (char*)"err=%0.2f", *pErr );
	    pCercleErr->set_pVal( pErr );
	}

	unsigned long 		color		= VCF4_2_COLOR32( cJaune );
	unsigned long 		color_light = VCF4_2_COLOR32( cGris );
	if ( bNuit )		 {
		color_light = COLOR32(128, 0, 0, 255);
		color		= COLOR32(255, 0, 0, 255);
	}
	
  	if (bMouseDeplace)              				pDeplacement->setColor(color);
    else                            				pDeplacement->setColor(color_light);

	
    if ( Serveur_mgr::getInstance().isConnect() )	pStellarium->setColor(color);
    else                            				pStellarium->setColor(color_light);
	
    if ( LX200::getInstance().isConnect() )	
    {
    	pRacket->changeText( (char*)"LX200" );
    	pRacket->setColor(color);				
    }
	else
    if ( SYNSCAN::getInstance().isConnect() )	
    {
    	pRacket->changeText( (char*)"SYNSCAN" );
    	pRacket->setColor(color);				
    }
	else
    {
    	pRacket->changeText( (char*)"Racket" );
    	pRacket->setColor(color_light);
	}
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void status_nuit(unsigned long color )
{
	
	unsigned long 		color_light = COLOR_GREY;
	
	if ( bNuit )
	{
		color_light	= VCF4_2_COLOR32(cRougeF);
		color		= VCF4_2_COLOR32(cRouge);
	}
	else
	{
		color_light	= VCF4_2_COLOR32(cGris);
		color		= VCF4_2_COLOR32(cBlanc);
	}


	pCercleAsserv->setColor( color );
	pCercleErr->setColor( color );
	pCercleTemps->setColor( color );
	pCercleSuivi1->setColor( color );

	pFlecheHaut->setColor( color );
	pFlecheBas->setColor( color );

	pUrgentUp->setColor( color );
	pUrgentDown->setColor( color );

	pFramesCapture->setColor( color );

	if ( !bNuit )		color = VCF4_2_COLOR32( cJaune );

	if (bMouseDeplace)              				pDeplacement->setColor(color);
    else                            				pDeplacement->setColor(color_light);

    if (bAsservissement)               				pAsservi->setColor(color);
    else                            				pAsservi->setColor(color_light);

    if ( bSuivi )                   				pSuivi->setColor(color);
    else                            				pSuivi->setColor(color_light);
    
    if ( Serial::getInstance().isConnect() )        pArduino->setColor(color);
    else                                            pArduino->setColor(color_light);

    if ( Serveur_mgr::getInstance().isConnect() )	pStellarium->setColor(color);
    else                            				pStellarium->setColor(color_light);

    if ( LX200::getInstance().isConnect() )	
    {
    	pRacket->changeText( (char*)"LX200" );
    	pRacket->setColor(color);				
    }
	else
    if ( SYNSCAN::getInstance().isConnect() )	
    {
    	pRacket->changeText( (char*)"SYNSCAN" );
    	pRacket->setColor(color);				
    }
	else
    {
    	pRacket->changeText( (char*)"Racket" );
    	pRacket->setColor(color_light);
	}
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------


