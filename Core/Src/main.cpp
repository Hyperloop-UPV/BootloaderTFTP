#include "main.h"
#include "ST-LIB.hpp"
#include "FDCBootloader/BootloaderTFTP.hpp"

void ExitBootloader(void) {
    const uint32_t MAIN_APP_ADDRESS = 0x08000000;

    // 2. Disable Interrupts
    __disable_irq();

    // 3. Disable SysTick
    SysTick->CTRL = 0;
    SysTick->LOAD = 0;
    SysTick->VAL  = 0;

    // 4. Clear all interrupts in NVIC
    for (int i = 0; i < 8; i++) {
        NVIC->ICER[i] = 0xFFFFFFFF;
        NVIC->ICPR[i] = 0xFFFFFFFF;
    }

    // 5. Disable MPU and Caches
    HAL_MPU_Disable();
    // SCB_DisableICache();
    // SCB_DisableDCache();

    // 6. De-init HAL
    HAL_DeInit();

    // 7. Force Reset Ethernet to ensure DMA stops
    #if defined(ETH)
    __HAL_RCC_ETH1MAC_FORCE_RESET();
    __HAL_RCC_ETH1MAC_RELEASE_RESET();
    #endif

    // 8. Barrier
    __DSB();
    __ISB();

    // 9. Set VTOR
    SCB->VTOR = MAIN_APP_ADDRESS;

    // 10. Set MSP
    uint32_t main_stack_pointer = *(__IO uint32_t*)MAIN_APP_ADDRESS;
    __set_MSP(main_stack_pointer);

    // 11. Jump
    uint32_t jump_address = *(__IO uint32_t*)(MAIN_APP_ADDRESS + 4);
    void (*reset_handler)(void) = (void (*)(void))jump_address;

    reset_handler();
}



int main(void) {
#ifdef SIM_ON
    SharedMemory::start();
#endif

    

    // STLIB::start();k
    uint8_t id =DigitalOutputService::inscribe(PB0);
    STLIB::start(MAC::parse_string("00:80:e1:00:00:50"), IPV4::parse_string("192.168.0.27"), IPV4::parse_string("255.255.0.0"), IPV4::parse_string("192.168.1.1"));
    DigitalOutputService::turn_on(id);
    BTFTP::start();
    BTFTP::on(BTFTP::Mode::WRITE);
    

    while (1) {
        if( BTFTP::end_bootloader ) {
            ExitBootloader();
        }
        STLIB::update();
    }

}

void Error_Handler(void) {
    ErrorHandler("HAL error handler triggered");
    while (1) {
    }
}
