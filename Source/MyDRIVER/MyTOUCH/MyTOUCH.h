/* NOTES
 * - MyTOUCH_get_screen_coordinate ritorna occasionalmente (0,0) qualche volta
*/

#pragma once
#include "MyENGINE_types.h"
#include "TouchPanel.h"
#include <stdbool.h>

typedef struct touchpanel_ctx MyTOUCH_handle_t;

// Inizializzazione implicita
MyTOUCH_handle_t *MyTOUCH_get_handle(void);

vec2_uint16_t MyTOUCH_get_screen_coordinate(MyTOUCH_handle_t *handle);
bool MyTOUCH_is_pressed(MyTOUCH_handle_t *handle);
Matrix MyTOUCH_get_calibration_matrix(MyTOUCH_handle_t *handle);