# Аудит физического сбоя погоды xCodeOn 1.1.1

Пользователь сообщил о перезагрузке при сохранении погоды; последовательность воспроизведена только на хосте, не на физической ESP8266. Без serial backtrace нельзя достоверно назвать конкретный источник перезагрузки. Ниже — проверяемые дефекты **выпущенного** ELF (`ba0b563ff5345fadbb4dcc34cffa77e91eeee85c4239f943a346794893013b17`) и pinned SDK 3.1.2.

## Реальные Xtensa фреймы стека
* `loop_wrapper` 16, `loop` 32, `App::update` 176, `Weather::update` 864, `meteo` 304, `fetch` 912: 2304 B до вызова внутреннего TLS/JSON. `prepareTrust`, HTTP header parser и массивы встроены в fetch. `CONT_STACKSIZE=4096` (SDK cont.h). Фреймы не являются динамическим измерением суммарного расхода; BearSSL применяет отдельный 6200-byte стек, вложенные вызовы/рекурсия могут существенно увеличить расход.
* `handleSettingsSet` 512, `Settings::save` 224, `Settings::apply` 96, `Settings::json`112; web handler 64, request handler80, parser208 — отдельные фазы, нельзя просто складывать одновременно.
* `ClockFace::draw` 720 B. Сравнить финальный ELF 1.1.2 (в отдельном логе).

## Реальный TLS heap
| RX | прежний нижний порог heap | минимальный subtotal (без TCP, JSON, CA, метаданных malloc, управляющих блоков RX/TX) | остаток |
|---:|---:|---:|---:|
|4096|18500|17722|778|
|8192|22000|21818|182|
|16384|27500|30010|-2510|

Формула: thunk6200 + `make_shared<br_ssl_client_context>`3424 (DWARF context3408+16) + `make_shared<br_x509_minimal_context>`3080 (3064+16) + RX+325 + TX512+85. Сертификатный decoder1124 B, максимальный DER1506 B, два одновременно удерживаемых DER до3012 B; доверенный CA и его DN/ключ, FS и TCP ещё увеличивают расходы. `ClientContext` точно52 B и TCP PCB/lwIP буферы сверх него. `StackThunk.cpp` abort при отказе malloc, а `abi.cpp` для сборки без exceptions завершает программу при отказе обычного new; проверки nullptr после make_shared не предотвращают этот путь. Прямой `WeatherTls` конструктор и обёртка одинаково вызывают stack_thunk_add_ref, деструктор уменьшает счётчик. Физических измерений runtime heap/stack нет.

`CertStore` имеет дополнительные пути: `_preprocessCert` возвращает zeroed record при OOM, но `initCertStore` засчитывает его; при ненулевом первом и нулевом втором malloc frees не обнуляя указатели; `findHashedTA` не проверяет возвращаемый `getTrustAnchors()` перед memcpy. `X509List` внутренний decoder и vector используют обычный new.

## HTTP
SDK `_handleRequest` освобождает URI, но сохраняет `_currentArgs` (включая JSON plain) до следующего запроса. `_postArgs` при сбое multipart также остаётся выделенным; collected headers удерживают память. `HC_WAIT_CLOSE` держит клиента до 2000 ms. 350 ms silence не гарантирует завершённый TCP. В 1.1.2 приложение освобождает transient fields после синхронного `handleClient`, сохраняет route/header names, не изменяет общий SDK; SDK move-assignment String вызывает invalidate/free. `networkBusy` видит connected/buffered/pending socket. Доказательство через фактический Webserver.cpp в host tests; native TCP ESP8266 физически не проверен.

## Статический бюджет
1.1.1 data2072 + rodata14936 + bss29016 =46024B. Крупнейшие application symbols `Settings settings`336 + `effective`336 (не дубликат назначения: расписание, переключение экранов), GIF wrapper584, weather176, integration212, OTA states 152+152. Нет одной большой ещё не оптимизированной application таблицы в DRAM; дальнейшие изменения требуют точной квалификации и не должны удалять функции.
