#include "sim_udp_client.h"

using namespace std;

//----------------------------------------------------------------------------------------------------------------
//
// Initialise le socket UDP et prépare l'adresse du simulateur 3D
//
//----------------------------------------------------------------------------------------------------------------
SimUdpClient::SimUdpClient()
{
	init( (char*)"127.0.0.1", 5556 );
}
//----------------------------------------------------------------------------------------------------------------
//
// Initialise le socket UDP et prépare l'adresse du simulateur 3D
//
//----------------------------------------------------------------------------------------------------------------
bool SimUdpClient::init(const char* pi8_ip = "127.0.0.1", int32_t i32_port = 5556) {
	i32_sockFd = socket(AF_INET, SOCK_DGRAM, 0);
	if (i32_sockFd < 0) {
		cerr << "[SimUdpClient] Erreur creation socket UDP\n";
		return false;
	}

	memset(&st_serverAddr, 0, sizeof(st_serverAddr));
	st_serverAddr.sin_family	= AF_INET;
	st_serverAddr.sin_port		= htons((uint16_t)i32_port);
	if (inet_pton(AF_INET, pi8_ip, &st_serverAddr.sin_addr) <= 0) {
		cerr << "[SimUdpClient] Adresse IP invalide : " << pi8_ip << "\n";
		close(i32_sockFd);
		i32_sockFd = -1;
		return false;
	}

	b_initialized = true;
	return true;
}

//----------------------------------------------------------------------------------------------------------------
//
// Envoie une chaîne ASCII brute au simulateur (ex: "I\nL45.8929\nO0.008333\n")
//
//----------------------------------------------------------------------------------------------------------------
void SimUdpClient::sendRaw(const string& str_cmd) {
	if (!b_initialized || i32_sockFd < 0) {
		return;
	}
	sendto(i32_sockFd, str_cmd.c_str(), str_cmd.size(), 0,
	       (sockaddr*)&st_serverAddr, sizeof(st_serverAddr));
}

//----------------------------------------------------------------------------------------------------------------
//
// Lit la dernière réponse télémétrique disponible sans bloquer (MSG_DONTWAIT)
// Retourne false uniquement si le simulateur signale "COLLISION"
//
//----------------------------------------------------------------------------------------------------------------
bool SimUdpClient::pollTelemetry(float& f32_outMargeCm) {
	char		ai8_buf[256]	= {0};
	ssize_t		i64_n			= 0;
	const char*	pi8_mPtr		= nullptr;
	bool		b_safe			= true;

	if (!b_initialized || i32_sockFd < 0) {
		return true;
	}

	while ((i64_n = recvfrom(i32_sockFd, ai8_buf, sizeof(ai8_buf) - 1, MSG_DONTWAIT, nullptr, nullptr)) > 0) {
		ai8_buf[i64_n]	= '\0';
		b_safe			= (strncmp(ai8_buf, "COLLISION", 9) != 0);
		pi8_mPtr		= strstr(ai8_buf, "M=");
		if (pi8_mPtr != nullptr) {
			f32_outMargeCm = strtof(pi8_mPtr + 2, nullptr);
		}
	}
	return b_safe;
}

//----------------------------------------------------------------------------------------------------------------
//
// Envoie une consigne absolue J2000 (Axxxx / Dxxxx en degrés) et lit la marge de collision
//
//----------------------------------------------------------------------------------------------------------------
bool SimUdpClient::sendPositionAbs(float f32_alphaJ2000Deg, float f32_deltaJ2000Deg, float& f32_outMargeCm) {
	char	ai8_msg[96]	= {0};

	if (!b_initialized || i32_sockFd < 0) {
		return true;
	}

	snprintf(ai8_msg, sizeof(ai8_msg), "A%.4f\nD%.4f\n", f32_alphaJ2000Deg, f32_deltaJ2000Deg);
	sendto(i32_sockFd, ai8_msg, strlen(ai8_msg), 0,
	       (sockaddr*)&st_serverAddr, sizeof(st_serverAddr));

	return pollTelemetry(f32_outMargeCm);
}

//----------------------------------------------------------------------------------------------------------------
//
// Envoie un déplacement relatif en degrés J2000 (axxxx / dxxxx) par rapport à la position courante
//
//----------------------------------------------------------------------------------------------------------------
bool SimUdpClient::sendPositionRel(float f32_deltaAlphaDeg, float f32_deltaDeltaDeg, float& f32_outMargeCm) {
	char	ai8_msg[96]	= {0};

	if (!b_initialized || i32_sockFd < 0) {
		return true;
	}

	snprintf(ai8_msg, sizeof(ai8_msg), "a%.5f\nd%.5f\n", f32_deltaAlphaDeg, f32_deltaDeltaDeg);
	sendto(i32_sockFd, ai8_msg, strlen(ai8_msg), 0,
	       (sockaddr*)&st_serverAddr, sizeof(st_serverAddr));

	return pollTelemetry(f32_outMargeCm);
}

//----------------------------------------------------------------------------------------------------------------
//
// Ferme proprement le socket UDP
//
//----------------------------------------------------------------------------------------------------------------
void SimUdpClient::closeSocket() {
	if (i32_sockFd >= 0) {
		close(i32_sockFd);
		i32_sockFd		= -1;
		b_initialized	= false;
	}
}
//----------------------------------------------------------------------------------------------------------------
//
//
//----------------------------------------------------------------------------------------------------------------


