/*
 * IC.h, part of the TinyTapeoutDIP project
 *
 *  Created on: Sep 16, 2026
 *      Author: Pat Deegan
 *  Copyright (C) 2026 Pat Deegan, https://psychogenic.com
 */

#ifndef SRC_INCLUDES_PLATFORM_IC_H_
#define SRC_INCLUDES_PLATFORM_IC_H_

#include "Clock.h"
#include "Flash.h"
#include "../settings.h"
namespace Platform {

class IC {
public:
	IC();
	bool init();
	void clockAndResetControl(bool enable);
	void muxControl(bool enable);

	Clock & clock() { return _clk;}
	Flash & flash() { return _flsh;}

	void projectReset(bool inreset);
	ClockRateHz loadFactoryTest();
	void manualClock(uint16_t times=1, uint16_t delay_millis=1);

	void delayMs(uint16_t millis);

	void modeInputPull(uint8_t pin, bool pull_up=true);
	void modeInput(uint8_t pin);
	void modeOutput(uint8_t pin, GPIOSpeed_TypeDef slew=GPIO_Speed_10MHz);

	void writeHigh(uint8_t pin);
	void writeLow(uint8_t pin);
	uint8_t digitalRead(uint8_t pin);

private:
	Clock _clk;
	Flash _flsh;
};

} /* namespace Platform */

#endif /* SRC_INCLUDES_PLATFORM_IC_H_ */
