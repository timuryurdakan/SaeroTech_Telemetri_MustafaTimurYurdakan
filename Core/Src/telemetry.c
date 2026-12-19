/* telemetry.c - $SAERO paketini olusturur, XOR kontrol degeri ekler. */
#include "telemetry.h"
#include <stdio.h>

volatile char     tlm_kayit[TLM_KAYIT_SAY][TLM_SATIR_MAX];
volatile uint32_t tlm_sayac = 0;

uint8_t telemetri_cs(const char *govde, size_t uzunluk)
{
    uint8_t cs = 0;
    for (size_t i = 0; i < uzunluk; i++) {
        cs ^= (uint8_t)govde[i];
    }
    return cs;
}

/* Float printf flash'i sisirmesin diye sayilar tamsayi olarak basilir. */
static int32_t yuvarla(float x, float carpan)
{
    float y = x * carpan;
    return (int32_t)(y + (y >= 0.0f ? 0.5f : -0.5f));
}

int telemetri_paketle(char *tampon, size_t boyut, uint32_t zaman_ms,
                      float irtifa_m, float ivme_g, durum_t durum)
{
    int32_t dm = yuvarla(irtifa_m, 10.0f);    /* 0.1 m */
    int32_t cg = yuvarla(ivme_g, 100.0f);     /* 0.01 g */
    int32_t adm = dm < 0 ? -dm : dm;
    int32_t acg = cg < 0 ? -cg : cg;

    /* Once govde: SAERO,... ('$' ve '*' haric) */
    int n = snprintf(tampon + 1, boyut - 1, "SAERO,%lu,%s%ld.%ld,%s%ld.%02ld,%s",
                     (unsigned long)zaman_ms,
                     dm < 0 ? "-" : "", (long)(adm / 10), (long)(adm % 10),
                     cg < 0 ? "-" : "", (long)(acg / 100), (long)(acg % 100),
                     fsm_durum_adi(durum));
    if (n < 0 || (size_t)n + 7 > boyut) return -1;
    tampon[0] = '$';
    uint8_t cs = telemetri_cs(tampon + 1, (size_t)n);
    snprintf(tampon + 1 + n, boyut - 1 - (size_t)n, "*%02X\r\n", cs);
    return n + 6;
}

void telemetri_kaydet(const char *paket)
{
    uint32_t yuva = tlm_sayac % TLM_KAYIT_SAY;
    size_t i = 0;
    for (; i < TLM_SATIR_MAX - 1 && paket[i]; i++) tlm_kayit[yuva][i] = paket[i];
    tlm_kayit[yuva][i] = '\0';
    tlm_sayac++;   /* sayac en son artar: PC yarim satir okumaz */
}
