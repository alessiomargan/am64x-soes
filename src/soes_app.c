#include <string.h>

#include <kernel/dpl/DebugP.h>
#include <soes/ecat_slv.h>
#include <tiescsoc.h>

#include "utypes.h"

_Objects Obj;

void cb_get_inputs(void)
{
    /* Loop the commanded output back as input for initial integration tests. */
    Obj.BUTTON = Obj.LED;
}

void cb_set_outputs(void)
{
    tiesc_setOutputLed((uint8_t)Obj.LED);
}

static void user_safeoutput(void)
{
    Obj.LED = 0U;
    tiesc_setOutputLed(0U);
}

esc_cfg_t gEscConfig =
{
    .user_arg = NULL,
    .use_interrupt = 0,
    .watchdog_cnt = 1000,
    .skip_default_initialization = false,
    .set_defaults_hook = NULL,
    .pre_state_change_hook = NULL,
    .post_state_change_hook = NULL,
    .application_hook = NULL,
    .safeoutput_override = user_safeoutput,
    .pre_object_download_hook = NULL,
    .post_object_download_hook = NULL,
    .pre_object_upload_hook = NULL,
    .post_object_upload_hook = NULL,
    .rxpdo_override = NULL,
    .txpdo_override = NULL,
    .esc_hw_interrupt_enable = NULL,
    .esc_hw_interrupt_disable = NULL,
    .esc_hw_eep_handler = NULL,
    .esc_check_dc_handler = NULL,
    .get_device_id = NULL,
};
