#include "middleware/user_tcp_client.h"


#define TCP_PORT_DEFAULT    (3334)

static struct espconn tcp_client_instance;
static esp_tcp tcp_proto;

static bool portAutoAssign = false;

/**
 * @brief Initialize the TCP Client.
 * @details Initializes the TCP Client and prepares it to connect to a server.
 *          The client may auto assign port or use the default port specified in TCP_PORT_DEFAULT.
 *          The client will also register necessary callbacks for connection, disconnection, and data reception.
 *          The client also assigns a default timeout to all connections at tcpClientTimeoutMax seconds.
 *
 * @return true if initialization is successful, false otherwise.
 */
bool init_tcp_client(void)
{    
    // Clear config to be redone.
    memset(&tcp_client_instance, 0, sizeof(struct espconn));

    /* Configure initial TCP state */
    tcp_client_instance.type = ESPCONN_TCP;
    tcp_client_instance.state = ESPCONN_NONE;
    
    // Redundant but okay.
    memset(&tcp_proto, 0, sizeof(esp_tcp));
   
    /* Configure Local Port */
    tcp_proto.local_port = (portAutoAssign) ? espconn_port() : TCP_PORT_DEFAULT;
    
    /* Register TCP Connection Callbacks */
    // tcp_proto.connect_callback = tcp_conn_cb;
    // tcp_proto.reconnect_callback = tcp_recon_cb;
    // tcp_proto.disconnect_callback = tcp_discon_cb;

    tcp_client_instance.proto.tcp = &tcp_proto;
    
    /* Register Communication Callbacks */
    // tcp_client_instance.recv_callback = tcp_recv_cb;
    // tcp_client_instance.sent_callback = tcp_sent_cb;

    /* Accept configuration and start listening */
    sint8 res = espconn_accept(&tcp_client_instance);
    if (res != ESPCONN_OK)
    {
        printf("TCP Client: espconn_accept failed with error code %d\n", res);
        return false;
    }

    // res = espconn_regist_time(&tcp_client_instance, tcpClientTimeoutMax, TCP_REG_ALL_PORTS);
    // if (res != ESPCONN_OK)
    // {
    //     printf("TCP Client: espconn_regist_time failed\n");
    //     return false;
    // }

    printf("TCP Client: Listening on port %d\n", tcp_client_instance.proto.tcp->local_port);
    return true;
}

/********** API Functions **********/


/********** Callback Functions **********/