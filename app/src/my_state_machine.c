/**
*   @file my_state_machine.c
*/
#include "my_state_machine.h"

#include <zephyr/kernel.h>
#include <zephyr/smf.h>

#include "BTN.h"
#include "LED.h"

static void led_on_state_entry(void* o);
static enum smf_state_result led_on_state_run(void* o);
static void led_off_state_entry(void* o);
static enum smf_state_result led_off_state_run(void* o);
static void char_entry2(void* o);
static void char_savede(void* o);
static void string_savede(void* o);
static void standbye(void* o);

enum led_state_machine_states {
    CHAR_ENTRY,
    CHAR_SAVED,
    STRING_SAVED,
    STANDBY
};

typedef struct {
    struct smf_ctx ctx;

    uint16_t events;
} led_state_object_t;

static const struct smf_state led_states[] = {
    [CHAR_ENTRY] = SMF_CREATE_STATE(char_entry2, led_on_state_run, led_off_state_entry, NULL, NULL),
    [CHAR_SAVED] = SMF_CREATE_STATE(char_savede, led_on_state_run, led_off_state_entry, NULL, NULL),
    [STRING_SAVED] = SMF_CREATE_STATE(string_savede, led_on_state_run, led_off_state_entry, NULL, NULL),
    [STANDBY] = SMF_CREATE_STATE(standbye, led_on_state_run, led_off_state_entry, NULL, NULL)
};

static led_state_object_t led_state_object;

void state_machine_init() {
    led_state_object.events = 0;
    smf_set_initial(SMF_CTX(&led_state_object), &led_states[CHAR_ENTRY]);
}

int state_machine_run() {
    led_state_object.events = k_event_wait_safe(&btn_event, BTN_ANY_EVENT, false, K_MSEC(10));
    return(smf_run_state(SMF_CTX(&led_state_object)));
}

static void char_entry2(void* o) {
    LED_blink(LED3, LED_1HZ);
}

static void char_savede(void* o) {
    LED_blink(LED3, LED_4HZ);
}

static void string_savede(void* o) {
    LED_blink(LED3, LED_16HZ);
}

static void standbye(void* o) {
    LED_set(LED0, LED_ON);
    LED_set(LED1, LED_ON);
    LED_set(LED2, LED_ON);
    LED_set(LED3, LED_ON);
}

static enum smf_state_result led_on_state_run(void* o) {
    static int64_t start_time = -1;
    struct smf_ctx *ctx = SMF_CTX(&led_state_object);
    const struct smf_state *s = smf_get_current_leaf_state(ctx);
    if (s == &led_states[STANDBY]) {
        if (led_state_object.events & BTN_ANY_EVENT) {
            smf_set_state(ctx, ctx->previous);
        }
        return SMF_EVENT_HANDLED;
    } 
    
    if (BTN_is_pressed(BTN0) && BTN_is_pressed(BTN1)) {
        if (start_time == -1) {
            start_time = k_uptime_get();
        }

        else if (k_uptime_get() - start_time >= 3000) {
            start_time = -1;
            smf_set_state(ctx, &led_states[STANDBY]);
        }
        return SMF_EVENT_HANDLED;
    } else {
        start_time = -1;
    }
    
    if (led_state_object.events & BTN1_EVENT) {
        smf_set_state(SMF_CTX(&led_state_object), &led_states[CHAR_ENTRY]);
    } else if (led_state_object.events & BTN2_EVENT) {

        if (s == &led_states[CHAR_ENTRY]) {
            smf_set_state(SMF_CTX(&led_state_object), &led_states[CHAR_SAVED]);
        } else if (s == &led_states[CHAR_SAVED]) {
            smf_set_state(SMF_CTX(&led_state_object), &led_states[STRING_SAVED]);
        } else if (s == &led_states[STRING_SAVED]) {
            smf_set_state(SMF_CTX(&led_state_object), &led_states[CHAR_ENTRY]);
        }
        
    }
    return SMF_EVENT_HANDLED;
}

static void led_off_state_entry(void* o) {
    LED_set(LED0, LED_OFF);
    LED_set(LED1, LED_OFF);
    LED_set(LED2, LED_OFF);
    LED_set(LED3, LED_OFF);
}

// static enum smf_state_result led_off_state_run(void* o) {
//     if (led_state_object.events & BTN1_EVENT) {
//         smf_set_state(SMF_CTX(&led_state_object), &led_states[LED_ON_STATE]);
//     }

//     return SMF_EVENT_HANDLED;
// }