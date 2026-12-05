/*
 * command_parser.c
 *
 *  Created on: Lab 5
 */

#include "command_parser.h"
#include <string.h>

typedef enum {
    PARSER_WAIT_START = 0,
    PARSER_RECEIVE_CMD
} ParserState;

uint8_t temp = 0;
uint8_t buffer[MAX_BUFFER_SIZE] = {0};
uint8_t index_buffer = 0;
uint8_t buffer_flag = 0;

uint8_t command_flag = 0;
uint8_t command_data = CMD_NONE;

static ParserState parser_state = PARSER_WAIT_START;
static uint8_t read_index = 0;
static char cmd_buf[MAX_BUFFER_SIZE];
static uint8_t cmd_len = 0;

void command_parser_fsm(void)
{
    while (read_index != index_buffer)
    {
        uint8_t ch = buffer[read_index++];
        if (read_index == MAX_BUFFER_SIZE)
        {
            read_index = 0;
        }

        switch (parser_state)
        {
            case PARSER_WAIT_START:
                if (ch == '!')
                {
                    cmd_len = 0;
                    parser_state = PARSER_RECEIVE_CMD;
                }
                break;

            case PARSER_RECEIVE_CMD:
                if (ch == '!')
                {
                    /* Restart frame if a new '!' arrives before '#' */
                    cmd_len = 0;
                }
                else if (ch == '#')
                {
                    cmd_buf[cmd_len] = '\0';
                    if (strcmp(cmd_buf, "RST") == 0)
                    {
                        command_data = CMD_RST;
                        command_flag = 1;
                    }
                    else if (strcmp(cmd_buf, "OK") == 0)
                    {
                        command_data = CMD_OK;
                        command_flag = 1;
                    }
                    parser_state = PARSER_WAIT_START;
                }
                else
                {
                    if (cmd_len < MAX_BUFFER_SIZE - 1)
                    {
                        cmd_buf[cmd_len++] = (char)ch;
                    }
                    else
                    {
                        /* Discard oversized malformed command */
                        cmd_len = 0;
                        parser_state = PARSER_WAIT_START;
                    }
                }
                break;

            default:
                parser_state = PARSER_WAIT_START;
                break;
        }
    }
}

