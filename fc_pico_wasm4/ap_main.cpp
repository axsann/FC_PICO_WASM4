/*
    ap_main.cpp - WASM-4 Mode
 */

#include "ap_main.h"

ap_main ap;

void ap_main::init() {
	Serial.printf("ap_main::init\n");
	setStep(ST_INIT);
}

void ap_main::setStep(uint8_t step) {
	m_step = step;
	m_step_sub = 0;
}

void ap_main::main() {
	sys.setKeyUpdate();

	switch (m_step) {
	case ST_INIT:
		// Do nothing - wait for setup() to set the correct step
		break;

	case ST_WASM4:
		if (m_step_sub == 0) {
			ap_g_wasm4.init();
			m_step_sub++;
		} else {
			ap_g_wasm4.main();
		}
		break;

	case ST_WAIT:
		break;

	default:
		setStep(ST_INIT);
		break;
	}

	ap.m_timer++;
}
