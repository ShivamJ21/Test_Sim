/*
 *      Copyright (c) 2025 Bacancy System PVT LTD.
 *      All rights reserved.
 *      Use of copyright notice does not imply publication.
 *      @author: BACANCY SYSTEMS PVT LTD (Developer: Shivam Joshi) 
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

 #ifndef USER_MODBUS_H_
 #define USER_MODBUS_H_

  /***********************************************************************
 * Include Header Files
 **********************************************************************/

 /***********************************************************************
* CONSTANTS
 **********************************************************************/
#define SERVER_PORT 502
#define MAX_REGS 10000
#define MODBUS_IP "10.0.0.90"
#define TRDP_IP "10.0.0.154" 
#define SUBSYSTEMS "brake"
#define MAXSPEED 120

#define IP_CHANGE_REQ  99   //IP change request modbus register address

#define DEFAULT_CONFIG {                      \
    .modbus_ip = MODBUS_IP,              \
    .trdp_ip = TRDP_IP,                \
    .subsystem = SUBSYSTEMS,                          \
    .max_speed = MAXSPEED                        \
}

 /***********************************************************************
 * GLOBALS
 **********************************************************************/

typedef struct {
    char modbus_ip[16];
    char trdp_ip[16];
    char subsystem[16];
    int max_speed;
} Config_t;

extern modbus_mapping_t *mb_mapping;

 /***********************************************************************
* TYPES
***********************************************************************/

/***********************************************************************
* PUBLIC FUNCTION PROTOTYPES
***********************************************************************/

int8_t i8ModbusInit(const char *modbus_ip);
void *vModbusServerThread(void *arg);
void vWrite_config_to_registers(Config_t *pstCfg);

 /***********************************************************************
* END OF FILE
***********************************************************************/
#endif /* USER_MODBUS_H_ */