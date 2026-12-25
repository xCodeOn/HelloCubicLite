# xCodeOn 1.1.4 — уточнение ошибки HTTPS

## Исходный симптом
На физической 1.1.3 вместо лимита памяти показано общее «Ошибка HTTPS». Пользователь подтвердил доступность Geocoding API в браузере своей сети и пустой необязательный фильтр страны. Это исключает очевидную недоступность API из браузера, но не устанавливает причину на ESP8266. Нельзя считать погодное соединение физически починенным до проверки. На cloud проверочный публичный запрос к Open-Meteo (Moscow) вернул JSON HTTP 200 через proxy; прямой TLS тест с openssl остановился на резолвинге DNS в cloud. Никаких пользовательских IP/координат/ключей в архиве нет.

## Изменения
- Ранее TLS deadline 2.6 s, TCP 0.8 s, DNS 0.75 s, HTTP 3 s. Новые конечные значения 10 s TLS, 2.5 s TCP, 2 s DNS, 6 s HTTP; 1.5 s application write. SDK по умолчанию использует TLS 15 s, поэтому 2.6 s мог быть чрезмерно коротким для программной криптографии ESP8266. См. [Arduino ESP8266 3.1.2 BearSSL documentation](https://arduino-esp8266.readthedocs.io/en/3.1.2/esp8266wifi/bearssl-client-secure-class.html). Сетевой вызов может временно задерживать экран/панель, SDK отдаёт управление для WiFi/WDT; фактический тайминг и отсутствие reset требуют устройства.
- Явно передаётся время NTP в проверку X.509, сохранены 12 CA/hostname/SNI и 1.1.3 IRAM-only allocation (ни setInsecure, ни plaintext fallback). Запрос явно просит `Accept-Encoding: identity`.
- Раздельный статус: «TCP: порт 443 недоступен»; «TLS: тайм-аут соединения»; «TLS: код N» (raw BearSSL code включая alert flags); «TLS: память, повтор через 30 сек»; ошибки отправки, статуса HTTP, заголовков, body и JSON. Это позволяет локализовать неустановленный физический сбой без передач секретных значений или журналов истории. Патч SDK numeric errors сохраняет raw числовой результат, не ссылаясь на большую английскую строковую таблицу, чтобы удержать Flash в пределах допустимого слота. Консервативные границы двух куч сохранены.
- Необязательное поле страны можно оставлять пустым, город обязателен. Автоматического угадывания страны не добавлено.

## Точные проверки нового выпуска
45/45 wire/policy; 26/26 обычный Weather runtime и 29/29 split heap runtime (включая TCP, TLS code, TLS timeout, OOM, отправку, HTTP503, invalid JSON, восстановление, explicit x509 time). 14/14 pinned native CA extraction/validation fixtures. 28 SDK extracted checks, включая numeric raw flags/OOM and bounded destination. Это host transport/heap stubs + native extracted code, не настоящий TLS peer на ESP8266. Final clean target build PASS. Structural 17/17 + exact 18 файлов LittleFS; OTA44/44, recovery13/13, 7/7 old FS readiness, LocalAccess53+20, host route47/47, embedded raw/gzip/ELF46/46, generator6/6. Результаты и SHA test logs в QA. Версионные параметры URL изменены, JS/CSS/WASM unchanged relative to 1.1.3; предыдущий широкий browser/GUI/media/Settings QA сохранён как baseline, не повторялся в этой точечной версии.

## Точный релиз
Firmware 1 037 728 B, SHA256 54f95c1d428fe83671d731cedc8f7747ecf34cfe43a1aed08c7c75c0b39bc2fb, CRC32 a72f3dad.
LittleFS 2 072 576 B, SHA256 85677273f38f2c25618cf8b42e7cfe5f973bd2de0e1037320c2323bc0498e1bc.
ELF SHA256 c917061eaf4a0bc8a259288261b35ad4cde3f702614fa554e1a5f83a125d3645.
Flash 1 033 583/1 044 464 B = 99.0%; raw spare 6 736 B. Static DRAM 46 052/81 920 = 56.2%. 1.1.3→1.1.4 OTA calculated staging gap 16 384 B; max future gap 12 288 B. Flash partitions unchanged. For compatible existing schema2, update only firmware.bin after full private backup and confirmed UART recovery; do not overwrite LittleFS. Physical power, actual device TLS handshake, error code and heap not independently observed.

## Что проверить
Обновите только firmware.bin, убедитесь в 1.1.4, укажите город, поле страны оставьте пустым. Закройте веб-панель на минуту. Если не появится погода, сообщите новый точный текст статуса. TLS 0 означает, что SDK не зарегистрировал отдельный BearSSL code; тогда нужны длительность/сеть. Не присылайте ключи. Для проверки источника можно открыть [официальный пример API](https://geocoding-api.open-meteo.com/v1/search?name=Moscow&count=1) на компьютере в той же сети. Физических гарантий нет.
