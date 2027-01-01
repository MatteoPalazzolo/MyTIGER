#include "LPC17xx.h"
#include <stdio.h>
#include <assert.h>
#include "MyBUTTON.h"
#include "MyBUTTON_debounce.h"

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
#include "supermario.h"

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

static MyAUDIO_channel_handle_t *channel;

static void on_press(void) {
	printf("pressed");
	MyAUDIO_configure_channel(channel, (MyAUDIO_channel_config_t) {
		.loop = true,
		.phase_increment = MyAUDIO_freq_to_phase_increment(440)
	});
	MyAUDIO_set_channel_enabled(channel, true);
}
static void on_released(void) {
	printf("released");
	MyAUDIO_set_channel_enabled(channel, false);
}

int main (void) {

 	SystemInit();
	
	MyMUSIC_init();
	MyMUSIC_play_song(&supermario_song, 2, true);
	
	channel = MyAUDIO_get_channel_handle(MYAUDIO_CHANNEL_6);
	MyAUDIO_set_channel_samples(channel, &MyAUDIO_sine_wave_samples);
	
	MyTIMER_handle_t *timer1_handle = MyTIMER_get_handle(MYTIMER_ID_1);
	MyBUTTON_debounce_set_global_timer(timer1_handle, 5);
	MyBUTTON_handle_t *button_handle = MyBUTTON_get_handle(MYBUTTON_KEY1);
	MyBUTTON_debounce_handle_t *debouce_handle = MyBUTTON_debounce_create(button_handle);
	
	MyBUTTON_debounce_set_callback(debouce_handle, MYBUTTON_INTERRUPT_ON_PRESSED, on_press);
	MyBUTTON_debounce_set_callback(debouce_handle, MYBUTTON_INTERRUPT_ON_RELEASED, on_released);
	
	while (1) {__ASM("wfi");};
	
}

