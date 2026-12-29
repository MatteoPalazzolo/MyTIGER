#include "MyDMA.h"

/* DMA Configuration Register (DMACConfig) */
#define DMA_CONFIGURATION_ENABLE_READ(reg) \
    (((reg) & (0x1UL << 0)) >> 0)
#define DMA_CONFIGURATION_ENABLE_WRITE(reg, value) \
    (((reg) & ~(0x1UL << 0)) | (((value) & 0x1UL) << 0))

#define DMA_CONFIGURATION_ENDIANNESS_READ(reg) \
    (((reg) & (0x1UL << 1)) >> 1)
#define DMA_CONFIGURATION_ENDIANNESS_WRITE(reg, value) \
    (((reg) & ~(0x1UL << 1)) | (((value) & 0x1UL) << 1))


/* Channel Control Register (DMACCControl) */

/* Bit 11:0: TransferSize (0..4095) */
#define DMA_CHANNEL_CONTROL_TRANSFER_SIZE_READ(reg) \
    (((reg) & (0xFFFUL << 0)) >> 0)
#define DMA_CHANNEL_CONTROL_TRANSFER_SIZE_WRITE(reg, value) \
    (((reg) & ~(0xFFFUL << 0)) | (((value) & 0xFFFUL) << 0))

/* Bit 14:12: SBSize - Source Burst Size */
#define DMA_CHANNEL_CONTROL_SB_SIZE_READ(reg) \
    (((reg) & (0x7UL << 12)) >> 12)
#define DMA_CHANNEL_CONTROL_SB_SIZE_WRITE(reg, value) \
    (((reg) & ~(0x7UL << 12)) | (((value) & 0x7UL) << 12))

/* Bit 17:15: DBSize - Destination Burst Size */
#define DMA_CHANNEL_CONTROL_DB_SIZE_READ(reg) \
    (((reg) & (0x7UL << 15)) >> 15)
#define DMA_CHANNEL_CONTROL_DB_SIZE_WRITE(reg, value) \
    (((reg) & ~(0x7UL << 15)) | (((value) & 0x7UL) << 15))

/* Bit 20:18: SWidth - Source Transfer Width */
#define DMA_CHANNEL_CONTROL_S_WIDTH_READ(reg) \
    (((reg) & (0x7UL << 18)) >> 18)
#define DMA_CHANNEL_CONTROL_S_WIDTH_WRITE(reg, value) \
    (((reg) & ~(0x7UL << 18)) | (((value) & 0x7UL) << 18))

/* Bit 23:21: DWidth - Destination Transfer Width */
#define DMA_CHANNEL_CONTROL_D_WIDTH_READ(reg) \
    (((reg) & (0x7UL << 21)) >> 21)
#define DMA_CHANNEL_CONTROL_D_WIDTH_WRITE(reg, value) \
    (((reg) & ~(0x7UL << 21)) | (((value) & 0x7UL) << 21))

/* Bit 26: SI - Source Increment */
#define DMA_CHANNEL_CONTROL_SRC_INC_READ(reg) \
    (((reg) & (0x1UL << 26)) >> 26)
#define DMA_CHANNEL_CONTROL_SRC_INC_WRITE(reg, value) \
    (((reg) & ~(0x1UL << 26)) | (((value) & 0x1UL) << 26))

/* Bit 27: DI - Destination Increment */
#define DMA_CHANNEL_CONTROL_DEST_INC_READ(reg) \
    (((reg) & (0x1UL << 27)) >> 27)
#define DMA_CHANNEL_CONTROL_DEST_INC_WRITE(reg, value) \
    (((reg) & ~(0x1UL << 27)) | (((value) & 0x1UL) << 27))

/* Bit 31: I - Terminal Count Interrupt Enable */
#define DMA_CHANNEL_CONTROL_TC_INT_EN_READ(reg) \
    (((reg) & (0x1UL << 31)) >> 31)
#define DMA_CHANNEL_CONTROL_TC_INT_EN_WRITE(reg, value) \
    (((reg) & ~(0x1UL << 31)) | (((value) & 0x1UL) << 31))


/* Channel Config Register (DMACCConfig) */

/* Bit 0: E - Channel Enable (0 = disabilitato, 1 = abilitato) */
#define DMA_CHANNEL_CONFIG_ENABLE_READ(reg) \
    (((reg) & (0x1UL << 0)) >> 0)
#define DMA_CHANNEL_CONFIG_ENABLE_WRITE(reg, value) \
    (((reg) & ~(0x1UL << 0)) | (((value) & 0x1UL) << 0))

/* Bit 5:1: SrcPeripheral - Request ID sorgente (0..15; bit 5:1 a 5 bit) */
#define DMA_CHANNEL_CONFIG_SRC_PERIPHERAL_READ(reg) \
    (((reg) & (0x1FUL << 1)) >> 1)
#define DMA_CHANNEL_CONFIG_SRC_PERIPHERAL_WRITE(reg, value) \
    (((reg) & ~(0x1FUL << 1)) | (((value) & 0x1FUL) << 1))

/* Bit 10:6: DestPeripheral - Request ID destinazione (es. 7 = DAC) */
#define DMA_CHANNEL_CONFIG_DEST_PERIPHERAL_READ(reg) \
    (((reg) & (0x1FUL << 6)) >> 6)
#define DMA_CHANNEL_CONFIG_DEST_PERIPHERAL_WRITE(reg, value) \
    (((reg) & ~(0x1FUL << 6)) | (((value) & 0x1FUL) << 6))

/* Bit 13:11: TransferType (0 = M2M, 1 = M2P, 2 = P2M, 3 = P2P; 4..7 riservati) */
#define DMA_CHANNEL_CONFIG_TRANSFER_TYPE_READ(reg) \
    (((reg) & (0x7UL << 11)) >> 11)
#define DMA_CHANNEL_CONFIG_TRANSFER_TYPE_WRITE(reg, value) \
    (((reg) & ~(0x7UL << 11)) | (((value) & 0x7UL) << 11))

/* Bit 14: IE - Interrupt Error Mask (0 = mascherato, 1 = abilitato) */
#define DMA_CHANNEL_CONFIG_IE_READ(reg) \
    (((reg) & (0x1UL << 14)) >> 14)
#define DMA_CHANNEL_CONFIG_IE_WRITE(reg, value) \
    (((reg) & ~(0x1UL << 14)) | (((value) & 0x1UL) << 14))

/* Bit 15: ITC - Terminal Count Interrupt Mask (0 = mascherato, 1 = abilitato) */
#define DMA_CHANNEL_CONFIG_ITC_READ(reg) \
    (((reg) & (0x1UL << 15)) >> 15)
#define DMA_CHANNEL_CONFIG_ITC_WRITE(reg, value) \
    (((reg) & ~(0x1UL << 15)) | (((value) & 0x1UL) << 15))

/* Bit 16: L - Lock (0 = normale, 1 = trasferimenti bloccati/locked) */
#define DMA_CHANNEL_CONFIG_LOCK_READ(reg) \
    (((reg) & (0x1UL << 16)) >> 16)
#define DMA_CHANNEL_CONFIG_LOCK_WRITE(reg, value) \
    (((reg) & ~(0x1UL << 16)) | (((value) & 0x1UL) << 16))

/* Bit 17: A - Active (sola lettura: 0 = FIFO vuota, 1 = dati presenti in FIFO) */
#define DMA_CHANNEL_CONFIG_ACTIVE_READ(reg) \
    (((reg) & (0x1UL << 17)) >> 17)

/* Bit 18: H - Halt (0 = accetta richieste, 1 = ignora nuove richieste sorgente) */
#define DMA_CHANNEL_CONFIG_HALT_READ(reg) \
    (((reg) & (0x1UL << 18)) >> 18)
#define DMA_CHANNEL_CONFIG_HALT_WRITE(reg, value) \
    (((reg) & ~(0x1UL << 18)) | (((value) & 0x1UL) << 18))

/* Bit 31:19: Riservati */

/* Interrupt Status / Clear Registers (bits 7:0) */
#define DMA_INT_STATUS_CH_READ(reg, ch) \
    (((reg) & (0x1UL << (uint32_t)(ch))) >> (uint32_t)(ch))
#define DMA_INT_CLEAR_CH_WRITE(ch) \
    (0x1UL << (uint32_t)(ch))

#define DMA_MAX_TRANSFER_SIZE  4095U


struct dma_ctx {
    bool initialized;
};

struct dma_channel_ctx {
    MyDMA_channel_id_t     id;
    LPC_GPDMACH_TypeDef   *channel_hardware_struct;
    MyDMA_channel_config_t channel_configuration;
	
	void_callback_t tc_callback;
	void_callback_t err_callback;
};


static struct dma_ctx dma = {
    .initialized = false
};

static struct dma_channel_ctx dma_channels[MYDMA_CHANNEL_NUM] = {
    [MYDMA_CHANNEL_0] = {
        .id = MYDMA_CHANNEL_0,
        .channel_hardware_struct = LPC_GPDMACH0,
        .channel_configuration = {0}
    },
    [MYDMA_CHANNEL_1] = {
        .id = MYDMA_CHANNEL_1,
        .channel_hardware_struct = LPC_GPDMACH1,
        .channel_configuration = {0}
    },
    [MYDMA_CHANNEL_2] = {
        .id = MYDMA_CHANNEL_2,
        .channel_hardware_struct = LPC_GPDMACH2,
        .channel_configuration = {0}
    },
    [MYDMA_CHANNEL_3] = {
        .id = MYDMA_CHANNEL_3,
        .channel_hardware_struct = LPC_GPDMACH3,
        .channel_configuration = {0}
    },
    [MYDMA_CHANNEL_4] = {
        .id = MYDMA_CHANNEL_4,
        .channel_hardware_struct = LPC_GPDMACH4,
        .channel_configuration = {0}
    },
    [MYDMA_CHANNEL_5] = {
        .id = MYDMA_CHANNEL_5,
        .channel_hardware_struct = LPC_GPDMACH5,
        .channel_configuration = {0}
    },
    [MYDMA_CHANNEL_6] = {
        .id = MYDMA_CHANNEL_6,
        .channel_hardware_struct = LPC_GPDMACH6,
        .channel_configuration = {0}
    },
    [MYDMA_CHANNEL_7] = {
        .id = MYDMA_CHANNEL_7,
        .channel_hardware_struct = LPC_GPDMACH7,
        .channel_configuration = {0}
    }
};


MyDMA_handle_t *MyDMA_get_handle(void) {
    if (!dma.initialized) {
        uint32_t dmac_cfg = 0UL;

        /* Alimentazione */
        LPC_SC->PCONP |= (1UL << 29);

        /* Azzera eventuali interrupt pendenti sugli 8 canali */
        LPC_GPDMA->DMACIntTCClear = 0xFFUL;
        LPC_GPDMA->DMACIntErrClr  = 0xFFUL;

        /* Configurazione GPDMA */
        dmac_cfg = DMA_CONFIGURATION_ENDIANNESS_WRITE(dmac_cfg, 0UL);
        dmac_cfg = DMA_CONFIGURATION_ENABLE_WRITE(dmac_cfg, 1UL);
        LPC_GPDMA->DMACConfig = dmac_cfg;

        /* Abilitazione degli interrupt */
        NVIC_ClearPendingIRQ(DMA_IRQn);
        NVIC_EnableIRQ(DMA_IRQn);

        dma.initialized = true;
    }

    return &dma;
}

MyDMA_channel_handle_t *MyDMA_get_channel_handle(MyDMA_handle_t *handle, MyDMA_channel_id_t channel_id) {
    if ((handle == NULL) || (!handle->initialized)) {
        return NULL;
    }
    if ((uint32_t)channel_id >= (uint32_t)MYDMA_CHANNEL_NUM) {
        return NULL;
    }

    return &dma_channels[channel_id];
}

MyLIB_err_t MyDMA_channel_configure(
	MyDMA_channel_handle_t *handle,
	MyDMA_channel_config_t configuration,
	void_callback_t tc_callback,
	void_callback_t err_callback
) {
    LPC_GPDMACH_TypeDef *ch;
    uint32_t ch_mask;
    uint32_t src_req  = 0UL;
    uint32_t dest_req = 0UL;
    uint32_t ctrl_reg = 0UL;
    uint32_t cfg_reg  = 0UL;

    if (!dma.initialized) {
        return MYLIB_ERR_NOT_INITIALIZED;
    }
    if ((handle == NULL) || (handle->channel_hardware_struct == NULL)) {
        return MYLIB_ERR_NULL_PTR;
    }
    if ((uint32_t)handle->id >= (uint32_t)MYDMA_CHANNEL_NUM) {
        return MYLIB_ERR_INVALID_ARG;
    }

    if ((configuration.src_addr == 0UL) || (configuration.dest_addr == 0UL)) {
        return MYLIB_ERR_NULL_PTR;
    }
    if ((configuration.transfer_size == 0U) || (configuration.transfer_size > DMA_MAX_TRANSFER_SIZE)) {
        return MYLIB_ERR_INVALID_ARG;
    }
    if (((uint32_t)configuration.src_burst_size > (uint32_t)MYDMA_BURST_SIZE_256) ||
        ((uint32_t)configuration.dest_burst_size > (uint32_t)MYDMA_BURST_SIZE_256)) {
        return MYLIB_ERR_INVALID_ARG;
    }
    if (((uint32_t)configuration.src_transfer_width > (uint32_t)MYDMA_TRANSFER_WIDTH_WORD) ||
        ((uint32_t)configuration.dest_transfer_width > (uint32_t)MYDMA_TRANSFER_WIDTH_WORD)) {
        return MYLIB_ERR_INVALID_ARG;
    }
    if ((uint32_t)configuration.transfer_type > (uint32_t)MYDMA_PERIPHERAL_TO_PERIPHERAL) {
        return MYLIB_ERR_INVALID_ARG;
    }

    /* Validazione e selezione Request ID solo per i lati periferica coinvolti */
    if ((configuration.transfer_type == MYDMA_PERIPHERAL_TO_MEMORY) ||
        (configuration.transfer_type == MYDMA_PERIPHERAL_TO_PERIPHERAL)) {
        if ((uint32_t)configuration.src_request_peripheral >= (uint32_t)MYDMA_CHANNEL_REQUEST_NUM) {
            return MYLIB_ERR_INVALID_ARG;
        }
        src_req = (uint32_t)configuration.src_request_peripheral;
    }
    if ((configuration.transfer_type == MYDMA_MEMORY_TO_PERIPHERAL) ||
        (configuration.transfer_type == MYDMA_PERIPHERAL_TO_PERIPHERAL)) {
        if ((uint32_t)configuration.dest_request_peripheral >= (uint32_t)MYDMA_CHANNEL_REQUEST_NUM) {
            return MYLIB_ERR_INVALID_ARG;
        }
        dest_req = (uint32_t)configuration.dest_request_peripheral;
    }

    ch = handle->channel_hardware_struct;

    /* Evita di riconfigurare un canale abilitato o ancora in svuotamento FIFO
       (MYLIB_ERR_BUSY non presente in MyCOMMON.h) */
    if ((DMA_CHANNEL_CONFIG_ENABLE_READ(ch->DMACCConfig) != 0UL) ||
        (DMA_CHANNEL_CONFIG_ACTIVE_READ(ch->DMACCConfig) != 0UL)) {
        return MYLIB_ERR_INVALID_ARG;
    }

    /* Azzera configurazione hardware e flag residui del solo canale interessato */
    ch_mask = (1UL << (uint32_t)handle->id);
    ch->DMACCConfig           = 0UL;
    LPC_GPDMA->DMACIntTCClear = ch_mask;
    LPC_GPDMA->DMACIntErrClr  = ch_mask;

    /* Salva la copia della configurazione nello stato del canale */
    handle->channel_configuration = configuration;

    /* Scrittura indirizzi sorgente, destinazione e LLI */
    ch->DMACCSrcAddr  = configuration.src_addr;
    ch->DMACCDestAddr = configuration.dest_addr;
    ch->DMACCLLI      = (uint32_t)(configuration.lli_addr);

    /* Costruzione e scrittura di DMACCControl */
    ctrl_reg = DMA_CHANNEL_CONTROL_TRANSFER_SIZE_WRITE(ctrl_reg, (uint32_t)configuration.transfer_size);
    ctrl_reg = DMA_CHANNEL_CONTROL_SB_SIZE_WRITE(ctrl_reg, (uint32_t)configuration.src_burst_size);
    ctrl_reg = DMA_CHANNEL_CONTROL_DB_SIZE_WRITE(ctrl_reg, (uint32_t)configuration.dest_burst_size);
    ctrl_reg = DMA_CHANNEL_CONTROL_S_WIDTH_WRITE(ctrl_reg, (uint32_t)configuration.src_transfer_width);
    ctrl_reg = DMA_CHANNEL_CONTROL_D_WIDTH_WRITE(ctrl_reg, (uint32_t)configuration.dest_transfer_width);
    ctrl_reg = DMA_CHANNEL_CONTROL_SRC_INC_WRITE(ctrl_reg, configuration.src_increment ? 1UL : 0UL);
    ctrl_reg = DMA_CHANNEL_CONTROL_DEST_INC_WRITE(ctrl_reg, configuration.dest_increment ? 1UL : 0UL);
    ctrl_reg = DMA_CHANNEL_CONTROL_TC_INT_EN_WRITE(ctrl_reg, configuration.enable_count_interrupt ? 1UL : 0UL);
    ch->DMACCControl = ctrl_reg;

    /* Costruzione e scrittura di DMACCConfig (E resta 0 fino all'abilitazione esplicita) */
    cfg_reg = DMA_CHANNEL_CONFIG_SRC_PERIPHERAL_WRITE(cfg_reg, src_req);
    cfg_reg = DMA_CHANNEL_CONFIG_DEST_PERIPHERAL_WRITE(cfg_reg, dest_req);
    cfg_reg = DMA_CHANNEL_CONFIG_TRANSFER_TYPE_WRITE(cfg_reg, (uint32_t)configuration.transfer_type);
    /* Polarita' hardware LPC1768: 0 = mascherato (disabilitato), 1 = abilitato */
    cfg_reg = DMA_CHANNEL_CONFIG_IE_WRITE(cfg_reg, configuration.mask_error_interrupt ? 0UL : 1UL);
    cfg_reg = DMA_CHANNEL_CONFIG_ITC_WRITE(cfg_reg, configuration.mask_count_interrupt ? 0UL : 1UL);
    cfg_reg = DMA_CHANNEL_CONFIG_ENABLE_WRITE(cfg_reg, 0UL);
    ch->DMACCConfig = cfg_reg;
	
	/* Setting dei callback */
	handle->tc_callback = tc_callback;
	handle->err_callback = err_callback;
	
    return MYLIB_OK;
}

MyLIB_err_t MyDMA_configure_lli(MyDMA_lli_t *lli, MyDMA_lli_config_t config) {
    uint32_t next_addr;
    uint32_t ctrl_reg = 0UL;

    if ((lli == NULL) || (config.src_addr == 0UL) || (config.dest_addr == 0UL)) {
        return MYLIB_ERR_NULL_PTR;
    }
    if ((config.transfer_size == 0U) || (config.transfer_size > DMA_MAX_TRANSFER_SIZE)) {
        return MYLIB_ERR_INVALID_ARG;
    }
    if (((uint32_t)config.src_burst_size > (uint32_t)MYDMA_BURST_SIZE_256) ||
        ((uint32_t)config.dest_burst_size > (uint32_t)MYDMA_BURST_SIZE_256)) {
        return MYLIB_ERR_INVALID_ARG;
    }
    if (((uint32_t)config.src_transfer_width > (uint32_t)MYDMA_TRANSFER_WIDTH_WORD) ||
        ((uint32_t)config.dest_transfer_width > (uint32_t)MYDMA_TRANSFER_WIDTH_WORD)) {
        return MYLIB_ERR_INVALID_ARG;
    }

    next_addr = (config.next != NULL) ? (uint32_t)config.next : 0UL;

	// Costruzione registro di controllo
    ctrl_reg = DMA_CHANNEL_CONTROL_TRANSFER_SIZE_WRITE(ctrl_reg, (uint32_t)config.transfer_size);
    ctrl_reg = DMA_CHANNEL_CONTROL_SB_SIZE_WRITE(ctrl_reg, (uint32_t)config.src_burst_size);
    ctrl_reg = DMA_CHANNEL_CONTROL_DB_SIZE_WRITE(ctrl_reg, (uint32_t)config.dest_burst_size);
    ctrl_reg = DMA_CHANNEL_CONTROL_S_WIDTH_WRITE(ctrl_reg, (uint32_t)config.src_transfer_width);
    ctrl_reg = DMA_CHANNEL_CONTROL_D_WIDTH_WRITE(ctrl_reg, (uint32_t)config.dest_transfer_width);
    ctrl_reg = DMA_CHANNEL_CONTROL_SRC_INC_WRITE(ctrl_reg, config.src_increment ? 1UL : 0UL);
    ctrl_reg = DMA_CHANNEL_CONTROL_DEST_INC_WRITE(ctrl_reg, config.dest_increment ? 1UL : 0UL);
    ctrl_reg = DMA_CHANNEL_CONTROL_TC_INT_EN_WRITE(ctrl_reg, config.enable_count_interrupt ? 1UL : 0UL);

    /* Scrittura dei 4 campi nell'ordine richiesto dall'hardware */
    lli->src_addr  = config.src_addr;
    lli->dest_addr = config.dest_addr;
    lli->next_lli  = next_addr;
    lli->control   = ctrl_reg;

    return MYLIB_OK;
}

MyLIB_err_t MyDMA_channel_enable(MyDMA_channel_handle_t *handle) {
    LPC_GPDMACH_TypeDef *ch;

    if (!dma.initialized) {
        return MYLIB_ERR_NOT_INITIALIZED;
    }
    if ((handle == NULL) || (handle->channel_hardware_struct == NULL)) {
        return MYLIB_ERR_NULL_PTR;
    }
    if ((uint32_t)handle->id >= (uint32_t)MYDMA_CHANNEL_NUM) {
        return MYLIB_ERR_INVALID_ARG;
    }

    ch = handle->channel_hardware_struct;
    if (DMA_CHANNEL_CONTROL_TRANSFER_SIZE_READ(ch->DMACCControl) == 0UL) {
        return MYLIB_ERR_NOT_INITIALIZED; /* Canale mai configurato o gia' esaurito */
    }

    ch->DMACCConfig = DMA_CHANNEL_CONFIG_ENABLE_WRITE(ch->DMACCConfig, 1UL);
    return MYLIB_OK;
}

MyLIB_err_t MyDMA_channel_disable(MyDMA_channel_handle_t *handle) {
    LPC_GPDMACH_TypeDef *ch;

    if (!dma.initialized) {
        return MYLIB_ERR_NOT_INITIALIZED;
    }
    if ((handle == NULL) || (handle->channel_hardware_struct == NULL)) {
        return MYLIB_ERR_NULL_PTR;
    }
    if ((uint32_t)handle->id >= (uint32_t)MYDMA_CHANNEL_NUM) {
        return MYLIB_ERR_INVALID_ARG;
    }

    ch = handle->channel_hardware_struct;
    ch->DMACCConfig = DMA_CHANNEL_CONFIG_ENABLE_WRITE(ch->DMACCConfig, 0UL);
    return MYLIB_OK;
}

void DMA_IRQHandler(void) {
    uint32_t int_stat;
    uint32_t tc_stat;
    uint32_t err_stat;
    uint32_t i;

    /* Masked interrupt status */
    int_stat = LPC_GPDMA->DMACIntStat;
    if (int_stat == 0UL) {
        return;
    }

    tc_stat  = LPC_GPDMA->DMACIntTCStat;
    err_stat = LPC_GPDMA->DMACIntErrStat;

    for (i = 0UL; i < (uint32_t)MYDMA_CHANNEL_NUM; i++) {
        struct dma_channel_ctx *ch = &dma_channels[i];
        uint32_t ch_id = (uint32_t)ch->id;

        if (DMA_INT_STATUS_CH_READ(int_stat, ch_id) == 0UL) {
            continue;
        }

        /* TC interrupt */
        if (DMA_INT_STATUS_CH_READ(tc_stat, ch_id) != 0UL) {
            LPC_GPDMA->DMACIntTCClear = DMA_INT_CLEAR_CH_WRITE(ch_id);
            if (ch->tc_callback != NULL) {
                ch->tc_callback();
            }
        }

        /* Error interrupt */
        if (DMA_INT_STATUS_CH_READ(err_stat, ch_id) != 0UL) {
            LPC_GPDMA->DMACIntErrClr = DMA_INT_CLEAR_CH_WRITE(ch_id);
            if (ch->err_callback != NULL) {
                ch->err_callback();
            }
        }
    }
}