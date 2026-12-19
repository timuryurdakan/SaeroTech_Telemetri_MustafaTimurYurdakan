// anapencere.h - SaeroTech yer istasyonu (Paket 4)
#pragma once
#include <QMainWindow>
#include <QSerialPort>
#include <QTimer>
#include <QFile>
#include <QtCharts>

class QComboBox; class QPushButton; class QLabel;

class AnaPencere : public QMainWindow {
    Q_OBJECT
public:
    explicit AnaPencere(QWidget *ust = nullptr);
    // "$SAERO,...*CS" satirini dogrular; gecerliyse alanlari doldurur.
    void dosyayiIsle(const QString &yol);   // tum dosyayi aninda isler (grafik.png icin)
    static bool paketiCoz(const QString &satir, double &t, double &irtifa,
                          double &ivme, QString &durum);
private slots:
    void baglanTikla();
    void testModuTikla();
    void seriOku();
    void testSatiriOku();
    void grafikKaydet();
private:
    void satirIsle(const QString &satir);
    void durumGoster(const QString &durum);
    void sifirla();

    QComboBox *portKutusu; QPushButton *baglanBtn, *testBtn;
    QLabel *durumEtiket, *bozukEtiket, *iyiEtiket, *irtifaEtiket, *apogeeEtiket;
    QSerialPort seri; QByteArray seriTampon;
    QTimer testZamanlayici; QFile testDosyasi;
    QLineSeries *irtifaSerisi; QScatterSeries *apogeeSerisi;
    QValueAxis *xEkseni, *yEkseni;
    int bozukSayisi = 0, iyiSayisi = 0;
    double maksIrtifa = 0;
    bool apogeeIsaretli = false;
};
