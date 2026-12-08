#ifndef CAMERA_ZWO_H
#define CAMERA_ZWO_H  1

#include "camera_v4l2.h"
#include "stars.h"
#include "timer.h"
#include "panel_camera.h"
#include "camera.h"
//#include "panel_spin_edit_text.h"

#include <WindowsManager.h>
#include <thread>
#include <atomic>
#include <ASICamera2.h>
#include <png.h>
#include "button_callback.h"
#include "star_compare.h"
#include "notification.h"



typedef enum FB_CALLBACK_KEY {
	FB_CALLBACK_KEY_s = 0,
	FB_CALLBACK_KEY_S,
	FB_CALLBACK_KEY_QUIT = -1
}FB_CALLBACK_KEY;

using namespace std;
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
//class CameraZWO : public Device_cam, ChangeValue, NotificationFindStar 
class CameraZWO : public Camera
{
public:
	enum UNITE { MICRO=0, MILI, SEC };
	
protected:
	int							iCamID;
	long						width;
	long						height;
	long						iImgSize;
	long						gain;
	long						expo;
	double						expo_val;
	UNITE						expo_unite;
	long						expo_coef;
	char*						expo_unites[3];
	long						wb_r;
	long						wb_b;
	long						bin;
	long						flip;
	long						bright;
	
	bool						bExpo;
	bool						bGain;
	bool						bWB_R;
	bool						bWB_B;
	bool						bBandwith;

	//string						sName;
	unsigned char* 				pImgBuf0;
	unsigned char* 				pImgBuf1;
	
    atomic<bool>				bThreadCaptureImage;
    atomic<bool>				bThreadCaptureVideo;
    atomic<bool>				bStopThreadVideo;
    atomic<bool>				bStopThreadImage;
    atomic<int>					iCharging;
    
    thread						th_enregistre;
    thread						th_video;

	ASI_CAMERA_INFO				ASI_camera_info;
	ASI_SUPPORTED_MODE			ASI_Supported_Mode;

//--------------------------------------------------------------------------------------------------------------
//--------------------------------------------------------------------------------------------------------------
public :
virtual	~CameraZWO();
		CameraZWO(string&);
    
		void					init();
virtual void 					changeValueDouble( double val, void *p );
virtual void 					changeValueDoubleClick( double val, void *p );
    
		void					save_var_control( ASI_CONTROL_TYPE, long, bool);
		void					compute_expo();
		void					load_var_control();
		long					get_var_control(ASI_CONTROL_TYPE);
		int						addControl();

		PanelCheckBox*			createCheckBox( int x, int y, ASI_CONTROL_CAPS*, Control*);
		PanelSpinEditText*		createSpinEdit( int x, int y, ASI_CONTROL_CAPS*, Control*);
		void					createControlID( int x, int y, ASI_CONTROL_CAPS*);
		void					CreateControl();

virtual void					CreatePreview();
virtual void					iconSizePreview(int, int);
virtual void					fullSizePreview(int, int);
virtual void					testMove();

virtual void					change_background();
    
		bool					keyboard( char );
    
		void					setVisible(bool b);
		void					setControlVisible(bool b);
virtual void					togglePanel();
virtual GLubyte*				getPtr();

		vec2&					getSuivi();
		void					recentreSuivi();

		void					setColor(long);

virtual	void					chargeGaiaDR3()						{};
virtual	void					eraseGaiaDR3()						{};

		void					compareStar();
		void					saveCompareStar();

		char*					str_erro( ASI_ERROR_CODE );
		char*					str_bayer( ASI_BAYER_PATTERN );
		char*					str_image( ASI_IMG_TYPE );
		char*					str_mode( ASI_CAMERA_MODE );
		char*					str_caps( ASI_CONTROL_TYPE );
		char*					str_flip( ASI_FLIP_STATUS );

		void					print_roi_format();
		void					print_mode();
		void					print_info( ASI_CAMERA_INFO* );
		void					print_images_spported( ASI_IMG_TYPE* );
		void					print_mode( ASI_SUPPORTED_MODE* );

		void					init_zwo( string& );
		void					close_zwo();
		void					coloriage( unsigned char* );
		void					thread_capture_image();
		void					thread_capture_video();

		void 					changeValueDoubleExpo( double, PanelSpinEditText* );
		void	 				changeValueDoubleClickExpo( double, PanelSpinEditText* );
		void					change_unite( bool, PanelSpinEditText* );
		void					init_unite( long );
		void					expo2str( string & );
		void					gain2str( string & );
		void					wb_r2str( string & );
		void					wb_b2str( string & );
		void					bin2str( string & );
		void					flip2str( string & );
	
virtual	void					enregistre();
		void					video();

virtual void					callback(bool, int, char*);
		void 					writeExifToPng( png_structp, png_infop );
		int						writeImage(char*, int, int, unsigned char*, char* );
	
inline	bool					getControlVisible()                 { return panelControl!= NULL  ? panelControl->getVisible() : false; }
inline	PanelCamera*			getPanelCamera()					{ return panelCamera; }
inline	PanelWindow*			getPanelControl()                   { return panelControl; }
inline	float					getHertz()                          { return hz; }
inline	PanelText*				getPanelName()                      { return pPanelName; }
inline	PanelText*				getpCamFilename()                   { return pCamFilename; }
inline	PanelText*				getPanelNbStars()                   { return pNbStars; }
inline	int						getNbStars()                        { return panelCamera->getNbStars(); }

inline	void					add_catalogue(StarCatalog* p)       { panelCamera->add_catalogue(p); }
inline	void					setRefCatalog(double _0, double _1) { panelCamera->setRefCatalog(_0, _1); }

inline	bool					getOnScreen()						{ return bOnScreen;}
inline	void					setOnScreen(bool b)					{ bOnScreen = b;}
inline	bool					getIconized()						{ return bIconized;}
inline	int						get_zwo_ID()						{ return iCamID;}

};

#endif

