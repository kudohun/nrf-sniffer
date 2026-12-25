#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
#include <zephyr/usb/usb_device.h>
#endif
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
#include <zephyr/drivers/uart.h>
#endif
#include <nrfx.h>

static const uint8_t ch_list[] = {5, 8, 14, 17, 32, 35, 41, 44, 62, 65, 71, 74};
static uint8_t rx_buf[64] __aligned(4);

static void radio_init_2m(void)
{
    NRF_RADIO->TASKS_DISABLE = 1;
    while (!NRF_RADIO->EVENTS_DISABLED) {
    }
    NRF_RADIO->EVENTS_DISABLED = 0;

    NRF_RADIO->MODE = RADIO_MODE_MODE_Nrf_2Mbit;
    NRF_RADIO->PCNF0 = (8UL << RADIO_PCNF0_S0LEN_Pos);
    NRF_RADIO->PCNF1 = (32UL << RADIO_PCNF1_MAXLEN_Pos) |
                       (32UL << RADIO_PCNF1_STATLEN_Pos) |
                       (3UL << RADIO_PCNF1_BALEN_Pos) |
                       RADIO_PCNF1_ENDIAN_Msk;

    NRF_RADIO->CRCCNF = RADIO_CRCCNF_LEN_Two;
    NRF_RADIO->CRCINIT = 0xFFFFUL;
    NRF_RADIO->CRCPOLY = 0x11021UL;

    NRF_RADIO->RXADDRESSES = RADIO_RXADDRESSES_ADDR0_Msk;
    NRF_RADIO->SHORTS = RADIO_SHORTS_READY_START_Msk | RADIO_SHORTS_END_DISABLE_Msk;
}

int main(void)
{
    radio_init_2m();
    printk("nice!nano v2 NRF_RADIO sweep start\r\n");

    while (1) {
        for (size_t i = 0; i < ARRAY_SIZE(ch_list); i++) {
            NRF_RADIO->FREQUENCY = ch_list[i];
            NRF_RADIO->PACKETPTR = (uint32_t)rx_buf;
            NRF_RADIO->EVENTS_READY = 0;
            NRF_RADIO->EVENTS_END = 0;
            NRF_RADIO->TASKS_RXEN = 1;

            while (NRF_RADIO->EVENTS_END == 0) {
                k_yield();
            }
            NRF_RADIO->TASKS_DISABLE = 1;
            while (NRF_RADIO->EVENTS_DISABLED == 0) {
                k_yield();
            }
        }
        k_sleep(K_MSEC(50));
    }
}
