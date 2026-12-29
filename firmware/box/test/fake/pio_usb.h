// SPDX-License-Identifier: MIT
#pragma once
#include <cstdint>
#define PIO_USB_EP_POOL_CNT 32
enum { EP_ATTR_INTERRUPT = 3 };
struct endpoint_t { uint8_t dev_addr; bool is_tx; uint16_t size; uint8_t attr, interval, data_id; bool has_transfer; uint16_t actual_len; };
struct pio_usb_configuration_t { uint8_t pin_dp; bool skip_alarm_pool; };
#define PIO_USB_DEFAULT_CONFIG {}
enum PIO_USB_PINOUT { PIO_USB_PINOUT_DPDM };
inline int pio_usb_host_add_port(uint8_t, PIO_USB_PINOUT) { return 0; }
inline void pio_usb_host_frame() {}
inline void pio_usb_host_set_interval_override(uint8_t) {}
