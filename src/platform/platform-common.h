/*
  RPCEmu - An Acorn system emulator

  This program is free software; you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation; either version 2 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program; if not, write to the Free Software
  Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
 */

#ifndef PLATFORM_COMMON_H
#define PLATFORM_COMMON_H

#include "enum-operators.h"
#include "rpcemu.h"

enum class StartupModifierKey
{
    None = 0, 
    Alt = (1 << 0),
    Control = (1 << 1),
    Meta = (1 << 2),
    Shift = (1 << 3)
};

struct disk_info
{
    uint64_t size; /**< Size of disk */
    uint64_t free; /**< Free space on disk */
};

extern int path_disk_info(const char *path, disk_info *d);

extern void rpcemu_log_os(void);

extern const char *rpcemu_get_datadir(void);
extern const char *rpcemu_get_log_path(void);

extern bool rpcemu_platform_startup(StartupModifierKey modifierMask);

ENUM_OPERATOR_AND(StartupModifierKey)
ENUM_OPERATOR_AND_EQUALS(StartupModifierKey)
ENUM_OPERATOR_NOT(StartupModifierKey)
ENUM_OPERATOR_OR(StartupModifierKey)
ENUM_OPERATOR_OR_EQUALS(StartupModifierKey)
#endif
