/* Flash algorithm for Cortex-M4 384kB Flash
 *
 * DAPLink Interface Firmware
 * Copyright (c) 2009-2026 Arm Limited, All Rights Reserved
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

// Generated from 'PY32F403xx_384.FLM' (Cortex-M4 384kB Flash)
// digest = cc4e4c448683fc29dcb892d81dbebb22d1b8e2f90da7bab88c4cab598034d7b0, file size = 18432
// algo version = 0x101, algo size = 512 (0x200)
static const uint32_t PY32F403xx_384_flash_prog_blob[] = {
    0xe7fdbe00,
    0x4770ba40, 0x4770bac0, 0x0030ea4f, 0x00004770, 0x4603b510, 0x4c744873, 0x487460a0, 0x200060a0,
    0x46206020, 0xf0406900, 0x61200001, 0x6a004620, 0x5080f400, 0xf245b940, 0x4c6d5055, 0x20066020,
    0xf6406060, 0x60a070ff, 0xbd102000, 0x48664601, 0xf0406940, 0x4a644000, 0x20006150, 0x48624770,
    0xf0406900, 0x49600001, 0x46086108, 0xf0406940, 0x61480004, 0x69404608, 0x7080f040, 0x20ff6148,
    0x6100f04f, 0xf3bf6008, 0xe0038f4f, 0x20aaf64a, 0x60084957, 0x69004854, 0x3080f400, 0xd1f52800,
    0x69404851, 0x0004f020, 0x6148494f, 0x69404608, 0x7080f020, 0x46086148, 0xf0006900, 0xb9300001,
    0x69004608, 0x0001f040, 0x20016108, 0x20004770, 0x4601e7fc, 0x69004844, 0x0001f040, 0x61104a42,
    0x69404610, 0x6000f440, 0x46106150, 0xf0406940, 0x61507080, 0x600820ff, 0x8f4ff3bf, 0xf64ae003,
    0x4a3b20aa, 0x48386010, 0xf4006900, 0x28003080, 0x4835d1f5, 0xf4206940, 0x4a336000, 0x46106150,
    0xf0206940, 0x61507080, 0x69004610, 0x0001f000, 0x4610b930, 0xf0406900, 0x61100001, 0x47702001,
    0xe7fc2000, 0x20014603, 0xb5304770, 0xf1014603, 0xf02000ff, 0x482401ff, 0xf0406900, 0x4c220001,
    0xe03a6120, 0x69404820, 0x0001f040, 0x61604c1e, 0x69404620, 0x7080f040, 0x20006160, 0xf852e00d,
    0xf8434020, 0x283e4020, 0x4c17d105, 0xf4446964, 0x4d152400, 0x1c44616c, 0x2840b2e0, 0xf3bfdbef,
    0xe0038f4f, 0x20aaf64a, 0x60204c11, 0x6900480e, 0x3080f400, 0xd1f52800, 0x6940480b, 0x0001f020,
    0x61604c09, 0x69404620, 0x7080f020, 0xf5036160, 0xf5027380, 0xf5a17280, 0x29007180, 0x2000d1c2,
    0x0000bd30, 0x45670123, 0x40022000, 0xcdef89ab, 0x40003000, 0x00000000, 0x00000000
};

// Start address of flash
static const uint32_t flash_start = 0x08000000;
// Size of flash
static const uint32_t flash_size = 0x00060000;

/**
* List of start and size for each size of flash sector - even indexes are start, odd are size
* The size will apply to all sectors between the listed address and the next address
* in the list.
* The last pair in the list will have sectors starting at that address and ending
* at address flash_start + flash_size.
*/
static const sector_info_t sectors_info[] = {
    {0x08000000, 0x00000800},
};

static const program_target_t flash = {
    0x20000015, // Init
    0x20000051, // UnInit
    0x20000063, // EraseChip
    0x200000d7, // EraseSector
    0x2000014f, // ProgramPage
    0x00000000, // Verify

    // BKPT : start of blob + 1
    // RSB  : blob start + header + rw data offset
    // RSP  : stack pointer
    {
        0x20000001,
        0x200001f8,
        0x20000a00
    },

    // mem buffer location
    0x20000a00,
    // location to write prog_blob in target RAM
    0x20000000,
    // prog_blob size
    sizeof(PY32F403xx_384_flash_prog_blob),
    // address of prog_blob
    PY32F403xx_384_flash_prog_blob,
    // ram_to_flash_bytes_to_be_written
    0x00000100
};
