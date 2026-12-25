#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/drivers/uart.h>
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
    const struct device *const dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_console));
    uint32_t dtr = 0;

    if (usb_enable(NULL) == 0 && device_is_ready(dev)) {
        for (int i = 0; i < 60; i++) {
            uart_line_ctrl_get(dev, UART_LINE_CTRL_DTR, &dtr);
            if (dtr) {
                break;
            }
            k_sleep(K_MSEC(100));
        }
    }

    radio_init_2m();
    printk("nice!nano v2 NRF_RADIO sweep start\r\n");

    size_t idx = 0;
    while (1) {
        uint8_t ch = ch_list[idx++ % ARRAY_SIZE(ch_list)];
        NRF_RADIO->FREQUENCY = ch;
        NRF_RADIO->PACKETPTR = (uint32_t)rx_buf;
        NRF_RADIO->EVENTS_END = 0;
        NRF_RADIO->TASKS_RXEN = 1;

        int64_t deadline = k_uptime_get() + 250;
        while (k_uptime_get() < deadline) {
            if (NRF_RADIO->EVENTS_END) {
                NRF_RADIO->EVENTS_END = 0;
                printk("CH=%u CRC=%u B0=%02X B1=%02X B2=%02X B3=%02X\r\n",
                       ch, NRF_RADIO->CRCSTATUS,
                       rx_buf[0], rx_buf[1], rx_buf[2], rx_buf[3]);
                break;
            }
            k_sleep(K_MSEC(5));
        }

        NRF_RADIO->TASKS_DISABLE = 1;
        while (!NRF_RADIO->EVENTS_DISABLED) {
        }
        NRF_RADIO->EVENTS_DISABLED = 0;
    }
}
