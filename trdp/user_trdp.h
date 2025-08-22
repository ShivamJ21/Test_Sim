/*
 *      Copyright (c) 2025 Bacancy System PVT LTD.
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

 #ifndef USER_TRDP_H_
 #define USER_TRDP_H_

 /***********************************************************************
 * Include Header Files
 **********************************************************************/
#include "trdp_if_light.h"
#include "vos_thread.h"
#include "vos_utils.h"
 
/***********************************************************************
* CONSTANTS
 **********************************************************************/
#define MODBUS_REG_COUNT 100
#define NUM_REGISTERS 20
#define DATA_MAX 1432u
#define PD_COMID 0u
#define PD_COMID_CYCLE 1000000u
#define RESERVED_MEMORY 160000u

 /***********************************************************************
 * GLOBALS
 **********************************************************************/

/***********************************************************************
* TYPES
***********************************************************************/

/***********************************************************************
* PUBLIC FUNCTION PROTOTYPES
***********************************************************************/

void dbgOut(void *pRefCon, TRDP_LOG_T category, const CHAR8 *pTime,
            const CHAR8 *pFile, UINT16 LineNumber, const CHAR8 *pMsgStr);
 void *vTrdp_publisher_thread(void *arg);
 void *vTrdp_subscriber_thread(void *arg);          
 
 /***********************************************************************
* END OF FILE
***********************************************************************/
#endif /* USER_TRDP_H_ */