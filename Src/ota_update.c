/**
 * @file   ota_update.c
 * @author Ricard Bitriá Ribes (https://github.com/dracir9)
 * Created Date: 15-10-2025
 * -----
 * Last Modified: 21-07-2026
 * Modified By: Ricard Bitriá Ribes
 * -----
 */

#include <stdint.h>
#include "ota_update.h"
#include "main.h"

#define MCU_F4		//Define here the MCU being used

#if defined(MCU_C0) // STM32C0xx
    #define BOOT_ADDR   0x1FFF0000  // MCU boot code base address
    #define MCU_IRQS    32u         // Number of NVIC interrupt vectors
#elif defined(MCU_F030x8) // STM32F030x8
    #define BOOT_ADDR   0x1FFFEC00  // MCU boot code base address
    #define MCU_IRQS    43u         // Number of NVIC interrupt vectors
#elif defined(MCU_F030xC) // STM32F030xC
    #define BOOT_ADDR   0x1FFFD800  // MCU boot code base address
    #define MCU_IRQS    43u         // Number of NVIC interrupt vectors
#elif defined(MCU_F03xx) // STM32F03xx
    #define BOOT_ADDR   0x1FFFEC00  // MCU boot code base address
    #define MCU_IRQS    43u         // Number of NVIC interrupt vectors
#elif defined(MCU_F05) // STM32F05xxx
    #define BOOT_ADDR   0x1FFFEC00  // MCU boot code base address
    #define MCU_IRQS    43u         // Number of NVIC interrupt vectors
#elif defined(MCU_F07) // STM32F07xxx
    #define BOOT_ADDR   0x1FFFC800  // MCU boot code base address
    #define MCU_IRQS    82u         // Number of NVIC interrupt vectors
#elif defined(MCU_F09) // STM32F09xxx
    #define BOOT_ADDR   0x1FFFD800  // MCU boot code base address
    #define MCU_IRQS    82u         // Number of NVIC interrupt vectors
#elif defined(MCU_F10xx) // STM32F10xxx
    #define BOOT_ADDR   0x1FFFF000  // MCU boot code base address
    #define MCU_IRQS    60u         // Number of NVIC interrupt vectors
#elif defined(MCU_F105) // STM32F105xx
    #define BOOT_ADDR   0x1FFFB000  // MCU boot code base address
    #define MCU_IRQS    60u         // Number of NVIC interrupt vectors
#elif defined(MCU_F107) // STM32F107xx
    #define BOOT_ADDR   0x1FFFB000  // MCU boot code base address
    #define MCU_IRQS    60u         // Number of NVIC interrupt vectors
#elif defined(MCU_F10XL) // STM32F10xLx
    #define BOOT_ADDR   0x1FFFE000  // MCU boot code base address
    #define MCU_IRQS    60u         // Number of NVIC interrupt vectors
#elif defined(MCU_F2) // STM32F2xx
    #define BOOT_ADDR   0x1FFF0000  // MCU boot code base address
    #define MCU_IRQS    82u         // Number of NVIC interrupt vectors
#elif defined(MCU_F3) // STM32F3xx
    #define BOOT_ADDR   0x1FFFD800  // MCU boot code base address
    #define MCU_IRQS    51u         // Number of NVIC interrupt vectors
#elif defined(MCU_F4) // STM32F4xx
    #define BOOT_ADDR   0x1FFF0000  // MCU boot code base address
    #define MCU_IRQS    82u + 12u   // Number of NVIC interrupt vectors
#elif defined(MCU_F7) // STM32F7xx
    #define BOOT_ADDR   0x1FF00000  // MCU boot code base address
    #define MCU_IRQS    140u        // Number of NVIC interrupt vectors
#elif defined(MCU_G0) // STM32G0xx
    #define BOOT_ADDR   0x1FFF0000  // MCU boot code base address
    #define MCU_IRQS    32u         // Number of NVIC interrupt vectors
#elif defined(MCU_G4) // STM32G4xx
    #define BOOT_ADDR   0x1FFF0000  // MCU boot code base address
    #define MCU_IRQS    82u         // Number of NVIC interrupt vectors
#elif defined(MCU_H503) // STM32H503xx
    #define BOOT_ADDR   0x0BF87000  // MCU boot code base address
    #define MCU_IRQS    32u         // Number of NVIC interrupt vectors
#elif defined(MCU_H563) // STM32H563xx
    #define BOOT_ADDR   0x0BF97000  // MCU boot code base address
    #define MCU_IRQS    82u         // Number of NVIC interrupt vectors
#elif defined(MCU_H573) // STM32H573xx
    #define BOOT_ADDR   0x0BF97000  // MCU boot code base address
    #define MCU_IRQS    82u         // Number of NVIC interrupt vectors
#elif defined(MCU_H7x) // STM32H7xxx
    #define BOOT_ADDR   0x1FF09800  // MCU boot code base address
    #define MCU_IRQS    140u        // Number of NVIC interrupt vectors
#elif defined(MCU_H7A) // STM32H7Axx
    #define BOOT_ADDR   0x1FF0A800  // MCU boot code base address
    #define MCU_IRQS    140u        // Number of NVIC interrupt vectors
#elif defined(MCU_H7B) // STM32H7Bxx
    #define BOOT_ADDR   0x1FF0A000  // MCU boot code base address
    #define MCU_IRQS    140u        // Number of NVIC interrupt vectors
#elif defined(MCU_L0) // STM32L0xx
    #define BOOT_ADDR   0x1FF00000  // MCU boot code base address
    #define MCU_IRQS    32u         // Number of NVIC interrupt vectors
#elif defined(MCU_L1) // STM32L1xx
    #define BOOT_ADDR   0x1FF00000  // MCU boot code base address
    #define MCU_IRQS    60u         // Number of NVIC interrupt vectors
#elif defined(MCU_L4) // STM32L4xx
    #define BOOT_ADDR   0x1FFF0000  // MCU boot code base address
    #define MCU_IRQS    82u         // Number of NVIC interrupt vectors
#elif defined(MCU_L5) // STM32L5xx
    #define BOOT_ADDR   0x0BF90000  // MCU boot code base address
    #define MCU_IRQS    82u         // Number of NVIC interrupt vectors
#elif defined(MCU_WBA) // STM32WBAxx
    #define BOOT_ADDR   0x0BF88000  // MCU boot code base address
    #define MCU_IRQS    82u         // Number of NVIC interrupt vectors
#elif defined(MCU_WBX) // STM32WBxx
    #define BOOT_ADDR   0x1FFF0000  // MCU boot code base address
    #define MCU_IRQS    82u         // Number of NVIC interrupt vectors
#elif defined(MCU_WL) // STM32WLxx
    #define BOOT_ADDR   0x1FFF0000  // MCU boot code base address
    #define MCU_IRQS    82u         // Number of NVIC interrupt vectors
#elif defined(MCU_U5) // STM32U5xx
    #define BOOT_ADDR   0x0BF90000  // MCU boot code base address
    #define MCU_IRQS    82u         // Number of NVIC interrupt vectors
#endif

struct boot_vectable_ {
    uint32_t Initial_SP;
    void (*Reset_Handler)(void);
};

#define BOOTVTAB	((struct boot_vectable_ *)BOOT_ADDR)

void OTA_SetFlag(volatile uint32_t *magic_addr)
{
    magic_addr[0] = 0xDEADBEEF;
    magic_addr[1] = 0xBEEFDEAD;
}

void OTA_ClearFlag(volatile uint32_t *magic_addr)
{
    magic_addr[0] = 0;
    magic_addr[1] = 0;
}

uint8_t OTA_CheckFlag(volatile uint32_t *magic_addr)
{
    return (magic_addr[0] == 0xDEADBEEF && magic_addr[1] == 0xBEEFDEAD);
}

void JumpToBootloader(void)
{
    /* Disable all interrupts */
    __disable_irq();

    /* Disable Systick timer */
    SysTick->CTRL = 0;

    /* Set the clock to the default state */
    HAL_RCC_DeInit();

    /* Clear Interrupt Enable Register & Interrupt Pending Register */
	for (uint8_t i = 0; i < (MCU_IRQS + 31u) / 32; i++)
	{
		NVIC->ICER[i]=0xFFFFFFFF;
		NVIC->ICPR[i]=0xFFFFFFFF;
	}

    /* Re-enable all interrupts */
    __enable_irq();

    /* Set the main stack pointer to the boot loader stack */
	__set_MSP(BOOTVTAB->Initial_SP);

	// Jump to app firmware
	BOOTVTAB->Reset_Handler();

    /* We should never get here */
    while (1);
}
