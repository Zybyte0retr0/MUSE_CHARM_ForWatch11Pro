#ifndef CEZ_CRASH_H
#define CEZ_CRASH_H
#include "../core/charm.h"
typedef enum { RESET_MENU=1, RESET_WATCHDOG, RESET_FAULT } reset_reason;
typedef struct { uint32_t code; uint8_t state, command, reason, version; uint32_t crc; } crash_log;
void crash_record(const charm *,uint8_t,reset_reason,uint32_t);
/* Endpoint local exclusivo da tela Sobre após toque prolongado. */
int crash_diagnostic(const charm *,uint32_t now,crash_log *);
#endif
