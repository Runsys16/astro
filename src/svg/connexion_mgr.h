#ifndef CONNEXION_MGR_H
#define CONNEXION_MGR_H  1


#ifndef TARGET_ARM
#include <GL/glew.h>
#include <GL/glut.h>
#include "camera_mgr.h"
#endif

#include <unistd.h>
#include <stdio.h>
#include <sys/types.h>
#include <dirent.h>
#include <string>

#include <libudev.h>
#include <poll.h>
//#include "MathlibD.h"
//#include <WindowsManager.h>
#include <thread>

#include "main.h"
#include "serial.h"
#include "serveur_mgr.h"


using namespace std;


enum class DeviceType {
    ARDUINO,
    CAMERA_V4L2,
    CAMERA_ZWO
};

struct DeviceEvent {
    DeviceType  type;
    std::string action;   // "add" ou "remove"
    std::string devnode;  // "/dev/ttyACM0", "/dev/video0", "/dev/bus/usb/001/005"
};

//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
#include "Singleton.h"

SINGLETON_BEGIN( Connexion_mgr )
   
private:
    std::thread                 th_poll_connexionDEV;
    vector<string>              exclude_dev;
    
    bool                        bStartDEV;
    atomic<bool>				bExitThreadDEV;  
    
    int							pCamZWO[16];
    int							nCamZWO;

public:
    Connexion_mgr();

    void                        startDEV();

	bool						parseUdevDevice(struct udev_device* dev, const std::string&, DeviceEvent&);
	void						scanInitialDevices(struct udev* );
    void                        threadPoolingDEV();
    bool                        isExclude(string&);  
    void                        add_port(string &);
    void                        sup_port(string &);
    
    void                        print_list();
    void						stopThreadDEV()					{ bExitThreadDEV = true; }

inline vector<string>&			get_exclude()					{ return exclude_dev; }
SINGLETON_END()

#endif

