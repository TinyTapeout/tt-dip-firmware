/*
 * Flash.h, part of the TinyTapeoutDIP project
 *
 *  Created on: Nov 1, 2026
 *      Author: Pat Deegan
 *  Copyright (C) 2026 Pat Deegan, https://psychogenic.com
 */

#ifndef SRC_INCLUDES_PLATFORM_FLASH_H_
#define SRC_INCLUDES_PLATFORM_FLASH_H_

#include "../settings.h"
namespace Platform {

class Flash {
public:
	Flash();
	bool loadSettings(Settings_t * into);
	bool saveSettings(Settings_t * s);

};

} /* namespace Platform */

#endif /* SRC_INCLUDES_PLATFORM_FLASH_H_ */
