#include "LPC17xx.h"
#include "MyDAC.h"
#include <stdbool.h>

void MyDAC_init(void) {
	LPC_PINCON->PINSEL1 |= (1 << 21);
    LPC_PINCON->PINSEL1 &= ~(1 << 20);
	LPC_GPIO0->FIODIR |= (1<<26);   // P0.26 (AOUT) come uscita
}

// write in [15:6]
void MyDAC_set_value(uint16_t val_10bit) {
	LPC_DAC->DACR = ((uint32_t)(val_10bit) & 0x3FFu) << 6;
}

MyLIB_err_t MyDAC_enable_dma(bool enable_double_buffer, uint16_t counter) {
	if (counter == 0) return MYLIB_ERR_INVALID_ARG;
	LPC_DAC->DACCNTVAL = counter;
	
	uint32_t ctrl_reg = LPC_DAC->DACCTRL;
	ctrl_reg |= (1UL << 2); // Enable counter
	ctrl_reg |= (1UL << 3); // Enable DMA requests
	if (enable_double_buffer) {
		ctrl_reg |= (1UL << 1);
	}
	else {
		ctrl_reg &= ~(1UL << 1);
	}
	LPC_DAC->DACCTRL = ctrl_reg;
	return MYLIB_OK;
}	

MyLIB_err_t MyDAC_disable_dma(void) {
	uint32_t ctrl_reg = LPC_DAC->DACCTRL;
	ctrl_reg &= ~(1UL << 0); // Disable DMA request
	ctrl_reg &= ~(1UL << 2); // Disable counter
	ctrl_reg &= ~(1UL << 3); // Disable DMA requests
	LPC_DAC->DACCTRL = ctrl_reg;
	return MYLIB_OK;
}