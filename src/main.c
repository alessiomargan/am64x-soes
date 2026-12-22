#include <stdint.h>

#include <kernel/dpl/DebugP.h>
#include <industrial_comms/ethercat_subdevice/icss_fwhal/tiescbsp.h>
#include <tieschw.h>
#include <soes/ecat_slv.h>
#include <tiescsoc.h>

#include "ti_drivers_config.h"
#include "ti_drivers_open_close.h"
#include "ti_board_config.h"
#include "ti_board_open_close.h"

extern esc_cfg_t gEscConfig;
PRUICSS_Handle pruIcss1Handle;

/* Required by tiescsoc.c and populated by the ICSS EtherCAT firmware HAL. */
uint8_t *pEEPROM;

static void am64x_soes_init(void)
{
    bsp_params bspInitParams;
    uint16_t pdiControl;
    uint16_t revision;
    uint16_t build;
    int32_t status;

    Drivers_open();
    status = Board_driversOpen();
    DebugP_assert(status == SystemP_SUCCESS);

    tiesc_socEvmInit();
    tiesc_ethphyEnablePowerDown();

    tiesc_socParamsInit(&bspInitParams);
    status = bsp_init(&bspInitParams);
    DebugP_assert(status == SystemP_SUCCESS);

    do
    {
        pdiControl = bsp_read_word(pruIcss1Handle, ESC_ADDR_PDI_CONTROL);
        pdiControl &= 0x00FFU;
    }
    while((pdiControl != ESC_PDI_INTERFACE_ON_CHIP_BUS) &&
          (pdiControl != ESC_PDI_INTERFACE_SPI_SUBDEVICE));

    revision = bsp_read_word(pruIcss1Handle, ESC_ADDR_REV_TYPE);
    build = bsp_read_word(pruIcss1Handle, ESC_ADDR_BUILD);
    tiesc_displayEscVersion(revision, build);

    tiesc_ethphyDisablePowerDown();
    ecat_slv_init(&gEscConfig);
}

int main(void)
{
    System_init();
    Board_init();

    DebugP_log("AM64x ICSSG1 SOES no-RTOS application\r\n");
    am64x_soes_init();
    DebugP_log("SOES initialization complete\r\n");

    for(;;)
    {
        ecat_slv();
    }
}
