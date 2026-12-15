#ifndef CTOOLS_H
#define CTOOLS_H

#include <sys/time.h>
#include <time.h>
//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
void				testCreerDir( char* pathname );
bool				test_dir( char* pathname );
//--------------------------------------------------------------------------------------------------------------------
string				get_basename( string s);
unsigned int		get_color( vcf4 v );
bool				fexists(const char *sFilename);
vector<string>		split (string s, string delimiter);
//--------------------------------------------------------------------------------------------------------------------
void				get_info_arduino();
//----------------- Conversion strcut hms et dms
double				hms2rad(struct hms& HMS);
double				dms2rad(struct dms& DMS);
void				rad2hms(double r, struct hms& HMS);
void				rad2dms(double v, struct dms& DMS);
char*				deg2str_hms(double r, char* str, int len);
char*				deg2str_dms(double d, char* str, int len);
void				deg2dms(double v, struct dms& DMS);
void				deg2hms(double v, struct hms& HMS);
void				exit_handler();

#ifdef TARGETARM
void		idle();
#endif




//--------------------------------------------------------------------------------------------------------------------
//
//--------------------------------------------------------------------------------------------------------------------
#endif
