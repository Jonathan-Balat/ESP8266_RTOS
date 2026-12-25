#include "user_wifi.h"
#include "middleware/user_tcp_server.h"
#include "application/device_status.h"


/********** ENUMS **********/
typedef enum
{
    WIFI_TASK_TCP_SERVER = 0,
    WIFI_TASK_TCP_CLIENT,
    WIFI_TASK_TYPE_MAX
} eWifiTask;

/********** STATIC VARS **********/
static struct station_config stationConf;

/********** HELPER FUNCTIONS **********/
void copy_ip_str(uint8_t* ip_byte_arr, const char *ip_str)
{
    uint32_t ip = ipaddr_addr(ip_str); // Convert string to 32-bit integer

    /* Extract and assign each bytes */
    ip_byte_arr[3] = (ip >> 24) & 0xFF;
    ip_byte_arr[2] = (ip >> 16) & 0xFF;
    ip_byte_arr[1] = (ip >> 8) & 0xFF; 
    ip_byte_arr[0] = ip & 0xFF;        
}

/********** WIFI FUNCTIONS **********/
/* Wi-Fi Event Handler */
void wifi_event_handler(System_Event_t* event)
{
    switch (event->event_id)
    {
        case EVENT_STAMODE_SCAN_DONE:
            // printf("Wi-Fi Scan Done\n");
            break;

        case EVENT_STAMODE_CONNECTED:
            printf("Wi-Fi Connected to SSID: %s\n", event->event_info.connected.ssid);
            set_device_status(STAT_NORMAL_CONN);
            break;

        case EVENT_STAMODE_DISCONNECTED:
            printf("Wi-Fi Disconnected. Reason: %d\n", event->event_info.disconnected.reason);
            set_device_status(STAT_NORMAL_DISC);
            break;

        case EVENT_STAMODE_AUTHMODE_CHANGE:
            // printf("Wi-Fi Auth Mode Changed\n");
            break;

        case EVENT_STAMODE_GOT_IP:
            printf("IP Address Acquired: " IPSTR "\n", IP2STR(&event->event_info.got_ip.ip));
            set_device_status(STAT_NORMAL_CONN);
            break;

        case EVENT_STAMODE_DHCP_TIMEOUT:
            printf("DHCP Timeout. Last IP Address: " IPSTR "\n", IP2STR(&event->event_info.got_ip.ip));
            break;

        case EVENT_SOFTAPMODE_STACONNECTED:
            printf("Device Connected to Network: %02x:%02x:%02x:%02x:%02x:%02x, AID= %d\n", MAC2STR(event->event_info.sta_connected.mac), event->event_info.sta_connected.aid);
            set_device_status(STAT_NORMAL_CONN);
            break;

        case EVENT_SOFTAPMODE_STADISCONNECTED:
            printf("Device Disconnected from Network: %02x:%02x:%02x:%02x:%02x:%02x, AID= %d\n", MAC2STR(event->event_info.sta_connected.mac), event->event_info.sta_connected.aid);
            set_device_status(STAT_NORMAL_DISC);
            break;

        case EVENT_SOFTAPMODE_PROBEREQRECVED:
            printf("Probed by %02x:%02x:%02x:%02x:%02x:%02x - %d\n", MAC2STR(event->event_info.ap_probereqrecved.mac), event->event_info.ap_probereqrecved.rssi);
            break;

        default:
            printf("Unhandled Wi-Fi Event: %d\n", event->event_id);
            set_device_status(STAT_ERROR);
            break;
    }
}

void init_wifi_host(void)
{
    /* Set Wi-Fi mode to Station */
    wifi_set_opmode(SOFTAP_MODE);

    /* Configure Wi-Fi connection */
    struct softap_config softapConf;
    memset(&softapConf, 0, sizeof(softapConf));
    softapConf.authmode = AUTH_WPA2_PSK;
    softapConf.max_connection = 3; // NOTE: Unsure why claims to be full when not set explicitly.
    softapConf.ssid_hidden = 1;
    strcpy((char*)softapConf.ssid, HOST_SSID);
    strcpy((char*)softapConf.password, HOST_PASS);

    /* Set the station configuration */
    wifi_softap_set_config(&softapConf);

    /* Register Wi-Fi event handler */
    wifi_set_event_handler_cb(wifi_event_handler);
}

bool init_wifi(void)
{
    /* Ensure Wi-Fi is disabled at startup to prevent auto-connect
        from any previously stored station configuration. */
    wifi_station_set_auto_connect(0);
    wifi_station_disconnect();
    wifi_set_opmode(NULL_MODE);

    /* Set Wi-Fi mode to Station */
    wifi_set_opmode(STATION_MODE);

    /* Configure Wi-Fi connection */
    memset(&stationConf, 0, sizeof(stationConf));

    wifi_set_ssid(WIFI_SSID);
    wifi_set_pass(WIFI_PASS);

    /* Set the station configuration */
    wifi_station_set_config(&stationConf);

    /* Register Wi-Fi event handler */
    wifi_set_event_handler_cb(wifi_event_handler);
    return true;
}

bool wifi_set_ssid(const char* ssid)
{
    uint8 ssid_len = strlen(ssid);
    uint8 ssid_max_len = sizeof(stationConf.ssid)-1;
    
    if (ssid_len > ssid_max_len)
    {
        printf("Error: ssid is too long. Max length is %d characters.\n", ssid_max_len);
        return false;
    }

    strncpy((char*)stationConf.ssid, ssid, ssid_len);
    stationConf.ssid[ssid_len-1] = '\0';

    return true;
}

bool wifi_set_pass(const char* pass)
{
    uint8 pass_len = strlen(pass);
    uint8 pass_max_len = sizeof(stationConf.password)-1;

    if (pass_len > pass_max_len)
    {
        printf("Error: pass is too long. Max length is %d characters.\n", pass_max_len);
        return false;
    }

    strncpy((char*)stationConf.password, pass, pass_len);
    stationConf.password[pass_len-1] = '\0';

    return true;
}

/* Wifi Task Loop */
bool _wifi_execute_task(void)
{
    eWifiTask wifi_task = WIFI_TASK_TCP_SERVER; // TODO: Add a selector.
    switch(wifi_task)
    {
        case WIFI_TASK_TCP_SERVER:   
            tcp_server_execute_task();
            break;

        case WIFI_TASK_TCP_CLIENT:
            tcp_client_execute_task();
            break;
        
        default:
            return false;
            break;
    }
    return true;
}
