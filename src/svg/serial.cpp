#include <unistd.h>
#ifndef TARGET_ARM
#include "panel_console_serial.h"    
#endif
#include "serial.h"    /* Standard input/output definitions */
#include "serveur_mgr.h"    /* Standard input/output definitions */
#include "var_mgr.h"
//--------------------------------------------------------------------------------------------------------------------
// Affiche la reponse arduino a la commande g (reponse W)
//--------------------------------------------------------------------------------------------------------------------
//#define DIAL_W_ARDUINO
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
Serial::Serial()
{
    logf_thread((char*)"Constructeur Serial::Serial() -------------" );
    fTimeOut = 0.0;
    fTimerArduino = 11.0;
    fd = -1;

    idx = 0;
    nbZero = 0;
    
	fTimerArduino = 0.0;
    bFree = true;
    bConnect = false;
    bOldJoy = false;// getJoy();
    
    VarManager& var = VarManager::getInstance();
    
    string sVersionArduino = VERSION_PROG_ARDUINO;
    
    LOAD_VARS( VER_ARDUINO, sVersionArduino );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Serial::init( string dev)
{
    logf_thread((char*)"Serial::init(%s) -------------", dev.c_str() );
    fd = -1;
    dev_name = dev;
    idx = 0;
    nbZero = 0;
    bPrintInfo = true;

    if ( sopen() )    start_thread();
    
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Serial::idle( double elapsedTime )
{
    fTimerArduino += elapsedTime;
    if ( fTimerArduino >= DELAY_ARDUINO )
    {
        fTimerArduino -= DELAY_ARDUINO;
        if ( fd != -1 )			write_g();
    }
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
int Serial::write_byte( char b)
{
    if ( fd ==-1 )      return -1;

    int n = write(fd,&b,1);

    if( n!=1)           return -1;
    return 0;
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
int Serial::write_string( const char* str, bool bAff)
{
    //return -1;
    
    if ( fd ==-1 )
    {
    	log_thread( (char*)"[Error] Serial::write_string() Fichier -1" );
    	return -1;
    }

	
    if ( (fTimeMili - fTimeOut) < 0.2 )     
    {
    	logf_thread( (char*)"[Error] Serial::write_string( ) TimeOut   %lf", fTimeMili  );
    	return -1;
    }
    
    

    if ( str[0] == 'a' || str[0] == 'd' )
    {
        if ( bFree )
        {
            bFree = false;
        }
        else
        {
            string s = string(str);
            tCommandes.push_back(s);
            logf_thread( (char*)"Cmd en attent: %s", (char*)s.c_str() );
            return 0;
        }
    }
    else    
    if ( str[0] == 'n' )                bFree = true;


    
    if ( bAff )
    {
        logf_thread( (char*)"Arduino : %s", str );

		#ifndef TARGET_ARM
		    PanelConsoleSerial::getInstance().getConsole()->affiche( (char*)"" );
		    PanelConsoleSerial::getInstance().getConsole()->affiche( (char*)str );
        #endif
    }
        
    fTimeOut = fTimeMili;
    

    int len = strlen(str);

    int n = write(fd, str, len);
    if( n!=len ) 
    {
        logf_thread( (char*)"Envoi %d/%d", n, len );
        return -1;
    }

    n = write_byte('\n');
    if( n!=0 ) 
    {
        logf_thread( (char*)"envoid de %d/1", n );
        return -1;
    }
    return 0;
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
int Serial::write_string( const char* str)
{
    return write_string( str, false );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Serial::write_g_thread()
{
	if ( fd == -1 )				return;
	
    char cmd[255];
    sprintf( cmd, "g" );

	int ret =  write_string(cmd, false);
	
	sleep( 1 );
	if ( bConnect == false )		nbConnect++;
	else	{
		arduino_online( true );
		nbConnect = 0;
	}
	if ( nbConnect >= 2 )			
	{
		log_thread( (char*)"Connexion pas de reponse arduino" );
		arduino_online( false );
		sclose();
	}
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Serial::write_g()
{
    VarManager& var = VarManager::getInstance();
	if ( var.geti("iVerboseArduino") != 0 )
		logf_thread( (char*)"[thread] Serial::write_g() !! %d", __LINE__ );

    th_write_g = std::thread(&Serial::write_g_thread, this);
    th_write_g.detach();
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Serial::push_cmd( char* cmd )
{
    tCommandes.push_back( string(cmd) );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Serial::push_cmd( string& cmd )
{
    tCommandes.push_back( string(cmd) );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Serial::emet_commande()
{
    //logf_thread((char*)"Serial::emet_commande()" );
    //log_tab(true);
    if ( fd == -1 )			return;
    
    if (tCommandes.size()!=0 )
    {
        string s = tCommandes[0];
        
        logf_thread( (char*)"Lance la comande en attente : %s", (char*)s.c_str() );        
        char* str = (char*)s.c_str();
        int len = strlen(str);
        int n = write(fd, str, len);

		#ifndef TARGET_ARM
		    PanelConsoleSerial::getInstance().getConsole()->affiche( (char*)"" );
		    PanelConsoleSerial::getInstance().getConsole()->affiche( (char*)str );
		#endif
        if( n!=len ){
            logf_thread((char*)"[Error] Il manque des caracteres !!" );
            //log_tab(false);
            return;
        }

        n = write_byte('\n');

        if( n!=0 ){
            logf_thread((char*)"[Error] Sur le retour chariot!!" );
            //log_tab(false);
            return;
        }
        tCommandes.erase( tCommandes.begin()+0 );
        bFree = false;
    }
    else
    logf_thread( (char*)"Plus de commande en attente" );        
    
    //log_tab(false);
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Serial::to_bin( unsigned val, char* buffer, int len)
{
	int bit  = 0;
	int mask = 1;
	int i;

	for ( i = 0 ; i < (len-1) ; i++) 
	{
		bit = (val & mask) >> i ;
		buffer[ 15 - i ] = (char)('0' + bit);
		mask <<= 1 ;
	}					
	buffer[i] = 0;
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Serial::read_thread()
{
    unsigned char b[1];
    int i=0;
    int bPremiereConnexion = true;
    
    bVersionArduino = false;
    
    logf_thread( (char*)"[ THREAD ]  Serial::read_thread() START" );
    VarManager& var= VarManager::getInstance();
    bConnect = false;
    
    get_info_arduino();
    
    do {
        if ( fd == -1 ) break;
         
        int n = read(fd, b, 1);  // read a char at a time
        if( n==-1) 
        {
            continue;
        }    // couldn't read
        if( n==0 ) {
            usleep( 10 * 1000 ); // wait 10 msec try again
            nbZero++;
            if ( nbZero > 10)        sclose();
            //printf("wait ...");
            continue;
        }
        //buf[i] = b[0]; i++;
        if ( n>1 )          logf_thread( (char*)"[ERREUR]Serial::read_thread() PERTE DE CARRACTERE nb=%d",  n );
        char c = b[0];
        //if ( c==10)
        //printf( "%c", c);
        bool bAffiche = true;

        if (   ( n==1 && buffer[0]!='W' && (c=='\n' || c=='\r') )     ||
               ( n==1 && idx==3 && buffer[0]=='W' ) )
        {
            if ( idx != 0 )
            {
                buffer[idx++] = 0;
                string test = buffer;
                
				#ifndef TARGET_ARM
		        	if ( buffer[0] == '-' && var.geti("iVerboseArduino") > 1 )
		        	{
				        PanelConsoleSerial::getInstance().getConsole()->affiche( (char*)buffer );
				    }
				    else
		        	if ( buffer[0] != 'W' && buffer[0] != '-' && var.geti("iVerboseArduino") > 0 )
		        	{
				        PanelConsoleSerial::getInstance().getConsole()->affiche( (char*)buffer );
				    }
				#endif
				                
				//-------------------------------------------------------------------
				//
                if ( test.find("= START") != string::npos )
                {
                    bPrintInfo = false;
                }
                else
				//-------------------------------------------------------------------
				//
                if ( test.find("= STOP") != string::npos )
                {
					if ( !bVersionArduino ) {		// pas de reception de version
						logf_thread((char*)"[ Erreur ] Mauvaise version Arduino sur STOP" );
					}
						
                    bPrintInfo = true;
                    bAffiche = false;
					
					// Initialise les coordonnées
					if ( bPremiereConnexion )
						Serveur_mgr::getInstance()._sync( pos_telescope.ad, pos_telescope.dc );
					bPremiereConnexion = false;
                }
                else
				//-------------------------------------------------------------------
				//
				//-------------------------------------------------------------------
                if ( test.find("dbl click") != string::npos )
                {
                    son( "/home/rene/.astropilot/sounds/logout.wav" );
                }
                else
				//-------------------------------------------------------------------
				//
                if ( test.find("Pas sideral") != string::npos )
                {
                    int n = test.find("Pas sideral");
                    string sPas = test.substr(n+11+3);
                    
                    pas_sideral = strtod(sPas.c_str(),NULL);
	
	 	            if ( var.geti("iVerboseArduino") > 0 )
	                    logf_thread( (char*)"Pas sideral : %0.8f", pas_sideral );
                }
                else
				//-------------------------------------------------------------------
				//
                if ( test.find("GOTO OK") != string::npos )
                {
                    son( "/home/rene/.astropilot/sounds/login.wav" );
                    bFree = true;
                    emet_commande();
                }
                else
				//-------------------------------------------------------------------
				//
                if ( test.find("V :") != string::npos )
                {
		        	if ( test.find( VER_ARDUINO ) == string::npos )	{
		        		logf_thread((char*)"[ Erreur ] Mauvaise version Arduino %s", test.c_str() );
		        		logf_thread((char*)"[ Erreur ]   recherchée \"Version %s\"  | trouvée \"%s\"", VER_ARDUINO.c_str(), buffer );
		        		bVersionArduino = false;
		        		arduino_online( false );
		        	}
		        	else {
		        		if ( bVersionArduino == false )	
		        		{
			        		logf_thread((char*)"Version OK %s", test.c_str() );
			        		logf_thread((char*)"|  recherchée \"%s\"   trouvée \"%s\"", VER_ARDUINO.c_str(), buffer );
			        	}
 		        		bConnect = true;
						bVersionArduino = true;
		        		arduino_online( true );
		        	}
                }
                else
				//-------------------------------------------------------------------
				// Lecture des booleens
				//  voir champ de bits (structure f_bool dans serial.h)
				//-------------------------------------------------------------------
                if ( buffer[0] == 'W' )
                {
					f_bool B;
					B.u = (unsigned)buffer[2]<<8 + (unsigned)buffer[1];
					B.u = 0 + (unsigned)buffer[1];

					char buf_bool[17];
					char str[80];

					to_bin( B.u, buf_bool, sizeof(buf_bool) );
					snprintf( str, sizeof(str), (char*)"W %s - %02X",  buf_bool, B.u );
					#ifdef DIAL_W_ARDUINO 
					logf_thread( (char*)str );
					#endif
					
	 	            if ( var.geti("iVerboseArduino") > 0 )	{
	 	            	#ifndef TARGET_ARM
				            PanelConsoleSerial::getInstance().getConsole()->affiche( (char*)str );
			            #endif
						logf_thread( (char*)str );
					}

					changeAsc( B.b.bRotAD );
					changeDec( B.b.bRotDC );
					changeSui( B.b.bRotSiderale );
					changeRetourPos( B.b.bRetStellar );

					//------------------------------------
					// Sur  front montant
					//------------------------------------
		            if ( B.b.bJoy != bOldJoy )
		            {
		                changeJoy(B.b.bJoy);
		                
			            if ( B.b.bJoy )			son( "/home/rene/.astropilot/sounds/receive.wav" );
						else	                son( "/home/rene/.astropilot/sounds/send.wav" );

		                bOldJoy = B.b.bJoy;
		            }
                }
                else
				//-------------------------------------------------------------------
				//
                if ( buffer[0] != '-'  )
                {
					#ifndef TARGET_ARM
                    if (bPrintInfo && var.geti("iVerboseArduino") > 1) 
                     PanelConsoleSerial::getInstance().getConsole()->affiche( (char*)buffer );
                    #endif
                }
				//-------------------------------------------------------------------
				//
                else
                    write_stellarium( (char*)buffer );
            }



            idx = 0;
            buffer[0] = 0;
            ///*
            //*/
        }
        else
        {
            buffer[idx++] = c;
        }
        b[0] = 0;
        //if ( c < 20 )   printf( "%d-%c,", (int)c, c );
        
    } while( true );

    bConnect = false;
	/*
	// change par arduino_online
	changeJoy( false );
    changeDec( false );
    changeAsc( false );
	changeSui( false );
	changeRetourPos( false );
	*/

    logf_thread( (char*)"[ THREAD ]  Serial::read_thread() STOP" );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Serial::start_thread()
{
    if ( fd != -1 )             
    {
		logf_thread( (char*)"[thread] Serial::start_thread() !! %d", __LINE__);
        th_serial = std::thread(&Serial::read_thread, this);
        th_serial.detach();
        nbConnect = 0;
		
		
		fTimerArduino = 0.0;
		sleep(1);
        logf_thread( (char*)"Envoi de la commande g" );
	   	write_g();
	   	

    }
    else                        logf_thread( (char*)"Port pas ouvert !! " );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
// takes the string name of the serial port (e.g. "/dev/tty.usbserial","COM1")
// and a baud rate (bps) and connects to that port at that speed and 8N1.
// opens the port in fully raw mode so you can send binary data.
// returns valid fd, or -1 on error
bool Serial::sopen()
{
    logf_thread( (char*)"Serial::sopen()");
    
    if (fd != -1)
    {        
        logf_thread( (char*)"sopen fd != -1 !! " );
        return false;
    }
    
    
    int baud = 115200;
    struct termios toptions;
    
    //fprintf(stderr,"init_serialport: opening port %s @ %d bps\n",
    //        serialport,baud);

    fd = open(dev_name.c_str(), O_RDWR | O_NOCTTY | O_NDELAY);
    if (fd == -1)  {
        logf_thread( (char*)"init_serialport: Unable to open port ");
        fd = -1;
        return false;
    }
    
    if (tcgetattr(fd, &toptions) < 0) {
        logf_thread( (char*)"init_serialport: Couldn't get term attributes");
        fd = -1;
        return false;
    }
    
    speed_t brate = baud; // let you override switch below if needed
    switch(baud) {
		case 4800:   brate=B4800;   break;
		case 9600:   brate=B9600;   break;
	#ifdef B14400
		case 14400:  brate=B14400;  break;
	#endif
		case 19200:  brate=B19200;  break;
	#ifdef B28800
		case 28800:  brate=B28800;  break;
	#endif
		case 38400:  brate=B38400;  break;
		case 57600:  brate=B57600;  break;
		case 115200: brate=B115200; break;
    }
    cfsetispeed(&toptions, brate);
    cfsetospeed(&toptions, brate);

    // 8N1
    toptions.c_cflag &= ~PARENB;
    toptions.c_cflag &= ~CSTOPB;
    toptions.c_cflag &= ~CSIZE;
    toptions.c_cflag |= CS8;
    // no flow control
    toptions.c_cflag &= ~CRTSCTS;

    toptions.c_cflag |= CREAD | CLOCAL;  // turn on READ & ignore ctrl lines
    toptions.c_iflag &= ~(IXON | IXOFF | IXANY); // turn off s/w flow ctrl

    toptions.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG); // make raw
    toptions.c_oflag &= ~OPOST; // make raw

    // see: http://unixwiz.net/techtips/termios-vmin-vtime.html
    toptions.c_cc[VMIN]  = 0;
    toptions.c_cc[VTIME] = 20;
    
    if( tcsetattr(fd, TCSANOW, &toptions) < 0) {
        logf_thread( (char*)"init_serialport: Couldn't set term attributes");
        fd = -1;
        return false;
    }
    
    return true;
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
// takes the string name of the serial port (e.g. "/dev/tty.usbserial","COM1")
// and a baud rate (bps) and connects to that port at that speed and 8N1.
// opens the port in fully raw mode so you can send binary data.
// returns valid fd, or -1 on error
void Serial::sclose()
{
    if ( fd ==-1 )      return;

    close( fd );
    fd = -1;
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Serial::reset()
{
    tCommandes.clear();
    bFree = true;
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Serial::print_list()
{
    logf( (char*)"---- Arduino --------" );
    if ( isConnect() )
    {
    	logf( (char*)"  EQ5_DRIVE  : v%s", VER_ARDUINO );
    }
    else
    {
    	logf( (char*)" Aucune Arduino connectée" );
    }
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Serial::write_stellarium( char* str )
{
	static double	ad_change;
	static double	dc_change;

    if ( str[0] == 0 || str[1] == 0)
    {
        logf( (char*)"[WARNING] Serial::write_stellarium chaine trop petite" );
        return;
    }
    
    if ( str[0] == '-' )
    {
        if ( str[1] == 'a' )
        {
            ad_change = strtod(&str[2],NULL);
            //logf( (char*)"AD" );
        }
        else if ( str[1] == 'd' )
        {
            dc_change = strtod(&str[2],NULL);
            
            // au demarage les valeurs sont nulles
            if ( ad_change != 0.0 && dc_change != 0.0 )
            {
		        change_ad_status( ad_change );
		        change_dc_status( dc_change );
	            //logf( (char*)"DEC" );
	        }
	        else
	        {
				char cmd[255];

				snprintf( (char*)cmd, sizeof(cmd), "ia%lf;id%lf", pos_telescope.ad, pos_telescope.dc );
				logf_thread( (char*)"Serveur_mgr::_sync() envoi arduino : %s", cmd );

				if (  write_string( (char*)cmd ) != 0 )
				{
					logf_thread( (char*)"[ERROR] Serial" );
				}
	        }
        }

        time_t t = time(0);
        //cout << t << endl;
        //long long tl = (unsigned long long)t * 1000000LL;
        long long tl = (unsigned long long)t;
        
        unsigned char buff[24];
        memset( buff, 0, 24);
        buff[0] = 24;
        
        unsigned char *          conv = (unsigned char*)&tl;
        
        
        buff[4] = conv[0];
        buff[5] = conv[1];
        buff[6] = conv[2];
        buff[7] = conv[3];
        buff[8] = conv[4];
        buff[9] = conv[5];
        buff[10] = conv[6];
        buff[11] = conv[7];
        
        
        float fa, fd;
        
        fa = ad_change;// / M_PI * 2147483648;
        fd = dc_change;//) / M_PI * 2147483648;

        if ( fa <0.0 )
        {      
            fa = 180.0 + fa;
            fd = 180.0 - fd;
        }
        
        if ( fd >180.0)
        {      
            fd = -fd + 180.0;
            if ( fa < 180.0 )       fa = -180.0 + fa;
        }
        
        fa = DEG2RAD(fa) / M_PI * 2147483648;
        fd = DEG2RAD(fd) / M_PI * 2147483648;   // 32eb   2147483648 dec = 0x80000000 hex

        int a, d;
        
        a = fa;
        d = fd;
        
        conv = (unsigned char*)&a;
        buff[12] = conv[0];
        buff[13] = conv[1];
        buff[14] = conv[2];
        buff[15] = conv[3];

        conv = (unsigned char*)&d;
        buff[16] = conv[0];
        buff[17] = conv[1];
        buff[18] = conv[2];
        buff[19] = conv[3];

        if ( ad_change!=0.0 && dc_change!=0.0 )
        {
            Serveur_mgr::getInstance().write_stellarium( (char*)buff );
            //logf( (char*)"Em Stellarium Ad=%0.8f Dc=%0.8f", ad_change, dc_change );
        }
        return;
    }
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------



