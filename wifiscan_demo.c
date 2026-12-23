/*****************************************************************/ /**
* @file wifiscan_demo.c
* @brief WiFi scan demonstration program
* @author david.deng@quectel.com
* @date 2025-04-23
*
* @copyright Copyright (c) 2023 Quectel Wireless Solution, Co., Ltd.
* All Rights Reserved. Quectel Wireless Solution Proprietary and Confidential.
*
* @par EDIT HISTORY FOR MODULE
* <table>
* <tr><th>Date <th>Version <th>Author <th>Description
* <tr><td>2025-04-23 <td>1.0 <td>david.deng <td> Initial version
* </table>
**********************************************************************/

#include "qosa_def.h"
#include "qosa_log.h"
#include "qosa_wifiscan.h"
#include "qosa_event_notify.h"
#if !(defined(CONFIG_QOSA_BK7238_PLATFORM_FUNC) ||defined(CONFIG_QOSA_BK7258_PLATFORM_FUNC) || defined(CONFIG_QOSA_ECR6600_PLATFORM_FUNC)) 
#include "qosa_network.h"
#endif
#include "unirtos_app_init_registry.h"

#define QOS_LOG_TAG LOG_TAG_DEMO

/** WiFi scan demonstration task handle */
qosa_task_t g_wifiscan_demo_task = QOSA_NULL;
#if !(defined(CONFIG_QOSA_BK7238_PLATFORM_FUNC) ||defined(CONFIG_QOSA_BK7258_PLATFORM_FUNC) || defined(CONFIG_QOSA_ECR6600_PLATFORM_FUNC)) 
qosa_flag_t g_wifiscan_rrc_idle_flag = QOSA_NULL;
#endif
qosa_flag_t g_wifiscan_async_done_flag = QOSA_NULL;
#define RRC_IDLE_FLAG (1 << 0)
#define ASYNC_DONE_FLAG (1 << 1)

/**
 * @brief Output WiFi AP information to log
 *
 * @param[in] ap_cnt
 *          - Number of scanned APs
 * @param[in] p_ap_infos
 *          - Pointer to AP information array
 * @note This function iterates through all scanned APs and outputs each AP's BSSID, RSSI value, and channel information to the log
 *
 */
void wifiscan_demo_ap_info_output(qosa_uint16_t ap_cnt, qosa_wifi_ap_info_t *p_ap_infos)
{
    qosa_uint16_t i = 0;

    // Check pointer validity
    if (p_ap_infos == QOSA_NULL)
    {
        return;
    }

    // Iterate through all APs and output information
    for (i = 0; i < ap_cnt; i++)
    {
        // Output AP information: RSSI value, SSID, channel
#if !(defined(CONFIG_QOSA_BK7238_PLATFORM_FUNC) ||defined(CONFIG_QOSA_BK7258_PLATFORM_FUNC) || defined(CONFIG_QOSA_ECR6600_PLATFORM_FUNC)) 
        QLOGV_EX(
            "WIFISCAN:(-,-,%d,\"%02X:%02X:%02X:%02X:%02X:%02X\",%d",
            p_ap_infos->rssival,   // Signal strength value
            p_ap_infos->bssid[0],  // BSSID byte 0
            p_ap_infos->bssid[1],  // BSSID byte 1
            p_ap_infos->bssid[2],  // BSSID byte 2
            p_ap_infos->bssid[3],  // BSSID byte 3
            p_ap_infos->bssid[4],  // BSSID byte 4
            p_ap_infos->bssid[5],  // BSSID byte 5
            p_ap_infos->channel    // Channel number
        );
#else
        QLOGV(
            "WIFISCAN:(%d,\"%s\",\"%02X:%02X:%02X:%02X:%02X:%02X\",%d)",
            p_ap_infos->rssival,   // Signal strength value
            (char *)p_ap_infos->ssid,
            p_ap_infos->bssid[0],  // BSSID byte 0
            p_ap_infos->bssid[1],  // BSSID byte 1
            p_ap_infos->bssid[2],  // BSSID byte 2
            p_ap_infos->bssid[3],  // BSSID byte 3
            p_ap_infos->bssid[4],  // BSSID byte 4
            p_ap_infos->bssid[5],  // BSSID byte 5
            p_ap_infos->channel    // Channel number
        );
#endif
        p_ap_infos++;              // Move to next AP information
    }
}

/**
 * @brief Synchronous WiFi scan complete flow demonstration
 *
 * This function demonstrates the complete synchronous WiFi scan flow: configure parameters -> open device -> perform scan -> close device -> output results
 *
 * @note Synchronous scan will block the current thread until scan completion
 */
void wifiscan_demo_synchro_complete_flow(void)
{
    qosa_uint16_t ap_cnt = 0;  // Number of scanned APs
    // Allocate memory space for AP information
    qosa_wifi_ap_info_t *ap_infos = (qosa_wifi_ap_info_t *)qosa_calloc(QOSA_WIFI_SCAN_AP_CNT_DEF, sizeof(qosa_wifi_ap_info_t));
    if (ap_infos == NULL)
    {
        QLOGE("Memory allocation failed");
        return;
    }
    qosa_memset(ap_infos, 0, QOSA_WIFI_SCAN_AP_CNT_DEF * sizeof(qosa_wifi_ap_info_t));
    qosa_wifiscan_config_t wifiscan_config = {0};  // WiFi scan configuration structure

    // Configure WiFi scan parameters
    wifiscan_config.max_ap_cnt = QOSA_WIFI_SCAN_AP_CNT_DEF;                    // Maximum AP count
    wifiscan_config.scan_round = QOSA_WIFI_SCAN_ROUND_DEF;                     // Scan rounds
    wifiscan_config.channel = QOSA_WIFISCAN_CHANNEL_ALL_BIT;                   // Scan all channels
    wifiscan_config.ch_time = QOSA_WIFI_SCAN_TIME_DEF;                         // Scan time per channel
    wifiscan_config.max_timeout = QOSA_WIFI_SCAN_TOTAL_TIME_VAL_DEF;           // Total timeout time
    wifiscan_config.scan_timeout = QOSA_WIFI_SCAN_EACH_ROUND_TIMEOUT_VAL_DEF;  // Scan timeout per round
    wifiscan_config.wifi_priority = QOSA_WIFI_SCAN_PRIORITY_VAL_DEF;           // WiFi scan priority

    // Set scan configuration options
    if (QOSA_WIFISCAN_SUCCESS != qosa_wifiscan_option_set(&wifiscan_config))
    {
        qosa_free(ap_infos);
        QLOGE("option set err");
        return;
    }

    // Open WiFi scan device
    if (QOSA_WIFISCAN_SUCCESS != qosa_wifiscan_open())
    {
        qosa_free(ap_infos);
        QLOGE("device open err");
        return;
    }

    // Perform synchronous scan
    if (QOSA_WIFISCAN_SUCCESS != qosa_wifiscan_do(&ap_cnt, ap_infos))
    {
        qosa_free(ap_infos);
        qosa_wifiscan_close();
        QLOGE("to do a scan err");
        return;
    }

    // Close WiFi scan device
    qosa_wifiscan_close();

    // Output number of scanned APs
    QLOGE("ap_cnt=%d", ap_cnt);

    // Output detailed information of all APs
    wifiscan_demo_ap_info_output(ap_cnt, ap_infos);

    // Free AP information memory
    qosa_free(ap_infos);
}

/**
 * @brief WiFi scan asynchronous callback function
 *
 * @param[in] user_data
 *          - User data pointer
 * @param[in] result
 *          - Scan result status code
 * @param[in] ap_cnt
 *          - Number of scanned APs
 * @param[in] ap_infos
 *          - Pointer to AP information array
 *
 * @note ap_infos and its sub-items will be automatically released by the core system after the callback function is called, no need to manually release
 */
void wifiscan_app_callback(void *user_data, qosa_wifiscan_error_e result, qosa_uint32_t ap_cnt, qosa_wifi_ap_info_t *ap_infos)
{
    QOSA_UNUSED(user_data);

    // Check if scan result is successful and AP information pointer is valid
    if ((QOSA_WIFISCAN_SUCCESS == result) && (QOSA_NULL != ap_infos))
    {
        // Output number of scanned APs
        QLOGV("ap_cnt=%d", ap_cnt);

        // Output detailed information of all APs
        wifiscan_demo_ap_info_output(ap_cnt, ap_infos);
    }

    // Close WiFi scan device
    qosa_wifiscan_close();
    if(QOSA_ERROR_OK == qosa_flag_set(g_wifiscan_async_done_flag, ASYNC_DONE_FLAG))
    {
        QLOGD("qosa_flag_set ASYNC_DONE_FLAG success");
    }
    else
    {
        QLOGD("qosa_flag_set ASYNC_DONE_FLAG fail");
    }
}

/**
 * @brief Start asynchronous WiFi scan
 *
 * This function demonstrates the asynchronous WiFi scan startup flow: configure parameters -> register callback -> open device -> start asynchronous scan
 * Scan results will be returned through the callback function and will not block the current thread
 */
void wifiscan_demo_async_start(void)
{
    qosa_wifiscan_config_t wifiscan_config = {0};  // WiFi scan configuration structure

    // Configure WiFi scan parameters
    wifiscan_config.max_ap_cnt = QOSA_WIFI_SCAN_AP_CNT_DEF;                    // Maximum AP count
    wifiscan_config.scan_round = QOSA_WIFI_SCAN_ROUND_DEF;                     // Scan rounds
    wifiscan_config.channel = QOSA_WIFISCAN_CHANNEL_ALL_BIT;                   // Scan all channels
    wifiscan_config.ch_time = QOSA_WIFI_SCAN_TIME_DEF;                         // Scan time per channel
    wifiscan_config.max_timeout = QOSA_WIFI_SCAN_TOTAL_TIME_VAL_DEF;           // Total timeout time
    wifiscan_config.scan_timeout = QOSA_WIFI_SCAN_EACH_ROUND_TIMEOUT_VAL_DEF;  // Scan timeout per round
    wifiscan_config.wifi_priority = QOSA_WIFI_SCAN_PRIORITY_VAL_DEF;           // WiFi scan priority

    // Set scan configuration options
    if (QOSA_WIFISCAN_SUCCESS != qosa_wifiscan_option_set(&wifiscan_config))
    {
        QLOGE("option set err");
        return;
    }

    // Register asynchronous scan callback function
    if (QOSA_WIFISCAN_SUCCESS != qosa_wifiscan_register_cb(wifiscan_app_callback, QOSA_NULL))
    {
        QLOGE("register cb err");
        return;
    }

    // Open WiFi scan device
    if (QOSA_WIFISCAN_SUCCESS != qosa_wifiscan_open())
    {
        QLOGE("device open err");
        return;
    }

    // Start asynchronous scan
    if (QOSA_WIFISCAN_SUCCESS != qosa_wifiscan_async())
    {
        qosa_wifiscan_close();
        QLOGE("to do a async scan err");
        return;
    }
}
#if !(defined(CONFIG_QOSA_BK7238_PLATFORM_FUNC) ||defined(CONFIG_QOSA_BK7258_PLATFORM_FUNC) || defined(CONFIG_QOSA_ECR6600_PLATFORM_FUNC)) 
/**
 * @brief RRC status change event callback
 *
 * This function serves as an event notification callback for Radio Resource Control (RRC) state changes.
 *
 * @param[in]  user_arg   User-defined parameter (not used in the current implementation)
 * @param[in]  argv       Parameter carried by the event, which is actually a pointer to qosa_nw_rrc_conn_event_t, containing the current RRC mode
 */
static qosa_e_n_error_e wifiscan_rrc_event_callback(void *user_arg, void *argv)
{
    qosa_nw_rrc_conn_event_t *rrc_event = (qosa_nw_rrc_conn_event_t *)argv;
    if (rrc_event == QOSA_NULL)
    {
        QLOGE("RRC event param is NULL!");
        return QOSA_EVENT_NOTIFY_ILLEGAL_EVENT_ERROR;
    }

    // Set the Flag only when RRC enters Idle state
    if (rrc_event->mode == QOSA_NW_RRC_CONN_MODE_IDLE)
    {
        if (QOSA_ERROR_OK == qosa_flag_set(g_wifiscan_rrc_idle_flag, RRC_IDLE_FLAG))
        {
            QLOGD("RRC Idle event flag trigger");
        }
    }
    // Clear the Flag when RRC enters Connect state
    else
    {
        QLOGD("RRC CONNECT, stop scan  mode:%d", rrc_event->mode);
        qosa_flag_clear(g_wifiscan_rrc_idle_flag, RRC_IDLE_FLAG);
    }
    return QOSA_EVENT_NOTIFY_OK;
}
#endif
/**
 * @brief WiFi scan demonstration task main function
 *
 * This function serves as the main loop of the demonstration task, periodically performing synchronous and asynchronous WiFi scans:
 * - Performs synchronous and asynchronous WiFi scans periodically when RRC is in IDLE mode
 *
 * @param[in] arg
 *          - Task parameter
 */
static void wifiscan_demo_task(void *arg)
{
    QOSA_UNUSED(arg);
#if !(defined(CONFIG_QOSA_BK7238_PLATFORM_FUNC) ||defined(CONFIG_QOSA_BK7258_PLATFORM_FUNC) || defined(CONFIG_QOSA_ECR6600_PLATFORM_FUNC)) 
    qosa_uint32_t recv_flag;
#endif
    int           ret = 0;
#if !(defined(CONFIG_QOSA_BK7238_PLATFORM_FUNC) ||defined(CONFIG_QOSA_BK7258_PLATFORM_FUNC) || defined(CONFIG_QOSA_ECR6600_PLATFORM_FUNC)) 
    int           idle_keep_flag = 0;
#endif
    static int    scan_mode = 1;

    while (1)
    {
#if !(defined(CONFIG_QOSA_BK7238_PLATFORM_FUNC) ||defined(CONFIG_QOSA_BK7258_PLATFORM_FUNC) || defined(CONFIG_QOSA_ECR6600_PLATFORM_FUNC)) 
        if (!idle_keep_flag)
        {
            // Wait for the RRC idle flag
            recv_flag = qosa_flag_wait(g_wifiscan_rrc_idle_flag, RRC_IDLE_FLAG, 0, 0, QOSA_WAIT_FOREVER);
            if (!(recv_flag & RRC_IDLE_FLAG))
            {
                continue;
            }
            idle_keep_flag = 1;
            QLOGD("Enter RRC IDLE mode");
        }

        if (idle_keep_flag)
        {
            // Check RRC idle flag
            ret = qosa_flag_wait(g_wifiscan_rrc_idle_flag, RRC_IDLE_FLAG, 0, 0, 0);
            if (!(ret & RRC_IDLE_FLAG))
            {
                idle_keep_flag = 0;
                qosa_flag_clear(g_wifiscan_rrc_idle_flag, RRC_IDLE_FLAG);
                QLOGD("Exit RRC IDLE mode");
                break;
            }

            if (scan_mode)
            {
                // Perform synchronous scan
                wifiscan_demo_synchro_complete_flow();
                QLOGD("synchro scan complete");
            }
            else
            {
                // Perform asynchronous scan
                wifiscan_demo_async_start();
                ret = qosa_flag_wait(g_wifiscan_async_done_flag, ASYNC_DONE_FLAG, 1, 0, 30000);
                if (!(ret & ASYNC_DONE_FLAG))
                {
                    qosa_wifiscan_close();
                }
                QLOGD("async scan complete");
            }
            scan_mode ^= 1;
        }
#else
        if (scan_mode)
        {
            // Perform synchronous scan
            wifiscan_demo_synchro_complete_flow();
            QLOGD("synchro scan complete");
        }
        else
        {
            // Perform asynchronous scan
            wifiscan_demo_async_start();
            ret = qosa_flag_wait(g_wifiscan_async_done_flag, ASYNC_DONE_FLAG, 1, 0, QOSA_WAIT_FOREVER);
            QLOGD("ret=%x\n", ret);
            if (!(ret & ASYNC_DONE_FLAG))
            {
                qosa_wifiscan_close();
            }
            QLOGD("async scan complete");
        }
        scan_mode ^= 1;
#endif
    }
}

/**
 * @brief Initialize WiFi scan example demo, create demonstration task
 *
 * This function is responsible for creating the WiFi scan demonstration task. After creation, the task will run automatically,
 * periodically performing synchronous and asynchronous WiFi scan operations to demonstrate WiFi scan functionality.
 *
 * @note Task stack size is 4KB, priority is normal priority
 */
void unir_wifiscan_demo_init(void)
{
    int err = 0;
#if !(defined(CONFIG_QOSA_BK7238_PLATFORM_FUNC) ||defined(CONFIG_QOSA_BK7258_PLATFORM_FUNC) || defined(CONFIG_QOSA_ECR6600_PLATFORM_FUNC)) 
    // Create RRC Idle Flag
    err = qosa_flag_create(&g_wifiscan_rrc_idle_flag);
    if (err != QOSA_OK)
    {
        QLOGE("Create RRC idle flag failed! err=%d", err);
        return;
    }
#endif
    // Create an asynchronous completed flag
    err = qosa_flag_create(&g_wifiscan_async_done_flag);
    if (err != QOSA_OK)
    {
        QLOGE("Create async done flag failed! err=%d", err);
#if !(defined(CONFIG_QOSA_BK7238_PLATFORM_FUNC) ||defined(CONFIG_QOSA_BK7258_PLATFORM_FUNC) || defined(CONFIG_QOSA_ECR6600_PLATFORM_FUNC)) 
        qosa_flag_delete(g_wifiscan_rrc_idle_flag);
#endif
        return;
    }
#if !(defined(CONFIG_QOSA_BK7238_PLATFORM_FUNC) ||defined(CONFIG_QOSA_BK7258_PLATFORM_FUNC) || defined(CONFIG_QOSA_ECR6600_PLATFORM_FUNC)) 
    // Register RRC status change event callback function
    err = qosa_event_notify_register(QOSA_EVENT_MODEM_NW_RRC_STATUS, wifiscan_rrc_event_callback, QOSA_NULL);
    if (err != QOSA_OK)
    {
        QLOGE("Register RRC callback failed! err=%d", err);
        qosa_flag_delete(g_wifiscan_rrc_idle_flag);
        qosa_flag_delete(g_wifiscan_async_done_flag);
        return;
    }
#endif
    // Create WiFi scan demonstration task
    err = qosa_task_create(&g_wifiscan_demo_task, 4 * 1024, QOSA_PRIORITY_NORMAL, "QWIFISCANDEMO", wifiscan_demo_task, QOSA_NULL);
    if (err != QOSA_OK)
    {
        QLOGE("wifiscan_demo_init task create error");
#if !(defined(CONFIG_QOSA_BK7238_PLATFORM_FUNC) ||defined(CONFIG_QOSA_BK7258_PLATFORM_FUNC) || defined(CONFIG_QOSA_ECR6600_PLATFORM_FUNC)) 
        qosa_event_notify_unregister(QOSA_EVENT_MODEM_NW_RRC_STATUS, wifiscan_rrc_event_callback);
        qosa_flag_delete(g_wifiscan_rrc_idle_flag);
#endif
        qosa_flag_delete(g_wifiscan_async_done_flag);
        return;
    }
}

UNIRTOS_APP_EXPORT(322, "wifiscan_demo", unir_wifiscan_demo_init);