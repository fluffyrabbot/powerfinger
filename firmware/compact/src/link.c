// SPDX-License-Identifier: MIT
// A single transient, encrypted bench session. No stored pairing or tuning.
#include "link.h"
#include <errno.h>
#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/bluetooth/uuid.h>

#define PF_UUID(n) BT_UUID_128_ENCODE(0x50463200U + (n), 0x6d33, 0x478a, 0x8143, 0x775740ed6192ULL)
#define PF_READ BT_GATT_PERM_READ_ENCRYPT
#define PF_WRITE BT_GATT_PERM_WRITE_ENCRYPT

BUILD_ASSERT(CONFIG_BT_MAX_CONN == 1);
static struct k_spinlock lock;
static struct bt_conn *peer;
static bool secure, subscribed, suspended, tuned;
static uint32_t revision;
static struct pf_profile settings;
static uint8_t snapshot[PF_SNAPSHOT_BYTES];
static atomic_t advertise, fatal;
#if defined(CONFIG_PF_POINTER_TEST)
static uint8_t last_button;
#endif

static void invalidate(void)
{
    // Caller holds lock. Do not carry permission over a change of peer or subscription.
    tuned = false;
    memset(snapshot, 0, sizeof(snapshot));
#if defined(CONFIG_PF_POINTER_TEST)
    last_button = 0;
#endif
    settings = (struct pf_profile){0};
    revision++;
}

struct pf_session pf_session_get(void)
{
    k_spinlock_key_t key = k_spin_lock(&lock);
    bool active = peer && secure && !suspended;
    bool hid = IS_ENABLED(CONFIG_PF_POINTER_TEST);
    struct pf_session session = {
        .generation = revision,
        .capture = active && IS_ENABLED(CONFIG_PF_HEAD_TEST) && (!hid || (subscribed && tuned)),
        .notify = active && hid && subscribed,
        .profile = settings,
    };
    k_spin_unlock(&lock, key);
    return session;
}

void pf_publish(uint32_t generation, const uint8_t data[PF_SNAPSHOT_BYTES])
{
    k_spinlock_key_t key = k_spin_lock(&lock);
    if (revision == generation && peer && secure) {
        memcpy(snapshot, data, sizeof(snapshot));
    }
    k_spin_unlock(&lock, key);
}

static ssize_t read_status(struct bt_conn *conn, const struct bt_gatt_attr *attr, void *buf,
                           uint16_t len, uint16_t offset)
{
    uint8_t local[PF_SNAPSHOT_BYTES];
    k_spinlock_key_t key = k_spin_lock(&lock);
    bool ready = peer == conn && secure && snapshot[0] != 0;
    if (ready) {
        memcpy(local, snapshot, sizeof(local));
    }
    k_spin_unlock(&lock, key);
    if (!ready) {
        return BT_GATT_ERR(BT_ATT_ERR_UNLIKELY);
    }
    return bt_gatt_attr_read(conn, attr, buf, len, offset, local, sizeof(local));
}

#if defined(CONFIG_PF_POINTER_TEST)
#include "hid_mouse.h"

static ssize_t write_profile(struct bt_conn *conn, const struct bt_gatt_attr *attr, const void *buf,
                             uint16_t len, uint16_t offset, uint8_t flags)
{
    ARG_UNUSED(attr);
    struct pf_profile profile;
    if (offset || flags) {
        return BT_GATT_ERR(BT_ATT_ERR_NOT_SUPPORTED);
    }
    bool stop = len == 1 && *(const uint8_t *)buf == 0;
    if (!stop && !pf_decode(&profile, buf, len)) {
        return BT_GATT_ERR(BT_ATT_ERR_VALUE_NOT_ALLOWED);
    }
    k_spinlock_key_t key = k_spin_lock(&lock);
    bool allowed = peer == conn && secure && (stop || (subscribed && !suspended));
    if (allowed) {
        invalidate();
        if (!stop) {
            settings = profile;
            tuned = true;
        }
    }
    k_spin_unlock(&lock, key);
    pf_wake();
    return allowed ? len : BT_GATT_ERR(BT_ATT_ERR_WRITE_NOT_PERMITTED);
}

#define PROFILE_ENTRY BT_GATT_CHARACTERISTIC(BT_UUID_DECLARE_128(PF_UUID(2)), \
    BT_GATT_CHRC_WRITE, PF_WRITE, NULL, write_profile, NULL),

static const uint8_t reference[] = {0, 1}; // no report ID, input
static ssize_t read_hid(struct bt_conn *conn, const struct bt_gatt_attr *attr, void *buf,
                        uint16_t len, uint16_t offset)
{
    uint8_t current[PF_REPORT_BYTES] = {0};
    const void *bytes = attr->user_data;
    size_t size;
    if (bytes == s_hid_report_map) {
        size = sizeof(s_hid_report_map);
    } else if (bytes == s_hid_info) {
        size = sizeof(s_hid_info);
    } else if (bytes == reference) {
        size = sizeof(reference);
    } else {
        k_spinlock_key_t key = k_spin_lock(&lock);
        current[0] = (peer == conn && tuned) ? last_button : 0;
        k_spin_unlock(&lock, key);
        bytes = current; // relative movement must never be replayed on read
        size = sizeof(current);
    }
    return bt_gatt_attr_read(conn, attr, buf, len, offset, bytes, size);
}

static void ccc(const struct bt_gatt_attr *attr, uint16_t value)
{
    ARG_UNUSED(attr);
    k_spinlock_key_t key = k_spin_lock(&lock);
    subscribed = value == BT_GATT_CCC_NOTIFY;
    invalidate();
    k_spin_unlock(&lock, key);
    pf_wake();
}

static ssize_t control(struct bt_conn *conn, const struct bt_gatt_attr *attr, const void *buf,
                       uint16_t len, uint16_t offset, uint8_t flags)
{
    ARG_UNUSED(attr);
    ARG_UNUSED(flags);
    if (offset || len != 1 || *(const uint8_t *)buf > 1) {
        return BT_GATT_ERR(BT_ATT_ERR_VALUE_NOT_ALLOWED);
    }
    k_spinlock_key_t key = k_spin_lock(&lock);
    if (peer == conn) {
        suspended = *(const uint8_t *)buf == 0;
        invalidate();
    }
    k_spin_unlock(&lock, key);
    pf_wake();
    return len;
}

BT_GATT_SERVICE_DEFINE(mouse,
    BT_GATT_PRIMARY_SERVICE(BT_UUID_HIDS),
    BT_GATT_CHARACTERISTIC(BT_UUID_HIDS_INFO, BT_GATT_CHRC_READ,
                           PF_READ, read_hid, NULL, (void *)s_hid_info),
    BT_GATT_CHARACTERISTIC(BT_UUID_HIDS_REPORT_MAP, BT_GATT_CHRC_READ,
                           PF_READ, read_hid, NULL, (void *)s_hid_report_map),
    BT_GATT_CHARACTERISTIC(BT_UUID_HIDS_REPORT, BT_GATT_CHRC_READ | BT_GATT_CHRC_NOTIFY,
                           PF_READ, read_hid, NULL, NULL),
    BT_GATT_CCC(ccc, PF_READ | PF_WRITE),
    BT_GATT_DESCRIPTOR(BT_UUID_HIDS_REPORT_REF, PF_READ, read_hid, NULL, (void *)reference),
    BT_GATT_CHARACTERISTIC(BT_UUID_HIDS_CTRL_POINT, BT_GATT_CHRC_WRITE_WITHOUT_RESP,
                           PF_WRITE, NULL, control, NULL)
);

// Only one report in flight. System workqueue GATT notifications return an
// error on exhausted ATT buffers instead of blocking acquisition indefinitely.
static struct {
    uint32_t generation, contact;
    uint8_t bytes[PF_REPORT_BYTES];
} pending;
static atomic_t busy, rejected;
static uint32_t queued_at;

static void finished(struct bt_conn *conn, void *arg)
{
    ARG_UNUSED(conn);
    ARG_UNUSED(arg);
    atomic_clear(&busy);
    pf_wake();
}

static void notify(struct k_work *work)
{
    ARG_UNUSED(work);
    k_spinlock_key_t key = k_spin_lock(&lock);
    bool valid = revision == pending.generation && peer && secure && subscribed && !suspended;
    struct bt_conn *dest = valid ? bt_conn_ref(peer) : NULL;
    k_spin_unlock(&lock, key);
    if (!dest) {
        atomic_clear(&busy);
        pf_wake();
        return;
    }
    if (k_uptime_get_32() - queued_at >= PF_BACKLOG_MS) {
        atomic_set(&rejected, -ETIMEDOUT);
        atomic_clear(&busy);
        bt_conn_unref(dest);
        pf_wake();
        return;
    }
    uint8_t data[PF_REPORT_BYTES];
    memcpy(data, pending.bytes, sizeof(data));
    uint32_t generation = pending.generation;
    if (pending.contact != pf_contact_generation()) {
        data[1] = data[2] = 0;
    }
    struct bt_gatt_notify_params params = {
        .uuid = BT_UUID_HIDS_REPORT, .data = data, .len = sizeof(data), .func = finished,
    };
    int rc = bt_gatt_notify_cb(dest, &params);
    if (rc == 0) {
        key = k_spin_lock(&lock);
        if (revision == generation) {
            last_button = data[0];
        }
        k_spin_unlock(&lock, key);
    } else {
        atomic_set(&rejected, rc);
        atomic_clear(&busy);
        pf_wake();
    }
    bt_conn_unref(dest);
}

static K_WORK_DEFINE(tx, notify);

int pf_offer(uint32_t generation, uint32_t contact, const uint8_t report[PF_REPORT_BYTES])
{
    if (!atomic_cas(&busy, 0, 1)) {
        return -EAGAIN;
    }
    queued_at = k_uptime_get_32();
    pending.generation = generation;
    pending.contact = contact;
    memcpy(pending.bytes, report, sizeof(pending.bytes));
    int rc = k_work_submit(&tx);
    if (rc <= 0) {
        atomic_clear(&busy);
        return rc < 0 ? rc : -EIO;
    }
    return 0;
}
#else
#define PROFILE_ENTRY
int pf_offer(uint32_t generation, uint32_t contact, const uint8_t report[PF_REPORT_BYTES])
{
    ARG_UNUSED(generation);
    ARG_UNUSED(contact);
    ARG_UNUSED(report);
    return -ENOTSUP;
}
#endif

BT_GATT_SERVICE_DEFINE(diagnostics,
    BT_GATT_PRIMARY_SERVICE(BT_UUID_DECLARE_128(PF_UUID(0))),
    BT_GATT_CHARACTERISTIC(BT_UUID_DECLARE_128(PF_UUID(1)), BT_GATT_CHRC_READ,
                           PF_READ, read_status, NULL, NULL),
    PROFILE_ENTRY
);

static void disconnected(struct bt_conn *conn, uint8_t reason)
{
    ARG_UNUSED(reason);
    k_spinlock_key_t key = k_spin_lock(&lock);
    struct bt_conn *old = peer == conn ? peer : NULL;
    if (old) {
        peer = NULL;
        subscribed = secure = suspended = false;
        invalidate();
    }
    k_spin_unlock(&lock, key);
    if (old) {
        bt_conn_unref(old);
    }
    pf_wake();
}

static void recycled(void)
{
    atomic_set(&advertise, 1);
    pf_wake();
}

static void security_changed(struct bt_conn *conn, bt_security_t level, enum bt_security_err err)
{
    k_spinlock_key_t key = k_spin_lock(&lock);
    if (peer == conn) {
        secure = !err && level >= BT_SECURITY_L2;
        invalidate();
    }
    k_spin_unlock(&lock, key);
    pf_wake();
}

static void connected(struct bt_conn *conn, uint8_t err)
{
    if (err) {
        return; // recycled restarts advertising
    }
    k_spinlock_key_t key = k_spin_lock(&lock);
    peer = bt_conn_ref(conn);
    invalidate();
    k_spin_unlock(&lock, key);
    int rc = bt_conn_set_security(conn, BT_SECURITY_L2);
    if (rc && rc != -EALREADY) {
        rc = bt_conn_disconnect(conn, BT_HCI_ERR_REMOTE_USER_TERM_CONN);
        if (rc && rc != -ENOTCONN) {
            atomic_set(&fatal, rc);
        }
    }
    pf_wake();
}

BT_CONN_CB_DEFINE(events) = {
    .connected = connected,
    .disconnected = disconnected,
    .recycled = recycled,
    .security_changed = security_changed,
};

int pf_link_service(void)
{
    if (atomic_get(&fatal)) {
        return (int)atomic_get(&fatal);
    }
#if defined(CONFIG_PF_POINTER_TEST)
    // Fail closed on a stuck or refused delivery, including an unconfirmed up.
    if (atomic_get(&rejected)) {
        return (int)atomic_get(&rejected);
    }
    if (atomic_get(&busy) && k_uptime_get_32() - queued_at > 500U) {
        return -ETIMEDOUT;
    }
#endif
    if (!atomic_cas(&advertise, 1, 0)) {
        return 0;
    }
    const struct bt_data ad[] = {
        BT_DATA_BYTES(BT_DATA_FLAGS, BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR),
#if defined(CONFIG_PF_POINTER_TEST)
        BT_DATA_BYTES(BT_DATA_UUID16_ALL, BT_UUID_16_ENCODE(BT_UUID_HIDS_VAL)),
#endif
        BT_DATA_BYTES(BT_DATA_UUID128_ALL, PF_UUID(0)),
    };
    static const struct bt_data name[] = {
        BT_DATA(BT_DATA_NAME_COMPLETE, CONFIG_BT_DEVICE_NAME, sizeof(CONFIG_BT_DEVICE_NAME) - 1),
    };
    return bt_le_adv_start(BT_LE_ADV_CONN_FAST_2, ad, ARRAY_SIZE(ad), name, ARRAY_SIZE(name));
}

int pf_link_start(void)
{
    int rc = bt_enable(NULL);
    if (!rc) {
        atomic_set(&advertise, 1);
    }
    return rc;
}
