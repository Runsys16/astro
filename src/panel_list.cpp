#include "panel_list.h"
#include "panel_telescope.h"
#include "adsb.h"
#include "main.h"

#define DY_LINE	14
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
PanelList::PanelList()
{
	setExtraString( "PanelTelescope" );
	panelHamburger.setExtraString( "PanelHamburger" );
	panelList.setExtraString( "PanelList" );

	panelHamburger.setVisible( true);
	panelHamburger.setFantome(true);
	//panelList.setFantome(true);
	panelList.setVisible( false );
	panelList.setCapturable(true);
	
	panelHamburger.setPosAndSize( 0, 0, 24, 24);
	panelList.setPosAndSize( 0, 32, 450, DY_LINE );
	
	
	panelHamburger.setUp(   (char*)"images/ham_norm.png" );
	panelHamburger.setDown( (char*)"images/ham_down.png" );
	panelHamburger.setOver( (char*)"images/ham_down.png" );

	panelHamburger.setChangeValue( this, (void*)&panelHamburger );
	panelList.setBackground( (char*)"images/background.tga" );

	add( &panelList );
	add( &panelHamburger );
	setSize( panelList.getDX(), 32 + panelList.getDY() );
	
	bListChange		= false;
	current			= -1;

	oldSelect		= -1
	;
}
/*
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void PanelList::wheelUp( int xm, int ym)
{
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void PanelList::wheelDown( int xm, int ym)
{
}
*/
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
string& PanelList::getCurrent()
{
	//logf( (char*)"PanelList::get(%d)", i );
	if ( current != -1 )
	{
		return pList.at(current);
	}
	static string str = string("");
	return str;	
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void PanelList::setCurrent( int n )
{
	unsigned int cR, cW;
	if ( bNuit )	{ cR = VCF4_2_COLOR32(cRougeC); cW = VCF4_2_COLOR32(cRouge); }
	else			{ cR = VCF4_2_COLOR32(cRouge);  cW = VCF4_2_COLOR32(cWhite); }

	current = n;
	if ( tPanelTexts.size()<=n || n<0  )	return;
	for( int i=0; i<tPanelTexts.size(); i++ )
	{
		//if ( i == oldSelect )	continue;
		if ( i == n )		tPanelTexts[i]->setColor( cR );
		else				tPanelTexts[i]->setColor( cW );
	}
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void PanelList::updateList( vector<string>* pl )
{
	{
		lock_guard<mutex> lock(mtx_list);
		bListChange		= false;
		pListTempo.clear();

		current = -1;
		if ( pl != NULL )
		{
			for(int i=0; i<pl->size(); i++ )
			{
				pListTempo.push_back( pl->at(i) );
				current = 0;
			}
		}
		bListChange		= true;
	}
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void PanelList::changeValueDoubleClick( double val, void *p )
{
	logf((char*)"PanelList::changeValueDoubleClick( %lf)", val );
	panelList.setVisible( !panelList.getVisible() );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void PanelList::idle( float fElapsedTime )
{
	//logf((char*)"PanelList::idle( %lf)", val );

	lock_guard<mutex> lock(mtx_list);
	
	if( bListChange )
	{
		pList.clear();
		
		for(int i=0; i<pListTempo.size(); i++ )
		{
			pList.push_back( string(pListTempo[i]) );
		}

		if ( pList.size() > tPanelTexts.size() )
		{
			int nb = pList.size() - tPanelTexts.size();
			for( int i=0; i<nb; i++ )
			{
				int y = tPanelTexts.size() * DY_LINE;
				PanelText* p = new PanelText( (char*)"",  PanelText::NORMAL_FONT, 5,  y );
				tPanelTexts.push_back( p );
				panelList.add( p );
				uint32_t color;
				if (bNuit)                  color = 0xFF0000FF;
				else                        color = 0xFFffFFff;
				p->setColor(color);
			} 
		}
		else
		if ( pList.size() < tPanelTexts.size() )
		{
			int nb = tPanelTexts.size() - pList.size();
			for( int i=0; i<nb; i++ )
			{
				int n = tPanelTexts.size() - 1;
				PanelText* p = tPanelTexts[n];
				panelList.sup( p );
				tPanelTexts.pop_back();
				delete p;
			} 
		}
		bListChange		= false;
	
		for( int i=0; i<pList.size(); i++ )
		{
			tPanelTexts[i]->changeText( pList.at(i) );
		}
		
		panelList.setSize( panelList.getDX(), tPanelTexts.size() * DY_LINE );
		setSize( panelList.getDX(), panelHamburger.getDY() + panelList.getDY() );
	}		

}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void PanelList::haveCapture()
{
	//logf( (char*)"haveCapture" );
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void PanelList::lostCapture()
{
	//logf( (char*)"lostCapture  %s", WindowsManager::getInstance() );
	if ( WindowsManager::getInstance().getCapture() != NULL )
	{
		string& str = WindowsManager::getInstance().getCapture()->getExtraString();
	}
	
	oldSelect = -1;
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void PanelList::releaseLeft( int x, int y )
{
	vector<PanelText*>& childs = (vector<PanelText*>&)panelList.getChilds();
	int cW, cR;
	
	if ( bNuit )	{ cR = VCF4_2_COLOR32(cRougeC); cW = VCF4_2_COLOR32(cRouge); }
	else			{ cR = VCF4_2_COLOR32(cRouge);  cW = VCF4_2_COLOR32(cWhite); }

	if ( oldSelect != -1 )
	{
		for( int i=0; i<childs.size(); i++ )
		{
			if ( oldSelect == i )
			{
				setCurrent(i);
				logf( (char*)"Select %d", i );
				PanelTelescope* pTelescope = (PanelTelescope*)getParent();
				pTelescope->setCurrent( tPanelTexts[oldSelect]->getText() );
				Adsb::getInstance().select(i);
				//tPanelTexts[oldSelect]->setColor( cR );
				oldSelect = -1;
			}
		}
	}
	
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void PanelList::selectMouseList( int x, int y )
{
	vector<PanelText*>& childs = (vector<PanelText*>&)panelList.getChilds();
	int cW, cR;

	if ( bNuit )	{ cR = VCF4_2_COLOR32(cRougeC); cW = VCF4_2_COLOR32(cRouge); }
	else			{ cR = VCF4_2_COLOR32(cRouge);  cW = VCF4_2_COLOR32(cWhite); }
	int i;

	i = y / DY_LINE;
	if ( 0>i || i>=childs.size() )			return;

	if ( oldSelect!=-1 && oldSelect != current )		tPanelTexts[oldSelect]->setColor( cW );

	//logf( (char*)"found %d", i );
	
	tPanelTexts[i]->setColor( cR );
	oldSelect = i;
	
	if ( oldSelect!=-1 &&  (WindowsManager::getInstance().getMouseState(0) == 0) )
	{
		releaseLeft(0,0);
	}
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
Panel* PanelList::isMouseOver( int x, int y )
{
	if ( !getVisible() )		return NULL;

	int cW, cR;
	if ( bNuit )	{ cR = VCF4_2_COLOR32(cRougeC); cW = VCF4_2_COLOR32(cRouge); }
	else			{ cR = VCF4_2_COLOR32(cRouge);  cW = VCF4_2_COLOR32(cWhite); }
	

	if ( panelList.isMouseOverRaw(x, y ) != NULL )
	{
		int X = x - panelList.getX();
		int Y = y - panelList.getY();
		selectMouseList( X, Y);
		WindowsManager::getInstance().changeCapture(this);
		
	}
	else
	{
		if (oldSelect != -1 && oldSelect!=current )		tPanelTexts[oldSelect]->setColor( cW );
		oldSelect = -1;
	}
	Panel* p = PanelSimple::isMouseOver(x, y);
	return p;
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void PanelList::setColor( long c )
//void PanelList::callback( bool bb, int ii, char* pp )
{
	int cW, cR;

	PanelSimple::setColor( c );
	panelHamburger.setColor( c );
	panelList.setColor( c );
	
	if ( bNuit )	{ cR = VCF4_2_COLOR32(cRougeC); cW = VCF4_2_COLOR32(cRouge); }
	else			{ cR = VCF4_2_COLOR32(cRouge);  cW = VCF4_2_COLOR32(cWhite); }
	for( int i=0; i<tPanelTexts.size(); i++ )
	{
		if ( i == current )	tPanelTexts[i]->setColor( cR );
		else				tPanelTexts[i]->setColor( cW );
	}
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------

