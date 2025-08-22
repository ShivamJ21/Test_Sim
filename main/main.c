/*
 *      Copyright (c) 2025 Bacancy System PVT LTD.
 *      All rights reserved.
 *      Use of copyright notice does not imply publication.
 *      @author: BACANCY SYSTEMS PVT LTD (Developer: Shivam Joshi/Ridham Dankhara) 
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
#include <modbus.h>
#include "user_trdp.h"
#include "user_modbus.h"

/***********************************************************************
 * CONSTANTS
 **********************************************************************/
#define DEFAULT_CONFIG_FILE "config_default.cfg"
#define ACTIVE_CONFIG_FILE "config_active.cfg"


/***********************************************************************
 * GLOBALS
 **********************************************************************/
Config_t stCfg;

/***********************************************************************
 * PRIVATES
 **********************************************************************/



 /**********************************************************************
 * PRIVATE FUNCTION PROTOTYPES
 **********************************************************************/
static void vCreate_default_config(Config_t *def_config);
static void vCopy_default_to_active_if_needed(const char *default_file, const char *active_file);
static int8_t i8Load_config_from_file(const char *filename, Config_t *config);


/***********************************************************************
 * PRIVATE FUNCTIONS
 **********************************************************************/

/**
 * @brief Create and write default configuration file.
 * @param[in] def_config : Pointer to default configuration structure.
 * @param[out] void
 */
static void vCreate_default_config(Config_t *def_config)
{
FILE *fp = fopen(DEFAULT_CONFIG_FILE, "w");
    if (!fp)
    {
        perror("Error opening default config file for creating");
        return;
    }
    fprintf(fp, "modbus_ip=%s\n", def_config->modbus_ip);
    fprintf(fp, "trdp_ip=%s\n", def_config->trdp_ip);
    fprintf(fp, "subsystem=%s\n", def_config->subsystem);
    fprintf(fp, "max_speed=%d\n", def_config->max_speed);

    fclose(fp);
}


/**
 * @brief Copy default configuration to active file if active config does not exist.
 * @param[in] default_file : Path to default config file.
 * @param[in] active_file  : Path to active config file.
 * @param[out] void
 */
static void vCopy_default_to_active_if_needed(const char *default_file, const char *active_file) 
{
    // Check if active config file exists
    FILE *fp = fopen(active_file, "r");
    if (fp) 
    {
        // File exists, nothing to do
        fclose(fp);
        printf("Active config found: %s\n", active_file);
        return;
    }

    // Active config doesn't exist, copy default
    FILE *src = fopen(default_file, "r");
    if (!src) 
    {
        perror("Default config missing");
        return;
    }

    FILE *dest = fopen(active_file, "w");
    if (!dest) 
    {
        perror("Cannot create active config");
        fclose(src);
        return;
    }

    char buffer[256];
    while (fgets(buffer, sizeof(buffer), src)) 
    {
        fputs(buffer, dest);
    }

    printf("Default config copied to active config.\n");

    fclose(src);
    fclose(dest);
}


/**
 * @brief Load configuration parameters from a file into config structure.
 * @param[in] filename : Path to configuration file.
 * @param[in] config  : Pointer to configuration structure to populate.
 * @param[out] int8_t : 0 on success, -1 on failure.
 */
static int8_t i8Load_config_from_file(const char *filename, Config_t *config) 
{
    FILE *file = fopen(filename, "r");
    if (!file)
    {
        perror("Cannot open config file");
        return -1;
    }

    char line[128];
    while (fgets(line, sizeof(line), file))
    {
        line[strcspn(line, "\r\n")] = 0;

        char key[64], value[64];
        if (sscanf(line, "%[^=]=%s", key, value) == 2)
        {
            if (strcmp(key, "modbus_ip") == 0)
                strncpy(config->modbus_ip, value, sizeof(config->modbus_ip));
            else if (strcmp(key, "trdp_ip") == 0)
                strncpy(config->trdp_ip, value, sizeof(config->trdp_ip));
            else if (strcmp(key, "subsystem") == 0)
                strncpy(config->subsystem,value,sizeof(config->subsystem));
            else if (strcmp(key, "max_speed") == 0)
                config->max_speed = atoi(value);
        }
    }

    fclose(file);
    return 0;
}

/***********************************************************************
 * PUBLIC FUNCTIONS
 **********************************************************************/

/**
 * @brief Main function - initializes configuration, Modbus, and TRDP communication.
 * @param[in] argc : Argument count.
 * @param[in] argv : Argument vector (expects VCU IP as input).
 * @return int : 0 on success, non-zero on failure.
 */
int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        printf("Usage: %s <VCU_IP>\n", argv[0]);
        return 1;
    }

    unsigned int ip[4];
    if (sscanf(argv[1], "%u.%u.%u.%u", &ip[3], &ip[2], &ip[1], &ip[0]) < 4)
    {
        fprintf(stderr, "Invalid IP format.\n");
        return 1;
    }

    UINT32 destIP = (ip[3] << 24) | (ip[2] << 16) | (ip[1] << 8) | ip[0];

    if(access(DEFAULT_CONFIG_FILE,F_OK) != 0)
    {
        printf("Default config not found. Creating it...\n");

        Config_t stDef_cfg = DEFAULT_CONFIG;
        vCreate_default_config(&stDef_cfg);

        printf("Default config created\n");
    }

    vCopy_default_to_active_if_needed(DEFAULT_CONFIG_FILE,ACTIVE_CONFIG_FILE);

    if (i8Load_config_from_file(ACTIVE_CONFIG_FILE, &stCfg) != 0)
    {
        fprintf(stderr, "Failed to load config.\n");
        return 1;
    }

    if (i8ModbusInit(stCfg.modbus_ip) != 0)
    {
        printf("Modbus init failed");
        return 1;
    }

    vWrite_config_to_registers(&stCfg);  // Load config into Modbus registers



    pthread_t modbusThread, pub_thread, sub_thread;

    pthread_create(&modbusThread, NULL, vModbusServerThread, NULL);
    sleep(1); // allow modbus server to initialize before TRDP threads

    pthread_create(&pub_thread, NULL, vTrdp_publisher_thread, &destIP);
    pthread_create(&sub_thread, NULL, vTrdp_subscriber_thread, &destIP);

    pthread_join(modbusThread, NULL);
    pthread_join(pub_thread, NULL);
    pthread_join(sub_thread, NULL);

    return 0;
}
/***********************************************************************
 * END OF FILE
 **********************************************************************/