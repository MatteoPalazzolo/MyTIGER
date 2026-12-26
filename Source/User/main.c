#include "LPC17xx.h"
#include <stdio.h>
#include <assert.h>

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
	LAYER_WALL 	  = (1U << 0),
	LAYER_PLAYER  = (1U << 0),
} MAIN_collision_layers;

static void pressed_callback() {
	printf("pressed\n");
}
static void released_callback() {
	printf("released\n");
}

int main (void) {

	SystemInit();
	#if 0
	MyENGINE_init();
	
	// MySYSTICK_wait(1000, MYSYSTICK_MS_TIMESCALE);
	//for (volatile uint32_t i = 0; i < 10000000; i++);
	//printf("I guess bro\n");
		
	// MyMUSIC_init();
	// MyMUSIC_play(songtitle_ode_to_joy.song, songtitle_ode_to_joy.song_len, songtitle_ode_to_joy.song_bpm*2, true);
	// MyMUSIC_play_song(&songtitle_super_mario, 2, true);
	
	// MyCOLLIDER_run_test_suite();
	
	// MySYNTH_init();
	// MySYNTH_play_note(440, 1000);
	
	// LCD_Initialization();
	
	// TP_Init();
	// TouchPanel_Calibrate();
	// LCD_Clear_HH(MYGRAPHICS_COLOR_BLACK, MYGRAPHICS_COLOR_BLUE);
	
	// GUI_TextWrap(0,  10, (uint8_t *) " CAN1 --> CAN 2 ", RGB565CONVERT(0xFF,0x00,0x00), Black);			
	// GUI_TextWrap(0, 160, (uint8_t *) " CAN2 --> CAN 1 ", Red, White);			
	// GUI_TextWrap(150, 280, (uint8_t *) " touch here : 1 sec to clear ", Black, Red);
	
	// MyLED_init();
	
	// MyBUTTON_init(MyBUTTON_KEY1, 0 /*MyBUTTON_KEY1*/);
	// MyBUTTON_bind(MyBUTTON_KEY1, MyBUTTON_ONCLICK  , on_button_click);
	// MyBUTTON_bind(MyBUTTON_KEY1, MyBUTTON_ONRELEASE, commit_char);
	
	// MyRIT_init();
	// MyRIT_bind(do_led,    30,  0);
	// MyRIT_bind(do_do_led, 30, 15);
	// MyRIT_enable();
	
	// MyTIMER_init(MyTIMER_T0 | MyTIMER_T1);
	// MyTIMER_set_timers_by_resolution(MyTIMER_T0 | MyTIMER_T1, 1000 /*1ms*/); 
	// MyTIMER_set_match(MyTIMER_T0, MyTIMER_MR0,  150 /*150ms*/, MyTIMER_MODE_INT, on_t0_150ms);
	// MyTIMER_set_match(MyTIMER_T0, MyTIMER_MR1,  300 /*300ms*/, MyTIMER_MODE_INT | MyTIMER_MODE_RESET | MyTIMER_MODE_STOP, on_t0_300ms);
	// MyTIMER_set_match(MyTIMER_T1, MyTIMER_MR0, 2000 /*  2s */, MyTIMER_MODE_INT | MyTIMER_MODE_RESET | MyTIMER_MODE_STOP, commit_world);
	
	// UI_RunTestSuite();
	
	MyMUSIC_init();
	MyMUSIC_play_song(&songtitle_super_mario, 2, true);
	
	/* NOTES:
	 * - DRAWABLE feels like a material
	 * - COLLISIONS feels like a collision
	 * - OBJECT looks good
	 */
	 
	MyOBJECT_handle_t player = NULL;
	{
		MyDRAWABLE_drawable_t sprite = MyDRAWABLE_create_color(MYGRAPHICS_COLOR_BLUE, 0);
		
		MyCOLLIDER_collider_t rect = MyCOLLIDER_make_rect(
			(vec2_uint16_t){0, 0}, 
			(vec2_uint16_t){16, 16},
			LAYER_PLAYER, LAYER_WALL | LAYER_PLAYER
		);

		player = MyOBJECT_create(
			(vec2_int16_t){0, 0}, (vec2_uint16_t){100, 100}, &rect, &sprite
		);
	}
	
	MyOBJECT_handle_t enemy = NULL;
	{
		MyDRAWABLE_drawable_t sprite = MyDRAWABLE_create_color(MYGRAPHICS_COLOR_RED, 1);
		
		MyCOLLIDER_collider_t rect = MyCOLLIDER_make_rect(
			(vec2_uint16_t){0, 0}, 
			(vec2_uint16_t){24, 24},
			LAYER_PLAYER, LAYER_WALL | LAYER_PLAYER
		);

		enemy = MyOBJECT_create(
			(vec2_int16_t){240-24, 50}, (vec2_uint16_t){24, 24}, &rect, &sprite
		);
	}
	
	while (1) {
        MyOBJECT_move(player, (vec2_int16_t){10, 10});
        MyOBJECT_move(enemy,  (vec2_int16_t){-10, 0});
		
		// HandleEvents // OPTIONAL
		// HandleInputs
		// HandleMovementsAndCollisions
		
		MyRENDERER_render();
		__ASM("wfi");
	}
	#endif
	MyBUTTON_debounce_set_global_timer(MyTIMER_get_handle(MYTIMER_ID_1), 10);
	MyBUTTON_debounce_handle_t *handle = MyBUTTON_debounce_create(MyBUTTON_get_handle(MYBUTTON_KEY1));
	
	MyBUTTON_debounce_set_callback(handle, MYBUTTON_INTERRUPT_ON_PRESSED, pressed_callback);
	MyBUTTON_debounce_set_callback(handle, MYBUTTON_INTERRUPT_ON_RELEASED, released_callback);
	
	while (1) {};
}

