# SaeroTech Paket 4: Telemetri Paketi ve Qt Yer İstasyonu

**Mustafa Timur Yurdakan**

Kart: STM32F103C6T6 (Blue Pill), FreeRTOS. Paket 3 projesinin devamıdır.

## Paket biçimi
```
$SAERO,zaman_ms,irtifa_m,ivme_g,DURUM*CS
```
`CS`, `$` ile `*` arasındaki karakterlerin XOR'udur ve 2 haneli hex olarak yazılır. Örnek: `$SAERO,7800,130.1,-0.04,APOGEE*46`

## Dosyalar
| Dosya | Açıklama |
|---|---|
| `Core/Inc/telemetry.h`, `Core/Src/telemetry.c` | Paketleme, XOR kontrol değeri, PC'nin okuduğu halka tampon |
| `Core/Src/freertos.c` | Sensör görevi (10 Hz): irtifa (Paket 1) ve FSM (Paket 2). Telemetri görevi (10 Hz): paketi USART2'ye (PA2, 115200) gönderir |
| `Core/Src/main.c` | Çevre birimleri ve RTOS başlatma |
| `araclar/yakala.py` | Kartı sıfırlar, paketleri ST-Link üzerinden yakalar ve `telemetri.txt`'ye yazar |
| `telemetri.txt` | Karttan yakalanan 150 paket |
| `qt_arayuz/` | Qt6 C++ yer istasyonu |
| `grafik.png` | Arayüzün ekran görüntüsü |

## Qt arayüzü
- Port seçme kutusu ve **Bağlan** butonu (115200 baud)
- Kontrol değeri tutmayan satırları sayıp atar
- Canlı zaman-irtifa grafiği çizer
- FSM durumunu ve bozuk paket sayısını gösterir
- **Test modu:** kart yoksa `telemetri.txt`'den 100 ms'de bir satır okur
- **Bonus:** FSM durumuna göre renk değiştiren gösterge ve apogee işareti

```bash
sudo apt install qt6-base-dev qt6-serialport-dev qt6-charts-dev
cmake -S qt_arayuz -B qt_arayuz/build && cmake --build qt_arayuz/build
./qt_arayuz/build/saero_yer_istasyonu            # arayüz
./qt_arayuz/build/saero_yer_istasyonu --test     # CS birim testi
```

## Not: USB-TTL olmadan yakalama
Paketler USART2'den de çıkıyor, ancak elimde USB-TTL dönüştürücü yok. Bu yüzden `yakala.py` aynı paketleri karttaki `tlm_kayit` tamponundan ST-Link (OpenOCD) üzerinden, işlemciyi durdurmadan okur. Dönüştürücü takıldığında Qt arayüzü seri porttan doğrudan bağlanır.
