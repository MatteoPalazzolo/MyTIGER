#pragma once
#include "LPC17xx.h"
#include "MyCOMMON.h"
#include <stdbool.h>

typedef struct dma_ctx MyDMA_handle_t;

typedef enum {
	MYDMA_CHANNEL_0,
	MYDMA_CHANNEL_1,
	MYDMA_CHANNEL_2,
	MYDMA_CHANNEL_3,
	MYDMA_CHANNEL_4,
	MYDMA_CHANNEL_5,
	MYDMA_CHANNEL_6,
	MYDMA_CHANNEL_7,
	MYDMA_CHANNEL_NUM
} MyDMA_channel_id_t;

typedef enum {
	MYDMA_CHANNEL_REQUEST_0,
	MYDMA_CHANNEL_REQUEST_1,
	MYDMA_CHANNEL_REQUEST_2,
	MYDMA_CHANNEL_REQUEST_3,
	MYDMA_CHANNEL_REQUEST_4,
	MYDMA_CHANNEL_REQUEST_5,
	MYDMA_CHANNEL_REQUEST_6,
	MYDMA_CHANNEL_REQUEST_7,
	MYDMA_CHANNEL_REQUEST_8,
	MYDMA_CHANNEL_REQUEST_9,
	MYDMA_CHANNEL_REQUEST_10,
	MYDMA_CHANNEL_REQUEST_11,
	MYDMA_CHANNEL_REQUEST_12,
	MYDMA_CHANNEL_REQUEST_13,
	MYDMA_CHANNEL_REQUEST_14,
	MYDMA_CHANNEL_REQUEST_15,
	MYDMA_CHANNEL_REQUEST_NUM,
} MyDMA_channel_request_id_t;

typedef enum {
	MYDMA_MEMORY_TO_MEMORY = 0,
	MYDMA_MEMORY_TO_PERIPHERAL = 1,
	MYDMA_PERIPHERAL_TO_MEMORY = 2,
	MYDMA_PERIPHERAL_TO_PERIPHERAL = 3
} MyDMA_transfer_type_t;

typedef enum {
	MYDMA_BURST_SIZE_1 = 0,
	MYDMA_BURST_SIZE_4 = 1,
	MYDMA_BURST_SIZE_8 = 2,
	MYDMA_BURST_SIZE_16 = 3,
	MYDMA_BURST_SIZE_32 = 4,
	MYDMA_BURST_SIZE_64 = 5,
	MYDMA_BURST_SIZE_128 = 6,
	MYDMA_BURST_SIZE_256 = 7,
} MyDMA_burst_size_t;

typedef enum {
	MYDMA_TRANSFER_WIDTH_BYTE = 0,
	MYDMA_TRANSFER_WIDTH_HALF = 1,
	MYDMA_TRANSFER_WIDTH_WORD = 2,
} MyDMA_transfer_width_t;

typedef struct dma_channel_ctx MyDMA_channel_handle_t;

// Struttura di un LinkedList Item richiesta dal DMA Controller
typedef struct {
	uint32_t src_addr;
	uint32_t dest_addr;
	uint32_t next_lli;
	uint32_t control;
} __attribute__((aligned(4))) MyDMA_lli_t;

typedef struct {
	uint32_t src_addr;
	uint32_t dest_addr;
	MyDMA_lli_t *next;
	uint16_t transfer_size;
	MyDMA_burst_size_t src_burst_size; // 1-256
	MyDMA_burst_size_t dest_burst_size; // 1-256
	MyDMA_transfer_width_t src_transfer_width; // byte - word
	MyDMA_transfer_width_t dest_transfer_width; // byte - word
	bool src_increment;
	bool dest_increment;
	bool enable_count_interrupt;
} MyDMA_lli_config_t;

typedef struct {
	uint32_t src_addr;
	uint32_t dest_addr;
	MyDMA_lli_t *lli_addr;
	
	/* DMA Channel Control Register fields */
	uint16_t transfer_size; // Max. 4096
	MyDMA_burst_size_t src_burst_size; // 1-256
	MyDMA_burst_size_t dest_burst_size; // 1-256
	MyDMA_transfer_width_t src_transfer_width; // byte - word
	MyDMA_transfer_width_t dest_transfer_width; // byte - word
	bool src_increment;
	bool dest_increment;
	bool enable_count_interrupt;
		
	/* DMA Channel Config Register fields */
	MyDMA_channel_request_id_t src_request_peripheral;
	MyDMA_channel_request_id_t dest_request_peripheral;
	MyDMA_transfer_type_t transfer_type;
	bool mask_error_interrupt;
	bool mask_count_interrupt;
	// bool enable_lock_transfer (Non utilizzato in LPC1700)
} MyDMA_channel_config_t;

MyDMA_handle_t *MyDMA_get_handle(void);
MyDMA_channel_handle_t *MyDMA_get_channel_handle(MyDMA_handle_t *handle, MyDMA_channel_id_t channel_id);

MyLIB_err_t MyDMA_channel_configure(
	MyDMA_channel_handle_t *handle,
	MyDMA_channel_config_t configuration,
	void_callback_t tc_callback,
	void_callback_t err_callback
);

MyLIB_err_t MyDMA_channel_enable(MyDMA_channel_handle_t *handle);
MyLIB_err_t MyDMA_channel_disable(MyDMA_channel_handle_t *handle);

MyLIB_err_t MyDMA_configure_lli(MyDMA_lli_t *lli, MyDMA_lli_config_t config);