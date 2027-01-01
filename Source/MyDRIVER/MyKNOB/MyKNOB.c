#include "MyKNOB.h"
#include "MyADC.h"

struct knob_ctx {
	bool initialized;
	MyADC_channel_handle_t *channel_handle;
};

static struct knob_ctx knob = {
	.initialized = false
};

MyKNOB_handle_t *MyKNOB_get_handle(void) {
	if (!knob.initialized) {
		if (MyADC_init(MYADC_DIVIDER_FULL, MYADC_INTERRUPT_MODE_CHANNEL) == MYLIB_OK) {
			MyADC_start();
			knob.channel_handle = MyADC_get_channel_handle(MYADC_CHANNEL_5);
			MyADC_enable_channel(knob.channel_handle);
			MyADC_disable_channel_interrupt(knob.channel_handle);
			return &(knob);
		}
		else return NULL;
	}
	else return &(knob);
}

MyKNOB_state_t MyKNOB_get_state(MyKNOB_handle_t *handle) {
	MyADC_read_result_t res = MyADC_read_channel(handle->channel_handle);
	int16_t centered_value = (int16_t)res.value - (MYADC_MAX_VALUE/2);
	return (MyKNOB_state_t){
		.value = res.value,
		.centered_value = centered_value
	};
}