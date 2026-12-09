#ifndef SYNSCAN_H
#define SYNSCAN_H  1


//#include "camera.h"
#include <GL/glew.h>
#include <GL/glut.h>

#include <unistd.h>
#include <stdio.h>
#include <sys/types.h>
#include <dirent.h>
#include <string>

#include <limits.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>

#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>


#include "MathlibD.h"
#include <WindowsManager.h>
#include <thread>

#include "main.h"
#include "serial.h"
#include "panel_debug.h"

using namespace std;

//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
#include "Singleton.h"
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
SINGLETON_BEGIN( SYNSCAN )

protected:
	thread						thSynscanListen;

	int                         sockListenSynscan;  
	int                         sockSynscan;
	unsigned					uPortSynscan;

	bool                        bListen;
	bool                        bTraite;
	
	double						ADdeg;
	double						DCdeg;
	
	int							AA;
	int							MM;
	int							JJ;
	int							HH;
	int							MN;
	int							SS;
	int							GMT;
	int							HETE;
	
	string						sIPsynscan;
	string						sIPappel;
	
	char						sHex[91];     // 3*30 + '0' terminal

public:
								SYNSCAN();
	
	void                        decodeTime(char*, int);
	void                        encodeTime(char*, int);
	void                        decodePrecise(char*, int);
	void                        encodePrecise(char*, int);

	void                        traiteCommande( char*, int);
	void						traiteConnexionSynscan();
	void                        threadListenSynscan();
	void                        startSynscan();
   
	void                        writeSynscan( char* s);
	void                        writeSynscan( int, char* s, int);
	void                        writeSynscan( int, char* s, int, bool );
	void                        toHex( char*, int );

	void                        closeAll();

	void                        print_List();

inline bool                     isConnect()						{ return sockSynscan != -1; }
//inline PanelWindow*				getPanelWindow()					{ return &panel_win; }
	
	
	
SINGLETON_END()

#endif

