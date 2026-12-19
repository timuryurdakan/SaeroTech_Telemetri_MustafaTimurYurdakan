// anapencere.cpp - port secimi, CS dogrulama, canli zaman-irtifa grafigi
#include "anapencere.h"
#include <QtWidgets>
#include <QSerialPortInfo>

static const char *TEST_DOSYASI = "telemetri.txt";

AnaPencere::AnaPencere(QWidget *ust) : QMainWindow(ust)
{
    setWindowTitle("SaeroTech Yer Istasyonu - Mustafa Timur Yurdakan");
    auto *merkez = new QWidget; auto *dikey = new QVBoxLayout(merkez);

    // Ust satir: port secimi, Baglan, test modu, PNG kaydet
    auto *ustSatir = new QHBoxLayout;
    portKutusu = new QComboBox;
    for (const auto &p : QSerialPortInfo::availablePorts()) portKutusu->addItem(p.portName());
    baglanBtn = new QPushButton("Bağlan");
    testBtn = new QPushButton("Test modu (telemetri.txt)");
    auto *pngBtn = new QPushButton("grafik.png kaydet");
    ustSatir->addWidget(new QLabel("Port:")); ustSatir->addWidget(portKutusu, 1);
    ustSatir->addWidget(baglanBtn); ustSatir->addWidget(testBtn); ustSatir->addWidget(pngBtn);
    dikey->addLayout(ustSatir);

    // Bilgi satiri: FSM durumu (renkli), irtifa, apogee, paket sayaclari
    auto *bilgi = new QHBoxLayout;
    durumEtiket = new QLabel("—"); durumEtiket->setAlignment(Qt::AlignCenter);
    durumEtiket->setMinimumWidth(160);
    irtifaEtiket = new QLabel("İrtifa: — m"); apogeeEtiket = new QLabel("Apogee: —");
    iyiEtiket = new QLabel("Geçerli: 0"); bozukEtiket = new QLabel("Bozuk: 0");
    for (QLabel *e : {durumEtiket, irtifaEtiket, apogeeEtiket, iyiEtiket, bozukEtiket}) {
        e->setStyleSheet(e->styleSheet() + "font-size:16px; padding:6px;");
        bilgi->addWidget(e);
    }
    dikey->addLayout(bilgi);
    durumGoster("—");

    // Grafik
    irtifaSerisi = new QLineSeries; irtifaSerisi->setName("İrtifa (m)");
    apogeeSerisi = new QScatterSeries; apogeeSerisi->setName("Apogee");
    apogeeSerisi->setColor(Qt::red); apogeeSerisi->setMarkerSize(12);
    auto *grafik = new QChart; grafik->addSeries(irtifaSerisi); grafik->addSeries(apogeeSerisi);
    grafik->setTitle("Zaman - İrtifa");
    xEkseni = new QValueAxis; xEkseni->setTitleText("Zaman (s)"); xEkseni->setRange(0, 15);
    yEkseni = new QValueAxis; yEkseni->setTitleText("İrtifa (m)"); yEkseni->setRange(0, 10);
    grafik->addAxis(xEkseni, Qt::AlignBottom); grafik->addAxis(yEkseni, Qt::AlignLeft);
    for (auto *s : {(QXYSeries *)irtifaSerisi, (QXYSeries *)apogeeSerisi}) {
        s->attachAxis(xEkseni); s->attachAxis(yEkseni);
    }
    auto *gorunum = new QChartView(grafik); gorunum->setRenderHint(QPainter::Antialiasing);
    dikey->addWidget(gorunum, 1);
    setCentralWidget(merkez); resize(1000, 650);

    connect(baglanBtn, &QPushButton::clicked, this, &AnaPencere::baglanTikla);
    connect(testBtn, &QPushButton::clicked, this, &AnaPencere::testModuTikla);
    connect(pngBtn, &QPushButton::clicked, this, &AnaPencere::grafikKaydet);
    connect(&seri, &QSerialPort::readyRead, this, &AnaPencere::seriOku);
    connect(&testZamanlayici, &QTimer::timeout, this, &AnaPencere::testSatiriOku);
}

bool AnaPencere::paketiCoz(const QString &satir, double &t, double &irtifa,
                           double &ivme, QString &durum)
{
    QString s = satir.trimmed();
    int yildiz = s.lastIndexOf('*');
    if (!s.startsWith("$SAERO,") || yildiz < 0 || yildiz + 3 != s.size()) return false;
    QByteArray govde = s.mid(1, yildiz - 1).toLatin1();
    quint8 cs = 0;
    for (char c : govde) cs ^= quint8(c);
    bool ok = false;
    if (s.mid(yildiz + 1, 2).toUInt(&ok, 16) != cs || !ok) return false;  // CS tutmadi
    QStringList a = QString::fromLatin1(govde).split(',');
    if (a.size() != 5) return false;
    bool o1, o2, o3;
    t = a[1].toDouble(&o1) / 1000.0; irtifa = a[2].toDouble(&o2); ivme = a[3].toDouble(&o3);
    durum = a[4];
    return o1 && o2 && o3;
}

void AnaPencere::sifirla()
{
    irtifaSerisi->clear(); apogeeSerisi->clear();
    bozukSayisi = iyiSayisi = 0; maksIrtifa = 0; apogeeIsaretli = false;
    xEkseni->setRange(0, 15); yEkseni->setRange(0, 10);
    bozukEtiket->setText("Bozuk: 0"); iyiEtiket->setText("Geçerli: 0");
    apogeeEtiket->setText("Apogee: —");
}

void AnaPencere::satirIsle(const QString &satir)
{
    if (satir.trimmed().isEmpty()) return;
    double t, h, a; QString d;
    if (!paketiCoz(satir, t, h, a, d)) {          // bozuk paketi say ve at
        bozukEtiket->setText(QString("Bozuk: %1").arg(++bozukSayisi));
        return;
    }
    iyiEtiket->setText(QString("Geçerli: %1").arg(++iyiSayisi));
    // Kart acilinca sayac 0'dan basladigi icin geri giden zaman = yeni ucus
    if (irtifaSerisi->count() && t < irtifaSerisi->at(irtifaSerisi->count() - 1).x()) {
        int b = bozukSayisi; sifirla(); bozukSayisi = b;
    }
    irtifaSerisi->append(t, h);
    maksIrtifa = qMax(maksIrtifa, h);
    if (t > xEkseni->max()) xEkseni->setMax(t + 2);
    if (h * 1.1 > yEkseni->max()) yEkseni->setMax(h * 1.15);
    irtifaEtiket->setText(QString("İrtifa: %1 m  (maks %2)").arg(h, 0, 'f', 1).arg(maksIrtifa, 0, 'f', 1));
    if (d == "APOGEE" && !apogeeIsaretli) {        // bonus: apogee noktasi
        apogeeIsaretli = true;
        apogeeSerisi->append(t, h);
        apogeeEtiket->setText(QString("Apogee: T+%1 s, %2 m").arg(t, 0, 'f', 1).arg(h, 0, 'f', 1));
    }
    durumGoster(d);
}

void AnaPencere::durumGoster(const QString &d)
{
    // bonus: FSM durumuna gore renk degistiren gosterge
    QString renk = d == "RAMPA" ? "#7f8c8d" : d == "YUKSELME" ? "#e67e22" :
                   d == "APOGEE" ? "#e74c3c" : d == "INIS" ? "#3498db" :
                   d == "INDI" ? "#27ae60" : "#bdc3c7";
    durumEtiket->setText(d);
    durumEtiket->setStyleSheet(QString("background:%1; color:white; font-weight:bold;"
                                       "border-radius:6px; font-size:16px; padding:6px;").arg(renk));
}

void AnaPencere::baglanTikla()
{
    if (seri.isOpen()) { seri.close(); baglanBtn->setText("Bağlan"); return; }
    testZamanlayici.stop();
    seri.setPortName(portKutusu->currentText());
    seri.setBaudRate(115200);
    if (!seri.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Hata", "Port açılamadı: " + seri.errorString());
        return;
    }
    sifirla(); seriTampon.clear(); baglanBtn->setText("Kes");
}

void AnaPencere::seriOku()
{
    seriTampon += seri.readAll();
    int i;
    while ((i = seriTampon.indexOf('\n')) >= 0) {
        satirIsle(QString::fromLatin1(seriTampon.left(i)));
        seriTampon.remove(0, i + 1);
    }
}

void AnaPencere::testModuTikla()
{
    if (seri.isOpen()) { seri.close(); baglanBtn->setText("Bağlan"); }
    testDosyasi.close();
    QString yol = QFileDialog::getOpenFileName(this, "Telemetri dosyası", TEST_DOSYASI, "*.txt");
    if (yol.isEmpty()) return;
    testDosyasi.setFileName(yol);
    if (!testDosyasi.open(QIODevice::ReadOnly | QIODevice::Text)) return;
    sifirla();
    testZamanlayici.start(100);                    // kart yoksa 100 ms'de bir satir
}

void AnaPencere::testSatiriOku()
{
    if (testDosyasi.atEnd()) { testZamanlayici.stop(); return; }
    satirIsle(QString::fromLatin1(testDosyasi.readLine()));
}

void AnaPencere::grafikKaydet()
{
    QString yol = QFileDialog::getSaveFileName(this, "Kaydet", "grafik.png", "*.png");
    if (!yol.isEmpty()) grab().save(yol);
}

void AnaPencere::dosyayiIsle(const QString &yol)
{
    QFile f(yol);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return;
    sifirla();
    while (!f.atEnd()) satirIsle(QString::fromLatin1(f.readLine()));
}
