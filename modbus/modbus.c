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
/***********************************************************************
 * Include Header Files
 **********************************************************************/
#include "common.h"
 #include "modbus.h"
 #include "user_modbus.h"

/***********************************************************************
 * CONSTANTS
 **********************************************************************/



 /***********************************************************************
 * GLOBALS
 **********************************************************************/
modbus_t *ctx;
modbus_mapping_t *mb_mapping;
int server_socket;
uint16_t written_data[MAX_REGS] = {0};

extern Config_t stCfg;

/***********************************************************************
 * PRIVATES
 **********************************************************************/

 /**********************************************************************
 * PRIVATE FUNCTION PROTOTYPES
 **********************************************************************/
static void vIP_to_registers(const char *ip_str, int reg_index);
static uint8_t u8Get_subsystem_id(const char *name);

 /***********************************************************************
 * PRIVATE FUNCTIONS
 **********************************************************************/

 /**
 * @brief Convert IPv4 string to 32-bit integer and store into Modbus registers.
 * @param[in] ip_str    : IP address string in dotted format (e.g., "192.168.1.1").
 * @param[in] reg_index : Starting Modbus register index where IP will be stored.
 *                        (High 16 bits at reg_index, low 16 bits at reg_index+1)
 * @param[out] void
 */
static void vIP_to_registers(const char *ip_str, int reg_index)
{
    struct in_addr ip_addr;
    if (inet_pton(AF_INET, ip_str, &ip_addr) != 1)
    {
        fprintf(stderr, "Invalid IP: %s\n", ip_str);
        return;
    }

    uint32_t ip = ntohl(ip_addr.s_addr);
    mb_mapping->tab_registers[reg_index] = (ip >> 16) & 0xFFFF;
    mb_mapping->tab_registers[reg_index + 1] = ip & 0xFFFF;
}

/**
 * @brief Get subsystem ID from name string.
 * @param[in] name : Subsystem name string ("brake", "traction").
 * @param[out] uint8_t : Subsystem ID (1=brake, 2=traction, 0=unknown).
 */
static uint8_t u8Get_subsystem_id(const char *name) {
    if (strcmp(name, "brake") == 0) return 1;
    if (strcmp(name, "traction") == 0) return 2;
    return 0;
}

 /***********************************************************************
 * PUBLIC FUNCTIONS
 **********************************************************************/

 /**
 * @brief Initialize Modbus TCP server with given IP.
 * @param[in] modbus_ip : Modbus server IP address string.
 * @return int8_t : 0 on success, -1 on failure.
 */
int8_t i8ModbusInit(const char *modbus_ip)
{
    // Create new TCP context
    ctx = modbus_new_tcp(modbus_ip, SERVER_PORT);
    if (ctx == NULL)
    {
        fprintf(stderr, "Unable to create the libmodbus context\n");
        return -1;
    }

    // Allocate memory for 10000 holding registers
    mb_mapping = modbus_mapping_new(0, 0, MAX_REGS, 0);  // only holding registers
    if (mb_mapping == NULL)
    {
        fprintf(stderr, "Failed to allocate mapping: %s\n", modbus_strerror(errno));
        modbus_free(ctx);
        return -1;
    }


    // Start TCP server socket
     server_socket = modbus_tcp_listen(ctx, 1);
     if (server_socket == -1)
    {
        fprintf(stderr, "Failed to start TCP server socket: %s\n", modbus_strerror(errno));
        modbus_mapping_free(mb_mapping);
        modbus_close(ctx);
        modbus_free(ctx);
        return -1;
    }
    return 0;
    
}


/**
 * @brief Write configuration values to Modbus registers.
 * @param[in] pstCfg : Pointer to configuration structure.
 * @param[out] void
 */
void vWrite_config_to_registers(Config_t *pstCfg)
{
    vIP_to_registers(pstCfg->modbus_ip, 100);   // modbus_ip to 100, 101
    vIP_to_registers(pstCfg->trdp_ip, 102);     // trdp_ip to 102, 103
    mb_mapping->tab_registers[104] = u8Get_subsystem_id(pstCfg->subsystem);
    mb_mapping->tab_registers[105] = pstCfg->max_speed;
}


/**
 * @brief Modbus server thread - handles incoming client requests.
 * @param[in] arg : Unused argument (reserved for pthread compatibility).
 * @return void* : Always returns NULL on exit.
 */
void *vModbusServerThread(void *arg)
{
    
    uint8_t u8Query[MODBUS_TCP_MAX_ADU_LENGTH];
 
    if (modbus_tcp_accept(ctx, &server_socket) == -1)
    {
        fprintf(stderr, "Failed to accept connection: %s\n", modbus_strerror(errno));
        pthread_exit(NULL);
    }

    printf("Modbus TCP Server running...\n");

    for (;;) 
    {
        int rc = modbus_receive(ctx, u8Query);
        if (rc > 0) {
            int address, nb;

            uint8_t func = u8Query[7];  // Function code

            if (func == 0x06) {
                // Write Single Register
                address = (u8Query[8] << 8) | u8Query[9];
                uint16_t value = (u8Query[10] << 8) | u8Query[11];

                printf("Write Single Reg - Address: %d, Value: %d\n", address, value);
                // Save to custom array if needed here

            } else if (func == 0x10) {
                // Write Multiple Registers
                address = (u8Query[8] << 8) | u8Query[9];
                nb = (u8Query[10] << 8) | u8Query[11];

                printf("Write Multiple Regs - Start Addr: %d, Count: %d\n", address, nb);

                for (int i = 0; i < nb; ++i) {
                    written_data[address+i] = (u8Query[13 + i * 2] << 8) | u8Query[14 + i * 2];
                    printf("    Address: %d, Value: %d\n", address + i, written_data[address+i]);
                    // Save to custom array if needed here
                }
            }

            // Always respond
            modbus_reply(ctx, u8Query, rc, mb_mapping);
        } else if (rc == -1) {
            printf("Client disconnected\n");
            break;
        }
    }

    // Cleanup
    close(server_socket);
    modbus_mapping_free(mb_mapping);
    modbus_close(ctx);
    modbus_free(ctx);

    pthread_exit(NULL);
}

/***********************************************************************
 * END OF FILE
 **********************************************************************/