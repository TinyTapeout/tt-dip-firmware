/*
 * CommandInterpreter.cpp, part of the TinyTapeoutDIP project
 *
 *  Created on: Sep 15, 2026
 *      Author: Pat Deegan
 *  Copyright (C) 2026 Pat Deegan, https://psychogenic.com
 */

#include "includes/CommandInterpreter.h"
#include "includes/USBSerial.h"
namespace TinyTapeout {
#define CMDINT_MAX_SWAP_LEN (COMMAND_INTERPRETER_INBUFLEN + 16)
static char out_swap_buf[CMDINT_MAX_SWAP_LEN + 1];

#define OUPUT_SWAP(func, tpl, contentstr) \
		snprintf(out_swap_buf, CMDINT_MAX_SWAP_LEN, tpl, contentstr); \
		USBSerial::func(out_swap_buf)

CommandInterpreter::CommandInterpreter() : buf_len(0), cmd_queue_len(0) {
	memset(in_buffer, 0, COMMAND_INTERPRETER_INBUFLEN + 1);

}


bool CommandInterpreter::appendInputData(uint8_t * bytes, uint8_t len) {
	uint8_t cmds_parsed = 0;
	for (uint8_t i=0; i<len; i++) {
		if (bytes[i] == '\r' || bytes[i] == '\n') {
			in_buffer[buf_len] = '\0';
			if (buf_len) {

				OUPUT_SWAP(outputDebug, "Parsing '%s'", (char*)in_buffer);
				if (parseCommand(in_buffer, buf_len)) {
					cmds_parsed++;
				} else {
					OUPUT_SWAP(outputError, "Unrecognized '%s'", (char*)in_buffer);
					USBSerial::outputPrompt();
				}
				buf_len = 0; // reset buffer regardless of whether command was parsed
			} else {
				USBSerial::outputPrompt();
			}
		} else if (bytes[i] == ' ' || bytes[i] == '\t' || bytes[i] == ';') {

			// USBSerial::outputDebug("skip whitespace");
		} else {
			if (buf_len < COMMAND_INTERPRETER_INBUFLEN) {
				in_buffer[buf_len++] = bytes[i];
			} else {
				USBSerial::outputError("cmd int buf overflow, flush.");
				buf_len = 0;
			}
		}
	}

	if (cmds_parsed) {
		return true;
	}
	return false;
}

static CommandStringMapping CmdStringMatchMap[] = {
			CommandStringMapping(Command::HELP, "?"),
			CommandStringMapping(Command::HELP, "help"),
			CommandStringMapping(Command::DUMP_STATE, CMDSTR_DUMP_STATE),
			CommandStringMapping(Command::SELECT_DESIGN, CMDSTR_SELECT_DESIGN),
			CommandStringMapping(Command::SET_DEFAULT_DESIGN, CMDSTR_SET_DEFAULT),
			CommandStringMapping(Command::SET_CLOCK_HZ, CMDSTR_SET_CLOCK_HZ),
			CommandStringMapping(Command::START_FACTORY_TEST, CMDSTR_START_FACTORY_TEST),
			CommandStringMapping(Command::RESET_PROJECT, CMDSTR_RESET_PROJECT),
			CommandStringMapping(Command::MANUAL_CLOCK, CMDSTR_MANUAL_CLOCK),
			CommandStringMapping(Command::READ_SHUTTLE, CMDSTR_READ_SHUTTLE),
			CommandStringMapping(Command::DUMP_SETTINGS, CMDSTR_DUMP_SETTINGS),
			CommandStringMapping(Command::ABOUT, CMDSTR_ABOUT),
			CommandStringMapping(Command::RESTART, CMDSTR_RESTART),
			CommandStringMapping(Command::SET_SYS_MUX_EXT, CMDSTR_SET_SYS_MUX_EXT),
			CommandStringMapping(Command::SET_SYS_CLK_EXT, CMDSTR_SET_SYS_CLK_EXT),

			CommandStringMapping(Command::CHECK_EXT_DRIVE, CMDSTR_CHECK_EXT_DRIVE),
			CommandStringMapping(Command::RESET_ON_LOAD, CMDSTR_RESET_ON_LOAD),
			CommandStringMapping(Command::DEBUG_LEVEL, CMDSTR_DEBUG_LEVEL),
			CommandStringMapping(Command::WRITE_CONFIG, CMDSTR_WRITE_CONFIG),

			CommandStringMapping(Command::NA, NULL),

	};


bool CommandInterpreter::parseCommand(uint8_t * bytes, uint8_t len)
{

	uint8_t i=0;
	while (CmdStringMatchMap[i].match_str != NULL) {
		size_t mxlen = strlen(CmdStringMatchMap[i].match_str);
		if (len < mxlen) {
			mxlen = len;
		}
		if (strncmp(CmdStringMatchMap[i].match_str, (const char*)bytes, mxlen) == 0) {
			// a match!
			OUPUT_SWAP(outputDebug, "Found '%s'", CmdStringMatchMap[i].match_str);

			if (cmd_queue_len >= COMMAND_INTERPRETER_CMDQUEUELEN) {
				USBSerial::outputError("Out of space in cmd Q");
				return true;
			}

			cmd_queue[cmd_queue_len] = Command(CmdStringMatchMap[i].type);
			cmd_queue[cmd_queue_len].extractParameters((char*)bytes, len);

			cmd_queue_len++;
			return true;
		}
		i++;
	}

	return false;


}
const Command * CommandInterpreter::commandsQueued() {
	return cmd_queue;
}
void CommandInterpreter::clearCommandsQueued() {
	Command clrd(Command::NA);
	for (uint8_t i=0; i<cmd_queue_len; i++) {
		cmd_queue[cmd_queue_len] = clrd;
	}
	cmd_queue_len = 0;
}

} /* namespace TinyTapeout */
