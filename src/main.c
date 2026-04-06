#include <libopencm3/cm3/systick.h>
#include <libopencm3/stm32/rcc.h>

#include "app.h"
#include "core/event_queue.h"
#include "core/events.h"
#include "usb_composite.h"

#define APP_EVENT_QUEUE_CAPACITY 32U

static volatile uint32_t g_millis;
static app_event_t g_event_storage[APP_EVENT_QUEUE_CAPACITY];
static event_queue_t g_event_queue;
static app_context_t g_app_ctx;

void sys_tick_handler(void)
{
    g_millis++;
}

uint32_t platform_millis(void)
{
    return g_millis;
}

static void clock_setup(void)
{
#if defined(STM32F1)
    rcc_clock_setup_pll(&rcc_hse_configs[RCC_CLOCK_HSE8_72MHZ]);
    rcc_periph_clock_enable(RCC_GPIOA);
#elif defined(STM32F4)
#if defined(STM32F411)
    rcc_clock_setup_hse_3v3(&rcc_hse_25mhz_3v3[RCC_CLOCK_3V3_100MHZ]);
#else
    rcc_clock_setup_hse_3v3(&rcc_hse_25mhz_3v3[RCC_CLOCK_3V3_84MHZ]);
#endif
    rcc_periph_clock_enable(RCC_GPIOA);
#else
#error Unsupported MCU family
#endif
}

static void systick_setup(void)
{
    systick_set_clocksource(STK_CSR_CLKSOURCE_AHB_DIV8);
    systick_set_reload((rcc_ahb_frequency / 8U / 1000U) - 1U);
    systick_interrupt_enable();
    systick_counter_enable();
}

int main(void)
{
    clock_setup();
    systick_setup();

    event_queue_init(&g_event_queue, g_event_storage, APP_EVENT_QUEUE_CAPACITY);
    g_app_ctx.queue = &g_event_queue;

    app_init(&g_app_ctx);
    usb_composite_init();

    while (1) {
        usb_composite_poll();
        app_process(&g_app_ctx);
    }

    return 0;
}
