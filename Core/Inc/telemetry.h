/* telemetry.h - SaeroTech telemetri paketi
 * Bicim: $SAERO,zaman_ms,irtifa_m,ivme_g,DURUM*CS\r\n
 * CS: '$' ile '*' arasindaki tum karakterlerin XOR'u, 2 haneli hex. */
#ifndef TELEMETRY_H
#define TELEMETRY_H

#include <stddef.h>
#include <stdint.h>
#include "flight_fsm.h"

#define TLM_SATIR_MAX  48U   /* en uzun paket ~40 karakter */
#define TLM_KAYIT_SAY  8U    /* PC'nin okudugu halka tampon */

/* PC tarafi (OpenOCD) bu tamponu okuyarak paketleri yakalar. */
extern volatile char     tlm_kayit[TLM_KAYIT_SAY][TLM_SATIR_MAX];
extern volatile uint32_t tlm_sayac;   /* toplam uretilen paket sayisi */

uint8_t telemetri_cs(const char *govde, size_t uzunluk);
int     telemetri_paketle(char *tampon, size_t boyut, uint32_t zaman_ms,
                          float irtifa_m, float ivme_g, durum_t durum);
void    telemetri_kaydet(const char *paket);

#endif
