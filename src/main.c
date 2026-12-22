#include <stdint.h>
#include <string.h>

#include <kernel/dpl/DebugP.h>
#include <industrial_comms/ethercat_subdevice/icss_fwhal/tiescbsp.h>
#include <tieschw.h>
#include <soes/ecat_slv.h>
#include <tiescsoc.h>

#include "ti_drivers_config.h"
#include "ti_drivers_open_close.h"
#include "ti_board_config.h"
#include "ti_board_open_close.h"

#include <kernel/dpl/TaskP.h>
#include <kernel/dpl/ClockP.h>

#include "FreeRTOS.h"
#include "task.h"

extern uint32_t gPdiEventCount;
extern const unsigned char tiesc_eeprom[];
extern esc_cfg_t config;

PRUICSS_Handle pruIcss1Handle;

#define MAIN_TASK_PRI           (4)
#define MAIN_TASK_SIZE          (16384U/sizeof(configSTACK_DEPTH_TYPE))

StackType_t gMainTaskStack[MAIN_TASK_SIZE] __attribute__((aligned(32)));
StaticTask_t gMainTaskObj;
TaskHandle_t gMainTask;

#define PDI_TASK_STACK_SIZE     (1152*2)
#define PDI_TASK_PRIORITY       (6)
TaskP_Object pdiTaskObject;  

#define LED_TASK_STACK_SIZE     (1152*2)
#define LED_TASK_PRIORITY       (4)
TaskP_Object ledTaskObject;

StackType_t gPdiTaskStack[PDI_TASK_STACK_SIZE/sizeof(uint32_t)] __attribute__((aligned(32)));
StackType_t gLedTaskStack[LED_TASK_STACK_SIZE/sizeof(uint32_t)] __attribute__((aligned(32)));


/* Required by tiescsoc.c and populated by the ICSS EtherCAT firmware HAL. */
uint8_t *pEEPROM;


volatile uint16_t gLastALEvent;
volatile uint32_t gSm0Word0;
volatile uint32_t gSm0Word1;
volatile uint32_t gSm1Word0;
volatile uint32_t gSm1Word1;

void LEDtask(void *arg)
{
    while(1) {

        ClockP_usleep(250 * 1000);
#if 0
        DebugP_log(
            "PDI=%u event=%04x SM0=%08x %08x SM1=%08x %08x\r\n",
            gPdiEventCount,
            gLastALEvent,
            gSm0Word0,
            gSm0Word1,
            gSm1Word0,
            gSm1Word1);
#endif
    }
}

void PDItask(void *arg)
{
    PRUICSS_Handle hdl = (PRUICSS_Handle)arg;
    //uint16_t event = 0;
    uint32_t evtOutNum = HOST_AL_EVENT - 20;

    //ClockP_usleep(10 * 1000);

    while(1)
    {
        PRUICSS_waitEvent(hdl, evtOutNum);
#if 0 
        event = bsp_read_word_isr(hdl, ESCREG_ALEVENT);
        if ((event & (ESCREG_ALEVENT_CONTROL |
                      ESCREG_ALEVENT_SMCHANGE)) != 0U)
        {
            gLastALEvent = event;
            gSm0Word0 = bsp_read_dword_isr(hdl, 0x0800U);
            gSm0Word1 = bsp_read_dword_isr(hdl, 0x0804U);
            gSm1Word0 = bsp_read_dword_isr(hdl, 0x0808U);
            gSm1Word1 = bsp_read_dword_isr(hdl, 0x080CU);
        }
#endif
        PDI_Isr();
    }
}

static void am64x_esc_init(void)
{
    TaskP_Params taskParams;
    bsp_params bspInitParams;
    uint16_t pdiControl;
    uint16_t revision;
    uint16_t build;
    int32_t status;

    Drivers_open();
    status = Board_driversOpen();
    DebugP_assert(status == SystemP_SUCCESS);

    tiesc_socEvmInit();
#ifdef MDIO_MANUAL_MODE_ENABLED
    tiesc_mdioManualModeSetup();
#endif
    /* Enable IEEE Power Down mode so that PHY does not establish any link */
    tiesc_ethphyEnablePowerDown();

    /////////////////////////////////////////////////////////////////////////
    //uint8_t HW_Init(void)
    tiesc_socParamsInit(&bspInitParams);
    status = bsp_init(&bspInitParams);
    DebugP_assert(status == SystemP_SUCCESS);

    DebugP_log("pEEPROM=%p\r\n", pEEPROM);

    if (pEEPROM != NULL)
    {
        for (uint32_t i = 0U; i < 64U; i += 16U)
        {
            DebugP_log(
                "%03u: "
                "%02x %02x %02x %02x %02x %02x %02x %02x "
                "%02x %02x %02x %02x %02x %02x %02x %02x\r\n",
                i,
                pEEPROM[i + 0U],  pEEPROM[i + 1U],
                pEEPROM[i + 2U],  pEEPROM[i + 3U],
                pEEPROM[i + 4U],  pEEPROM[i + 5U],
                pEEPROM[i + 6U],  pEEPROM[i + 7U],
                pEEPROM[i + 8U],  pEEPROM[i + 9U],
                pEEPROM[i + 10U], pEEPROM[i + 11U],
                pEEPROM[i + 12U], pEEPROM[i + 13U],
                pEEPROM[i + 14U], pEEPROM[i + 15U]);
        }
    }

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
    
    /* Required by the TI FWHAL initialization sequence */
    bsp_start_esc_isr(pruIcss1Handle);
    
    /////////////////////////////////////////////////////////////////////////
    
    tiesc_ethphyDisablePowerDown();
       
    TaskP_Params_init(&taskParams);
    taskParams.name = "PDItask";
    taskParams.stackSize = PDI_TASK_STACK_SIZE;
    taskParams.stack = (uint8_t *)gPdiTaskStack;
    taskParams.priority = PDI_TASK_PRIORITY;
    taskParams.args = (void *)pruIcss1Handle;
    taskParams.taskMain = (TaskP_FxnMain)PDItask;
    status = TaskP_construct(&pdiTaskObject, &taskParams);
    if(status != SystemP_SUCCESS) {
        DebugP_log("PDItask creation failed\r\n");
    }

    TaskP_Params_init(&taskParams);
    taskParams.name = "LEDtask";
    taskParams.stackSize = LED_TASK_STACK_SIZE;
    taskParams.stack = (uint8_t *)gLedTaskStack;
    taskParams.priority = LED_TASK_PRIORITY;
    taskParams.args = (void *)pruIcss1Handle;
    taskParams.taskMain = (TaskP_FxnMain)LEDtask;
    status = TaskP_construct(&ledTaskObject, &taskParams);
    if(status != SystemP_SUCCESS) {
        DebugP_log("LEDtask creation failed\r\n");
    }

}

void freertos_main(void *args)
{
    am64x_esc_init();
    DebugP_log("AM64x ICSSG1 SOES FREERTOS application\r\n");
    
    ecat_slv_init(&config);
    DebugP_log("SOES initialization complete\r\n");
    
    for(;;)
    {
        ecat_slv();
        taskYIELD();
    }

    vTaskDelete(NULL);
}

int main(void)
{
    /* init SOC specific modules */
    System_init();
    Board_init();
    
    /* This task is created at highest priority, it should create more tasks and then delete itself */
    gMainTask = xTaskCreateStatic( freertos_main,   /* Pointer to the function that implements the task. */
                                  "freertos_main", /* Text name for the task.  This is to facilitate debugging only. */
                                  MAIN_TASK_SIZE,  /* Stack depth in units of StackType_t typically uint32_t on 32b CPUs */
                                  NULL,            /* We are not using the task parameter. */
                                  MAIN_TASK_PRI,   /* task priority, 0 is lowest priority, configMAX_PRIORITIES-1 is highest */
                                  gMainTaskStack,  /* pointer to stack base */
                                  &gMainTaskObj ); /* pointer to statically allocated task object memory */
    configASSERT(gMainTask != NULL);

    /* Start the scheduler to start the tasks executing. */
    vTaskStartScheduler();

    /* The following line should never be reached because vTaskStartScheduler()
    will only return if there was not enough FreeRTOS heap memory available to
    create the Idle and (if configured) Timer tasks.  Heap management, and
    techniques for trapping heap exhaustion, are described in the book text. */
    DebugP_assertNoLog(0);

    return 0;
}
