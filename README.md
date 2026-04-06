# STM32 USB Composite Template (CDC + HID Keyboard + HID Mouse + HID Generic)

Шаблон прошивки на **чистом C** и **libopencm3** с минимальной, но расширяемой архитектурой:

- USB CDC ACM
- USB HID Keyboard (Report ID)
- USB HID Mouse (Report ID)
- USB HID Generic IN/OUT (Report ID)
- Event queue
- Сервисы: UART↔CDC bridge и PS/2→HID
- Host-side unit tests для сервисов и очереди

Поддерживаемые MCU:

- `stm32f103c8t6`
- `stm32f401ccu6`
- `stm32f411ceu6`

## Сборка firmware

```bash
git submodule update --init --recursive
make -C libopencm3
make DEVICE=stm32f103c8t6
```

Для F4:

```bash
make clean
make DEVICE=stm32f401ccu6
# или
make DEVICE=stm32f411ceu6
```

## Запуск unit-тестов

```bash
make test
```

Тесты компилируются host-компилятором (`gcc`) и проверяют:

- FIFO event queue
- двусторонний bridge UART↔CDC
- трансляцию PS/2 событий в HID keyboard/mouse reports

## Архитектура

```text
main.c (composition root)
  ├─ core/event_queue
  ├─ drivers (uart_ring, ps2, usb_composite)
  ├─ services (svc_bridge_uart_cdc, svc_ps2_to_hid)
  └─ app.c (оркестрация)
```

### Идея

1. **Drivers** — только транспорт/декодирование (UART ring, PS/2 parser, USB transport).
2. **Services** — бизнес-сценарии, зависят от интерфейсов, а не от железа.
3. **App** — связывает всё вместе и маршрутизирует события из очереди.

Это даёт простой DI через function pointers (`core/interfaces.h`) и удобные unit-тесты без MCU.

## Как расширять

- Добавить реальный low-level UART IRQ handler и вызывать `uart_ring_isr_push_rx()`.
- Подключить PS/2 IRQ/таймер и кормить байты в `ps2_driver_feed_*()`.
- Для новых use-case добавлять отдельный `svc_*` модуль, не смешивая логику с USB callbacks.

## CI

В `.gitlab-ci.yml` есть job-ы для F103/F401/F411 в образе:

`192.168.56.240:5050/infra/docker-images/arm-none-eabi-toolchain:latest`

с `tags: ["docker"]`.
