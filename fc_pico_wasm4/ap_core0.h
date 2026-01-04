/**
   Copyright (c) 2025 impact soft

*/

#define SOFT_SOUND 0     // =1 USE SOFT SOUND TEST
#define DFPLAYER_MINI 0  // =1 USE DFPLAYER_MINI







//=================================================
//			LED点滅関数
//=================================================
void BLINK_LED() {
	static char led_fg = 0;
	led_fg ^= 1;
	gpio_put(LED_PIN, led_fg);
}

//=================================================
//			割り込み関数
//=================================================


// 割り込みハンドラ
void pio0_itr0() {
	// IRQ命令でセットされた値を取得
	uint32_t irq = pio0_hw->irq;
	// 各ビットは１書き込む事でクリアできます
	pio0_hw->irq = irq;

	//	Serial.println("IRQ0");
	sys.jobRcvCom();

//	sys.WDT_update();
//	BLINK_LED();
	// 割り込み要求のクリア
	irq_clear(PIO0_IRQ_0);
}

void enable_pico_ir() {
	irq_set_exclusive_handler(PIO0_IRQ_0, pio0_itr0);
	irq_set_enabled(PIO0_IRQ_0, true);
	//	pio0_hw->inte0 = PIO_IRQ0_INTE_SM0_BITS;
	pio0_hw->inte0 = PIO_IRQ0_INTE_SM0_RXNEMPTY_BITS;
}


//=================================================
//			タイマー割り込み
//=================================================

bool timer_callback(repeating_timer_t *rt) {
	BLINK_LED();
	/* 500us待機 */
	//  busy_wait_us_32( 500 );
//	WDT_check();


#if SOFT_SOUND
	// famistudio_update
	emu.run(0xE000 + 4 * 7, 0, 0x00, 0x00);
	snd.system();
#endif

	return (true);
}

void init_timer_callback() {
	static repeating_timer_t timer;
	/* インターバルタイマ設定 */
//	add_repeating_timer_ms(TIME_INTERVAL, &timer_callback, NULL, &timer);
}





//=================================================
//			WASM-4 Initialization
//=================================================
#include "wasm4_env.h"

// Initialize WASM-4 runtime
bool initWASM4() {
	Serial.println("Initializing WASM-4 runtime");
	w4_runtimeInit();
	Serial.println("WASM-4 runtime OK");
	return true;
}

void setup() {

	Serial.begin(115200);
	sleep_ms(1800);

	sys.init();

	if (watchdog_caused_reboot()){
		Serial.printf("Rebooted by Watchdog!\n");
	}

	//	ap.init();

	enable_pico_ir();
	init_timer_callback();  // タイマー割り込み開始


	sys.frame_draw = 1;
	ap.init();

	// Initialize LittleFS for save data (diskr/diskw)
	if (!LittleFS.begin()) {
		Serial.println("LittleFS mount failed, formatting...");
		LittleFS.format();
		LittleFS.begin();
	}
	Serial.println("LittleFS initialized");

	// Initialize WASM-4 runtime and switch to WASM-4 mode
	if (initWASM4()) {
		Serial.println("Switching to WASM-4 mode");
		ap.setStep(ST_WASM4);
	} else {
		Serial.println("WASM-4 mode disabled");
	}
}

// Diagnostic: Frame execution tracking
static volatile bool in_main_loop = false;
static uint32_t frame_exec_count = 0;
static uint32_t frame_skip_count = 0;
static uint32_t frame_double_count = 0;
static uint32_t frame_last_check_ms = 0;

void loop() {
	if( sys.frame_draw == 0 ) {
		// Detect concurrent execution (interrupt during main loop)
		if (in_main_loop) {
			frame_double_count++;
			Serial.println("ERROR: Double frame execution!");
		}
		in_main_loop = true;
		frame_exec_count++;

		WDT_update();
		TRACE(DTR_ROOT)
		ap.main();
		TRACE(DTR_ROOT)
		sys.frame_draw++;
		sys.update();
		TRACE(DTR_ROOT)
		TRACE_END(DTR_ROOT)

		in_main_loop = false;
	} else {
		// frame_draw != 0 means we're waiting for next frame
		frame_skip_count++;
	}

	// Diagnostic: Report frame stats every second
	uint32_t now_ms = millis();
	if (now_ms - frame_last_check_ms >= 1000) {
		if (frame_exec_count != 60 || frame_double_count > 0) {
			Serial.printf("FRAME: exec=%d skip=%d double=%d\n",
				frame_exec_count, frame_skip_count, frame_double_count);
		}
		frame_exec_count = 0;
		frame_skip_count = 0;
		frame_double_count = 0;
		frame_last_check_ms = now_ms;
	}

	sleep_ms(LOOP_MS);
}
