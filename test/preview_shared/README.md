# Точный LCD-предпросмотр xCodeOn 1.1.0

Браузерный `data/web/js/clockface-preview.wasm` собирается из **того же `src/display/ClockFace.cpp`**, который работает на ESP8266, а не из HTML-макета. Числа, кириллица, погодные иконки, цвета и настройки используют общие таблицы и весь код отрисовки. Буфер RGB565 240×240 находится **только в браузерном WASM или на компьютере для теста**, на ESP8266 по-прежнему прямые графические команды и никакого кадрового буфера.

`extract_gfx_reference.py` извлекает используемые методы `drawLine/writeSlashLine`, ellipse/circle helpers, `fillRoundRect/drawRoundRect`, `fillTriangle` из исходника именно закреплённой версии **Arduino_GFX 1.6.4**. Снимок передаёт исходные RGB565 span/pixel команды на хостовую поверхность. Это устраняет приближённую реализацию окружностей/треугольников прежнего хостового теста; алгоритмы остаются алгоритмами оригинального Arduino_GFX (Moon On Our Nation, основано на Adafruit GFX). Источник залежности не копируется в архив отдельно: генератор берёт установленную `.pio/libdeps/esp12e/GFX Library for Arduino/src/Arduino_GFX.cpp`; сверяет номер версии в `library.properties`.

## Сборка

1. Установите зависимость PlatformIO, зафиксированную в `platformio.ini`.
2. Скачайте официальный WASI SDK 24.0 [release](https://github.com/WebAssembly/wasi-sdk/releases/tag/wasi-sdk-24) для вашей системы; путь укажите в `WASI_SDK_PATH`. В использованной Linux x86_64-сборке архив `wasi-sdk-24.0-x86_64-linux.tar.gz` (официальный asset) SHA-256 `c6c38aab56e5de88adf6c1ebc9c3ae8da72f88ec2b656fb024eda8d4167a0bc5`.
3. Из корня проекта вызовите `WASI_SDK_PATH=/path/to/wasi-sdk-24.0-x86_64-linux bash test/preview_shared/build_preview.sh`. При нестандартном пути GFX укажите `GFX_SRC`; для native C++ можно задать `CXX`.
4. Exact browser test: `python3 test/preview_shared/compare_browser.py "$PWD/build/preview-shared/preview-native" "$PWD/build/preview-shared/qa" --chromium /path/to/chromium` (Python Pillow и Playwright). Тест запускает локальный HTML с настоящим browser JS/WASM, затем сравнивает каждый canvas-картинку с native RGB565-decoded PPM. Флаг `--chromium` обязателен, если системная Chromium отсутствует. `comparison.json` содержит число отличающихся пикселей и SHA-256 RGB каждого изображения.

## Логический и физический экран

Сравниваются пиксели **одного и того же состояния** (дата, время, настройки, данные погоды, инструменты). Физический дисплей, оптическая призма, ориентация самого устройства и PWM яркость не измерялись. На реальном устройстве фаза анимации может отличаться из-за задержки HTTP и времени кадра; сам рисунок и алгоритм соответствуют снимку. Для GIF/JPG панель дополнительно показывает медиа через браузерный декодер: текущее фото/GIF выбирается по данным устройства, но это не гарантирует совпадение текущего кадра GIF, ресемплинга, декодирования или физического изображения. В прошивке пользовательский GIF остаётся локальным; браузерный clock preview не требует памяти кадра на кубе. WASM передаётся локальным HTTP сжатым из встроенных web-ресурсов, не загружается с CDN.
