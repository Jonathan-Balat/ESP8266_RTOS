#include "middleware/user_tcp.h"

static struct espconn tcp_instance;
static struct espconn *tcp_cfg = NULL;
static esp_tcp tcp_proto;

/*
 * TCP INIT REFACTOR GUIDE (no behavior change yet)
 *
 * Goal:
 * - Remove heap allocation from init_tcp_client.
 * - Keep a single static listener instance.
 * - Ensure repeated init calls do not create duplicate listeners.
 *
 * TODO 1:
 * - Add static storage at file scope:
 *      static struct espconn tcp_cfg_store;
 *      static esp_tcp tcp_proto_store;
 *
 * TODO 2:
 * - Replace os_zalloc/os_free flow with memset on static storage.
 * - Point tcp_cfg_store.proto.tcp to &tcp_proto_store.
 *
 * TODO 3:
 * - Add duplicate-init guard:
 *      if (tcp_cfg != NULL) { return; }
 *
 * TODO 4:
 * - On espconn_accept failure, clear static objects and leave tcp_cfg as NULL.
 *
 * TODO 5:
 * - Keep set_tcp_instance/get_tcp_instance API for now,
 *   then simplify later to direct static access if desired.
 */

/*
 * EXAMPLE (commented): static-memory init pattern
 *
 * static struct espconn tcp_cfg_store;
 * static esp_tcp tcp_proto_store;
 *
 * void init_tcp_client(void)
 * {
 *     struct espconn *cfg = NULL;
 *
 *     if (tcp_cfg != NULL)
 *     {
 *         printf("TCP Client: already initialized on port %d\n", tcp_cfg->proto.tcp->local_port);
 *         return;
 *     }
 *
 *     memset(&tcp_cfg_store, 0, sizeof(tcp_cfg_store));
 *     memset(&tcp_proto_store, 0, sizeof(tcp_proto_store));
 *
 *     tcp_cfg_store.type = ESPCONN_TCP;
 *     tcp_cfg_store.state = ESPCONN_NONE;
 *     tcp_cfg_store.proto.tcp = &tcp_proto_store;
 *     tcp_cfg_store.proto.tcp->local_port = 3333;
 *
 *     espconn_regist_connectcb(&tcp_cfg_store, &tcp_conn_cb);
 *     espconn_regist_reconcb(&tcp_cfg_store, tcp_recon_cb);
 *
 *     if (espconn_accept(&tcp_cfg_store) != ESPCONN_OK)
 *     {
 *         memset(&tcp_cfg_store, 0, sizeof(tcp_cfg_store));
 *         memset(&tcp_proto_store, 0, sizeof(tcp_proto_store));
 *         return;
 *     }
 *
 *     cfg = &tcp_cfg_store;
 *     set_tcp_instance(&cfg);
 * }
 */

bool init_tcp_client(void)
{    
    // Clear config to be redone.
    memset(&tcp_instance, 0, sizeof(struct espconn));

    /* Configure initial TCP state */
    tcp_instance.type = ESPCONN_TCP;
    tcp_instance.state = ESPCONN_NONE;
    
    // Redundant but okay.
    memset(&tcp_proto, 0, sizeof(esp_tcp));
   
    /* Configure Local Port */
    tcp_instance.proto.tcp = &tcp_proto;
    tcp_instance.proto.tcp->local_port = 3333; // espconn_port(); // Auto Assigns port.

    /* Register Callbacks */
    // Only connect is needed to have an initial connection, the others
    // are registered so the IP/Port info is available in the callbacks.
    set_tcp_instance(&tcp_instance);
    espconn_regist_connectcb(tcp_cfg, &tcp_conn_cb);
    espconn_regist_reconcb(tcp_cfg, &tcp_recon_cb);

    /* Accept configuration and start listening */
    sint8 res = espconn_accept(tcp_cfg);
    if (res != ESPCONN_OK)
    {
        printf("TCP Client: espconn_accept failed with error code %d\n", res);
        return false;
    }

    /* Store the TCP instance for later use */
    // TODO: Where do we call cleanup to delete stored instance?

    printf("TCP Client: Listening on port %d\n", tcp_instance.proto.tcp->local_port);
    return true;
}

/********** Setter/Getter Functions **********/
void set_tcp_instance(struct espconn *conn)
{
    tcp_cfg = conn;
}

struct espconn* get_tcp_instance(void)
{
    return tcp_cfg;
}

/********** API Functions **********/
void send_tcp_message(const char* message)
{    
    if (tcp_cfg && tcp_cfg->state == ESPCONN_CONNECT)
    {
        espconn_sent(tcp_cfg, (uint8*)message, strlen(message));
    }
}

/********** Callback Functions **********/
void tcp_conn_cb(void *arg) // TODO: Evaluate this usage.
{
    printf("TCP Client: Connected to server (conn=%p)\n", tcp_instance);

    espconn_regist_disconcb(&tcp_instance, &tcp_discon_cb);
    espconn_regist_recvcb(&tcp_instance, &tcp_recv_cb);
    espconn_regist_sentcb(&tcp_instance, &tcp_sent_cb);

    espconn_sent(&tcp_instance, "Connected to ESP!", 18);
}

void tcp_recon_cb(void *arg, sint8 err)
{
    printf("TCP Client: Connection failed. Error code: %d\n", err);
}

void tcp_discon_cb(void *arg)
{
    struct espconn *conn = (struct espconn *)arg;
    printf("TCP Client: Disconnected from server (conn=%p)\n", conn);
}
void tcp_recv_cb(void *arg, char *pdata, unsigned short len)
{
    struct espconn *conn = (struct espconn *)arg;
    printf("TCP Client: received %d bytes: %s\n", len, pdata);

    parse_data((const uint8_t *)pdata, len);

    /* TODO: Optional, send ACK */
    espconn_sent(conn, pdata, 7);
    // send_tcp_message(pdata);
}

void tcp_sent_cb(void* arg)
{
    struct espconn *conn = (struct espconn *)arg;
    printf("TCP Client: data sent (conn=%p)\n", conn);
}