#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/gap.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/bluetooth/uuid.h>

/* Compteur pour les données */
static uint8_t counter = 0;

/* UUID Service personnalisé : 12345678-1234-5678-1234-56789abcdef0 */
#define BT_UUID_CUSTOM_SERVICE \
    BT_UUID_DECLARE_128(BT_UUID_128_ENCODE(0x12345678, 0x1234, 0x5678, 0x1234, 0x56789abcdef0))

/* UUID Characteristic : 12345678-1234-5678-1234-56789abcdef1 */
#define BT_UUID_CUSTOM_CHAR \
    BT_UUID_DECLARE_128(BT_UUID_128_ENCODE(0x12345678, 0x1234, 0x5678, 0x1234, 0x56789abcdef1))

static struct bt_conn *current_conn = NULL;
static bool notify_enabled = false;

/* Callback pour les notifications activées/désactivées */
static void ccc_changed(const struct bt_gatt_attr *attr, uint16_t value)
{
    notify_enabled = (value == BT_GATT_CCC_NOTIFY);
    printk("Notifications %s\n", notify_enabled ? "ENABLED" : "DISABLED");
}

/* Service GATT */
BT_GATT_SERVICE_DEFINE(test_service,
    BT_GATT_PRIMARY_SERVICE(BT_UUID_CUSTOM_SERVICE),
    BT_GATT_CHARACTERISTIC(BT_UUID_CUSTOM_CHAR,
                          BT_GATT_CHRC_READ | BT_GATT_CHRC_NOTIFY,
                          BT_GATT_PERM_READ,
                          NULL, NULL, &counter),
    BT_GATT_CCC(ccc_changed, BT_GATT_PERM_READ | BT_GATT_PERM_WRITE),
);

/* Callback de connexion */
static void connected(struct bt_conn *conn, uint8_t err)
{
    char addr[BT_ADDR_LE_STR_LEN];
    bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));

    if (err) {
        printk("Connection FAILED: err %u\n", err);
        return;
    }

    printk("✓ CONNECTED: %s\n", addr);
    current_conn = bt_conn_ref(conn);
}

/* Callback de déconnexion */
static void disconnected(struct bt_conn *conn, uint8_t reason)
{
    char addr[BT_ADDR_LE_STR_LEN];
    bt_addr_le_to_str(bt_conn_get_dst(conn), addr, sizeof(addr));

    printk("✗ DISCONNECTED: %s (reason %u)\n", addr, reason);

    if (current_conn) {
        bt_conn_unref(current_conn);
        current_conn = NULL;
    }
    notify_enabled = false;
}

BT_CONN_CB_DEFINE(conn_callbacks) = {
    .connected = connected,
    .disconnected = disconnected,
};

/* Advertising data */
static const struct bt_data ad[] = {
    BT_DATA_BYTES(BT_DATA_FLAGS, (BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR)),
    BT_DATA_BYTES(BT_DATA_NAME_COMPLETE, 'E', 'S', 'P', '3', '2', 'T', 'e', 's', 't'),
};

int main(void)
{
    int err;
    
    printk("\n\n");
    printk("========================================\n");
    printk("===  ESP32 BLE TEST APPLICATION  ===\n");
    printk("========================================\n\n");

    /* Initialiser Bluetooth */
    err = bt_enable(NULL);
    if (err) {
        printk("✗ Bluetooth init FAILED: %d\n", err);
        return err;
    }
    printk("✓ Bluetooth initialized\n");

    /* Afficher l'adresse MAC */
    bt_addr_le_t addr;
    size_t count = 1;
    bt_id_get(&addr, &count);
    
    char addr_str[BT_ADDR_LE_STR_LEN];
    bt_addr_le_to_str(&addr, addr_str, sizeof(addr_str));
    printk("✓ MAC Address: %s\n\n", addr_str);

    /* Démarrer l'advertising */
    struct bt_le_adv_param adv_param = BT_LE_ADV_PARAM_INIT(
        BT_LE_ADV_OPT_CONNECTABLE | BT_LE_ADV_OPT_USE_IDENTITY,
        BT_GAP_ADV_FAST_INT_MIN_2,
        BT_GAP_ADV_FAST_INT_MAX_2,
        NULL
    );

    err = bt_le_adv_start(&adv_param, ad, ARRAY_SIZE(ad), NULL, 0);
    if (err) {
        printk("✗ Advertising start FAILED: %d\n", err);
        return err;
    }
    
    printk("✓ Advertising started\n");
    printk("✓ Device name: ESP32Test\n");
    printk("✓ Ready for connections!\n\n");

    /* Boucle principale */
    while (1) {
        counter++;
        
        printk("[%d] Counter: %u | Connected: %s | Notify: %s\n",
               k_uptime_get_32() / 1000,
               counter,
               current_conn ? "YES" : "NO ",
               notify_enabled ? "YES" : "NO ");

        /* Envoyer notification si activée */
        if (current_conn && notify_enabled) {
            err = bt_gatt_notify(current_conn, &test_service.attrs[1], 
                                &counter, sizeof(counter));
            if (err == 0) {
                printk("    → Notification sent: %u\n", counter);
            } else {
                printk("    → Notification FAILED: %d\n", err);
            }
        }

        k_sleep(K_SECONDS(2));
    }

    return 0;
}
