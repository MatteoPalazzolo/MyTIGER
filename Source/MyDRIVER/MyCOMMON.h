#pragma once
#include <stdint.h>
#include <stddef.h>
#include "LPC17xx.h"

#ifdef SIMULATOR
#define CLOCK_DIVIDER 32UL
#define CCLKCFG_Val (64UL-1UL)
#else
#define CLOCK_DIVIDER 4UL
#endif

#define SystemCoreClock (400000000/CLOCK_DIVIDER)

typedef void (*void_callback_t)(void);

typedef enum {
    MYLIB_OK              =  0,
    MYLIB_ERR_NULL_PTR    = -1, // Puntatore NULL passato come argomento
    MYLIB_ERR_INVALID_ARG = -2, // Flag sconosciuto, period_ticks == 0, indice fuori range
    MYLIB_ERR_FULL        = -3, // Array di callback/task esaurito
    MYLIB_ERR_NOT_FOUND   = -4,  // Elemento da rimuovere (es. in unbind) non trovato
	MYLIB_ERR_NOT_INITIALIZED = -5 // Il componente non è stato inizializzato
} MyLIB_err_t;

typedef enum {
	MYLIB_SECONDS = 1,
	MYLIB_MILLISECONDS = 1000,
	MYLIB_MICROSECONDS = 1000000
} MyLIB_timescale_t;