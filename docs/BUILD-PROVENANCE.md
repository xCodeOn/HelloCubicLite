# xCodeOn — воспроизводимая сборка HelloCubic-Lite

Платформа для **ESP8266 ESP-12E, 4 МБ Flash, DIO, 40 MHz, ST7789 240×240**. Сторонняя открытая основа Times-Z/GeekMagic-Open-Firmware, commit `a0c2ddcef4e76fa6eb040f6f544124763a2d85f5`, лицензия GPL-3.0-or-later по исходным заголовкам. Это функциональная альтернатива, а не оригинальные исходники GeekMagic.

## Версии и источник инструментов

PlatformIO Core 6.2.0; PlatformIO espressif8266 4.2.1; Xtensa LX106 GCC 10.3.0, packaging 2.100300.220621; Arduino ESP8266 framework 3.30102.0 (upstream 3.1.2); esptool 1.413.0; esptoolpy 1.30000.201119; mklittlefs 1.203.210628; SCons 4.41101.0. Библиотеки ArduinoJson 7.4.2, GFX Library for Arduino 1.6.4, AnimatedGIF 2.2.0, TJpg_Decoder 1.1.0. Версии и SHA-256 исходных архивов указанны в `package-lock.json`; загружены только по метаданным официального PlatformIO registry, проверены SHA-256 до распаковки. Отдельно проверены оригинальные релизы Arduino/GCC upstream как запасной вариант, но в финальной среде используются точные архивы PlatformIO.

## Сборка

В каталоге проекта (при наличии Python 3 и доступного интернета):

```sh
python3 -m venv .venv
source .venv/bin/activate
python -m pip install platformio==6.2.0
export PLATFORMIO_SETTING_ENABLE_TELEMETRY=false
export PLATFORMIO_DISABLE_UPGRADE_CHECK=true
pio run -e esp12e
pio run -e esp12e --target buildfs
```

Проверить наличие `.pio/build/esp12e/firmware.bin` и `.pio/build/esp12e/littlefs.bin`. В рабочей среде использовался собственный `PLATFORMIO_CORE_DIR`, чтобы не трогать другие проекты; это не требуется на обычном компьютере.

## Разметка и безопасная миграция

Из `eagle.flash.4m2m.ld`: прошивка с загрузчиком начинается `0x000000`; область для новой файловой системы `0x200000`–`0x3FA000` (2072576 байт); EEPROM `0x3FB000`; RF-калибровка `0x3FC000`; конфигурация Wi-Fi `0x3FD000`–`0x400000`. Не путать файловый образ с прошивкой. Запись обоих образов не должна затрагивать EEPROM/калибровку, однако может заменить прежнюю медиа-библиотеку и настройки, несовместимые с новым форматом.

Перед переходом на альтернативную прошивку рекомендуется **сделать полный приватный резервный образ Flash 4 МБ с конкретного устройства**, убедиться в возможности подключения к ROM загрузчику UART и сохранить фотографии/настройки отдельно. Не публикуйте резервную копию — она может содержать секреты Wi-Fi. Устройство не прошивалось и физическая совместимость не подтверждена; гарантировать, что штатный OTA на конкретном экземпляре примет оба образа и позволит откатиться без UART, нельзя. Не применять к другим моделям GeekMagic.

## Офлайн-проверка образов

`verify_release.py` независимо проверяет структуру образа ESP8266, заголовок загрузчика и приложения, DIO/4MB, XOR-суммы сегментов, записанную eboot длину и CRC32, размер/адрес LittleFS и точное соответствие распакованных файлов каталогу `data`. Для её запуска указать путь к mklittlefs, установленному PlatformIO:

```sh
python verify_release.py --firmware .pio/build/esp12e/firmware.bin \
  --fs .pio/build/esp12e/littlefs.bin --data data \
  --mklittlefs "$HOME/.platformio/packages/tool-mklittlefs/mklittlefs" \
  --report release-structural.json
```

Эти тесты не исполняют прошивку на реальном ESP8266, не проверяют физический дисплей, Wi-Fi, NTP, погодный API или OTA на конкретном устройстве.

Если PlatformIO `buildfs` пытается установить необязательный `tool-mkspiffs`, хотя выбран LittleFS, используйте **тот же точный mklittlefs 1.203.210628**, установленный PlatformIO. Параметры взяты из linker script и выходят идентичным форматом raw LittleFS:

```sh
"$HOME/.platformio/packages/tool-mklittlefs/mklittlefs" -c data -b 8192 -p 256 -s 2072576 .pio/build/esp12e/littlefs.bin
```

Скрипт `scripts/patch_gfx_esp8266.py` проверяет SHA256 двух файлов точной библиотеки GFX 1.6.4 и переносит неизменённые таблицы YCbCr в PROGMEM ESP8266, а обращения в общем DataBus переводит на безопасное `pgm_read_word` с сохранением signed/unsigned типов. Повторный запуск проверяет идентичность детерминированного патча. Другие архитектуры оставляют прежний тип хранения/доступа; исходные лицензии сохраняются.


## Веб-панель 1.1.3 внутри firmware.bin

При каждой сборке PlatformIO выполняет `pre:scripts/embed_web_assets.py`; он вызывает `scripts/generate_web_assets.py` с каталогом `data/web`. Gzip детерминирован (mtime 0, пустое имя), массивы в PROGMEM и манифест генерируются только в `.pio/build/esp12e/generated_web`, не требуют старой `.pio` или отдельной сети. `pio run -e esp12e` из чистых исходников создаёт их заново. Только согласованные файлы панели включаются, метка схемы LittleFS не отдаётся как статический ресурс. `Webserver` передаёт gzip с явной длиной, правильным Content-Type/Content-Encoding, Vary и no-store; при неподдерживаемой кодировке — 406. Старые HTML/JS на LittleFS не выдаются. Маршрут recovery при повреждённой/несовместимой FS остаётся отдельным.

Независимая host-проверка генерации и фактического Webserver.cpp без физического ESP8266:

```sh
mkdir -p /tmp/xcodeon-web-qa
python3 scripts/generate_web_assets.py --web data/web --output /tmp/xcodeon-web-qa/EmbeddedWebAssets.h --manifest /tmp/xcodeon-web-qa/web-assets-manifest.json
c++ -std=c++17 -O2 -DXCODEON_RECOVERY_HEADER_TEST -Itest/web_embed_host/stubs -Iinclude -I/tmp/xcodeon-web-qa src/web/Webserver.cpp test/web_embed_host/test_embed.cpp -o /tmp/xcodeon-web-qa/test_embed
/tmp/xcodeon-web-qa/test_embed /tmp/xcodeon-web-qa/http-response
python3 tools/verify_embedded_web.py --web data/web --header /tmp/xcodeon-web-qa/EmbeddedWebAssets.h --manifest /tmp/xcodeon-web-qa/web-assets-manifest.json --http /tmp/xcodeon-web-qa/http-response --report /tmp/xcodeon-web-qa/result.json
```

Проверка точного ELF использует дополнительные параметры `--elf`, `--nm`, `--objdump` с путями `.pio/build/esp12e/firmware.elf` и `~/.platformio/packages/toolchain-xtensa/bin/xtensa-lx106-elf-nm`, `xtensa-lx106-elf-objdump`. Она сверяет встроенные байты в `.irom0.text` с SHA-256 gzip и исходников. Эти проверки не заменяют HTTP/Flash/дисплей тест на физическом кубе.

## Поправка версии 1.1.2

Реальный ESP8266WebServer 3.1.2 сбрасывает собранные заголовки перед каждым запросом; POST разбирается по двоеточию и trim, имена сравниваются регистронезависимо, Authorization включён SDK автоматически. Панель и Recovery теперь отвечают Referrer-Policy: same-origin. Отдельная браузерная проверка использует заголовки, фактически возвращённые C++ обработчиками на host-адаптере, и реальные HTTP POST JSON/multipart. Наличие Safari-совместимых пустых заголовков проверяется отдельной политикой и тестами; физическая Safari↔ESP8266 проверка не выполнена.

## Компактность и точный браузерный preview

Скрипт scripts/patch_tjpg_esp8266.py проверяет два исходных SHA-256 TJpg_Decoder 1.1.0, перенаправляет default FS на LittleFS и исключает неиспользуемый SD на ESP8266. Флаг NO_GLOBAL_SPIFFS исключает вторую файловую систему SDK. Алгоритм JPEG и размер его рабочего буфера не меняются; на ESP8266 рабочий пул 3500 B теперь выделяется только на время декодирования/чтения размера, с RAII-освобождением и JDR_MEM1 при нехватке. Исходные лицензии сохраняются. Эксперимент на точной 1.0.2 дал -48 820 байт sketch flash и -700 статической RAM; см. BUDGET-AUDIT-RU.md. Итоговая 1.1.2 проверяется отдельно.

Генератор включает WASM с MIME application/wasm, лимит всех gzip 160 KiB, отдельно raw 512 KiB/gzip 112 KiB. Preview работает в браузере, не добавляет framebuffer LCD в RAM ESP8266. Сборка прошивки остаётся обычным PlatformIO из исходников с подготовленными веб-ресурсами; отдельная сборка WASM для разработчика описана в соответствующем документационном файле.

## Узкие исправления SDK ESP8266 3.1.2

Скрипт scripts/patch_sdk_esp8266.py проверяет два исходных SHA-256 SDK: ESP8266WiFiScan.cpp cdf4264eae07d560edc43f2734a1a13c3f3417e3416034bb9c9e04240fa8f4f3 и WiFiClientSecureBearSSL.cpp c993ccd21b962c67e3e07ff4747ab4d812ecbf619223aaf54443e971cfd5c487. PlatformIO build middleware заменяет только две единицы трансляции из локальных копий в .pio/build/esp12e/xcodeon-sdk-patch; установленный SDK не меняется. При отсутствующей подмене link gate останавливает сборку. Wi-Fi scan сохраняет до 32 наиболее сильных AP (не более 2560 B массива), с nothrow и безопасной проверкой индекса; stock callback lifecycle остаётся. TLS сохраняет заданный caller timeout при начальной очистке _connectSSL, не меняет доверенные сертификаты, SNI или последующую штатную обработку ошибки. Host-команда (с установленным pinned SDK): ESP8266_FRAMEWORK_DIR=/path/to/framework-arduinoespressif8266 bash test/sdk_patch_host/run.sh. Физические время/сеть/датчики не проверены.

Версия 1.1.2 дополнительно подставляет три SHA-pinned SDK translation units (`ESP8266WiFiScan.cpp`, `WiFiClientSecureBearSSL.cpp`, `WiFiClient.cpp`) исключительно в проектной сборке. См. SDK-PATCH-RU.md и тест `test/sdk_patch_host/run.sh`; исходные лицензии LGPL сохранены. Сборка релиза выполняется при отключённой телеметрии и cached dependencies.


## 1.1.3
В platformio.ini добавлены штатный PIO_FRAMEWORK_ARDUINO_MMU_CACHE16_IRAM48_SECHEAP_SHARED и XCODEON_TLS_IRAM_ONLY. Скрипт patch_sdk_esp8266.py исключает непредусмотренный fallback TLS record buffers в DRAM; изменения применяются только к SHA-проверенной копии SDK. Все предыдущие размеры/замеры относятся к выпускам, явно указанным в их разделах. Для точных 1.1.3 измерений см. QA-REPORT-RU.md.


## 1.1.4
Сохранена конфигурация IRAM 1.1.3. XCODEON_TLS_NUMERIC_ERRORS оставляет точный raw код ошибки SDK, исключая длинную английскую таблицу текста. Увеличены ограниченные тайм-ауты и добавлена диагностика стадий. См. QA-REPORT-RU.md.
