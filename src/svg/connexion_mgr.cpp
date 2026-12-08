#include "connexion_mgr.h"
#include <ASICamera2.h>

constexpr const char* ZWO_VENDOR_ID = "03c3";
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
Connexion_mgr::Connexion_mgr()
{
    bStartDEV = false;
    bExitThreadDEV = false;

	#ifdef TARGET_ARM
    for( int i=10; i<=31; i++ )
    {
    	char sDev[20];
    	snprintf( sDev, sizeof(sDev), "/dev/video%2d", i );
    	exclude_dev.push_back( string(sDev) );
    }
	#endif
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Connexion_mgr::startDEV()
{
    if ( !bStartDEV )
    {
        th_poll_connexionDEV = std::thread(&Connexion_mgr::threadPoolingDEV, this); 
        th_poll_connexionDEV.detach();
        log_thread( (char*)"[ THREAD ] Connexion_mgr::start() !! " );
        bStartDEV = true;
    }
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
bool Connexion_mgr::isExclude(string& st)
{
    int nb = exclude_dev.size();
    for( int i=0; i<nb; i++ )
    {
        if ( st.find(exclude_dev[i]) != string::npos ) {
	        return true;
        }
    }
    return false;
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Connexion_mgr::add_port( string& device )
{
    logf_thread( (char*)"Connexion_mgr::add_port()  %s  END", device.c_str() );
    if ( isExclude(device)	)			return;

    if ( device.find("ACM") != string::npos )
    {
        Serial::getInstance().init( device );
        arduino_online(true);
    }
#ifndef TARGET_ARM
    else if ( device.find("video") != string::npos )
    {
        log_tab(true);
        Camera_mgr::getInstance().add( device );

        log_tab(false);
        logf_thread( (char*)"Connexion_mgr::add_port()  %s  END", device.c_str() );
    }
    else if ( device.find("bus/usb") != string::npos )
    {
		int n = ASIGetNumOfConnectedCameras();
		Camera_mgr::getInstance().add_zwo( device );
    }
#endif
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Connexion_mgr::sup_port( string& device )
{
    logf_thread( (char*)"Connexion_mgr::sup_port( %s ) END", device.c_str() );

    if ( device.find("ACM") != string::npos )
    {
        Serial::getInstance().sclose();
        arduino_online(false);
    }
#ifndef TARGET_ARM
    else if ( device.find("video") != string::npos )
    {
        Camera_mgr::getInstance().sup( device );
    }
    else if ( device.find("bus/usb") != string::npos )
    {
		Camera_mgr::getInstance().sup_zwo( device );
    }
#endif
    
}
//--------------------------------------------------------------------------------------------------------------------
//
// Fonction centralisée qui analyse un udev_device et retourne true si c'est l'un de vos 3 matériels
//
//--------------------------------------------------------------------------------------------------------------------
bool Connexion_mgr::parseUdevDevice(struct udev_device* dev, const std::string& action, DeviceEvent& outEvent) {
	//logf_thread( (char*)"*************************   Connexion_mgr::parseUdevDevice()" );
	
	
    const char* subsys_c  = udev_device_get_subsystem(dev);
    const char* devnode_c = udev_device_get_devnode(dev);

    if (!subsys_c || !devnode_c) return false;

    std::string subsys(subsys_c);
    std::string devnode(devnode_c); // Contient toujours "/dev/..."

	//-----------------------------------------------------------------------
    // 1. ARDUINO -> /dev/ttyACM... ou /dev/ttyUSB...
	//-----------------------------------------------------------------------
    if (subsys == "tty" && (devnode.find("/dev/ttyACM") == 0 || devnode.find("/dev/ttyUSB") == 0)) {
        outEvent = { DeviceType::ARDUINO, action, devnode };
        return true;
    }

	//-----------------------------------------------------------------------
    // 2. CAMERA V4L2 -> /dev/video...
	//-----------------------------------------------------------------------
    if (subsys == "video4linux" && devnode.find("/dev/video") == 0) {
        const char* index_c = udev_device_get_sysattr_value(dev, "index");
        if (!index_c || std::string(index_c) == "0") {
            outEvent = { DeviceType::CAMERA_V4L2, action, devnode };
            return true;
        }
    }

	//-----------------------------------------------------------------------
	// 3. CAMERA ZWO ASI -> /dev/bus/usb/XXX/YYY
	//-----------------------------------------------------------------------
	if (subsys == "usb")
	{
		const char* vid_c     = udev_device_get_sysattr_value(dev, "idVendor");
		const char* devtype_c = udev_device_get_devtype(dev);
		const char* prod_c    = udev_device_get_property_value(dev, "PRODUCT");

		/*
		logf_thread((char*)"[DEBUG USB] action=%s devnode=%s devtype=%s vid=%s prod=%s",
		                action.c_str(), devnode.c_str(), devtype_c ? devtype_c : "NULL",
		                vid_c     ? vid_c     : "NULL", prod_c    ? prod_c    : "NULL");

		*/
		// On vérifie que c'est bien un périphérique USB (et pas juste une interface)

		if (devtype_c && std::string(devtype_c) != "usb_device") {
		    return false;
		}

		// Lecture idVendor (sysfs) ou ID_VENDOR_ID (propriété udev)

		if (!vid_c) vid_c = udev_device_get_property_value(dev, "ID_VENDOR_ID");

		if (vid_c) {
		    std::string vid(vid_c);
		    // Comparaison insensible à la casse ("03c3" ou "03C3")
		    if (vid == "03c3" || vid == "03C3") {
		        outEvent = { DeviceType::CAMERA_ZWO, action, devnode };
		        return true;
		    }
		}

		// Secours (notamment pour "remove") via la propriété noyau PRODUCT ("3c3/xxxx/xxxx")
		if (prod_c) {
		    std::string prod(prod_c);
		    if (prod.find("3c3/") == 0 || prod.find("3C3/") == 0) {
		        outEvent = { DeviceType::CAMERA_ZWO, action, devnode };
		        return true;
		    }
		}
	}
    

    return false;
}

//--------------------------------------------------------------------------------------------------------------------
//
// Scan initial au démarrage du programme (pour les périphériques déjà branchés)
//
//--------------------------------------------------------------------------------------------------------------------
void Connexion_mgr::scanInitialDevices(struct udev* udev) {
    struct udev_enumerate* enumerate = udev_enumerate_new(udev);
    udev_enumerate_add_match_subsystem(enumerate, "tty");
    udev_enumerate_add_match_subsystem(enumerate, "video4linux");
    udev_enumerate_add_match_subsystem(enumerate, "usb");
    udev_enumerate_scan_devices(enumerate);

    struct udev_list_entry* devices = udev_enumerate_get_list_entry(enumerate);
    struct udev_list_entry* entry;

    udev_list_entry_foreach(entry, devices)
    {
        const char*			syspath	= udev_list_entry_get_name(entry);
        struct udev_device*	dev		= udev_device_new_from_syspath(udev, syspath);
        
        if (dev)
        {
            DeviceEvent ev;
            if (parseUdevDevice(dev, "add", ev)) {
	    		add_port( ev.devnode);
            }
            udev_device_unref(dev);
        }
    }
    udev_enumerate_unref(enumerate);
}
//--------------------------------------------------------------------------------------------------------------------
//
//
//
//--------------------------------------------------------------------------------------------------------------------
void Connexion_mgr::threadPoolingDEV()
{
    struct udev* udev = udev_new();
    if (!udev) {
        logf_thread((char*)"[ THREAD ] Erreur udev_new()");
        return;
    }

    // 1. Préparation des filtres udev (Arduino, V4L2, ZWO ASI)
    struct udev_monitor* mon = udev_monitor_new_from_netlink(udev, "udev");
    udev_monitor_filter_add_match_subsystem_devtype(mon, "tty", nullptr);
    udev_monitor_filter_add_match_subsystem_devtype(mon, "video4linux", nullptr);
    udev_monitor_filter_add_match_subsystem_devtype(mon, "usb", "usb_device");
    udev_monitor_enable_receiving(mon);

    // 2. Scan initial au démarrage (remplace le premier tour de opendir("/dev"))
    scanInitialDevices(udev); // Appelle add_port(devnode) pour chaque périphérique déjà branché

    // 3. Boucle événementielle (remplace while(1) + sleep(1))
    struct pollfd fds[1] = { { udev_monitor_get_fd(mon), POLLIN, 0 } };

    while (!bExitThreadDEV.load())
    {
        // Attend un événement jusqu'à 500ms (0% CPU au repos)
        int ret = poll(fds, 1, 500);

        if (bExitThreadDEV.load()) break;

        if (ret > 0 && (fds[0].revents & POLLIN))
        {
            struct udev_device* dev = udev_monitor_receive_device(mon);
            if (dev)
            {
                const char* action_c = udev_device_get_action(dev);
                DeviceEvent ev;

                if (action_c && parseUdevDevice(dev, action_c, ev))
                {
                	logf_thread( (char*)"Acion : %s", ev.action.c_str() );
                    if (ev.action == "add")
                    {
					    //t_port_polling.push_back( string( (char*)ev.devnode.c_str() ));
			    		add_port( ev.devnode);
			    	}
                    else if (ev.action == "remove")
                    {
					    //t_port_polling.push_back( string( (char*)ev.devnode.c_str() ));
                        sup_port(ev.devnode);
                    }
                    
                }
                udev_device_unref(dev);
            }
        }
    }

    udev_monitor_unref(mon);
    udev_unref(udev);
}
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void Connexion_mgr::print_list()
{
    logf( (char*)"---- Connexion sur /dev" );

    
    bool bFound = false;

    logf( (char*)"  exclude_dev : " );

    int nb = exclude_dev.size();
    for( int i=0; i<nb; i++ )
    {
        logf( (char*)"    %s", exclude_dev[i].c_str() );
    }

	logf( (char*)"  %d camera(s) ZWO connected", nCamZWO);
}    
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------




