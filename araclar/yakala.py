#!/usr/bin/env python3
"""Karttan $SAERO paketlerini yakalayip telemetri.txt'ye yazar.

USB-TTL donusturucu olmadigi icin paketler ST-Link uzerinden okunur:
OpenOCD kartin RAM'indeki tlm_kayit halka tamponunu (8 satir) islemciyi
durdurmadan 20 ms'de bir okur. Kart 10 Hz paket urettigi icin hic paket
kacmaz. Paketler ayrica USART2'den (PA2, 115200) de gonderilmektedir.
Kullanim: python3 yakala.py [paket_sayisi]   (varsayilan 150)
"""
import os, socket, subprocess, sys, time

BURASI = os.path.dirname(os.path.abspath(__file__))
PROJE = os.path.dirname(BURASI)
ELF = os.path.join(PROJE, 'Debug', 'SaeroTech_Telemetri_MustafaTimurYurdakan.elf')
CIKTI = os.path.join(PROJE, 'telemetri.txt')
ST = '/opt/st/stm32cubeide_1.18.1/plugins/'
NM = ST + 'com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.13.3.rel1.linux64_1.0.0.202410170706/tools/bin/arm-none-eabi-nm'
OPENOCD = ST + 'com.st.stm32cube.ide.mcu.externaltools.openocd.linux64_2.4.100.202501161620/tools/bin/openocd'
SCRIPTS = ST + 'com.st.stm32cube.ide.mcu.debug.openocd_2.3.100.202501240831/resources/openocd/st_scripts'
KAYIT_SAY, SATIR_MAX = 8, 48


def sembol(ad):
    for satir in subprocess.run([NM, ELF], capture_output=True, text=True, check=True).stdout.splitlines():
        p = satir.split()
        if len(p) == 3 and p[2] == ad:
            return int(p[0], 16)
    raise RuntimeError(ad + ' bulunamadi')


def komut(s, metin):
    s.sendall(metin.encode() + b'\x1a')
    tampon = b''
    while not tampon.endswith(b'\x1a'):
        parca = s.recv(65536)
        if not parca:
            raise ConnectionError('OpenOCD koptu')
        tampon += parca
    return tampon[:-1].decode()


def main():
    hedef = int(sys.argv[1]) if len(sys.argv) > 1 else 150
    kayit, sayac = sembol('tlm_kayit'), sembol('tlm_sayac')
    ocd = subprocess.Popen([OPENOCD, '-s', SCRIPTS, '-f', 'interface/stlink-dap.cfg',
                            '-c', 'transport select dapdirect_swd', '-f', 'target/stm32f1x.cfg',
                            '-c', 'tcl_port 6666', '-c', 'gdb_port disabled',
                            '-c', 'telnet_port disabled', '-c', 'init'],
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        for _ in range(30):
            try:
                s = socket.create_connection(('127.0.0.1', 6666), timeout=2)
                break
            except OSError:
                time.sleep(0.3)
        else:
            raise RuntimeError('OpenOCD baglanamadi')
        komut(s, 'reset run')          # ucusu bastan baslat
        time.sleep(0.3)
        okunan, satirlar = 0, []
        while len(satirlar) < hedef:
            n = int(komut(s, f'read_memory {sayac:#x} 32 1').split()[0], 16)
            if n - okunan > KAYIT_SAY:
                print(f'UYARI: {n - okunan - KAYIT_SAY} paket kacti')
                okunan = n - KAYIT_SAY
            if n > okunan:
                ham = bytes(int(x, 16) for x in komut(s, f'read_memory {kayit:#x} 8 {KAYIT_SAY * SATIR_MAX}').split())
                for i in range(okunan, n):
                    yuva = ham[(i % KAYIT_SAY) * SATIR_MAX:(i % KAYIT_SAY + 1) * SATIR_MAX]
                    satir = yuva.split(b'\0')[0].decode(errors='replace').strip()
                    satirlar.append(satir)
                    print(satir)
                okunan = n
            time.sleep(0.02)
        with open(CIKTI, 'w') as f:
            f.write('\n'.join(satirlar[:hedef]) + '\n')
        print(f'{hedef} paket -> {CIKTI}')
    finally:
        ocd.terminate()


if __name__ == '__main__':
    main()
