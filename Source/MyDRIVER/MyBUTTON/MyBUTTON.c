#include "MyBUTTON.h"

struct button_ctx {
	uint32_t eint_mask;
	uint32_t pin_mask;
	uint8_t pinsel4_shift;
	IRQn_Type irqn;
	
	bool initialized;
	void_callback_t callback;
};

static struct button_ctx buttons[] = {
	[MYBUTTON_INT0] = {
		.eint_mask = (1UL << 0),
		.pin_mask = (1UL << 10),
		.pinsel4_shift = 20U,
		.irqn = EINT0_IRQn,
		.initialized = false,
		.callback = NULL
	},
	[MYBUTTON_KEY1] = {
		.eint_mask = (1UL << 1),
		.pin_mask = (1UL << 11),
		.pinsel4_shift = 22U,
		.irqn = EINT1_IRQn,
		.initialized = false,
		.callback = NULL
	},
	[MYBUTTON_KEY2] = {
		.eint_mask = (1UL << 2),
		.pin_mask = (1UL << 12),
		.pinsel4_shift = 24U,
		.irqn = EINT2_IRQn,
		.initialized = false,
		.callback = NULL
	},
};

MyBUTTON_handle_t *MyBUTTON_get_handle(MyBUTTON_id_t id) {
	if (id < 0 || id >= MYBUTTON_NUM_BUTTONS) return NULL;
	if (buttons[id].initialized) return &(buttons[id]);
	else {
		MyBUTTON_handle_t *handle = &(buttons[id]);
		// Disabilita gli interrupt
		NVIC_DisableIRQ(handle->irqn);
		/* Imposta il pin di Porta 2 come ingresso */
		LPC_GPIO2->FIODIR &= ~(handle->pin_mask);

		/* Abilita gli external interrupt in PINSEL4 */
		LPC_PINCON->PINSEL4 &= ~(0x03UL << handle->pinsel4_shift);
		LPC_PINCON->PINSEL4 |=  (0x01UL << handle->pinsel4_shift);

		LPC_SC->EXTINT = handle->eint_mask;
		NVIC_ClearPendingIRQ(handle->irqn);
		
		handle->initialized = true;
		return handle;
	}
}

MyLIB_err_t MyBUTTON_set_interrupt_enabled(MyBUTTON_handle_t *handle, bool enabled) {
	if (handle == NULL) return MYLIB_ERR_NULL_PTR;
	LPC_SC->EXTINT = handle->eint_mask;
	if (enabled) NVIC_EnableIRQ(handle->irqn);
	else NVIC_DisableIRQ(handle->irqn);
	return MYLIB_OK;
}

MyLIB_err_t MyBUTTON_set_callback(MyBUTTON_handle_t *handle, MyBUTTON_interrupt_mode_t mode, void_callback_t callback) {
	if (handle == NULL) return MYLIB_ERR_NULL_PTR;
	switch (mode) {
		case MYBUTTON_INTERRUPT_ON_PRESSED:
			LPC_SC->EXTMODE |= handle->eint_mask;
			LPC_SC->EXTPOLAR &= ~(handle->eint_mask);
			break;
		case MYBUTTON_INTERRUPT_ON_RELEASED:
			LPC_SC->EXTMODE |= handle->eint_mask;
			LPC_SC->EXTPOLAR |= handle->eint_mask;
			break;
		case MYBUTTON_INTERRUPT_WHILE_PRESSED:
			LPC_SC->EXTMODE &= ~(handle->eint_mask);
			LPC_SC->EXTPOLAR &= ~(handle->eint_mask);
			break;
		case MYBUTTON_INTERRUPT_WHILE_RELEASED:
			LPC_SC->EXTMODE &= ~(handle->eint_mask);
			LPC_SC->EXTPOLAR |= handle->eint_mask;
			break;
		default:
			return MYLIB_ERR_INVALID_ARG;
	}
	LPC_SC->EXTINT = handle->eint_mask;
	handle->callback = callback;
	NVIC_EnableIRQ(handle->irqn);
	return MYLIB_OK;
}

bool MyBUTTON_is_pressed(MyBUTTON_handle_t *handle) {
	if (handle == NULL) return false;

#ifdef SIMULATOR
	uint32_t pinsel_mask = (0x03UL << handle->pinsel4_shift);
	uint32_t old_pinsel = LPC_PINCON->PINSEL4 & pinsel_mask;

	if (old_pinsel != 0U) {
		bool was_enabled = (NVIC->ISER[0] & (1UL << (uint32_t)handle->irqn)) != 0U;
		bool pressed;

		/* Disable IRQ and switch pin from EINT (01) to GPIO (00) */
		NVIC_DisableIRQ(handle->irqn);
		LPC_PINCON->PINSEL4 &= ~pinsel_mask;
		__NOP();

		pressed = (LPC_GPIO2->FIOPIN & handle->pin_mask) == 0U;

		/* Restore EINT mode and clear any spurious flag from toggling PINSEL4 */
		LPC_PINCON->PINSEL4 = (LPC_PINCON->PINSEL4 & ~pinsel_mask) | old_pinsel;
		LPC_SC->EXTINT = handle->eint_mask;
		NVIC_ClearPendingIRQ(handle->irqn);
		if (was_enabled) {
			NVIC_EnableIRQ(handle->irqn);
		}
		return pressed;
	}
#endif
	return (LPC_GPIO2->FIOPIN & handle->pin_mask) == 0U;
}

static void _HandleInterrupt(MyBUTTON_handle_t *handle) {
	LPC_SC->EXTINT = handle->eint_mask;
	if (!handle->initialized || handle->callback == NULL) return;
	(handle->callback)();
}

void EINT0_IRQHandler(void) {
	_HandleInterrupt(&(buttons[MYBUTTON_INT0]));
}
void EINT1_IRQHandler(void) {
	_HandleInterrupt(&(buttons[MYBUTTON_KEY1]));
}
void EINT2_IRQHandler(void) {
	_HandleInterrupt(&(buttons[MYBUTTON_KEY2]));
}