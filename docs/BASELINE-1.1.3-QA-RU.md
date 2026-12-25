# xCodeOn 1.1.3 — дополнительная память для защищённой погоды

## Исходный физический симптом
На версии 1.1.2 защитный шлюз сообщает «Недостаточно памяти для HTTPS, повтор через 30 сек». Диагностика: свободно 19,8 КБ, крупнейший блок 16,6 КБ, uptime более 11 минут, сильный Wi-Fi. Порог старой реализации 23 222 байта до конструктора TLS (не включая предварительный trust scratch); значит эта машина закономерно не проходила gate. Это не свидетельство нехватки Flash. Пользовательские медиа, темы и функции не удалялись.

## Изменение
- Штатный режим Arduino ESP8266 3.1.2 `PIO_FRAMEWORK_ARDUINO_MMU_CACHE16_IRAM48_SECHEAP_SHARED`: 16 КиБ cache, 48 КиБ IRAM с дополнительной кучей. Оригинальный режим 32/32 не имел отдельной IRAM-кучи. Изменение памяти не меняет hardware или 4m2m flash partition.
- Защищённые TLS record buffers RX/TX теперь выделяются в этой куче. SHA-pinned SDK patch запрещает непредусмотренный fallback в DRAM при выбранном split budget. При отказе выделения возвращается ошибка, не создаётся пустой shared_ptr control block. Проверка 12 исходных CA, SNI, hostname, даты, алгоритмы TLS остаются прежними; HTTP fallback отсутствует.
- TLS fixed DRAM 12 704 B = thunk6200 + client3424 + X509 3080. До конструктора сохраняется прежний reserve 5500 B, порог 18 204 B, largest >=6500. После TCP/thunk порог 10 704 B, largest >=4500. Отдельная IRAM-проверка: RX+922 record overhead+768 reserve и largest >= RX+453. Измерение обеих куч выполняется до и после TCP, штатный RAII heap selector восстанавливает DRAM. Выбирается 16/8/4 КиБ RX, если помещается; 16 КиБ не ограничивает обычный TLS record. 8/4 КиБ могут быть недостаточны на отдельных серверах без MFLN.
- Фильтры ArduinoJson shrinkToFit до проверки TLS, уменьшая временный пул. Качество прогноза, интерфейс, часы, медиа, настройки и безопасность не урезаны. Статическая DRAM выросла всего на 48 B относительно 1.1.2 (добавочная heap bookkeeping); экономия достигается в пиковых выделениях.
- Точный ELF `_text_end=0x401074bd`, штатное начало второй кучи `(end+32)&~7=0x401074d8`, теоретический размер до 0x4010c000 = 19 240 B до служебных структур и runtime. Реальный IRAM heap и скорость меньшего flash cache требуют физической проверки. ELF содержит `umm_init_iram`, `umm_set_heap_by_id` и `_alloc_iobuf` с одним nothrow вызовом выделения; извлечённая функция тестируется отдельно.

## Финальные проверки 1.1.3
- 45/45 wire/policy incl exact DRAM/IRAM boundaries, fragmented heap and reported 19.8 KiB model.
- 18/18 обычный runtime; 21/21 split-heap runtime, включая reported DRAM budget minus 1.1 KiB preparation (19150 B before mocked TLS), full 16KiB RX, восстановление обеих куч, simulated IRAM OOM deferral and recovery. Настоящий C++ Weather::update + host transport/heap stubs; не radio/TLS execution on device.
- 14/14 pinned native SDK CA extraction/validation fixtures. 27/27 SDK extracted checks, включая strict IRAM OOM without fallback, unchanged certificate/SNI path, TCP allocation safety.
- Clean target build succeeds, identical firmware SHA on incremental and clean recompilation; FLASH layout/CRC/LittleFS exact 17/17 and 18/18 files. 44/44 OTA validation; 13/13 recovery; old FS readiness 6/6; LocalAccess 53+20; embedded web host 47/47 and 46 exact byte/ELF checks; generator 6/6. All three pinned SDK patches linked; no real unused SPIFFS/SD symbols. UI 1.1.2 JS/CSS/WASM unchanged, only cache-busting label in index was bumped: previous 74/74 Chromium and WebKit and other broad regression evidence documented as baseline, not repeated 1.1.3 browser tests.

## Точные образы
- firmware.bin 1 036 592 B; SHA-256 96d18d210f212454a26fb67438f202fe006e86dd1ccbbc05441e80bd11add955; CRC32 95bb4011.
- littlefs.bin 2 072 576 B; SHA-256 160669b0db84bc50e8632275ebdf7e8f0855a52d5e353e6a69d5263d394692aa.
- ELF SHA a3ad4cf0906f33ddc2ee89b30f3ef4b15f83b99c3dbab29063646e8b1e151d17.
- Flash 1 032 447 / 1 044 464 B = 98,8%; raw margin 7872 B. DRAM 46 020 / 81 920 B = 56,2% static. Не обещание физического runtime heap или вместимости новых фич.
- OTA geometry 1.1.2→1.1.3 positive staging gap 20 480 B; max future raw image from current gap 12 288 B. Reverse geometry positive, но аппаратный rollback не гарантируется. Все разделы/секреты/медиа сохраняются на совместимой исправной schema2 FS при firmware-only update. Не переписывать LittleFS для обычного обновления.

## Физическая приёмка
После проверенного приватного 4 МБ бэкапа и подтверждённого UART recovery обновить только firmware.bin. После запуска убедиться в 1.1.3, сохранить город один раз, закрыть веб-панель на 30–60 секунд, затем проверить погоду и uptime. При повторном отказе или перезапуске нужны показания heap/max block/reset reason и текущий текст статуса. В новой прошивке используется стандартный режим SDK, но фактическое выделение второй кучи, тайминг и TLS handshake на устройстве ещё не подтверждены. Не отключать защиту HTTPS. Если условия не позволяют использовать вторую кучу либо запросить погоду автономно, рассмотреть отдельный локальный weather proxy с HTTPS на стороне сервера по согласованию, без незаметного downgrade.
