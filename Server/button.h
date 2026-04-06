#ifndef BUTTON_H
#define BUTTON_H

#include <stdint.h>
#include <stdbool.h>

#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "pico/time.h"

/* Timing constants (milliseconds) */

#ifndef DEBOUNCE_TIME
#define DEBOUNCE_TIME   50
#endif

#ifndef CLICK_TIME
#define CLICK_TIME      50
#endif

#ifndef LPRESS_TIME
#define LPRESS_TIME     1000
#endif

#ifndef DBCLICK_TIME
#define DBCLICK_TIME    400
#endif


/* Button state machine */

typedef enum {
    BTN_NOTREADY = 0,
    BTN_OPEN,
    BTN_CLOSED,
    BTN_DEBOUNCE_WINDOW
} button_state_t;


/* Events */

typedef enum {
    WAITING = 0,
    CLICK,
    DBCLICK,
    LPRESS
} button_event_t;


/* Callback type */

typedef void (*button_callback_t)(button_event_t e);


/* Button object */

typedef struct {
    uint gpio_pin;
    volatile button_state_t state;
    volatile button_event_t event;
    volatile bool double_click;
    uint32_t b_tran_time;
    button_callback_t callback;
} button_t;


/* API */

void button_init(button_t *btn);

void button_init_with_callback(
    button_t *btn,
    uint gpio,
    button_callback_t cb);

void button_gpio_setup(
    button_t *btn,
    uint gpio);

void button_set_callback(
    button_t *btn,
    button_callback_t cb);

void button_interrupt_handler(
    uint gpio,
    uint32_t events);

button_event_t button_get_event(
    button_t *btn);

#endif