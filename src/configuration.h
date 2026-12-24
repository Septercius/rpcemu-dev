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

#ifndef CONFIGURATION_H
#define CONFIGURATION_H

#include <limits.h>
#include <stdbool.h>
#include <type_traits>
#include <unistd.h>

#include "enum-operators.h"
#include "models.h"

/* First HostFS drive. */
constexpr int kHostFSDriveBase = 4;

/* Maximum number of HostFS drives. */
constexpr int kHostFSDriveMaximum = 4;

/* First IDE drive. */
constexpr int kIDEDriveBase = 4;

/* Maximum number of IDE drives. */
constexpr int kIDEDriveMaximum = 2;

/* Maximum number of port forwards */
constexpr int kPortForwardMaximum = 32;

/* Maximum number of podule ROMs */
constexpr int kPoduleRomMaximum = 16;

/* System memory capacities. */
constexpr int kSystemMemoryCapacityMaximum = 7;
constexpr unsigned int kSystemMemoryCapacities[kSystemMemoryCapacityMaximum] = {4, 8, 16, 32, 64, 128, 256};

/* Video memory capaciities. */
constexpr int kVideoMemoryCapacityMaximum = 3;
constexpr unsigned int kVideoMemoryCapacities[kVideoMemoryCapacityMaximum] = {0, 2, 8};

/** A drive configuration for HostFS. */
struct HostFSDrive
{
    int id;
    int boot_option;
    bool enabled;
    char drive_name[13];
    char host_path[PATH_MAX];
    char resolved_host_path[PATH_MAX];
};

/* A protocol for a port forwarding rule for NAT networking */
enum class PortForwardProtocol
{
    None = 0, 
    TCP = 1,
    UDP = 2
};

/** A port forwarding rule for NAT networking */
struct PortForwardRule
{
    PortForwardProtocol protocol;
    uint16_t emulator_port;
    uint16_t host_port;
};

/** The user's configuration of the emulator */
struct Configuration
{
    unsigned mem_size;
    unsigned vram_size;
    
    int refresh_rate;
    
    bool cpu_idle;
    
    bool cdrom_enabled;
    int cdrom_type;
    char iso_name[PATH_MAX];
    
    bool mouse_hack_on;
    bool mouse_two_button;
    
    bool sound_enabled;
    
    NetworkType network_type;
    
    char bridge_name[255];
    char ip_address[255];
    char mac_address[255];
    char network_capture[PATH_MAX];
    char user_name[255];
    
    bool confirm_quit;
    bool confirm_reset;
    
    bool show_dot_files;
    bool show_system_files;
    bool show_fullscreen_message;
    
    int podule_rom_count;
    
    char last_cdrom_directory[PATH_MAX];
    char last_floppy_directory[PATH_MAX];
    char last_screenshot_directory[PATH_MAX];
    
    HostFSDrive hostfs_drive[kHostFSDriveMaximum];
};

extern PortForwardRule port_forward_rules[kPortForwardMaximum];

enum class ConfigurationChangeFlags
{
    Default = (1 << 0),
    ResetRequired = (1 << 1),
    ModelChanged = (1 << 2),
    NetworkChanged = (1 << 3),
    PoduleRomChanged = (1 << 4),
    RomChanged = (1 << 5),
    SoundChanged = (1 << 6)
};

ENUM_OPERATOR_AND(ConfigurationChangeFlags)
ENUM_OPERATOR_AND_EQUALS(ConfigurationChangeFlags)
ENUM_OPERATOR_NOT(ConfigurationChangeFlags)
ENUM_OPERATOR_OR(ConfigurationChangeFlags)
ENUM_OPERATOR_OR_EQUALS(ConfigurationChangeFlags)

extern Configuration configuration;

#endif

