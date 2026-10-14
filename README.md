# ESP32 PPPoE Router (WT32-ETH01)

Полнофункциональный NAT-роутер на базе ESP32 + LAN8720A (WT32-ETH01) с проводным аплинком.

## Возможности

- PPPoE uplink (PAP/CHAP/auto) с поддержкой VLAN
- DHCP uplink для обычного Ethernet
- WiFi точка доступа для клиентов
- Файрвол с ACL-списками и счётчиками срабатываний
- DHCP-сервер с резервированием IP и блокировкой устройств
- Проброс портов (TCP/UDP)
- WireGuard VPN клиент (route-all / split tunnel, kill switch)
- Динамический DNS (NoIP, DuckDNS, Selfhost.de, Dynu, Namecheap)
- Веб-интерфейс с OTA-обновлением
- Резервное копирование конфигурации (JSON или зашифрованный)
- PCAP-захват пакетов (опционально)
- Удалённая консоль по TCP
- Syslog-форвардинг

## Аппаратное обеспечение

| Параметр | Значение |
|----------|----------|
| MCU | ESP32 (240 МГц, 2 ядра) |
| Flash | 4 МБ |
| Ethernet PHY | LAN8720A (RMII) |
| WiFi | 802.11 b/g/n 2.4 ГГц |
| MDC GPIO | 23 |
| MDIO GPIO | 18 |
| PHY address | 1 |
| PHY power GPIO | 16 |

## Сборка

Требуется ESP-IDF v5.5 или новее.

```bash
idf.py set-target esp32
idf.py menuconfig   # опционально
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
