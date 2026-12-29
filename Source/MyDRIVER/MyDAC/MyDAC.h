#pragma once
#include "MyCOMMON.h"
#include <stdint.h>
#include <stdbool.h>

void MyDAC_init(void);
void MyDAC_set_value(uint16_t val_10bit);

MyLIB_err_t MyDAC_enable_dma(bool enable_double_buffer, uint16_t counter);
MyLIB_err_t MyDAC_disable_dma(void);