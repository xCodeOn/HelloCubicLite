<div align="center">

<img src="docs/preview/cube-hero.png" alt="HelloCubicLite — открытая прошивка xCodeOn, часы и погода, орбита и виджеты" width="100%">

[![Release](https://img.shields.io/github/v/release/xCodeOn/HelloCubicLite?style=for-the-badge&color=85b1ff&label=Версия)](https://github.com/xCodeOn/HelloCubicLite/releases/latest)
[![ESP8266](https://img.shields.io/badge/ESP8266-4%20MB-172235?style=for-the-badge)](https://github.com/xCodeOn/HelloCubicLite)
[![License](https://img.shields.io/badge/License-GPL--3.0-445d80?style=for-the-badge)](LICENSE)
[![CloudTips](https://img.shields.io/badge/Поддержать_проект-CloudTips-8b5cf6?style=for-the-badge)](https://pay.cloudtips.ru/p/22326183)

**Русский** · [English](README.en.md)

Современная открытая прошивка для **GeekMagic HelloCubic-Lite**: 
тёмный адаптивный интерфейс, анимированные часы, погода, медиатека GIF и собственные экраны.

[Скачать прошивку](https://github.com/xCodeOn/HelloCubicLite/releases/latest) ·
[Инструкция](docs/INSTALL-RU.md) ·
[Восстановление](docs/FLASH-RECOVERY-RU.md) ·
[Отчёт о проверках](docs/WIFI-RECOVERY-1.1.9-RU.md)

</div>

---

## Возможности

| Экран и оформление | Система и интеграции |
| --- | --- |
| Часы, календарь, мировое время, таймер, обратный отсчёт и Pomodoro | Настройка Wi-Fi, NTP, локальный веб-интерфейс |
| Тёмные темы, цвета, яркость, шрифты, анимации и прозрачные GIF | Погода Open-Meteo без обязательного платного API-ключа, поиск города |
| Конструктор экрана 4×4, собственные композиции и профили | Расписания яркости и переключения экранов |
| Фотоальбом, JPG/GIF, загрузка, удаление и автоматические переходы | Локальные интеграции, уведомления, метрики, MQTT |
| Общий C++/WebAssembly-рендерер для точного браузерного предпросмотра | Диагностика DRAM/IRAM, FPS GIF, OTA, необязательная защита токеном |

## Интерфейс

<p align="center">
  <img src="docs/preview/dashboard.png" width="100%" alt="Обзор веб-панели xCodeOn">
</p>

<table>
  <tr>
    <td width="70%"><img src="docs/preview/screen-editor.png" alt="Конструктор экрана"></td>
    <td width="30%"><img src="docs/preview/mobile.png" alt="Мобильная панель"></td>
  </tr>
  <tr>
    <td align="center">Конструктор виджетов и предпросмотр</td>
    <td align="center">Мобильная версия</td>
  </tr>
</table>

<table>
  <tr>
    <td width="50%"><img src="docs/preview/media-library.png" alt="Медиатека"></td>
    <td width="50%"><img src="docs/preview/weather-settings.png" alt="Погода"></td>
  </tr>
  <tr>
    <td align="center">Медиатека — JPG и GIF</td>
    <td align="center">Настройки погоды</td>
  </tr>
</table>

## Экраны куба

<img src="docs/preview/cube-gallery.png" alt="Девять программных предпросмотров экранов куба" width="100%">

> Изображения экрана получены из общего рендерера, скриншоты панели — из версии 1.1.8 с тестовым API. Это не фотографии физического устройства. Фактический FPS зависит от содержимого GIF и возможностей конкретного ESP8266.

## Версия 1.1.9 — Wi-Fi после отключения питания

- Последняя подтверждённая Wi-Fi сеть и пароль сохраняются отдельно от файловых настроек; при обычном перезапуске автоматически используются снова.
- Если роутер ещё не включился, куб продолжает попытки подключения и сохраняет резервную точку доступа для настройки.
- Обычные отключения питания и программный перезапуск больше не увеличивают счётчик аварийных перезапусков. Защита при реальных сбоях (watchdog/exception) сохранена.
- При ошибке подключения или записи новая сеть не заменяет последнюю сохранённую; панель подтверждает подключение только после успешного сохранения.

[Проверки 1.1.9](docs/WIFI-RECOVERY-1.1.9-RU.md). Физическое устройство не прошивалось.

## Версия 1.1.8

- Поддержка длинных GIF до 4096 кадров с проверкой формата и оптимизацией в браузере.
- Прямой вывод RGB565 по SPI без повторной конвертации; одно адресное окно для последовательных непрозрачных строк.
- Корректная обработка прозрачности, отсутствие предварительной заливки будущего кадра, оптимизированное планирование.
- Измерение FPS, длительности кадра и остановок декодера в диагностике.
- Прежние настройки и файлы при штатном firmware-only OTA сохраняются.
- 15 174 проверки медиаподсистемы и 433 кадра реальных GIF (включая первые кадры следующих циклов) точно совпали с эталонным рендером. Это программная проверка, не аппаратный замер скорости.

Подробнее: [QA 1.1.8](docs/QA-REPORT-RU.md) · [История версий](docs/history/RELEASE-HISTORY-RU.md).

## Установка и обновление

**Только для GeekMagic HelloCubic-Lite, ESP8266, Flash 4 МБ, ST7789 240×240.** Прошивка альтернативная, не официальная от GeekMagic. Не записывайте её в другую модель или аппаратную ревизию.

1. Скачайте нужные файлы из [Releases](https://github.com/xCodeOn/HelloCubicLite/releases/latest).
2. Перед первой установкой или обновлением сделайте проверенный приватный полный дамп Flash 4 МБ и убедитесь в возможности восстановления через UART 3,3 В.
3. Для уже работающей совместимой xCodeOn RC3–1.1.8 с исправной LittleFS schema 2 обновляйте **только `firmware.bin`** через панель. Не выбирайте файловый образ — это перезапишет настройки и медиа.
4. Для первичной установки по UART следуйте [подробной инструкции](docs/INSTALL-RU.md) и [руководству Flash Recovery](docs/FLASH-RECOVERY-RU.md). Не используйте `erase_flash` без необходимости и проверенного бэкапа.

| Файл в релизе | Назначение |
| --- | --- |
| `firmware.bin` | Прошивка и встроенная веб-панель |
| `littlefs.bin` | Файловая система для первичной установки / восстановления |
| `SHA256SUMS` | Контрольные суммы обоих BIN |
| `FLASH-RECOVERY-RU.md` | Инструкция по безопасному обновлению и восстановлению |

После первичной установки: точка доступа **MagicCube**, пароль **88888888**, адрес **http://192.168.4.1/**. Это публичные заводские значения: используйте доверенную локальную сеть, не открывайте HTTP-порт устройства в Интернет. API-токен защиты по умолчанию отключён; его можно включить в панели. MQTT по умолчанию отключён.

## Сборка из исходников

Поддерживаемая среда: Python 3, PlatformIO Core 6.2.0. Зависимости и версии зафиксированы в `platformio.ini` и `package-lock.json`.

```bash
git clone https://github.com/xCodeOn/HelloCubicLite.git
cd HelloCubicLite
python3 -m venv .venv
source .venv/bin/activate
pip install platformio==6.2.0
export PLATFORMIO_SETTING_ENABLE_TELEMETRY=false
export PLATFORMIO_DISABLE_UPGRADE_CHECK=true
pio run -e esp12e
pio run -e esp12e -t buildfs
```

Результат: `.pio/build/esp12e/firmware.bin` и `.pio/build/esp12e/littlefs.bin`.

| Каталог | Назначение |
| --- | --- |
| `src/`, `include/` | C++ прошивка, сеть, рендерер, API и инструменты |
| `data/web/` | HTML, CSS, JS, WebAssembly, встроенные ресурсы панели |
| `scripts/` | Сборочные генераторы и проверяемые узкие патчи SDK/библиотек |
| `test/` | Программные тесты, в том числе GIF, OTA и сетевые политики |
| `docs/` | Установка, восстановление, отчёты, воспроизводимость |
| `licenses/` | Лицензии сторонних компонентов |

Подробности: [воспроизводимая сборка](docs/BUILD-PROVENANCE.md). Для проверки медиа и OTA см. [отчёт QA](docs/QA-REPORT-RU.md). Физическое устройство не прошивалось в ходе разработки; на своём экземпляре проверьте работу дисплея, сети и OTA.

## Поддержать проект

Прошивка доступна бесплатно. Если она полезна, поставь ⭐ репозиторию или поддержи дальнейшую разработку.

<div align="center">

[![Поддержать проект](https://img.shields.io/badge/♥_Поддержать_проект-CloudTips-8b5cf6?style=for-the-badge)](https://pay.cloudtips.ru/p/22326183)

</div>

## Лицензия и благодарности

**GPL-3.0-or-later.** Проект основан на открытых исходниках [Times-Z/GeekMagic-Open-Firmware](https://github.com/Times-Z/GeekMagic-Open-Firmware), commit `a0c2ddcef4e76fa6eb040f6f544124763a2d85f5`. Оригинальные авторские уведомления сохранены; см. [LICENSE](LICENSE), [UPSTREAM-README.md](UPSTREAM-README.md) и каталог [licenses/](licenses/).

GeekMagic и HelloCubic-Lite — обозначения производителя. xCodeOn — независимый проект; он не является официальной прошивкой GeekMagic.
