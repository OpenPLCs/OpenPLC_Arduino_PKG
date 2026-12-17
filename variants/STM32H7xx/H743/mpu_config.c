/*
 * MPU regions, the bootloader's (OpenPLC_BootLoader Core/Src/main.c
 * MPU_Config, generated from its .ioc), so the application runs with the same
 * memory attributes the bootloader and the fixture firmware were measured
 * with. Called from premain() before the caches are enabled.
 *
 *   region 0  0x60000000-0xBFFFFFFF no access, no execute: the unpopulated
 *             FMC NOR/PSRAM banks and the QSPI window. Without it a
 *             speculative read there stalls the bus (ST AN4861). Subregions
 *             0-2 and 6-7 are disabled, so the SDRAM at 0xC0000000, flash,
 *             RAM and peripherals keep the default map.
 *   region 1  0x30000000 128K: the lwIP heap, normal memory, not cacheable.
 *   region 2  0x30020000 2K: the Ethernet DMA descriptors, shareable and
 *             bufferable, not cacheable.
 *
 * The D-cache stays off (boards.txt -DD_CACHE_DISABLED, as in the bootloader);
 * with these regions the DMA buffers would stay coherent even if it were on.
 * Byte-compared in normalised form against the bootloader by case P2
 * (OpenPLC_Test tools/check_mirror_sync.py).
 */
#if defined(ARDUINO_PLC_H743)
#include "stm32h7xx_hal.h"

void MPU_Config(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct = {0};

  /* Disables the MPU */
  HAL_MPU_Disable();

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER0;
  MPU_InitStruct.BaseAddress = 0x0;
  MPU_InitStruct.Size = MPU_REGION_SIZE_4GB;
  MPU_InitStruct.SubRegionDisable = 0xC7;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL0;
  MPU_InitStruct.AccessPermission = MPU_REGION_NO_ACCESS;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
  MPU_InitStruct.IsShareable = MPU_ACCESS_SHAREABLE;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Number = MPU_REGION_NUMBER1;
  MPU_InitStruct.BaseAddress = 0x30000000;
  MPU_InitStruct.Size = MPU_REGION_SIZE_128KB;
  MPU_InitStruct.SubRegionDisable = 0x0;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL1;
  MPU_InitStruct.AccessPermission = MPU_REGION_FULL_ACCESS;
  MPU_InitStruct.IsShareable = MPU_ACCESS_NOT_SHAREABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Number = MPU_REGION_NUMBER2;
  MPU_InitStruct.BaseAddress = 0x30020000;
  MPU_InitStruct.Size = MPU_REGION_SIZE_2KB;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL0;
  MPU_InitStruct.IsShareable = MPU_ACCESS_SHAREABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);
  /* Enables the MPU */
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);

}
#endif /* ARDUINO_PLC_H743 */
