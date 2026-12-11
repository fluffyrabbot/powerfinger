// SPDX-License-Identifier: MIT
// PowerFinger HAL — BLE HID peripheral implementation for ESP-IDF (NimBLE)
//
// This file contains all NimBLE-specific code. The portable hal_ble.h
// interface exposes only HID-level operations.

#include "hal_ble.h"
#include "ring_identity.h"
#include "ring_settings.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_nimble_hci.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "host/ble_gap.h"
#include "host/ble_gatt.h"
#include "host/util/util.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"
#include "store/config/ble_store_config.h"

#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include <stdatomic.h>
#include <string.h>

static const char *TAG = "hal_ble";
// Link-loss detection: 4 seconds in BLE units of 10 ms.
static const uint16_t BLE_SUPERVISION_TIMEOUT = 400;

// ESP-IDF ships the implementation but does not expose a public prototype.
void ble_store_config_init(void);

// --- Forward declarations ---
static int ble_gap_event_handler(struct ble_gap_event *event, void *arg);
static void ble_host_task(void *param);
static void ble_on_sync(void);
static void ble_on_reset(int reason);
static int ble_delete_all_bonds(void);

// --- Module state ---
static hal_ble_event_cb_t s_app_cb = NULL;
static void *s_app_cb_arg = NULL;
// GAP callbacks publish link state to the application task.
static _Atomic uint16_t s_conn_handle = BLE_HS_CONN_HANDLE_NONE;
static atomic_bool s_hid_subscribed;
static const char *s_device_name = "PowerFinger";
static atomic_uchar s_battery_level;
static portMUX_TYPE s_diagnostic_lock = portMUX_INITIALIZER_UNLOCKED;
static StaticEventGroup_t s_host_events_storage;
static EventGroupHandle_t s_host_events;
#define HOST_READY_BIT BIT0
// Bound host synchronization below the application watchdog interval.
#define HOST_SYNC_TIMEOUT_MS 3000
static uint8_t s_diagnostic_payload[HAL_BLE_DIAGNOSTIC_MAX_LEN] = {0};
static size_t s_diagnostic_payload_len = 0;
static char s_serial_number[18] = "UNKNOWN";

// PowerFinger discovery marker carried in the HID Service Data AD field.
// Layout: [0x12, 0x18, 'P', 'F', 'R', 0x01]
// Keep both the marker and HID UUID in the primary advertisement.
static const uint8_t s_powerfinger_service_data[] = {
    0x12, 0x18, 'P', 'F', 'R', 0x01,
};

// HID report characteristic value handle (set during GATT registration)
static uint16_t s_hid_report_handle = 0;

// PowerFinger config UUIDs use a valid hex prefix "5046" ("PF" in ASCII):
//   5046xxxx-7269-6E67-B054-706F77657266
// NimBLE expects BLE_UUID128_DECLARE bytes in little-endian order.
#define PF_UUID128_CONFIG_SERVICE \
    BLE_UUID128_DECLARE(0x66, 0x72, 0x65, 0x77, 0x6F, 0x70, 0x54, 0xB0, \
                        0x67, 0x6E, 0x69, 0x72, 0x01, 0x00, 0x46, 0x50)
#define PF_UUID128_DPI \
    BLE_UUID128_DECLARE(0x66, 0x72, 0x65, 0x77, 0x6F, 0x70, 0x54, 0xB0, \
                        0x67, 0x6E, 0x69, 0x72, 0x01, 0x01, 0x46, 0x50)
#define PF_UUID128_DEAD_ZONE_TIME \
    BLE_UUID128_DECLARE(0x66, 0x72, 0x65, 0x77, 0x6F, 0x70, 0x54, 0xB0, \
                        0x67, 0x6E, 0x69, 0x72, 0x02, 0x01, 0x46, 0x50)
#define PF_UUID128_DEAD_ZONE_DISTANCE \
    BLE_UUID128_DECLARE(0x66, 0x72, 0x65, 0x77, 0x6F, 0x70, 0x54, 0xB0, \
                        0x67, 0x6E, 0x69, 0x72, 0x03, 0x01, 0x46, 0x50)
#define PF_UUID128_FIRMWARE_VERSION \
    BLE_UUID128_DECLARE(0x66, 0x72, 0x65, 0x77, 0x6F, 0x70, 0x54, 0xB0, \
                        0x67, 0x6E, 0x69, 0x72, 0x01, 0x02, 0x46, 0x50)
#define PF_UUID128_DIAGNOSTICS \
    BLE_UUID128_DECLARE(0x66, 0x72, 0x65, 0x77, 0x6F, 0x70, 0x54, 0xB0, \
                        0x67, 0x6E, 0x69, 0x72, 0x01, 0x04, 0x46, 0x50)

// --- HID Report Descriptor ---
// Standard mouse: 3 buttons + X + Y + wheel (4-byte report)
static const uint8_t s_hid_report_map[] = {
    0x05, 0x01,       // Usage Page (Generic Desktop)
    0x09, 0x02,       // Usage (Mouse)
    0xA1, 0x01,       // Collection (Application)
    0x09, 0x01,       //   Usage (Pointer)
    0xA1, 0x00,       //   Collection (Physical)
    0x05, 0x09,       //     Usage Page (Button)
    0x19, 0x01,       //     Usage Minimum (1)
    0x29, 0x03,       //     Usage Maximum (3)
    0x15, 0x00,       //     Logical Minimum (0)
    0x25, 0x01,       //     Logical Maximum (1)
    0x95, 0x03,       //     Report Count (3)
    0x75, 0x01,       //     Report Size (1)
    0x81, 0x02,       //     Input (Data, Variable, Absolute) — 3 buttons
    0x95, 0x01,       //     Report Count (1)
    0x75, 0x05,       //     Report Size (5)
    0x81, 0x03,       //     Input (Constant) — 5-bit padding
    0x05, 0x01,       //     Usage Page (Generic Desktop)
    0x09, 0x30,       //     Usage (X)
    0x09, 0x31,       //     Usage (Y)
    0x09, 0x38,       //     Usage (Wheel)
    0x15, 0x81,       //     Logical Minimum (-127)
    0x25, 0x7F,       //     Logical Maximum (127)
    0x75, 0x08,       //     Report Size (8)
    0x95, 0x03,       //     Report Count (3)
    0x81, 0x06,       //     Input (Data, Variable, Relative) — X, Y, wheel
    0xC0,             //   End Collection
    0xC0,             // End Collection
};

// --- HID Information characteristic (bcdHID 1.11, no localization, not boot capable) ---
static const uint8_t s_hid_info[] = { 0x11, 0x01, 0x00, 0x02 };

// --- GATT service definitions ---

static int ble_hid_report_map_access(uint16_t conn_handle, uint16_t attr_handle,
                                     struct ble_gatt_access_ctxt *ctxt, void *arg);
static int ble_hid_report_access(uint16_t conn_handle, uint16_t attr_handle,
                                 struct ble_gatt_access_ctxt *ctxt, void *arg);
static int ble_hid_info_access(uint16_t conn_handle, uint16_t attr_handle,
                               struct ble_gatt_access_ctxt *ctxt, void *arg);
static int ble_pf_config_access(uint16_t conn_handle, uint16_t attr_handle,
                                struct ble_gatt_access_ctxt *ctxt, void *arg);

// HID Report Reference descriptor: Report ID 0, Input
static const uint8_t s_report_ref_input[] = { 0x00, 0x01 };

static const struct ble_gatt_svc_def s_gatt_svcs[] = {
    {
        // HID Service (0x1812)
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BLE_UUID16_DECLARE(0x1812),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                // Report Map characteristic
                .uuid = BLE_UUID16_DECLARE(0x2A4B),
                .access_cb = ble_hid_report_map_access,
                .flags = BLE_GATT_CHR_F_READ,
            },
            {
                // HID Report characteristic (Input — mouse data)
                .uuid = BLE_UUID16_DECLARE(0x2A4D),
                .access_cb = ble_hid_report_access,
                .val_handle = &s_hid_report_handle,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .descriptors = (struct ble_gatt_dsc_def[]) {
                    {
                        // Report Reference descriptor
                        .uuid = BLE_UUID16_DECLARE(0x2908),
                        .att_flags = BLE_ATT_F_READ,
                        .access_cb = ble_hid_report_access,
                    },
                    { 0 }, // terminator
                },
            },
            {
                // HID Information characteristic
                .uuid = BLE_UUID16_DECLARE(0x2A4A),
                .access_cb = ble_hid_info_access,
                .flags = BLE_GATT_CHR_F_READ,
            },
            {
                // Protocol Mode characteristic (Report Protocol = 0x01)
                .uuid = BLE_UUID16_DECLARE(0x2A4E),
                .access_cb = ble_hid_info_access,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE_NO_RSP,
            },
            { 0 }, // terminator
        },
    },
    {
        // Device Information Service (0x180A)
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BLE_UUID16_DECLARE(0x180A),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                // Manufacturer Name
                .uuid = BLE_UUID16_DECLARE(0x2A29),
                .access_cb = ble_hid_info_access,
                .flags = BLE_GATT_CHR_F_READ,
            },
            {
                // Model Number
                .uuid = BLE_UUID16_DECLARE(0x2A24),
                .access_cb = ble_hid_info_access,
                .flags = BLE_GATT_CHR_F_READ,
            },
            {
                // Serial Number
                .uuid = BLE_UUID16_DECLARE(0x2A25),
                .access_cb = ble_hid_info_access,
                .flags = BLE_GATT_CHR_F_READ,
            },
            {
                // Firmware Revision
                .uuid = BLE_UUID16_DECLARE(0x2A26),
                .access_cb = ble_hid_info_access,
                .flags = BLE_GATT_CHR_F_READ,
            },
            {
                // Hardware Revision
                .uuid = BLE_UUID16_DECLARE(0x2A27),
                .access_cb = ble_hid_info_access,
                .flags = BLE_GATT_CHR_F_READ,
            },
            {
                // PnP ID
                .uuid = BLE_UUID16_DECLARE(0x2A50),
                .access_cb = ble_hid_info_access,
                .flags = BLE_GATT_CHR_F_READ,
            },
            { 0 },
        },
    },
    {
        // Battery Service (0x180F)
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BLE_UUID16_DECLARE(0x180F),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                // Battery Level
                .uuid = BLE_UUID16_DECLARE(0x2A19),
                .access_cb = ble_hid_info_access,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
            },
            { 0 },
        },
    },
    {
        // PowerFinger Config Service
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = PF_UUID128_CONFIG_SERVICE,
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = PF_UUID128_DPI,
                .access_cb = ble_pf_config_access,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE,
            },
            {
                .uuid = PF_UUID128_DEAD_ZONE_TIME,
                .access_cb = ble_pf_config_access,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE,
            },
            {
                .uuid = PF_UUID128_DEAD_ZONE_DISTANCE,
                .access_cb = ble_pf_config_access,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE,
            },
            {
                .uuid = PF_UUID128_FIRMWARE_VERSION,
                .access_cb = ble_pf_config_access,
                .flags = BLE_GATT_CHR_F_READ,
            },
            {
                .uuid = PF_UUID128_DIAGNOSTICS,
                .access_cb = ble_pf_config_access,
                .flags = BLE_GATT_CHR_F_READ,
            },
            { 0 },
        },
    },
    { 0 }, // terminator
};

// --- GATT access callbacks ---

static int ble_hid_report_map_access(uint16_t conn_handle, uint16_t attr_handle,
                                     struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    (void)conn_handle; (void)attr_handle; (void)arg;
    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        int rc = os_mbuf_append(ctxt->om, s_hid_report_map, sizeof(s_hid_report_map));
        return (rc == 0) ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
    }
    return BLE_ATT_ERR_UNLIKELY;
}

static int ble_hid_report_access(uint16_t conn_handle, uint16_t attr_handle,
                                 struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    (void)conn_handle; (void)arg;

    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        uint8_t empty_report[4] = { 0 };
        int rc = os_mbuf_append(ctxt->om, empty_report, sizeof(empty_report));
        return (rc == 0) ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
    }
    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_DSC) {
        int rc = os_mbuf_append(ctxt->om, s_report_ref_input, sizeof(s_report_ref_input));
        return (rc == 0) ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
    }
    return BLE_ATT_ERR_UNLIKELY;
}

static int ble_hid_info_access(uint16_t conn_handle, uint16_t attr_handle,
                               struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    (void)conn_handle; (void)attr_handle; (void)arg;

    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        const ble_uuid_t *uuid = ctxt->chr->uuid;
        int rc = 0;

        if (ble_uuid_cmp(uuid, BLE_UUID16_DECLARE(0x2A4A)) == 0) {
            // HID Information
            rc = os_mbuf_append(ctxt->om, s_hid_info, sizeof(s_hid_info));
        } else if (ble_uuid_cmp(uuid, BLE_UUID16_DECLARE(0x2A4E)) == 0) {
            // Protocol Mode: Report Protocol
            uint8_t protocol_mode = 0x01;
            rc = os_mbuf_append(ctxt->om, &protocol_mode, 1);
        } else if (ble_uuid_cmp(uuid, BLE_UUID16_DECLARE(0x2A29)) == 0) {
            // Manufacturer Name
            const char *name = "PowerFinger";
            rc = os_mbuf_append(ctxt->om, name, strlen(name));
        } else if (ble_uuid_cmp(uuid, BLE_UUID16_DECLARE(0x2A24)) == 0) {
            const char *model = ring_identity_model_number();
            rc = os_mbuf_append(ctxt->om, model, strlen(model));
        } else if (ble_uuid_cmp(uuid, BLE_UUID16_DECLARE(0x2A25)) == 0) {
            rc = os_mbuf_append(ctxt->om, s_serial_number, strlen(s_serial_number));
        } else if (ble_uuid_cmp(uuid, BLE_UUID16_DECLARE(0x2A26)) == 0) {
            const char *fw_rev = ring_identity_firmware_revision();
            rc = os_mbuf_append(ctxt->om, fw_rev, strlen(fw_rev));
        } else if (ble_uuid_cmp(uuid, BLE_UUID16_DECLARE(0x2A27)) == 0) {
            const char *hw_rev = ring_identity_hardware_revision();
            rc = os_mbuf_append(ctxt->om, hw_rev, strlen(hw_rev));
        } else if (ble_uuid_cmp(uuid, BLE_UUID16_DECLARE(0x2A50)) == 0) {
            // PnP ID: Bluetooth SIG vendor source (0x02).
            // VID 0x02C4 = Espressif (Bluetooth SIG member company ID).
            // PID/version are project placeholders — replace with USB-IF
            // or Bluetooth SIG assigned values before production.
            uint8_t pnp_id[] = { 0x02, 0xC4, 0x02, 0x01, 0x00, 0x01, 0x00 };
            rc = os_mbuf_append(ctxt->om, pnp_id, sizeof(pnp_id));
        } else if (ble_uuid_cmp(uuid, BLE_UUID16_DECLARE(0x2A19)) == 0) {
            uint8_t level = s_battery_level;
            rc = os_mbuf_append(ctxt->om, &level, sizeof(level));
        }
        return (rc == 0) ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
    }
    if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        // Protocol Mode write (switch between Boot and Report protocol)
        return 0;
    }
    return BLE_ATT_ERR_UNLIKELY;
}

static int ble_append_u8(struct ble_gatt_access_ctxt *ctxt, uint8_t value)
{
    int rc = os_mbuf_append(ctxt->om, &value, sizeof(value));
    return (rc == 0) ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
}

static int ble_append_u16_le(struct ble_gatt_access_ctxt *ctxt, uint16_t value)
{
    uint8_t buf[2] = {
        (uint8_t)(value & 0xFFU),
        (uint8_t)((value >> 8) & 0xFFU),
    };
    int rc = os_mbuf_append(ctxt->om, buf, sizeof(buf));
    return (rc == 0) ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
}

static int ble_append_bytes(struct ble_gatt_access_ctxt *ctxt,
                            const void *data,
                            size_t len)
{
    int rc = os_mbuf_append(ctxt->om, data, len);
    return (rc == 0) ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
}

static int ble_pf_config_access(uint16_t conn_handle, uint16_t attr_handle,
                                struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    (void)conn_handle;
    (void)attr_handle;
    (void)arg;

    const ble_uuid_t *uuid = ctxt->chr->uuid;

    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        uint8_t firmware_version[3] = {0};

        if (ble_uuid_cmp(uuid, PF_UUID128_DPI) == 0) {
            return ble_append_u8(ctxt, ring_settings_get_dpi_multiplier());
        }
        if (ble_uuid_cmp(uuid, PF_UUID128_DEAD_ZONE_TIME) == 0) {
            return ble_append_u16_le(ctxt, ring_settings_get_dead_zone_time_ms());
        }
        if (ble_uuid_cmp(uuid, PF_UUID128_DEAD_ZONE_DISTANCE) == 0) {
            return ble_append_u8(ctxt, ring_settings_get_dead_zone_distance());
        }
        if (ble_uuid_cmp(uuid, PF_UUID128_FIRMWARE_VERSION) == 0) {
            ring_identity_firmware_version(firmware_version);
            return ble_append_bytes(ctxt, firmware_version, sizeof(firmware_version));
        }
        if (ble_uuid_cmp(uuid, PF_UUID128_DIAGNOSTICS) == 0) {
            uint8_t snapshot[HAL_BLE_DIAGNOSTIC_MAX_LEN];
            portENTER_CRITICAL(&s_diagnostic_lock);
            size_t length = s_diagnostic_payload_len;
            memcpy(snapshot, s_diagnostic_payload, length);
            portEXIT_CRITICAL(&s_diagnostic_lock);
            return ble_append_bytes(ctxt, snapshot, length);
        }
        return BLE_ATT_ERR_UNLIKELY;
    }

    if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        size_t value_len = OS_MBUF_PKTLEN(ctxt->om);

        if (ble_uuid_cmp(uuid, PF_UUID128_DPI) == 0) {
            uint8_t value = 0;

            if (value_len != sizeof(value) ||
                os_mbuf_copydata(ctxt->om, 0, sizeof(value), &value) != 0) {
                return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
            }
            return (ring_settings_set_dpi_multiplier(value) == HAL_OK)
                ? 0
                : BLE_ATT_ERR_VALUE_NOT_ALLOWED;
        }

        if (ble_uuid_cmp(uuid, PF_UUID128_DEAD_ZONE_TIME) == 0) {
            uint8_t buf[2] = {0};
            uint16_t value = 0;

            if (value_len != sizeof(buf) ||
                os_mbuf_copydata(ctxt->om, 0, sizeof(buf), buf) != 0) {
                return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
            }

            value = (uint16_t)buf[0] | ((uint16_t)buf[1] << 8);
            return (ring_settings_set_dead_zone_time_ms(value) == HAL_OK)
                ? 0
                : BLE_ATT_ERR_VALUE_NOT_ALLOWED;
        }

        if (ble_uuid_cmp(uuid, PF_UUID128_DEAD_ZONE_DISTANCE) == 0) {
            uint8_t value = 0;

            if (value_len != sizeof(value) ||
                os_mbuf_copydata(ctxt->om, 0, sizeof(value), &value) != 0) {
                return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
            }
            return (ring_settings_set_dead_zone_distance(value) == HAL_OK)
                ? 0
                : BLE_ATT_ERR_VALUE_NOT_ALLOWED;
        }

        return BLE_ATT_ERR_UNLIKELY;
    }

    return BLE_ATT_ERR_UNLIKELY;
}

// --- GAP event handler ---

static void notify_app(hal_ble_event_t type)
{
    if (s_app_cb) {
        hal_ble_event_data_t evt = { .type = type };
        s_app_cb(&evt, s_app_cb_arg);
    }
}

static void notify_app_conn_interval(hal_ble_event_t type, uint16_t conn_interval_1_25ms)
{
    if (s_app_cb) {
        hal_ble_event_data_t evt = {
            .type = type,
            .data.conn_params.conn_interval_1_25ms = conn_interval_1_25ms,
        };
        s_app_cb(&evt, s_app_cb_arg);
    }
}


static int ble_gap_event_handler(struct ble_gap_event *event, void *arg)
{
    (void)arg;

    switch (event->type) {
    case BLE_GAP_EVENT_CONNECT:
        if (event->connect.status == 0) {
            s_conn_handle = event->connect.conn_handle;
            ESP_LOGI(TAG, "connected, handle=%d", s_conn_handle);
            uint16_t conn_interval_1_25ms = 0;

            struct ble_gap_conn_desc desc;
            if (ble_gap_conn_find(s_conn_handle, &desc) == 0) {
                conn_interval_1_25ms = desc.conn_itvl;
            }

            // Request encryption (triggers bonding).
            // H3: log on failure; connection proceeds but some centrals
            // may reject unencrypted HID notifications.
            {
                int sec_rc = ble_gap_security_initiate(s_conn_handle);
                if (sec_rc != 0) {
                    ESP_LOGW(TAG, "security initiate failed (rc=%d), "
                             "proceeding without encryption", sec_rc);
                }
            }

            notify_app_conn_interval(HAL_BLE_EVT_CONNECTED, conn_interval_1_25ms);
        } else {
            ESP_LOGW(TAG, "connection failed, status=%d", event->connect.status);
            s_hid_subscribed = false;
            s_conn_handle = BLE_HS_CONN_HANDLE_NONE;
            // Do NOT auto-advertise here — let the state machine decide.
            // The app callback will receive DISCONNECTED and determine
            // whether to re-advertise or enter deep sleep.
            notify_app(HAL_BLE_EVT_DISCONNECTED);
        }
        break;

    case BLE_GAP_EVENT_DISCONNECT:
        ESP_LOGI(TAG, "disconnected, reason=%d", event->disconnect.reason);
        s_conn_handle = BLE_HS_CONN_HANDLE_NONE;
        s_hid_subscribed = false;
        notify_app(HAL_BLE_EVT_DISCONNECTED);
        // Do NOT auto-advertise — state machine controls advertising lifecycle
        break;

    case BLE_GAP_EVENT_ENC_CHANGE:
        if (event->enc_change.status == 0) {
            ESP_LOGI(TAG, "encryption enabled (bonded)");
            notify_app(HAL_BLE_EVT_BOND_RESTORED);
        } else {
            // Bond asymmetry: host deleted the bond but ring still has it.
            // Delete stale bond and re-advertise for fresh pairing.
            ESP_LOGW(TAG, "encryption failed (status=%d), clearing stale bond",
                     event->enc_change.status);
            // Look up the actual peer address — a zeroed address would fail
            // to match and leave the stale bond in place, causing a
            // permanent reconnection failure loop.
            struct ble_gap_conn_desc enc_desc;
            if (ble_gap_conn_find(s_conn_handle, &enc_desc) == 0) {
                ble_store_util_delete_peer(&enc_desc.peer_id_addr);
            } else {
                // Stale handle — delete all bonds as fallback
                ESP_LOGW(TAG, "conn_find failed, deleting all bonds");
                ble_delete_all_bonds();
            }
            ble_gap_terminate(s_conn_handle, BLE_ERR_AUTH_FAIL);
            notify_app(HAL_BLE_EVT_BOND_FAILED);
        }
        break;

    case BLE_GAP_EVENT_REPEAT_PAIRING: {
        // Delete old bond and allow re-pairing.
        // C3 fix: check ble_gap_conn_find return — on failure, desc is
        // uninitialized and delete_peer would operate on stack garbage.
        struct ble_gap_conn_desc desc;
        if (ble_gap_conn_find(event->repeat_pairing.conn_handle, &desc) == 0) {
            ble_store_util_delete_peer(&desc.peer_id_addr);
        } else {
            ESP_LOGW(TAG, "repeat pairing: conn_find failed, deleting all bonds");
            ble_delete_all_bonds();
        }
        return BLE_GAP_REPEAT_PAIRING_RETRY;
    }

    case BLE_GAP_EVENT_CONN_UPDATE:
        if (event->conn_update.conn_handle != s_conn_handle) {
            ESP_LOGW(TAG, "ignoring conn update for stale handle=%d",
                     event->conn_update.conn_handle);
            break;
        }
        if (event->conn_update.status == 0) {
            struct ble_gap_conn_desc desc;
            if (ble_gap_conn_find(event->conn_update.conn_handle, &desc) != 0) {
                ESP_LOGW(TAG, "ignoring conn update for stale/unknown handle=%d",
                         event->conn_update.conn_handle);
                break;
            }
            ESP_LOGI(TAG, "conn params updated: interval=%d",
                     desc.conn_itvl);
            notify_app_conn_interval(HAL_BLE_EVT_CONN_PARAMS_UPDATED, desc.conn_itvl);
        } else {
            ESP_LOGW(TAG, "conn param update rejected");
            notify_app(HAL_BLE_EVT_CONN_PARAMS_REJECTED);
        }
        break;

    case BLE_GAP_EVENT_ADV_COMPLETE:
        ESP_LOGI(TAG, "advertising complete");
        break;

    case BLE_GAP_EVENT_SUBSCRIBE:
        if (event->subscribe.conn_handle == s_conn_handle &&
            event->subscribe.attr_handle == s_hid_report_handle) {
            s_hid_subscribed = event->subscribe.cur_notify;
        }
        break;

    case BLE_GAP_EVENT_MTU:
        ESP_LOGI(TAG, "MTU updated: %d", event->mtu.value);
        break;

    default:
        break;
    }

    return 0;
}

// --- Advertising ---

// Returns 0 on success, NimBLE error code on failure
static int start_advertising(uint32_t timeout_ms)
{
    struct ble_gap_adv_params adv_params = {
        .conn_mode = BLE_GAP_CONN_MODE_UND,
        .disc_mode = BLE_GAP_DISC_MODE_GEN,
        .itvl_min = 0x20,   // 20ms
        .itvl_max = 0x40,   // 40ms
    };

    struct ble_hs_adv_fields fields = { 0 };
    fields.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;
    fields.tx_pwr_lvl_is_present = 1;
    fields.tx_pwr_lvl = BLE_HS_ADV_TX_PWR_LVL_AUTO;
    // Advertise HID service UUID (0x1812) so hub can find us
    ble_uuid16_t hid_uuid = BLE_UUID16_INIT(0x1812);
    fields.uuids16 = &hid_uuid;
    fields.num_uuids16 = 1;
    fields.uuids16_is_complete = 1;
    fields.svc_data_uuid16 = s_powerfinger_service_data;
    fields.svc_data_uuid16_len = sizeof(s_powerfinger_service_data);

    int adv_rc = ble_gap_adv_set_fields(&fields);
    if (adv_rc != 0) {
        ESP_LOGE(TAG, "ble_gap_adv_set_fields failed: %d (adv data too large?)", adv_rc);
        return adv_rc;
    }

    // The fixed fields take 18 bytes. A complete R30 name would push the
    // advertisement to 35 bytes. Put the name with the mouse appearance.
    struct ble_hs_adv_fields rsp_fields = { 0 };
    rsp_fields.name = (uint8_t *)s_device_name;
    rsp_fields.name_len = strlen(s_device_name);
    rsp_fields.name_is_complete = 1;
    rsp_fields.appearance = 0x03C2;
    rsp_fields.appearance_is_present = 1;
    int rsp_rc = ble_gap_adv_rsp_set_fields(&rsp_fields);
    if (rsp_rc != 0) {
        ESP_LOGE(TAG, "ble_gap_adv_rsp_set_fields failed: %d", rsp_rc);
        return rsp_rc;
    }

    int32_t timeout = timeout_ms ? (int32_t)timeout_ms : BLE_HS_FOREVER;
    int rc = ble_gap_adv_start(
        BLE_OWN_ADDR_PUBLIC, NULL, timeout,
        &adv_params, ble_gap_event_handler, NULL
    );
    if (rc != 0 && rc != BLE_HS_EALREADY) {
        ESP_LOGE(TAG, "advertising start failed: %d", rc);
    }
    return (rc == BLE_HS_EALREADY) ? 0 : rc;
}

// --- NimBLE host callbacks ---

static void ble_on_sync(void)
{
    ESP_LOGI(TAG, "BLE host synced");

    // Use best available address
    int rc = ble_hs_util_ensure_addr(0);
    if (rc != 0) {
        ESP_LOGE(TAG, "ble_hs_util_ensure_addr failed: %d", rc);
        return;
    }

    xEventGroupSetBits(s_host_events, HOST_READY_BIT);
}

static void ble_on_reset(int reason)
{
    ESP_LOGE(TAG, "BLE host reset, reason=%d", reason);
    xEventGroupClearBits(s_host_events, HOST_READY_BIT);
    s_hid_subscribed = false;
    s_conn_handle = BLE_HS_CONN_HANDLE_NONE;
    // Reset cancels advertising as well as established links.
    notify_app(HAL_BLE_EVT_DISCONNECTED);
}

static void ble_host_task(void *param)
{
    (void)param;
    nimble_port_run();
    nimble_port_freertos_deinit();
}

static int ble_delete_all_bonds(void)
{
    int rc = ble_store_util_delete_all(BLE_STORE_OBJ_TYPE_OUR_SEC, NULL);
    if (rc != 0) {
        return rc;
    }

    rc = ble_store_util_delete_all(BLE_STORE_OBJ_TYPE_PEER_SEC, NULL);
    if (rc != 0) {
        return rc;
    }

    rc = ble_store_util_delete_all(BLE_STORE_OBJ_TYPE_CCCD, NULL);
    if (rc != 0) {
        return rc;
    }

#if MYNEWT_VAL(ENC_ADV_DATA)
    rc = ble_store_util_delete_all(BLE_STORE_OBJ_TYPE_ENC_ADV_DATA, NULL);
    if (rc != 0) {
        return rc;
    }
#endif

    rc = ble_store_util_delete_all(BLE_STORE_OBJ_TYPE_PEER_ADDR, NULL);
    if (rc != 0) {
        return rc;
    }

#ifdef BLE_STORE_OBJ_TYPE_PEER_DEV_REC
    rc = ble_store_util_delete_all(BLE_STORE_OBJ_TYPE_PEER_DEV_REC, NULL);
    if (rc != 0) {
        return rc;
    }
#endif

#ifdef BLE_STORE_OBJ_TYPE_LOCAL_IRK
    rc = ble_store_util_delete_all(BLE_STORE_OBJ_TYPE_LOCAL_IRK, NULL);
    if (rc != 0) {
        return rc;
    }
#endif

#ifdef BLE_STORE_OBJ_TYPE_CSFC
    rc = ble_store_util_delete_all(BLE_STORE_OBJ_TYPE_CSFC, NULL);
    if (rc != 0) {
        return rc;
    }
#endif

    return 0;
}

// --- Public API ---

hal_status_t hal_ble_init(const char *device_name, hal_ble_event_cb_t cb, void *arg)
{
    // Scan response reserves four bytes for appearance and two for name framing.
    if (device_name && strlen(device_name) > BLE_HS_ADV_MAX_SZ - 6) {
        return HAL_ERR_INVALID_ARG;
    }
    s_host_events = xEventGroupCreateStatic(&s_host_events_storage);
    s_app_cb = cb;
    s_app_cb_arg = arg;
    if (device_name) {
        s_device_name = device_name;
    }

    uint8_t bt_mac[6] = {0};
    esp_err_t mac_rc = esp_read_mac(bt_mac, ESP_MAC_BT);
    if (mac_rc == ESP_OK) {
        if (ring_identity_format_serial(bt_mac,
                                        s_serial_number,
                                        sizeof(s_serial_number)) != HAL_OK) {
            strncpy(s_serial_number, "UNKNOWN", sizeof(s_serial_number) - 1);
            s_serial_number[sizeof(s_serial_number) - 1] = '\0';
        }
    } else {
        ESP_LOGW(TAG, "esp_read_mac failed: %s", esp_err_to_name(mac_rc));
        strncpy(s_serial_number, "UNKNOWN", sizeof(s_serial_number) - 1);
        s_serial_number[sizeof(s_serial_number) - 1] = '\0';
    }

    esp_err_t ret = nimble_port_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "nimble_port_init failed: %s", esp_err_to_name(ret));
        return HAL_ERR_IO;
    }

    // Configure NimBLE host
    ble_hs_cfg.reset_cb = ble_on_reset;
    ble_hs_cfg.sync_cb = ble_on_sync;
    ble_hs_cfg.store_status_cb = ble_store_util_status_rr;

    // Security: bonding, no MITM (NoInputNoOutput), secure connections preferred
    ble_hs_cfg.sm_bonding = 1;
    ble_hs_cfg.sm_mitm = 0;
    ble_hs_cfg.sm_sc = 1;
    ble_hs_cfg.sm_our_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
    ble_hs_cfg.sm_their_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
    ble_hs_cfg.sm_io_cap = BLE_SM_IO_CAP_NO_IO;

    // Register GATT services
    ble_svc_gap_init();
    ble_svc_gatt_init();

    int rc = ble_gatts_count_cfg(s_gatt_svcs);
    if (rc != 0) {
        ESP_LOGE(TAG, "ble_gatts_count_cfg failed: %d", rc);
        return HAL_ERR_IO;
    }
    rc = ble_gatts_add_svcs(s_gatt_svcs);
    if (rc != 0) {
        ESP_LOGE(TAG, "ble_gatts_add_svcs failed: %d", rc);
        return HAL_ERR_IO;
    }

    // Set device name
    if (ble_svc_gap_device_name_set(s_device_name) != 0) return HAL_ERR_IO;

    // Set appearance: HID Mouse
    ble_svc_gap_device_appearance_set(0x03C2);

    // Initialize NimBLE bond store
    ble_store_config_init();

    // Start NimBLE host task
    nimble_port_freertos_init(ble_host_task);

    ESP_LOGI(TAG, "BLE HID initialized as '%s'", s_device_name);
    return HAL_OK;
}

hal_status_t hal_ble_start_advertising(uint32_t timeout_ms)
{
    if (timeout_ms > INT32_MAX) return HAL_ERR_INVALID_ARG;
    EventBits_t events = xEventGroupWaitBits(s_host_events, HOST_READY_BIT,
                                             pdFALSE, pdTRUE, pdMS_TO_TICKS(HOST_SYNC_TIMEOUT_MS));
    if (!(events & HOST_READY_BIT)) return HAL_ERR_TIMEOUT;
    if (ble_gap_adv_active()) return HAL_OK;
    int rc = start_advertising(timeout_ms);
    return (rc == 0) ? HAL_OK : HAL_ERR_IO;
}

hal_status_t hal_ble_stop_advertising(void)
{
    int rc = ble_gap_adv_stop();
    return (rc == 0 || rc == BLE_HS_EALREADY) ? HAL_OK : HAL_ERR_IO;
}

hal_status_t hal_ble_send_mouse_report(const hal_hid_mouse_report_t *report)
{
    uint16_t handle = s_conn_handle;
    if (handle == BLE_HS_CONN_HANDLE_NONE || !s_hid_subscribed) {
        return HAL_ERR_BUSY;
    }
    if (!report) return HAL_ERR_INVALID_ARG;
    if (s_hid_report_handle == 0) return HAL_ERR_IO;

    // Build 4-byte HID report: [buttons, dx, dy, wheel]
    uint8_t buf[4] = {
        report->buttons,
        (uint8_t)report->dx,
        (uint8_t)report->dy,
        (uint8_t)report->wheel,
    };

    struct os_mbuf *om = ble_hs_mbuf_from_flat(buf, sizeof(buf));
    if (!om) return HAL_ERR_NO_MEM;

    int rc = ble_gatts_notify_custom(handle, s_hid_report_handle, om);
    if (rc != 0) {
        ESP_LOGW(TAG, "HID notify failed: %d", rc);
        return HAL_ERR_IO;
    }

    return HAL_OK;
}

hal_status_t hal_ble_request_conn_params(uint16_t min_1_25ms, uint16_t max_1_25ms)
{
    uint16_t handle = s_conn_handle;
    if (handle == BLE_HS_CONN_HANDLE_NONE) return HAL_ERR_BUSY;

    struct ble_gap_upd_params params = {
        .itvl_min = min_1_25ms,
        .itvl_max = max_1_25ms,
        .latency = 0,
        .supervision_timeout = BLE_SUPERVISION_TIMEOUT,
        .min_ce_len = 0,
        .max_ce_len = 0,
    };

    int rc = ble_gap_update_params(handle, &params);
    if (rc != 0) {
        ESP_LOGW(TAG, "conn param update request failed: %d", rc);
        if (rc == BLE_HS_EBUSY || rc == BLE_HS_EALREADY || rc == BLE_HS_ENOTCONN) {
            return HAL_ERR_BUSY;
        }
        if (rc == BLE_HS_EREJECT) {
            return HAL_ERR_REJECTED;
        }
        return HAL_ERR_IO;
    }
    return HAL_OK;
}

hal_status_t hal_ble_delete_all_bonds(void)
{
    int rc = ble_delete_all_bonds();
    return (rc == 0) ? HAL_OK : HAL_ERR_IO;
}

void hal_ble_set_battery_level(uint8_t level_percent)
{
    s_battery_level = (level_percent > 100) ? 100 : level_percent;
}

void hal_ble_set_diagnostic_payload(const uint8_t *data, size_t len)
{
    if (!data) len = 0;
    if (len > sizeof(s_diagnostic_payload)) len = sizeof(s_diagnostic_payload);
    portENTER_CRITICAL(&s_diagnostic_lock);
    if (len) memcpy(s_diagnostic_payload, data, len);
    s_diagnostic_payload_len = len;
    portEXIT_CRITICAL(&s_diagnostic_lock);
}

bool hal_ble_is_connected(void)
{
    return s_conn_handle != BLE_HS_CONN_HANDLE_NONE;
}
