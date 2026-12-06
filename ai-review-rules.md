## Контекст проекта
Прошивка для ESP32-S3 на базе ESP-IDF и FreeRTOS (C++17).

## Обязательные правила ревью
- **Аллокации:** запрещены `new` / `malloc` / `std::vector` / `std::string` после фазы инициализации (`app_main`). Только статические буферы или `heap_caps_malloc` с явным указанием `MALLOC_CAP_DMA` / `MALLOC_CAP_SPIRAM` на старте.
- **C++ ограничения:** исключения (`try/catch/throw`) и `dynamic_cast` (RTTI) отключены в `sdkconfig` — помечай их использование как критическую ошибку сборки.
- **ISR и FreeRTOS:** все вызовы из прерываний I2S/DMA обязаны использовать `*FromISR` и передавать `pxHigherPriorityTaskWoken` в `portYIELD_FROM_ISR`.
- **Заголовки:** в новых `.h` и `.cpp` файлах должен присутствовать `SPDX-License-Identifier: Apache-2.0`.
