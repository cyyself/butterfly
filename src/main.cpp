#include <stdbool.h>
#include <stdint.h>
#include "nrf.h"
#include "core.h"

int main(void) {
	SCB->VTOR = (uint32_t)&__isr_vector;
	__DSB();
	__ISB();
	__enable_irq();
	Core core;
	core.init();
	core.loop();
}
