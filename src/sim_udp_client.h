#ifndef SIM_UDP_CLIENT_H
#define SIM_UDP_CLIENT_H

#include <iostream>
#include <string>
#include <cstring>
#include <cstdio>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

#include "Singleton.h"

using namespace std;

// =========================================================================
// CLIENT UDP NON-BLOQUANT POUR LE SIMULATEUR 3D PERL BELLATRIX 200/1000
// =========================================================================
SINGLETON_BEGIN( SimUdpClient )
private:
	int32_t			i32_sockFd		= -1;
	sockaddr_in		st_serverAddr{};
	bool			b_initialized	= false;

	SimUdpClient();
public:
	bool			init(const char* pi8_ip, int32_t i32_port );
	void			sendRaw(const string& str_cmd);
	bool			pollTelemetry(float& f32_outMargeCm);
	bool			sendPositionAbs(float f32_alphaJ2000Deg, float f32_deltaJ2000Deg, float& f32_outMargeCm);
	bool			sendPositionRel(float f32_deltaAlphaDeg, float f32_deltaDeltaDeg, float& f32_outMargeCm);
	void			closeSocket();

SINGLETON_END()

#endif // SIM_UDP_CLIENT_HPP
