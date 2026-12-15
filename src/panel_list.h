#ifndef PANEL_LIST_H
#define PANEL_LIST_H

#include <GL/glew.h>
#include <GL/glut.h>

#include <stdio.h>
#include <stdarg.h>
#include <mutex>

#include <vector>
#include "MathAstro.h"
#include <WindowsManager.h>
//#include "button_callback.h"


using namespace std;


class PanelList : public PanelSimple, public ChangeValue
{

protected:
	PanelButton						panelHamburger;
	PanelSimple						panelList;

	vector<string>					tListEmpty;			// toujours vide
	vector<string>					pListTempo;			// Pour etre thread safz
	vector<string>					pList;
	vector<PanelText*>				tPanelTexts;
	int								current;
	bool							bListChange			= false;
	mutex							mtx_list;
	
	int								oldSelect;
	
public:
									PanelList();
/*
virtual void						wheelUp( int, int);
virtual void						wheelDown( int, int);

virtual void						releaseLeft( int, int);
virtual Panel*						isMouseOver( int, int);
*/
		string&						getCurrent();
		void						setCurrent(int);
		void						updateList( vector<string>* );
//virtual void						changeValueCheck( bool, int, char* );
virtual void						changeValueDoubleClick( double val, void *p );
virtual void						idle( float fElapsedtime );
		
		//int							getNPanelText()													
virtual void						haveCapture();
virtual void						lostCapture();
virtual void						releaseLeft( int, int);
		void						selectMouseList( int x, int y );
virtual Panel*						isMouseOver( int, int);
//virtual void						passiveMotionFunc( int, int );

		void						setColor( long );

};


#endif
