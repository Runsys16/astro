#ifndef POS_STATUS_H
#define POS_STATUS_H

#define DX_ICON_STATUS	18
#define Y_TEXT_STATUS	2
#define DY_STATUS		20

#define X_ALPHA			34
#define Y_ALPHA			Y_TEXT_STATUS

#define X_AZI			X_ALPHA
#define Y_AZI			(Y_ALPHA-1)

#define X_DELTA			(X_ALPHA+130)
#define Y_DELTA			Y_ALPHA

#define X_HAU			X_DELTA
#define Y_HAU			(Y_DELTA-1)

#define X_AD			(X_ALPHA+10)
#define Y_AD			(Y_ALPHA)

#define X_DC			(X_DELTA+10)
#define Y_DC			(Y_DELTA)

#define X_CHECK_BOX		(X_DELTA + 120)
	

#define X_FPS			(3*DX_ICON_STATUS)
#define X_HZ			(X_FPS+2*DX_ICON_STATUS)
#define X_ARDUI			(X_HZ+3*DX_ICON_STATUS)
#define X_STEL			(X_ARDUI+4*DX_ICON_STATUS)
#define X_PAS			(X_STEL+4*DX_ICON_STATUS)
#define X_DEPL			(X_PAS+2*DX_ICON_STATUS)
#define X_RACK			(X_DEPL+3*DX_ICON_STATUS)
#define X_CAPT			(X_RACK + 2*DX_ICON_STATUS)
#define X_COORD			(X_CAPT + 6*DX_ICON_STATUS)
#define X_SUIV			(X_COORD + 2*DX_ICON_STATUS)
#define X_GUID			(X_SUIV + 2*DX_ICON_STATUS)
	

#endif
