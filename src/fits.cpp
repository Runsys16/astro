#include "fits.h"
//--------------------------------------------------------------------------------------------------------------------
//
// Lecture des fichiers FITS (Flexible Image Transport System)
//		https://www.aanda.org/articles/aa/full_html/2010/16/aa15362-10/aa15362-10.html
//		https://fits.gsfc.nasa.gov/standard30/fits_standard30.pdf
//
//--------------------------------------------------------------------------------------------------------------------
//--------------------------------------------------------------------------------------------------------------------
Fits::Fits(string filename, PanelCapture* p)
{
    logf((char*)"Constructeur Fits::Fits() -------------" );
    log_tab(true);
    
    readBgr.ptr = NULL;
    _filename = filename;
    pPanelCapture = p;
    
    bValid = false;
    bFlip = true;
    
    bDebugPC = false;
    bDebugCD = false;
    nbPC = 0;
    nbCD = 0;

    dCDELT1 =  1.0;
    dCDELT2 =  1.0;

    dCRPIX1 = -1.0;
    dCRPIX2 = -1.0;

    dCRVAL1 =  0.0;
    dCRVAL2 =  0.0;

    dCBLACK = -1.0;
    dCWHITE = -1.0;
    
    dMIPS_HI = -9999999.0;
    dMIPS_LO = -9999999.0;

    dDATAMAX = -1.0;
    dDATAMIN = -1.0;

    dCD1_1  = -1.0;
    dCD1_2  = -1.0;
    dCD2_1  = -1.0;
    dCD2_2  = -1.0;

    dBZERO  = -9999999.0;
    dBSCALE = -9999999.0;
    iOFFSET = -1;

	bCD = bPC = false;

	mPC.identity();
	mCD.identity();
	mEchl.identity();
	mMat.identity();
	mMatInv.identity();

    dMin0 = dMin1 = dMin2 = dMin3 = 999999999999.9;
    dMax0 = dMax1 = dMax2 = dMax3 = -999999999999.9;

	pPanelCorrectionFits = NULL;
	pPanelFits = NULL;
	//------------------------------------------------------------------------
	create_panel_fits();
	//create_correction_fits();
	//------------------------------------------------------------------------
    log_tab(false);
    logf((char*)"Constructeur Fits::Fits() -------END------" );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::create_correction_fits()
{
	//------------------------------------------------------------------------
    VarManager& 		var	= VarManager::getInstance();
	WindowsManager&     wm  = WindowsManager::getInstance();

    pPanelCorrectionFits = new PanelCorrectionFits();
    pPanelCorrectionFits->setPos( 150, 150 );
    
    //pPanelCorrectionFits->getCDELT1()->set_val( dCDELT1 );
    //pPanelCorrectionFits->getCDELT2()->set_val( dCDELT2 );
    //pPanelCorrectionFits->getCDELT1()->set_pVal( (double*)&dCDELT1 );
    //pPanelCorrectionFits->getCDELT2()->set_pVal( (double*)&dCDELT2 );


	pPanelCorrectionFits->getCDELT1()->set_val( vCRPIX.x );
    pPanelCorrectionFits->getCDELT1()->set_pVal( (double*)&(vCRPIX.x) );
    
    pPanelCorrectionFits->getCDELT2()->set_val( vCRPIX.y );
    pPanelCorrectionFits->getCDELT2()->set_pVal( (double*)&(vCRPIX.y) );
    
	pPanelCorrectionFits->setVisible( var.getb("bAffFitsCorrection") );

    wm.add( pPanelCorrectionFits );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::create_panel_fits()
{
	WindowsManager&     wm  = WindowsManager::getInstance();

    pPanelFits = new PanelFits();
    pPanelFits->setPosAndSize( 10, 10, 650, 150 );
    pPanelFits->setVisible( false );

    //wm.add( pPanelFits );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
Fits::~Fits()
{
    logf((char*)"Destructeur Fits::~Fits()" );

	WindowsManager&     wm  = WindowsManager::getInstance();
    //if ( readBgr.ptr != NULL )          free( readBgr.ptr );
    //readBgr.ptr = NULL;
	if ( pPanelFits )
	{
		wm.sup(pPanelFits);
		delete pPanelFits;
	}
	if ( pPanelCorrectionFits )
	{
		wm.sup(pPanelCorrectionFits);
		delete pPanelFits;
	}
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::chargeFits()
{
	int n = 0;
	//bEOF = false;
	//while( !bEOF )    {
	while( true )    {
		if ( chargeHDU(n++) )		break;
		if ( n>10)	{
			logf( (char*)"[Erreur} Chargement de 3 FDU" );
			logf( (char*)"  %s", _filename.c_str() );
			return;
		}
	}
    
    chargeTexture(n);
    
    sauveMatrice();
}
//--------------------------------------------------------------------------------------------------------------------
//
// Lit un bloc HDU de l'entete FITS
// ---------------------------------
// Appelle des fonctions d'extractions de donnees
// Mise en place des variables
// 
//------------------------------
// retour = true si denier bloc
//
//--------------------------------------------------------------------------------------------------------------------
bool Fits::chargeHDU(int n)
{
    //_filename = filename;

    logf( (char*)"Fits::chargeHDU(%d)", n );
    bool bRet = false;

    std::ifstream fichier;
    fichier.open(_filename, std::ios_base::app);

    if ( !fichier ) 
    {
        logf( (char*)"[ERROR]impossble d'ouvrir : '%s'", (char*)_filename.c_str() );
        return true;
    }

    fichier.seekg( 0, fichier.end );
    int lenght = fichier.tellg();
    fichier.seekg( (long)n*LENGTH_HDU, fichier.beg );

    char buffer[LENGTH_HDU];
    fichier.read(buffer, LENGTH_HDU);
    
    for( int i=0; i<(LENGTH_HDU/80); i++ )
    {
        string k = "";	// key
        string v = "";  // value
        
		//  Recuperation de la valeur keyword        
        for( int j=0; j<8; j++ )
        {
            k = k + buffer[i*80+j];
        }
        
		//  Recuperation de la valeur        
        for( int j=9; j<80; j++ )
        {
            v = v + buffer[i*80+j];
        }

        //logf( (char*)"Fits::chargeHDU()         '%s' : '%s'", (char*)k.c_str() ,(char*)v.c_str() );
        
             if ( k.find("BITPIX") == 0 )				readBITPIX(v);
        else if ( k.find("NAXIS") == 0 )				readNAXIS( k, v );
        else if ( k.find("CDELT" ) == 0 )				readCDELT( k, v );
        else if ( k.find("CR") == 0 )					readCR( k, v );
        else if ( k.find("CD") == 0 )					readCD( k, v );
        else if ( k.find("PC") == 0 )					readPC( k, v );
        
        else if ( k.find("BZERO   ") == 0 )             dBZERO		= getDouble( v );
        else if ( k.find("BSCALE  ") == 0 )             dBSCALE 	= getDouble( v );
        else if ( k.find("OFFSET  ") == 0 )             iOFFSET		= getInt( v );
        else if ( k.find("CWHITE  ") == 0 )				dCWHITE		= getDouble( v );
        else if ( k.find("CBLACK  ") == 0 )				dCBLACK		= getDouble( v );
        else if ( k.find("MIPS-HI ") == 0 )				dMIPS_HI	= getDouble( v );
        else if ( k.find("MIPS-LO ") == 0 )				dMIPS_LO	= getDouble( v );
        else if ( k.find("DATAMAX ") == 0 )				dDATAMAX	= getDouble( v );
        else if ( k.find("DATAMIN ") == 0 )				dDATAMIN	= getDouble( v );
        else if ( k.find("HISTORY ") == 0 )				
        {
        	k = "";
	        for( int j=0; j<80; j++ )            k = k + buffer[i*80+j];
	        v = "";
        	//readHistory( k );
        }
        else if ( v.find("ASILive") != -1 )
    	{ 
    		log( (char*)"Image ASI" ); 
    		bFlip = false; 
    	}
        else if ( v.find("oacapture") != -1 )
    	{ 
    		log( (char*)"Image oacapture" ); 
    		bFlip = false; 
    	}
        
        // Sauvegarde de la ligne
        row r;
        
        r.key = k;
        r.value = v;
        datas.push_back( r );
        
        // Affichage de l'entete
        // panelFits
        pPanelFits->add_key_value( k, v);
        
        if ( bDebugPC ) 			debug_PC();
        if ( bDebugCD ) 			debug_CD();
        
        // Fin d'entete HDU
        if ( k.find("END") == 0 )       { bRet = true; break; }
    }

    fichier.close();
    
	if ( nBITPIX == -32 )			nBITPIX = 32;
	
	//--------------------------------------------------------------------
	// correction CDELT1
	// https://danmoser.github.io/notes/gai_fits-imgs.html#fits-header-example
	//
	// https://www.atnf.csiro.au/computing/software/miriad/progguide/node33.html    : Table 2.8
	//
	//dCDELT1 =  dCDELT1 / cos( DEG2RAD(dCRVAL2) );
	//
	//voir void Fits::J2000_2_tex(vec2 j, vec2& s )
	//voir void Fits::tex_2_J2000(vec2 j, vec2& s )
	
	vCRPIX =  vec2( dCRPIX1, dCRPIX2 );
	vCRVAL =  vec2( dCRVAL1, dCRVAL2 );
	vCDELT =  vec2( dCDELT1, dCDELT2 );

	/*
    pPanelCorrectionFits->getCDELT1()->set_val( vCDELT.x );
    pPanelCorrectionFits->getCDELT1()->set_pVal( (double*)&(vCDELT.x) );
    
    pPanelCorrectionFits->getCDELT2()->set_val( vCDELT.y );
    pPanelCorrectionFits->getCDELT2()->set_pVal( (double*)&(vCDELT.y) );
	*/
	return bRet;
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
bool Fits::intersection( vec2&r, vec2& a, vec2& b, vec2& c, vec2& d )
{
    vec2 I = vec2(b.x - a.x, b.y - a.y);
    vec2 J = vec2(d.x - c.x, d.y - c.y);
    
    float m = 0, k = 0, diviseur = I.x * J.y - I.y * J.x;
 
    if(diviseur != 0)
    {
        m = (I.x * a.y - I.x * c.y - I.y * a.x + I.y * c.x ) / diviseur;
        k = (J.x * a.y - J.x * c.y - J.y * a.x + J.y * c.x ) / diviseur;
    }
   	
   	//vec2 rr = c + m * J;
   	vec2 rr = a + k * I;
   	r.x = rr.x;
   	r.y = rr.y;
   	
   	if ( m>=a.x && m<=b.x) 			return true;
	return false;
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::intersectionH( vec2&r, vec2& c, vec2& d )
{
	vec2 a = vec2( -nNAXISn[0]/2, -nNAXISn[1]/2 );
	vec2 b = vec2(  nNAXISn[0]/2, -nNAXISn[1]/2 );

	intersection( r, a, b, c, d);
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::intersectionB( vec2&r, vec2& c, vec2& d )
{
	vec2 a = vec2( -nNAXISn[0]/2, nNAXISn[1]/2 );
	vec2 b = vec2(  nNAXISn[0]/2, nNAXISn[1]/2 );

	intersection( r, a, b, c, d);
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::intersectionG( vec2&r, vec2& c, vec2& d )
{
	vec2 a = vec2( -nNAXISn[0]/2, -nNAXISn[1]/2 );
	vec2 b = vec2( -nNAXISn[0]/2,  nNAXISn[1]/2 );

	intersection( r, a, b, c, d);
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::intersectionD( vec2&r, vec2& c, vec2& d )
{
	vec2 a = vec2( nNAXISn[0]/2, -nNAXISn[1]/2 );
	vec2 b = vec2( nNAXISn[0]/2,  nNAXISn[1]/2 );

	intersection( r, a, b, c, d);
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
double Fits::computeEchelle(vec2 v)
{
	vec2 w = mMatInv * v;
	
	return  5.0 * w.length() / v.length();
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::normalizeEchelleMatrice()
{
	return;
	if ( dCDELT1==1.0 && dCDELT2==1.0)	{
		dCDELT1 /= 1000.0;
		dCDELT2 /= 1000.0;
		/*
		pPanelCorrectionFits->getCDELT1()->set_val( dCDELT1 );
		pPanelCorrectionFits->getCDELT1()->set_pVal( (double*)&dCDELT1 );
		pPanelCorrectionFits->getCDELT2()->set_val( dCDELT2 );
		pPanelCorrectionFits->getCDELT2()->set_pVal( (double*)&dCDELT2 );
		*/
		dPC1_1 *= 1000.0;
		dPC1_2 *= 1000.0;
		dPC2_1 *= 1000.0;
		dPC2_2 *= 1000.0;
		
		mEchl *= 1000.0;
	}
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::sauveMatrice()
{
	/*
    pPanelCorrectionFits->getCDELT1()->set_val( vCRPIX.x );
    pPanelCorrectionFits->getCDELT1()->set_pVal( (double*)&(vCRPIX.x) );
    
    pPanelCorrectionFits->getCDELT2()->set_val( vCRPIX.y );
    pPanelCorrectionFits->getCDELT2()->set_pVal( (double*)&(vCRPIX.y) );
	*/
	
	//------------------------------------------------------------------------
	// Calcul de la matrice  d'echelle
	//------------------------------------------------------------------------
	mat2 mMoinsY	= mat2( 1.0, 0.0, 0.0, -1.0 );
	double _x;
	
	if ( bPC )	{
		_x =  vCDELT.x / cos( DEG2RAD(vCRVAL.y) );
	}
	else
	if ( bCD )	{
		vCRPIX.y = nNAXISn[1] - vCRPIX.y;
		_x =  1.0 / cos( DEG2RAD(vCRVAL.y) );
	}
	mEchl = mat2( _x, 0.0, 0.0, dCDELT2 );
	//------------------------------------------------------------------------
	// Calcul de la matrice et de son inverse
	//------------------------------------------------------------------------
	if (bPC)		mMat = mEchl * mPC * mMoinsY;
	if (bCD)		mMat = mEchl * mCD * mMoinsY;
	
	mMatInv			= mMat.inverse();
	//------------------------------------------------------------------------
	char STR[255];
    row r;

    r.key = "mEchl";    mEchl.to_str(STR);		r.value = string( STR );
    pPanelFits->add_key_value( r.key, r.value );
	
    r.key = "mPC";    	mPC.to_str(STR);			r.value = string( STR );
    pPanelFits->add_key_value( r.key, r.value );

    r.key = "mCD";		mCD.to_str(STR);			r.value = string( STR );
    pPanelFits->add_key_value( r.key, r.value );

    r.key = "mMat";		mMat.to_str_exp(STR);			r.value = string( STR );
    //r.key = "mMat";		mMat.to_str(STR);			r.value = string( STR );
    pPanelFits->add_key_value( r.key, r.value );

    r.key = "mMatInv";	mMatInv.to_str(STR);		r.value = string( STR );
    pPanelFits->add_key_value( r.key, r.value );

    r.key = "vCRPIX";	vCRPIX.to_str(STR);		r.value = string( STR );
    pPanelFits->add_key_value( r.key, r.value );

    r.key = "vCRVAL";	vCRVAL.to_str(STR);		r.value = string( STR );
    pPanelFits->add_key_value( r.key, r.value );
	//------------------------------------------------------------------------
	vec2	hg = vec2(0.0, 0.0);
	vec2	bd = vec2(nNAXISn[0], nNAXISn[1]);
	vec2	v, w;
	v = hg;
	w = bd;
	double	d;

	tex_2_J2000(v);//v = (mMat * (hg-vCRPIX)) + vCRVAL;
    r.key = "Coord Ha-Ga";	v.to_str(STR);			r.value = string( STR );
    pPanelFits->add_key_value( r.key, r.value );
    
	tex_2_J2000(w);//w = (mMat * (bd-vCRPIX)) + vCRVAL;  // + vec2(nNAXISn[0]/2.0, nNAXISn[1]/2.0);
    r.key = "Coord Ba-Dr";	w.to_str(STR);			r.value = string( STR );
    pPanelFits->add_key_value( r.key, r.value );
    
    d = (v-w).length();
    snprintf( STR, sizeof(STR), "R" ); 						r.key	= string( STR );
    snprintf( STR, sizeof(STR), "rayon image = %lf", d );	r.value = string( STR );
    pPanelFits->add_key_value( r.key, r.value );
    
    if ( bCD )
    {
    	//vCRPIX -= vec2(nNAXISn[0]/2, nNAXISn[1]/2);// / 2.0;
    	//vCRPIX.y = nNAXISn[1] - vCRPIX.y;
    }
    
}
//--------------------------------------------------------------------------------------------------------------------
// Pour une image en 8eb par couleur
// Lit une couleur du fichier fit, et applique les corrections si nessecaire
// Lecture normalisee entre 0.0 et 1.0
//--------------------------------------------------------------------------------------------------------------------
	#define NORMALIZE(n,N)	n = n/N;
	#define INTERVAL(c, N)	dMax##N = C>dMax##N ? C : dMax##N; dMin##N = C<dMin##N ? C : dMin##N;
//--------------------------------------------------------------------------------------------------------------------
void Fits::read_RGB_8( float &C, uint8_t* pBuffer )
{
	C = *pBuffer;
	INTERVAL(C, 0)

	if ( dBZERO!=-9999999.0 && dBSCALE!=-9999999.0 )	C = (C - dBZERO) * dBSCALE;
	INTERVAL(C, 1)

	NORMALIZE(C, 255.0)
	INTERVAL(C, 2)


}
//--------------------------------------------------------------------------------------------------------------------
// Pour une image en 16eb par couleur
// Lit une couleur du fichier fit, et applique les corrections si nessecaire
// Lecture normalisee entre 0.0 et 1.0
//--------------------------------------------------------------------------------------------------------------------
void Fits::read_RGB_16( float &C, uint16_t* pBuffer )
{
	uint8_t* pBuffer8 = (uint8_t*) pBuffer;
	uint16_t C_00 = *(pBuffer8 + 0)<<8;
	uint16_t C_01 = *(pBuffer8 + 1);
	
	C = (float)C_00 + (float)C_01;
	INTERVAL(C, 0)


	if ( dBZERO!=-9999999.0 && dBSCALE!=-9999999.0 )	C = (C - dBZERO ) * dBSCALE;
	INTERVAL(C, 1);

	/*
	if ( dCWHITE!=-1 && dCBLACK!=-1 )
	{
		C = clamp( C, dCBLACK, dCWHITE );
		C -= (dCBLACK);
		C *= 65535.0 / (dCWHITE-dCBLACK);
	}
	INTERVAL(C, 2);

	if ( dDATAMAX!=-1 && dDATAMIN!=-1 )
	{
		C -= dBZERO;
		C = clamp( C, (dDATAMIN), (dDATAMAX) );
		C -= (dDATAMIN);
		C *= 65535.0 / (dDATAMAX-dDATAMIN);
	}
	*/
	
	/*
	if ( dMIPS_HI!=-9999999.0 && dMIPS_LO!=-9999999.0 )
	{
		//C = clamp( C, dMIPS_LO, dMIPS_HI );
		C -= (dMIPS_LO);
		C *= 65535.0 / (dMIPS_HI-dMIPS_LO);
		//C = clamp( C, 0.0, 65535.0 );
	}
	*/
	if ( dMIPS_LO!=-9999999.0 )
	{
		//C = clamp( C, dMIPS_LO, dMIPS_HI );
		C -= (dMIPS_LO);
		//printf( (char*)"dMIPS_LO" );
		//C *= 65535.0 / (dMIPS_HI-dMIPS_LO);
		//C = clamp( C, 0.0, 65535.0 );
	}
	INTERVAL(C, 3);
	
	NORMALIZE(C, 65536.0);
	INTERVAL(C, 4);
	//clamp( C, 0, 65535.0 );
}
//--------------------------------------------------------------------------------------------------------------------
// Pour une image en 16eb par couleur
// Lit une couleur du fichier fit, et applique les corrections si nessecaire
// Lecture normalisee entre 0.0 et 1.0
//--------------------------------------------------------------------------------------------------------------------
void Fits::read_RGB_32( float &C, uint32_t* pBuffer )
{
	uint8_t* pBuffer8 = (uint8_t*) pBuffer;
	
	uint32_t C_00 = *(pBuffer8 + 0)<<24;
	uint32_t C_01 = *(pBuffer8 + 1)<<16;
	uint32_t C_02 = *(pBuffer8 + 2)<<8;
	uint32_t C_03 = *(pBuffer8 + 3);
	
	C = (float)( C_00 + (float)C_01 + (float)C_02 + (float)C_03);
	INTERVAL(C, 0)


	if ( dBZERO!=-9999999.0 && dBSCALE!=-9999999.0 )	C = (C - dBZERO ) * dBSCALE;
	INTERVAL(C, 1);



	if ( dCWHITE!=-1 && dCBLACK!=-1 )
	{
		C = clamp( C, dCBLACK, dCWHITE );
		C -= (dCBLACK);
		C *= 4294967296.0 / (dCWHITE-dCBLACK);
	}
	INTERVAL(C, 2);

	/*
	if ( dDATAMAX!=-1 && dDATAMIN!=-1 )
	{
		C -= dBZERO;
		C = clamp( C, (dDATAMIN), (dDATAMAX) );
		C -= (dDATAMIN);
		C *= 65535.0 / (dDATAMAX-dDATAMIN);
	}
	*/

	if ( dMIPS_HI!=-1.0 && dMIPS_LO!=-1.0 )
	{
		//C = clamp( C, dMIPS_LO, dMIPS_HI );
		C -= (dMIPS_LO);
		C *= 4294967296.0 / (dMIPS_HI-dMIPS_LO);
		//C = clamp( C, 0.0, 65535.0 );
	}
	INTERVAL(C, 3);
	/*
	*/
	
	NORMALIZE(C, 4294967296.0);
	INTERVAL(C, 4);
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::chargeTexture(int nHDU)
{
	//---------------------------------------------------
    //nombre d'element d'un plan
    // size_fit = size_gl = nNAXIS0 * nNAXIS1
	//---------------------------------------------------
    // Nombre total d'elements 
	// l_fit = l_gl = nNAXIS1 * nNAXIS2 * .... * nNAXISm 
	//---------------------------------------------------
    size_fit = size_gl = nNAXISn[0] * nNAXISn[1];
    
	unsigned long l_fit = 1.0;		for (int i=0; i<nNAXIS; i++)	l_fit *= nNAXISn[i];
	unsigned long l_gl  = 1.0;		for (int i=0; i<nNAXIS; i++)	l_gl  *= nNAXISn[i];
    
    logf( (char*)"Fits::chargeTexture()" ); 
    log_tab(true);
    logf( (char*)"Longueur des buffer : fits %ld, opengl  %ld", (long)l_fit*nBITPIX/8, (long)l_gl ); 
    logf( (char*)"size_fits %ld, size_gl  %ld", (long)size_fit, (long)size_gl ); 
	//---------------------------------------------------
	// Mise en place la structure readBackground
	// texture openGL
    if ( l_fit>0 && l_gl>0 )      
    {
        bValid = true;
        readBgr.w = nNAXISn[0];
        readBgr.h = nNAXISn[1];
        //readBgr.d = nNAXIS;
        readBgr.d = 3;
    }
	//---------------------------------------------------
	// Allocation des buffer
    GLubyte* 		pBuffer_gl     	= (GLubyte*)malloc( 3*size_gl );
    uint8_t* 		pBuffer_8   	= NULL;
    uint16_t* 		pBuffer_16  	= NULL;
    uint32_t* 		pBuffer_32  	= NULL;
    float* 			pBuffer_fit 	= NULL;

	if 		( nBITPIX == 32 )		pBuffer_32  = (uint32_t*)malloc( l_fit * sizeof(uint32_t) );
	else if	( nBITPIX == 16 )		pBuffer_16  = (uint16_t*)malloc( l_fit * sizeof(uint16_t) );
	else if	( nBITPIX == 8  )		pBuffer_8   = (uint8_t*) malloc( l_fit * sizeof(uint8_t)  );
    else {
        logf( (char*)"[ERROR] Nompbre de bits par pixel non pris en charge ..." );
        log_tab(false);
        return;
    }
    
	pBuffer_fit  = (float*)malloc( l_fit * sizeof(float) );
	//---------------------------------------------------
	// traitement des erreurs d'allocation
    if ( pBuffer_gl == NULL )	{
        logf( (char*)"[ERROR] Impossible d\'alloue la memoire pBuffer_gl" );
        log_tab(false);
        return;
    }
    if ( pBuffer_fit == NULL )	{
        logf( (char*)"[ERROR] Impossible d\'alloue la memoire pBuffer_fit" );
        log_tab(false);
        return;
    }
    if (   nBITPIX == 8 && pBuffer_8 == NULL ) 		{
        logf( (char*)"[ERROR] Impossible d\'alloue la memoire pBuffer_8" );
        log_tab(false);
        return;
    }
    if (   nBITPIX == 16 && pBuffer_16 == NULL ) 		{
        logf( (char*)"[ERROR] Impossible d\'alloue la memoire pBuffer_16" );
        log_tab(false);
        return;
    }
	//---------------------------------------------------
	// Ouvrir le fichier
    std::ifstream fichier;
    fichier.open(_filename, std::ios_base::app);
	//---------------------------------------------------
	// Erreur ?
    if ( !fichier ) 		{
        logf( (char*)"[ERROR]impossble d'ouvrir : '%s'", (char*)_filename.c_str() );
        log_tab(false);
        return;
    }
	//---------------------------------------------------
    // se placer apres l'entete HDU
    fichier.seekg( LENGTH_HDU*nHDU, fichier.beg );
	//---------------------------------------------------
    // lecture des plans memoires
	if 		( nBITPIX == 32 )		fichier.read( (char*)pBuffer_32, l_fit * sizeof(uint32_t) );
	else if	( nBITPIX == 16 )		fichier.read( (char*)pBuffer_16, l_fit * sizeof(uint16_t) );
	else if	( nBITPIX == 8  )		fichier.read( (char*)pBuffer_8,  l_fit * sizeof(uint8_t) );
    fichier.close();    
	//---------------------------------------------------
    // Buffer sous la forme  NAXIS = 3   (3 plans)
    //   NAXIS0     NAXIS1     NAXIS2        Buffer GL
    // RRRRRRRRRR GGGGGGGGGG BBBBBBBBBB => RGBRGBRGB

	//---------------------------------------------------
	// Pour tout les plans
	//    Pout tout le contenu d'un plan
	//
	// remplissage du pointeur pBuffer_gl alias le pointeur readBackground
	long			i_fit, i_gl;
    long 			idx;
    float			RR, GG, BB;
	
    i_fit		= 0;
    i_gl		= 0;
    idx			= 0;
	//---------------------------------------------------
	// LECTURE DU FICHIER FIT  
	//   Conversion  entier->float (0.0<Pix<1.0)
	//	 Sauvegarde dans pBuffer_fit
	//   Memoire panel capture readBgr.ptr = pBuffer_gl;
	//---------------------------------------------------
    for( long i_gl=0; i_gl<nNAXISn[0]*nNAXISn[1]; i_gl++ )    {

        if ( nBITPIX == 32 )			
        {
            if ( nNAXIS == 1 )	{
            	read_RGB_32( RR, pBuffer_32 + 0*size_fit + i_fit );
			    GG = BB = RR;
            }
            else
            if ( nNAXIS == 3 )	{
            	read_RGB_32( RR, pBuffer_32 + 0*size_fit + i_fit );
            	read_RGB_32( GG, pBuffer_32 + 1*size_fit + i_fit );
            	read_RGB_32( BB, pBuffer_32 + 2*size_fit + i_fit );
            }
		}
        else if ( nBITPIX == 16 )			
        {
            if ( nNAXIS == 1 )	{
            	read_RGB_16( RR, pBuffer_16 + 0*size_fit + i_fit );
			    GG = BB = RR;
            }
            else
            if ( nNAXIS == 3 )	{
            	read_RGB_16( RR, pBuffer_16 + 0*size_fit + i_fit );
            	read_RGB_16( GG, pBuffer_16 + 1*size_fit + i_fit );
            	read_RGB_16( BB, pBuffer_16 + 2*size_fit + i_fit );
            	
            	/*
            	if ( RR < 0 )		RR = 1.0;
            	if ( GG < 0 )		GG = 1.0;
            	if ( BB < 0 )		BB = 1.0;
            	*/
            }
		}
		else  if ( nBITPIX == 8  )	
		{
            if ( nNAXIS == 1 )	{
            	read_RGB_8( RR, pBuffer_8 + 0*size_fit + i_fit );
			    GG = BB = RR;
            }
            else
            if ( nNAXIS == 3 )	{
            	read_RGB_8( RR, pBuffer_8 + 0*size_fit + i_fit );
            	read_RGB_8( GG, pBuffer_8 + 1*size_fit + i_fit );
            	read_RGB_8( BB, pBuffer_8 + 2*size_fit + i_fit );
            }
        }

	    pBuffer_fit[idx + 0] = RR;
	    pBuffer_fit[idx + 1] = GG;
	    pBuffer_fit[idx + 2] = BB;
	    
		idx += 3;
		i_fit++;
		//if ( nBITPIX == 16 )			i_fit++;
    }
	//---------------------------------------------------
	// INIT TEXTURE OPENGL
	// Transfert de pBuffer_fit => pBuffer_gl
	//---------------------------------------------------
	for( long y=0; y<nNAXISn[1]; y++ )	{
		for( long x=0; x<nNAXISn[0]; x++ )	{
			long idx_gl;
			long idx_fit;
		    if ( bFlip )
		    {
				idx_gl		= (y * nNAXISn[0]) 	              + x;
				idx_fit 	= ((nNAXISn[1]-1-y) * nNAXISn[0]) + x;
	    	}
			else
			{
				idx_gl		= (y * nNAXISn[0])  + x;
				idx_fit 	= (y * nNAXISn[0])  + x;
			}

			idx_gl  *= 3;
			idx_fit *= 3;
			
			pBuffer_gl[idx_gl + 0] = 255.0* pBuffer_fit[idx_fit + 0];
			pBuffer_gl[idx_gl + 1] = 255.0* pBuffer_fit[idx_fit + 1];
			pBuffer_gl[idx_gl + 2] = 255.0* pBuffer_fit[idx_fit + 2];
		}
    }
    //------------------------------------------------
	// Liberation de la memoire
	if		( nBITPIX == 32 )		free( pBuffer_32 );
	else if	( nBITPIX == 16 )		free( pBuffer_16 );
	else if	( nBITPIX == 8  )		free( pBuffer_8  );
		
	free( pBuffer_fit );
    //------------------------------------------------
	// Affectation de la texture du fond de fenetre 
	readBgr.ptr = pBuffer_gl;
	
	string s0 = "Min, Max";
	string s1 = "Min="+ to_string(dMin0) +" Max="+ to_string(dMax0) +" bFlip="+ string(BOOL2STR(bFlip)) ;
	
    pPanelFits->add_key_value( s0, s1 );

    log_tab(false);
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
int Fits::getInt(string value )
{
    return stoi( value );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
double Fits::getDouble(string value )
{
    std::string::size_type sz;
    return stod( value, NULL );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::readBITPIX( string value )
{
    nBITPIX = getInt(value);
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::readNAXIS( string key, string value )
{
    if ( key.find("NAXIS ") == 0 )          nNAXIS  = getInt( value );   
    else {
       nNAXISn.push_back( getInt(value) );   
    }
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::readCR( string key, string value )
{
            if ( key.find("CRVAL1") == 0 )          dCRVAL1  = getDouble( value );   
    else    if ( key.find("CRVAL2") == 0 )          dCRVAL2  = getDouble( value );
    else    if ( key.find("CRPIX1") == 0 )          dCRPIX1  = getDouble( value );
    else    if ( key.find("CRPIX2") == 0 )          dCRPIX2  = getDouble( value );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::readCDELT( string key, string value )
{
	bool	bOK = true;
    if ( key.find("CDELT1") == 0 )	{
		dCDELT1  = getDouble( value );
		//pPanelCorrectionFits->getCDELT1()->set_val( dCDELT1 );
		//pPanelCorrectionFits->getCDELT1()->set_pVal( (double*)&dCDELT1 );
	}
    else    if ( key.find("CDELT2") == 0 )  {
		dCDELT2  = getDouble( value );
		//pPanelCorrectionFits->getCDELT2()->set_val( dCDELT2 );
		//pPanelCorrectionFits->getCDELT2()->set_pVal( (double*)&dCDELT2 );
	}
    else	bOK = false;
    /*
    if ( bOK )	{
		mEchl = mat2( dCDELT1, 0.0, 0.0, dCDELT2 );
		char STR[255];
		mEchl.to_str(STR);
		logf( (char*)"Coefficiens d\'echelle : %s", STR );
	}
    */
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::readCD( string key, string value )
{
	bool	bOK = true;
            if ( key.find("CD1_1") == 0 )           dCD1_1  = getDouble( value );   
    else    if ( key.find("CD1_2") == 0 )           dCD1_2  = getDouble( value );
    else    if ( key.find("CD2_1") == 0 )           dCD2_1  = getDouble( value );
    else    if ( key.find("CD2_2") == 0 )           dCD2_2  = getDouble( value );
    else	bOK = false;
    
    nbCD++;
    
    if ( bOK )	{
		mCD = mat2( dCD1_1, dCD2_1, dCD1_2, dCD2_2 );
		bCD = true;
	}
	
	if ( nbCD == 4 ) {
		bDebugCD = true;
	}
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::readPC( string key, string value )
{
	bool	bOK = true;
            if ( key.find("PC1_1") == 0 )           dPC1_1  = getDouble( value );   
    else    if ( key.find("PC1_2") == 0 )           dPC1_2  = getDouble( value );
    else    if ( key.find("PC2_1") == 0 )           dPC2_1  = getDouble( value );
    else    if ( key.find("PC2_2") == 0 )           dPC2_2  = getDouble( value );
    else	bOK = false;
    
    nbPC++;

    if ( bOK )	{
		mPC = mat2( dPC1_1, dPC2_1, dPC1_2, dPC2_2 );
		mEchl.identity();
		bPC = true;
	}

	if ( nbPC == 4 )	{
		bDebugPC = true;
	}
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::debug_PC()
{
	//------------------------------------------------------------------------
	char STR[255];
	row r;
	double X, Y, l0, l1;

	X = mPC.mat[0];
	Y = mPC.mat[1];
	l0 = sqrt( X*X + Y*Y );
	Y = mPC.mat[2];
	l1 = sqrt( X*X + Y*Y );
	
	snprintf( (char*)STR, sizeof(STR), "%.16lf, %.16lf", l0, l1 );
	r.key		= string( "SQRT_PC" );
	r.value		= string( STR );
	pPanelFits->add_key_value( r.key, r.value );
	
	X = mPC.mat[3];
	Y = mPC.mat[1];
	l0 = sqrt( X*X + Y*Y );
	Y = mPC.mat[2];
	l1 = sqrt( X*X + Y*Y );
	
	snprintf( (char*)STR, sizeof(STR), "%.16lf, %.16lf", l0, l1 );
	r.key		= string( "------ " );
	r.value		= string( STR );
	pPanelFits->add_key_value( r.key, r.value );
	
	bDebugPC = false;
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::debug_CD()
{
	//------------------------------------------------------------------------
	char STR[255];
	row r;
	double X, Y, l0, l1;

	X = mCD.mat[0];
	Y = mCD.mat[1];
	l0 = sqrt( X*X + Y*Y );
	Y = mCD.mat[2];
	l1 = sqrt( X*X + Y*Y );
	
	snprintf( (char*)STR, sizeof(STR), "%.16lf, %.16lf", l0, l1 );
	r.key		= string( "SQRT_CD" );
	r.value		= string( STR );
	pPanelFits->add_key_value( r.key, r.value );
	
	X = mCD.mat[3];
	Y = mCD.mat[1];
	l0 = sqrt( X*X + Y*Y );
	Y = mCD.mat[2];
	l1 = sqrt( X*X + Y*Y );
	
	snprintf( (char*)STR, sizeof(STR), "%.16lf, %.16lf", l0, l1 );
	r.key		= string( "------ " );
	r.value		= string( STR );
	pPanelFits->add_key_value( r.key, r.value );

	bDebugCD = false;
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::afficheDic()
{
    logf( (char*)"Affichage des donnees FITS" );

    int nb = datas.size();
    for( int i=0; i<nb; i++ )
    {
        logf( (char*)" - %s\t: %s", (char*)datas[i].key.c_str(), (char*)datas[i].value.c_str() );
    }
    afficheDatas();
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
bool Fits::haveKey( string k )
{
    logf( (char*)"Affichage des donnees FITS" );

    int nb = datas.size();
    for( int i=0; i<nb; i++ )
    {
        if ( datas[i].key.find(k) == 0)		return true;
    }
    return false;
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::afficheDatas()
{
    logf( (char*)"Resultat parser" );
    logf( (char*)" - nBITPIX %d", nBITPIX );    
    logf( (char*)" - nNAXIS  %d", nNAXIS );    

    logf( (char*)" - dCDELT1 %f", dCDELT1 );    
    logf( (char*)" - dCDELT2 %f", dCDELT2 );    

    logf( (char*)" - dCRPIX1 %f", dCRPIX1 );    
    logf( (char*)" - dCRVAL1 %f", dCRVAL1 );    

    logf( (char*)" - dCRPIX2 %f", dCRPIX2 );    
    logf( (char*)" - dCRVAL2 %f", dCRVAL2 );    

    logf( (char*)" - dCD1_1 %f", dCD1_1 );    
    logf( (char*)" - dCD1_2 %f", dCD1_2 );    

    logf( (char*)" - dCD2_1 %f", dCD2_1 );    
    logf( (char*)" - dCD2_2 %f", dCD2_2 );
    logf( (char*)" - dCD2_2 %f", dCD2_2 );

    logf( (char*)" - dBZERO %f", dBZERO );
    logf( (char*)" - dBSCALE %f", dBSCALE );

    logf( (char*)" - iOFFSET %d", iOFFSET );

    logf( (char*)" - dMIPS_HI %f", dMIPS_HI );
    logf( (char*)" - dMIPS_LO %f", dMIPS_LO );

    logf( (char*)" - dCWHITE %f", dCWHITE );
    logf( (char*)" - dCBLACK %f", dCBLACK );

    logf( (char*)" - dDATAMIN %f", dDATAMIN );
    logf( (char*)" - dDATAMAX %f", dDATAMAX );

    logf( (char*)" - min0/max0 %f/%f", dMin0, dMax0 );
    logf( (char*)" - min1/max1 %f/%f", dMin1, dMax1 );
    logf( (char*)" - min2/max2 %f/%f", dMin2, dMax2 );
    logf( (char*)" - min3/max3 %f/%f", dMin3, dMax3 );
    logf( (char*)" - min4/max4 %f/%f", dMin4, dMax4 );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::afficheInfoFits()
{
	if( pPanelFits != NULL )		{
		afficheInfoFits( !pPanelFits->getVisible() );
	}
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::afficheInfoFits(bool b)
{
	//logf( (char*)"Fits::afficheInfoFits(%s)", BOOL2STR(b) );
	if( pPanelFits != NULL )		
	{
		if ( b != pPanelFits->getVisible() )
		{
			WindowsManager&     wm  = WindowsManager::getInstance();
			pPanelFits->setVisible( b );

			if ( b )	{
				if (pPanelFits)				WindowsManager::getInstance().onTop(pPanelFits);
				if (pPanelCorrectionFits)	WindowsManager::getInstance().onTop(pPanelCorrectionFits);
				wm.add( pPanelFits );
			}
			else
				wm.sup( pPanelFits );
		}
	}
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::getRB( struct readBackground* p )
{
    p->ptr = readBgr.ptr.load();
    p->w   = readBgr.w.load();
    p->h   = readBgr.h.load();
    p->d   = readBgr.d.load();
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::tex_2_J2000( vec2& v )
{
	vec2 w = vec2(v);
	tex_2_J2000( w, v );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::tex_2_J2000(vec2 s, vec2& j )
{
/*	
//#define DEBUG
	#ifdef DEBUG
		char STR[255];
		r.to_str(STR);
		logf( (char*)"Fits::screen2J2000( %s, x=%d, y=%d )", STR, x, y );
		log_tab( true );
	#endif
*/

	s -= vCRPIX;
	j = mMat * s;
	j += vCRVAL;

/*	
	#ifdef DEBUG
		r.to_str(STR);
		logf( (char*)"valeur de retour %s", STR );
		
		log_tab( false );
	#endif
//#undef DEBUG
*/
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::J2000_2_tex( vec2& v )
{
	vec2 w = vec2(v);
	J2000_2_tex( w, v );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::J2000_2_tex(vec2 j, vec2& s )
{
/*
//#define DEBUG
	#ifdef DEBUG
		char str1[255];
		char str2[255];
		j.to_str(str1);
		s.to_str(str2);

		logf( (char*)"Fits::J2000_2_screen( j%s, s%s )", str1, str2 );
		log_tab( true );
	#endif
*/	
	j -= vCRVAL;
	s = mMatInv * j;
	s += vCRPIX;

/*	
	#ifdef DEBUG
		s.to_str(str1);
		logf( (char*)"valeur de retour s%s", str1 );
		
		log_tab( false );
	#endif
//#undef DEBUG
*/
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::iconize()
{
	//pPanelFits->setVisible( false );
	afficheInfoFits( false );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Fits::restaure( bool bAffInfo )
{
	//pPanelFits->setVisible( bAffInfo );
	afficheInfoFits( bAffInfo );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------

