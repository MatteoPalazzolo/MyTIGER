#include "LPC17xx.h"
#include <stdio.h>
#include <assert.h>
#include "MyTOUCH.h"

int fputc(int ch, FILE *f) {
    (void)f;
    return ITM_SendChar(ch);
}

void __aeabi_assert(const char *expr, const char *file, int line) {
    printf("Assert fallita: %s in %s:%d\n", expr, file, line);
    __BKPT(0);
    while (1);
}

#include "MyDRIVER.h"
#include "MyENGINE.h"
#include "MyCOLLIDER_test_suite.h"
#include "assets_songs.h"

#ifdef SIMULATOR
extern uint8_t ScaleFlag; // <- ScaleFlag needs to visible in order for the emulator to find the symbol (can be placed also inside system_LPC17xx.h but since it is RO, it needs more work)
#endif

/*----------------------------------------------------------------------------
  Main Program
 *----------------------------------------------------------------------------*/

typedef enum {
	MAIN_COLLISION_LAYER_WALL 	  = (1U << 0),
	MAIN_COLLISION_LAYER_PLAYER   = (1U << 1),
} MAIN_collision_layer_t;

/* temp */ static uint16_t test_target_buffer[24*48] = {0};

// extern int MyGRAPHICS_run_test_suite(void);

static volatile  bool s_next_frame = false; 
static void s_start_next_frame(void) {
	s_next_frame = true;
}

int main (void) {

	SystemInit();
	MyENGINE_init();
	
	// MySYSTICK_wait(1000, MYSYSTICK_MS_TIMESCALE);
	//for (volatile uint32_t i = 0; i < 10000000; i++);
	//printf("I guess bro\n");
		
	MyMUSIC_init();
	MyMUSIC_play_song(&songtitle_super_mario, 1, true);
	
	// MyCOLLIDER_run_test_suite();
	
	// MySYNTH_init();
	// MySYNTH_play_note(440, 1000);
	
	// MyLCD_init();
	
	// TP_Init();
	// TouchPanel_Calibrate();
	// MyLCD_Clear_HH(MYGRAPHICS_COLOR_BLACK, MYGRAPHICS_COLOR_BLUE);
	
	// GUI_TextWrap(0,  10, (uint8_t *) " CAN1 --> CAN 2 ", RGB565CONVERT(0xFF,0x00,0x00), Black);			
	// GUI_TextWrap(0, 160, (uint8_t *) " CAN2 --> CAN 1 ", Red, White);			
	// GUI_TextWrap(150, 280, (uint8_t *) " touch here : 1 sec to clear ", Black, Red);
	
	// MyLED_init();
	
	// MyBUTTON_init(MYBUTTON_KEY1, 0 /*MYBUTTON_KEY1*/);
	// MyBUTTON_bind(MYBUTTON_KEY1, MYBUTTON_ONCLICK  , on_button_click);
	// MyBUTTON_bind(MYBUTTON_KEY1, MYBUTTON_ONRELEASE, commit_char);
	
	// MyRIT_init();
	// MyRIT_bind(do_led,    30,  0);
	// MyRIT_bind(do_do_led, 30, 15);
	// MyRIT_enable();
	
	// MyTIMER_init(MyTIMER_T0 | MyTIMER_T1);
	// MyTIMER_set_timers_by_resolution(MyTIMER_T0 | MyTIMER_T1, 1000 /*1ms*/); 
	// MyTIMER_set_match(MyTIMER_T0, MyTIMER_MR0,  150 /*150ms*/, MyTIMER_MODE_INT, on_t0_150ms);
	// MyTIMER_set_match(MyTIMER_T0, MyTIMER_MR1,  300 /*300ms*/, MyTIMER_MODE_INT | MyTIMER_MODE_RESET | MyTIMER_MODE_STOP, on_t0_300ms);
	// MyTIMER_set_match(MyTIMER_T1, MyTIMER_MR0, 2000 /*  2s */, MyTIMER_MODE_INT | MyTIMER_MODE_RESET | MyTIMER_MODE_STOP, commit_world);
	
	/* NOTES:
	 * - DRAWABLE feels like a material
	 * - COLLISIONS feels like a collision
	 * - OBJECT looks good
	 */
	
	#ifdef NODEF_RENDERING_TEST
	MyOBJECT_handle_t player = NULL;
	{
		MyDRAWABLE_drawable_t sprite = MyDRAWABLE_create_color(MYGRAPHICS_COLOR_BLUE, 2);
		
		/* MyCOLLIDER_collider_t rect = MyCOLLIDER_make_rect(
			(vec2_int16_t){0, 0}, 
			(vec2_uint16_t){16, 16},
			MAIN_COLLISION_LAYER_PLAYER, MAIN_COLLISION_LAYER_WALL | MAIN_COLLISION_LAYER_PLAYER
		); */

		player = MyOBJECT_create(
			(vec2_int16_t){100, 120}, (vec2_uint16_t){100, 100}, NULL, &sprite
		);
	}
	
	MyOBJECT_handle_t enemy = NULL;
	{
		MyDRAWABLE_drawable_t sprite = MyDRAWABLE_create_color(MYGRAPHICS_COLOR_RED, 1);
		
		/* MyCOLLIDER_collider_t rect = MyCOLLIDER_make_rect(
			(vec2_int16_t){0, 0}, 
			(vec2_uint16_t){24, 24},
			MAIN_COLLISION_LAYER_PLAYER, MAIN_COLLISION_LAYER_WALL | MAIN_COLLISION_LAYER_PLAYER
		); */

		enemy = MyOBJECT_create(
			(vec2_int16_t){240-24, 50}, (vec2_uint16_t){24, 24}, NULL, &sprite
		);
	}
	
	MyOBJECT_handle_t something = NULL;
	{
		MyDRAWABLE_drawable_t sprite = MyDRAWABLE_create_color(MYGRAPHICS_COLOR_GREEN, 0);
		
		/* MyCOLLIDER_collider_t rect = MyCOLLIDER_make_rect(
			(vec2_int16_t){0, 0}, 
			(vec2_uint16_t){2, 2},
			MAIN_COLLISION_LAYER_PLAYER, MAIN_COLLISION_LAYER_WALL | MAIN_COLLISION_LAYER_PLAYER
		); */

		something = MyOBJECT_create(
			(vec2_int16_t){120, 0}, (vec2_uint16_t){40, 40}, NULL, &sprite
		);
	}
	
	MyTIMER_handle_t *timer2 = MyTIMER_get_handle(MYTIMER_ID_2);
	MyTIMER_set_timescale_unit(timer2, MYLIB_MILLISECONDS, MYTIMER_DIVIDER_FOURTH);
	MyTIMER_init_match(timer2, MYTIMER_MATCH_0, 33 /*ms*/, MYTIMER_GENERATE_INTERRUPT | MYTIMER_RESET_AFTER );
	MyTIMER_set_match_callback(timer2, MYTIMER_MATCH_0, s_start_next_frame);
	MyTIMER_restart(timer2);
	
	while (1) {
		while (!s_next_frame) __ASM("wfe");
		s_next_frame = false;
		MyRENDERER_render();
		MyOBJECT_update_all_previous_transform();
		
        //MyOBJECT_move(player, 	 (vec2_int16_t){10, 10});
        //MyOBJECT_move(enemy,  	 (vec2_int16_t){-10, 0});
        MyOBJECT_move(something, (vec2_int16_t){  0, 40});
		
		// HandleEvents // OPTIONAL
		// HandleInputs
		// HandleMovementsAndCollisions
		
		
		// __ASM("wfi");
		
	}
	#endif
	
	#ifdef NODEF_MYKNOB_EXAMPLE
	MyKNOB_handle_t *knob_handle = MyKNOB_get_handle();
	while (1) {
		MyKNOB_state_t state = MyKNOB_get_state(knob_handle);
		printf("value: %i | centered: %i\n", state.value, state.centered_value);
	};
	#endif
	
	#ifdef NODEF_MYBUTTON_EXAMPLE
	MyBUTTON_debounce_set_global_timer(MyTIMER_get_handle(MYTIMER_ID_1), 10);
	MyBUTTON_debounce_handle_t *handle = MyBUTTON_debounce_create(MyBUTTON_get_handle(MYBUTTON_KEY1));
	
	MyBUTTON_debounce_set_callback(handle, MYBUTTON_INTERRUPT_ON_PRESSED, NULL);
	MyBUTTON_debounce_set_callback(handle, MYBUTTON_INTERRUPT_ON_RELEASED, NULL);
	#endif

	#ifdef NODEF_MYTOUCH_EXAMPLE
	MyTOUCH_handle_t *touch_handle = MyTOUCH_get_handle();
	while (1) {
		if (MyTOUCH_is_pressed(touch_handle)) {
			vec2_uint16_t press_vec = MyTOUCH_get_screen_coordinate(touch_handle);
			printf("(%i, %i)\n", press_vec.x, press_vec.y);
		}
	}
	#endif
	
}

	

