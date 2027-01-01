#include "MyTOUCH.h"
#include "TouchPanel.h"
#include <stddef.h>

struct touchpanel_ctx {
	bool initialized;
	Matrix calibration_matrix;
};

static struct touchpanel_ctx touchpanel = {
	.initialized = false,
	.calibration_matrix = {0}
};

MyTOUCH_handle_t *MyTOUCH_get_handle(void) {
	if (touchpanel.initialized) return &(touchpanel);
	TP_Init();
	TouchPanel_Calibrate();
	touchpanel.initialized = true;
	touchpanel.calibration_matrix = matrix;
	return &(touchpanel);
}

vec2_uint16_t MyTOUCH_get_screen_coordinate(MyTOUCH_handle_t *handle) {
	if (handle == NULL) return (vec2_uint16_t){0, 0};
	Coordinate *touchPtr = Read_Ads7846();
	if (touchPtr == NULL) return (vec2_uint16_t){0, 0};
	Coordinate displayPtr = {0, 0};
	if (getDisplayPoint(&displayPtr, touchPtr, &(matrix)) > 0) {
		return (vec2_uint16_t) {displayPtr.x, displayPtr.y};
	}
	else {
		return (vec2_uint16_t) {0, 0};
	}
}

bool MyTOUCH_is_pressed(MyTOUCH_handle_t *handle) {
	if (handle == NULL) return false;
	return Read_Ads7846() != NULL;
}

Matrix MyTOUCH_get_calibration_matrix(MyTOUCH_handle_t *handle) {
	if (handle == NULL) return (Matrix){0};
	return handle->calibration_matrix;
}