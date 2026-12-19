// main.cpp - SaeroTech yer istasyonu
// Kullanim: ./saero_yer_istasyonu            (normal)
//           ./saero_yer_istasyonu --test     (CS dogrulama birim testi)
//           ./saero_yer_istasyonu --png telemetri.txt grafik.png
#include "anapencere.h"
#include <QApplication>

static int birimTesti()
{
    double t, h, a; QString d;
    bool iyi = AnaPencere::paketiCoz("$SAERO,7700,136.3,0.02,APOGEE*66", t, h, a, d);
    bool bozuk = AnaPencere::paketiCoz("$SAERO,7700,186.3,0.02,APOGEE*66", t, h, a, d);
    printf("gecerli paket: %s, bozuk paket reddi: %s\n", iyi ? "OK" : "HATA", !bozuk ? "OK" : "HATA");
    return (iyi && !bozuk) ? 0 : 1;
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    if (argc > 1 && QString(argv[1]) == "--test") return birimTesti();
    AnaPencere w; w.show();
    if (argc > 3 && QString(argv[1]) == "--png") {
        w.dosyayiIsle(argv[2]);
        app.processEvents();
        return w.grab().save(argv[3]) ? 0 : 1;
    }
    return app.exec();
}
