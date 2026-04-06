#include "button.h"

/* Forward declaration */

static int64_t button_alarm_callback(alarm_id_t id, void *user_data);
static button_t *s_button = NULL;


/* Initialize defaults */

void button_init(button_t *btn)
{
    btn->state = BTN_NOTREADY;
    btn->event = WAITING;
    btn->double_click = false;
    btn->callback = NULL;
    s_button = btn;   // store pointer
    alarm_pool_init_default();
}


/* Initialize with GPIO + callback */

void button_init_with_callback(button_t *btn, uint gpio, button_callback_t cb)
{
    button_init(btn);
    button_gpio_setup(btn, gpio);
    button_set_callback(btn, cb);
}


/* GPIO setup */

void button_gpio_setup(button_t *btn, uint gpio)
{
    btn->gpio_pin = gpio;
    gpio_init(gpio);
    gpio_pull_up(gpio);
    gpio_set_dir(gpio, GPIO_IN);
    if (gpio_get(gpio)) {
        btn->state = BTN_OPEN;
    } else {
        btn->state = BTN_CLOSED;
    }
}


/* Set callback */

void button_set_callback(button_t *btn, button_callback_t cb)
{
    btn->callback = cb;
}


/* Debounce timer callback */

static int64_t button_alarm_callback(alarm_id_t id, void *user_data)
{
    button_t *btn = (button_t *) user_data;
    btn->b_tran_time = time_us_32();
    if (gpio_get(btn->gpio_pin)) {
        btn->state = BTN_OPEN;
    } else {
        btn->state = BTN_CLOSED;
    }
    return 0;   /* do not reschedule */
}


/* ISR dispatcher */

void button_interrupt_handler(uint gpio, uint32_t hw_evt)
{
    button_t *btn = s_button;
    if (btn == NULL) return;

    uint32_t time_elapsed;
    switch (btn->state) {
    case BTN_OPEN:
        if (hw_evt & GPIO_IRQ_EDGE_FALL) {
            time_elapsed = (time_us_32() - btn->b_tran_time) / 1000;
            if (time_elapsed < DBCLICK_TIME) {
                btn->double_click = true;
            }
            add_alarm_in_ms(DEBOUNCE_TIME, button_alarm_callback, btn, true);
            btn->state = BTN_DEBOUNCE_WINDOW;
        }
        break;

    case BTN_DEBOUNCE_WINDOW:
        /* ignore interrupts */
        break;

    case BTN_CLOSED:
        if (hw_evt & GPIO_IRQ_EDGE_RISE) {
            time_elapsed = (time_us_32() - btn->b_tran_time) / 1000;
            if (time_elapsed > LPRESS_TIME) {
                btn->event = LPRESS;
            } else if (time_elapsed > CLICK_TIME) {
                if (btn->double_click) {
                    btn->event = DBCLICK;
                    btn->double_click = false;
                } else {
                    btn->event = CLICK;
                }
            }
            if (btn->callback) {
                btn->callback(btn->event);
            }
            add_alarm_in_ms(DEBOUNCE_TIME, button_alarm_callback, btn, true);
            btn->state = BTN_DEBOUNCE_WINDOW;
        }
        break;
    default:
        break;
    }
}


/* Polling interface */

button_event_t button_get_event(button_t *btn)
{
    if (btn->event != WAITING) {
        button_event_t tmp = btn->event;
        btn->event = WAITING;
        return tmp;
    }
    return WAITING;
}