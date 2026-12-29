#include <stdint.h>
#include "xparameters.h"
#include "xil_io.h"
#include "xil_printf.h"
#include "sleep.h"
#include "platform.h"

#ifndef XPAR_PULSEGEN_IP_0_S00_AXI_BASEADDR
#define PULSEGEN_BASEADDR       0x44A00000U
#else
#define PULSEGEN_BASEADDR       XPAR_PULSEGEN_IP_0_S00_AXI_BASEADDR
#endif

/* Register offsets */
#define REG_CTRL                0x00U
#define REG_STATUS              0x04U
#define REG_WIDTH               0x08U
#define REG_GAP                 0x0CU
#define REG_NUM_PULSES          0x10U
#define REG_CNT_OUT             0x14U

/* Control & Status bits */
#define CTRL_START_BIT          0x01U
#define CTRL_CLEAR_BIT          0x02U
#define STATUS_BUSY_BIT         0x01U
#define STATUS_DONE_BIT         0x02U

/* 0: test nhanh (100 MHz -> ms); 1: nhay cham (~0.5s) de quay LED/Pmod */
#define SLOW_LED_DEMO           0

typedef struct {
    const char *name;
    uint32_t width_cycles;
    uint32_t gap_cycles;
    uint32_t num_pulses;
} pulsegen_cfg_t;

static inline void pulsegen_write(uint32_t offset, uint32_t val)
{
    Xil_Out32((UINTPTR)(PULSEGEN_BASEADDR + offset), val);
}

static inline uint32_t pulsegen_read(uint32_t offset)
{
    return Xil_In32((UINTPTR)(PULSEGEN_BASEADDR + offset));
}

static void pulsegen_clear(void)
{
    pulsegen_write(REG_CTRL, CTRL_CLEAR_BIT);
    usleep(10U);
    pulsegen_write(REG_CTRL, 0U);
}

static void pulsegen_configure(const pulsegen_cfg_t *cfg)
{
    pulsegen_write(REG_WIDTH, cfg->width_cycles);
    pulsegen_write(REG_GAP, cfg->gap_cycles);
    pulsegen_write(REG_NUM_PULSES, cfg->num_pulses);
}

static void pulsegen_start(void)
{
    pulsegen_write(REG_CTRL, CTRL_START_BIT);
    usleep(2U);
    pulsegen_write(REG_CTRL, 0U);
}

static void pulsegen_run_burst(const pulsegen_cfg_t *cfg, int max_polls, uint32_t poll_delay_us)
{
    uint32_t status = 0U;
    uint32_t cnt = 0U;
    int step = 0;

    pulsegen_clear();
    pulsegen_configure(cfg);

    xil_printf("\r\n--- %s (N=%lu) ---\r\n", cfg->name, (unsigned long)cfg->num_pulses);
    xil_printf("Cfg readback: WIDTH=0x%08lX GAP=0x%08lX N=0x%08lX\r\n",
               (unsigned long)pulsegen_read(REG_WIDTH),
               (unsigned long)pulsegen_read(REG_GAP),
               (unsigned long)pulsegen_read(REG_NUM_PULSES));

    pulsegen_start();

    for (int i = 0; i < max_polls; i++) {
        status = pulsegen_read(REG_STATUS);
        cnt = pulsegen_read(REG_CNT_OUT);

        if (i == 0 || (status & STATUS_DONE_BIT) || (i % 25 == 0)) {
            uint32_t busy = (status & STATUS_BUSY_BIT) ? 1U : 0U;
            uint32_t done = (status & STATUS_DONE_BIT) ? 1U : 0U;
            xil_printf("  [%02d] STATUS=0x%08lX (BUSY=%lu, DONE=%lu) CNT_OUT=%lu\r\n",
                       step++,
                       (unsigned long)status,
                       (unsigned long)busy,
                       (unsigned long)done,
                       (unsigned long)cnt);
        }

        if (status & STATUS_DONE_BIT) {
            break;
        }
        usleep(poll_delay_us);
    }
}

int main(void)
{
    init_platform();

    xil_printf("\r\n========================================\r\n");
    xil_printf("PULSEGEN_IP AXI4-Lite Multi-Config Test\r\n");
    xil_printf("Base Address: 0x%08lX\r\n", (unsigned long)PULSEGEN_BASEADDR);
    xil_printf("========================================\r\n");

#if SLOW_LED_DEMO
    const pulsegen_cfg_t tests[] = {
        { "Burst 1 (50/50 LED)",  50000000U, 50000000U, 5U }, /* ~0.5s / 0.5s @ 100MHz */
        { "Burst 2 (20/80 LED)",  20000000U, 80000000U, 4U }, /* ~0.2s / 0.8s @ 100MHz */
    };
    const int poll_count = 4000;
    const uint32_t poll_delay_us = 10000U;
#else
    const pulsegen_cfg_t tests[] = {
        { "Burst 1 (25ms / 25ms)", 2500000U, 2500000U, 5U },
        { "Burst 2 (10ms / 40ms)", 1000000U, 4000000U, 10U },
        { "Burst 3 (40ms / 15ms)", 4000000U, 1500000U, 7U },
    };
    const int poll_count = 2000;
    const uint32_t poll_delay_us = 1000U;
#endif

    int num_tests = (int)(sizeof(tests) / sizeof(tests[0]));
    for (int i = 0; i < num_tests; i++) {
        pulsegen_run_burst(&tests[i], poll_count, poll_delay_us);
    }

    xil_printf("\r\nFinal REG_WIDTH=0x%08lX REG_GAP=0x%08lX REG_NUM_PULSES=0x%08lX\r\n",
               (unsigned long)pulsegen_read(REG_WIDTH),
               (unsigned long)pulsegen_read(REG_GAP),
               (unsigned long)pulsegen_read(REG_NUM_PULSES));
    xil_printf("Test finished.\r\n");

    cleanup_platform();
    return 0;
}
