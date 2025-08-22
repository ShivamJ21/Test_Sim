/*
 *      Copyright (c) 2024 Bacancy System PVT LTD.
 *      All rights reserved.
 *      Use of copyright notice does not imply publication.
 *      @author: BACANCY SYSTEMS PVT LTD (Developer: Ridham Dankhara) 
 *      Date:    AUG 2025
 *
 *
 *                      CONFIDENTIAL INFORMATION
 *                      ------------------------
 *      This Document contains Confidential Information or Trade Secrets,
 *      or both, which are the property of Bacancy System LLP.
 *      This document may not be copied, reproduced, reduced to any
 *      electronic medium or machine readable form or otherwise
 *      duplicated and the information herein may not be used,
 *      disseminated or otherwise disclosed, except with the prior
 *      written consent of Bacancy System LLP.
 *
 */
/*!
 * \file
 * \brief
 */
/***********************************************************************
 * Include Header Files
 **********************************************************************/
#include "common.h"
#include "user_trdp.h"
#include "modbus.h"
#include "user_modbus.h"
/***********************************************************************
 * CONSTANTS
 **********************************************************************/

 /***********************************************************************
 * GLOBALS
 **********************************************************************/
uint8_t keep_running = 1;


/***********************************************************************
 * PRIVATES
 **********************************************************************/

 
 /**********************************************************************
 * PRIVATE FUNCTION PROTOTYPES
 **********************************************************************/

 /***********************************************************************
 * PRIVATE FUNCTIONS
 **********************************************************************/

 /***********************************************************************
 * PUBLIC FUNCTIONS
 **********************************************************************/

/**
 * @brief TRDP debug/logging callback function.
 * @param[in] pRefCon    : User reference context (unused here).
 * @param[in] category   : Log category (Error, Warning, Info, Debug, User).
 * @param[in] pTime      : Timestamp string (unused).
 * @param[in] pFile      : Source file name where log was generated.
 * @param[in] LineNumber : Line number in source file.
 * @param[in] pMsgStr    : Log message string.
 * @param[out] void
 */
void dbgOut(void *pRefCon, TRDP_LOG_T category, const CHAR8 *pTime,
            const CHAR8 *pFile, UINT16 LineNumber, const CHAR8 *pMsgStr)
{
    const char *catStr[] = {"**Error:", "Warning:", "   Info:", "  Debug:", "   User:"};
    CHAR8 *pF = strrchr(pFile, VOS_DIR_SEP);
    if (category != VOS_LOG_DBG)
    {
        printf("%s %s:%d %s\n", catStr[category], (pF == NULL) ? pFile : pF + 1, LineNumber, pMsgStr);
    }
}


/**
 * @brief TRDP Publisher Thread - publishes Modbus register values via TRDP PD.
 * @param[in] arg : Pointer to destination IP address (UINT32).
 * @return void* : Always returns NULL when thread exits.
 */
void *vTrdp_publisher_thread(void *arg)
{
    TRDP_APP_SESSION_T appHandle;
    TRDP_PUB_T pubHandle;
    TRDP_ERR_T err;

    UINT8 payload[NUM_REGISTERS];
    UINT8 last_payload[NUM_REGISTERS] = {0};

    UINT32 ownIP = 0u;
    UINT32 destIP = *((UINT32 *)arg);
    UINT32 interval = PD_COMID_CYCLE;
    UINT32 comId = PD_COMID;

    TRDP_MEM_CONFIG_T dynamicConfig = {NULL, RESERVED_MEMORY, {0}};
    TRDP_PROCESS_CONFIG_T processConfig = {"Publisher", "", "", TRDP_PROCESS_DEFAULT_CYCLE_TIME, 0u, TRDP_OPTION_BLOCK};
    TRDP_PD_CONFIG_T pdConfiguration = {NULL, NULL, TRDP_PD_DEFAULT_SEND_PARAM, TRDP_FLAGS_NONE, 1000000u, TRDP_TO_SET_TO_ZERO, 0};

    if (tlc_init(&dbgOut, NULL, &dynamicConfig) != TRDP_NO_ERR)
    {
        printf("TRDP initialization error\n");
        return NULL;
    }

    if (tlc_openSession(&appHandle, ownIP, 0, NULL, &pdConfiguration, NULL, &processConfig) != TRDP_NO_ERR)
    {
        printf("TRDP session error\n");
        return NULL;
    }

    err = tlp_publish(appHandle, &pubHandle, NULL, NULL, 0, comId, 0, 0, ownIP, destIP,
                      interval, 0, TRDP_FLAGS_NONE, NULL, payload, NUM_REGISTERS);
    if (err != TRDP_NO_ERR)
    {
        printf("tlp_publish error\n");
        return NULL;
    }

    while (keep_running)
    {
        TRDP_FDS_T rfds;
        INT32 noDesc;
        TRDP_TIME_T tv;
        const TRDP_TIME_T max_tv = {0, 1000000};
        const TRDP_TIME_T min_tv = {0, TRDP_PROCESS_DEFAULT_CYCLE_TIME};

        FD_ZERO(&rfds);
        tlc_getInterval(appHandle, &tv, &rfds, &noDesc);
        if (vos_cmpTime(&tv, &max_tv) > 0) tv = max_tv;
        else if (vos_cmpTime(&tv, &min_tv) < 0) tv = min_tv;

        vos_select(noDesc, &rfds, NULL, NULL, &tv);
        tlc_process(appHandle, &rfds, &noDesc);

        if (!mb_mapping) continue;

        int j = 0;
        for (int i = 0; i < NUM_REGISTERS / 2 ; i++)
        {
            payload[j++] = mb_mapping->tab_registers[i] & 0xFF;
            payload[j++] = (mb_mapping->tab_registers[i] >> 8) & 0xFF;
        }

        if (memcmp(payload, last_payload, NUM_REGISTERS) != 0)
        {
            err = tlp_put(appHandle, pubHandle, payload, NUM_REGISTERS);
            if (err != TRDP_NO_ERR)
            {
                printf("tlp_put error\n");
            }
            memcpy(last_payload, payload, NUM_REGISTERS);
        }
    }

    tlp_unpublish(appHandle, pubHandle);
    tlc_closeSession(appHandle);
    tlc_terminate();
    return NULL;
}

/**
 * @brief TRDP Subscriber Thread - receives TRDP PD packets and writes them into Modbus registers.
 * @param[in] arg : Pointer to destination IP address (UINT32).
 * @return void* : Always returns NULL when thread exits.
 */
void *vTrdp_subscriber_thread(void *arg)
{
    TRDP_APP_SESSION_T appHandle;
    TRDP_SUB_T subHandle;
    TRDP_ERR_T err;

    UINT32 ownIP = 0u;
    UINT32 dstIP = *((UINT32 *)arg);
    UINT32 comId = PD_COMID;

    TRDP_PD_CONFIG_T pdConfiguration = {NULL, NULL, TRDP_PD_DEFAULT_SEND_PARAM, TRDP_FLAGS_NONE, 1000000u, TRDP_TO_SET_TO_ZERO, 0u};
    TRDP_MEM_CONFIG_T dynamicConfig = {NULL, RESERVED_MEMORY, {0}};
    TRDP_PROCESS_CONFIG_T processConfig = {"Subscriber", "", "", TRDP_PROCESS_DEFAULT_CYCLE_TIME, 0, TRDP_OPTION_NONE};

    TRDP_COM_PARAM_T comParam = {0};
    TRDP_PD_INFO_T pdInfo;
    UINT8 recvBuffer[DATA_MAX];
    UINT32 recvSize;

    if (tlc_init(&dbgOut, NULL, &dynamicConfig) != TRDP_NO_ERR)
    {
        printf("TRDP init error\n");
        return NULL;
    }

    if (tlc_openSession(&appHandle, ownIP, 0, NULL, &pdConfiguration, NULL, &processConfig) != TRDP_NO_ERR)
    {
        printf("TRDP openSession error\n");
        return NULL;
    }

    err = tlp_subscribe(appHandle, &subHandle, NULL, NULL, 0, comId, 0, 0, 0, 0, dstIP,
                        TRDP_FLAGS_DEFAULT, &comParam, 100000, TRDP_TO_SET_TO_ZERO);
    if (err != TRDP_NO_ERR)
    {
        printf("Subscription error\n");
        return NULL;
    }

    while (keep_running)
    {
        TRDP_FDS_T rfds;
        INT32 noDesc;
        TRDP_TIME_T tv = {0, 0};
        const TRDP_TIME_T max_tv = {1, 0};
        const TRDP_TIME_T min_tv = {0, TRDP_PROCESS_DEFAULT_CYCLE_TIME};

        FD_ZERO(&rfds);
        tlc_getInterval(appHandle, &tv, &rfds, &noDesc);
        if (vos_cmpTime(&tv, &max_tv) > 0) tv = max_tv;
        if (vos_cmpTime(&tv, &min_tv) < 0) tv = min_tv;

        vos_select(noDesc, &rfds, NULL, NULL, &tv);
        tlc_process(appHandle, &rfds, &noDesc);

        recvSize = sizeof(recvBuffer);
        err = tlp_get(appHandle, subHandle, &pdInfo, recvBuffer, &recvSize);
        if ((err == TRDP_NO_ERR) && recvSize > 0 && mb_mapping)
        {
			int j=0;
			// recvSize / 2 && i < MODBUS_REG_COUNT
            for (int i = 10 ; i < NUM_REGISTERS; i++,j++)
            {
                mb_mapping->tab_registers[i] = (recvBuffer[2 * j + 1] << 8) |recvBuffer[2 * j];
            }

//            printf("TRDP subscriber wrote %u bytes to modbus registers.\n", recvSize);
        }
    }

    tlp_unsubscribe(appHandle, subHandle);
    tlc_closeSession(appHandle);
    tlc_terminate();
    return NULL;
}
/***********************************************************************
 * END OF FILE
 **********************************************************************/