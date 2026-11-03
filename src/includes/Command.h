/*
 * Command.h, part of the TinyTapeoutDIP project
 *
 *  Created on: Sep 15, 2026
 *      Author: Pat Deegan
 *  Copyright (C) 2026 Pat Deegan, https://psychogenic.com
 *
 *
 *  We *could* use a bunch of polymorphism, but that would prob mean
 *  using pointers/dynamic allocations and a bunch of classes, instead
 *  this Command class acts kind of like a factory but just knows
 *  everything about the "subclasses" and handles things in one cpp file.
 *
 *
 */

#ifndef SRC_COMMAND_H_
#define SRC_COMMAND_H_
#include "TTDIPincludes.h"
namespace TinyTapeout {

class Command {

public:
	typedef enum cmdtype {
		NA=0,
		HELP,
		READ_SHUTTLE,
		DUMP_STATE,
		SELECT_DESIGN,
		SET_DEFAULT_DESIGN,

		SET_CLOCK_HZ,
		START_FACTORY_TEST,
		RESET_PROJECT,
		MANUAL_CLOCK,
		WRITE_CONFIG,

		CHECK_EXT_DRIVE,
		RESET_ON_LOAD,
		DEBUG_LEVEL,


		DUMP_SETTINGS,
		SET_SYS_MUX_EXT,
		SET_SYS_CLK_EXT,
		ABOUT,

		RESTART
	} Type;
	Command(Type tp=NA);

	Type type() const {return cmd_type;}
	void extractParameters(char * bytes, uint8_t len);
	void dump() const;

	bool execute() const;



private:
	Type cmd_type;
	int32_t parameters[COMMAND_MAX_PARAMS];
	uint8_t num_params;
	uint8_t extractIntegers(char * bytes, uint8_t len);
};


typedef struct commandstrmap {
	Command::Type type;
	const char * match_str;
	commandstrmap(Command::Type t, const char * cmpstr) : type(t), match_str(cmpstr) {

	}

} CommandStringMapping;

#define CMDSTR_READ_SHUTTLE			"read_shuttle"
#define CMDSTR_SELECT_DESIGN		"select_design"
#define CMDSTR_SET_CLOCK_HZ			"set_clock_hz"
#define CMDSTR_RESET_PROJECT		"reset_project"
#define CMDSTR_MANUAL_CLOCK			"manual_clock"
#define CMDSTR_START_FACTORY_TEST	"start_factory_test"

#define CMDSTR_SET_DEFAULT			"set_default"
#define CMDSTR_SET_SYS_MUX_EXT		"set_mux_ext"
#define CMDSTR_SET_SYS_CLK_EXT		"set_clk_ext"

#define CMDSTR_CHECK_EXT_DRIVE		"check_ext_drive"
#define CMDSTR_RESET_ON_LOAD		"reset_on_load"
#define CMDSTR_DEBUG_LEVEL			"debug_level"

#define CMDSTR_WRITE_CONFIG			"write_config"

#define CMDSTR_DUMP_SETTINGS		"dump_settings"
#define CMDSTR_DUMP_STATE			"dump_state"

#define CMDSTR_ABOUT				"about"
#define CMDSTR_RESTART				"restart"

} /* namespace TinyTapeout */

#endif /* SRC_COMMAND_H_ */
