// SPDX-License-Identifier: MIT
#pragma once
#include <cstddef>
#include <cstdint>
#define FLASH_SECTOR_SIZE 4096
#define FLASH_PAGE_SIZE 256
extern uintptr_t fake_xip_base;
#define XIP_BASE fake_xip_base
void flash_range_erase(uint32_t offset, size_t count);
void flash_range_program(uint32_t offset, const uint8_t* data, size_t count);
