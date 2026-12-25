/*
  RPCEmu - An Acorn system emulator

  Copyright (C) 2017 Peter Howkins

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
#include <QSettings>

#include "emulator.h"
#include "hostfs.h"
#include "models.h"
#include "paths.h"
#include "rpcemu.h"

#define MEMORY_ARRAYSIZE 7
#define VIDEO_ARRAYSIZE 2

static unsigned memoryValues[MEMORY_ARRAYSIZE] = {4, 8, 16, 32, 64, 128, 256};
static unsigned videoValues[VIDEO_ARRAYSIZE] = {0, 2};

bool config_get_bool(QSettings &settings, QAnyStringView key, bool defaultValue)
{
    QString value = settings.value(key).toString();
    if (value.length() == 0)
    {
        return defaultValue;
    }
    
    int num = value.toInt();
    return num != 0;
}

void config_get_string(QSettings &settings, QAnyStringView key, const QVariant &defaultValue, char *buffer, size_t maxlength)
{
    QString value = settings.value(key, defaultValue).toString();
    QByteArray ba = value.toUtf8();
    
    strncpy(buffer, ba.constData(), maxlength);
}

void config_set_bool(QSettings &settings, QAnyStringView key, bool value)
{
    settings.setValue(key, value ? 1 : 0);
}

void config_set_string(QSettings &settings, QAnyStringView key, const char *value)
{
    if (value == NULL)
    {
        settings.setValue(key, "");
    }
    else
    {
        settings.setValue(key, QString(value));
    }
}

/**
 * Parse and load HostFS configuration
 */
static void config_hostfs_load(QSettings &settings, Configuration *configuration)
{
    int driveNumber;
    QByteArray ba;
    QString sText;
    HostFSDrive *drive;

    settings.beginReadArray("HostFS");

    for (int i = 0; i < kHostFSDriveMaximum; i += 1)
    {
        settings.setArrayIndex(i);

        driveNumber = kHostFSDriveBase + i;

        drive = &configuration->hostfs_drive[i];
        drive->id = driveNumber;

        // Read the enabled flag and the boot option.
        drive->enabled = config_get_bool(settings, "enabled", (i == 0 ? true : false));
        drive->boot_option = settings.value("bootOption", (i == 0 ? "2" : "0")).toInt();

        // Read the drive name.
        sText = settings.value("name", (i == 0 ? "HostFS" : "")).toString();

        ba = sText.toUtf8();

        if (strlen(ba.data()) == 0)
        {
            strcpy(drive->drive_name, "");
            drive->enabled = false;
        }
        else
        {
            strncpy(drive->drive_name, ba.constData(), sizeof(drive->drive_name));
        }

        // Read the mapped folder.
#ifdef RPCEMU_PLATFORM_WIN32
        sText = settings.value("path", (i == 0 ? ".\\hostfs" : "")).toString();
#else
        sText = settings.value("path", (i == 0 ? "./hostfs" : "")).toString();
#endif /* RPCEMU_PLATFORM_WIN32 */
        ba = sText.toUtf8();

        if (strlen(ba.data()) == 0)
        {
            strcpy(drive->host_path, "");
            drive->enabled = false;
        }
        else
        {
            strncpy(drive->host_path, ba.constData(), PATH_MAX);
            Path::makeAbsolute(drive->resolved_host_path, drive->host_path);
            
            // Ensure the path is valid.
            if (!Path::directoryExists(drive->resolved_host_path))
            {
                drive->enabled = false;
            }
        }

        if (drive->enabled)
        {
            rpclog("HostFS: '%s' mapped to drive %d, '%s' (boot option = %d)\n", drive->resolved_host_path, drive->id, drive->drive_name, drive->boot_option);
        }
        else
        {
            rpclog("HostFS: drive %d disabled.\n", drive->id);
        }
    }

    settings.endArray();
}

/**
 * Store HostFS configuration.
 */
static void config_hostfs_save(QSettings &settings, Configuration *configuration)
{
    HostFSDrive *drive;

    settings.beginWriteArray("HostFS");

    for (int i = 0; i < kHostFSDriveMaximum; i += 1)
    {
        settings.setArrayIndex(i);

        drive = &configuration->hostfs_drive[i];

        config_set_bool(settings, "enabled", (drive == NULL ? 0 : drive->enabled));
        if (drive == NULL || !drive->enabled)
        {
            continue;
        }

        settings.setValue("boot_option", drive->boot_option);
        config_set_string(settings, "name", drive->drive_name);
        config_set_string(settings, "path", drive->host_path);
    }

    settings.endArray();
}

/**
 * Parse and load NAT port forwarding rules into the global list
 */
static void config_nat_rules_load(QSettings &settings)
{
    const int size = settings.beginReadArray("nat_port_forward_rules");

    for (int i = 0; i < size; i++)
    {
        PortForwardRule rule;

        settings.setArrayIndex(i);

        QString rule_type_name = settings.value("type", "").toString();
        if (rule_type_name == "TCP")
        {
            rule.protocol = PortForwardProtocol::TCP;
        }
        else if (rule_type_name == "UDP")
        {
            rule.protocol = PortForwardProtocol::UDP;
        }
        else
        {
            continue;
        }

        const unsigned emu_port = settings.value("emu_port", 0).toUInt();
        const unsigned host_port = settings.value("host_port", 0).toUInt();

        if (emu_port < 1 || emu_port > 65535)
        {
            error("Invalid port forward emu port");
            continue;
        }
        if (host_port < 1 || host_port > 65535)
        {
            error("Invalid port forward host port");
            continue;
        }

        rule.emulator_port = (uint16_t) emu_port;
        rule.host_port = (uint16_t) host_port;

        rpcemu_nat_forward_add(rule);
    }
    settings.endArray();
}

/**
 * Store NAT port forwarding rules from the global list
 */
static void config_nat_rules_save(QSettings &settings)
{
    int itemnum = 0;

    settings.beginWriteArray("nat_port_forward_rules");
    for (int i = 0; i < kPortForwardMaximum; i++)
    {
        if (port_forward_rules[i].protocol != PortForwardProtocol::None)
        {
            settings.setArrayIndex(itemnum);
            settings.setValue("type", port_forward_rules[i].protocol == PortForwardProtocol::TCP ? "TCP" : "UDP");
            settings.setValue("emu_port", port_forward_rules[i].emulator_port);
            settings.setValue("host_port", port_forward_rules[i].host_port);
            itemnum++;
        }
    }
    settings.endArray();
}

/**
 * Initialises the configuration with sensible defaults
 */
void config_init(Configuration *configuration)
{
    configuration->mem_size = 64;
    configuration->vram_size = 2;
    configuration->refresh_rate = 60;
    configuration->cpu_idle = 0;
    configuration->cdrom_enabled = false;
    configuration->cdrom_type = 0;
    configuration->mouse_hack_on = true;
    configuration->mouse_two_button = false;
    configuration->sound_enabled = true;
    configuration->network_type = NetworkType::Off;
    configuration->confirm_quit = true;
    configuration->confirm_reset = true;
    configuration->show_fullscreen_message = true;
    configuration->show_dot_files = false;
    configuration->show_system_files = false;
    configuration->podule_rom_count = 0;
    
    strcpy(configuration->iso_name, "");
    strcpy(configuration->bridge_name, "");
    strcpy(configuration->ip_address, "");
    strcpy(configuration->mac_address, "");
    strcpy(configuration->network_capture, "");
    strcpy(configuration->user_name, "");
    strcpy(configuration->last_cdrom_directory, "");
    strcpy(configuration->last_floppy_directory, "");
    strcpy(configuration->last_screenshot_directory, "");
    
    for (int i = 0; i < kHostFSDriveMaximum; i += 1)
    {
        configuration->hostfs_drive[i].id = kHostFSDriveBase + i;
        configuration->hostfs_drive[i].boot_option = 0;
        configuration->hostfs_drive[i].enabled = false;
        
        strcpy(configuration->hostfs_drive[i].drive_name, "");
        strcpy(configuration->hostfs_drive[i].host_path, "");
        strcpy(configuration->hostfs_drive[i].resolved_host_path, "");
    }
}

/**
 * Load the user's previous chosen configuration. Will fill in sensible
 * defaults if any configuration values are absent.
 *
 * Called on program startup.
 *
 * @param configuration
 */
void config_load(Configuration *configuration)
{
    char configpath[PATH_MAX];
    char model_name[20];
    Model model;
    unsigned int size;
    QString sText;
    QByteArray ba;
    bool valid;

    Path::makeFilePath(configpath, DataDirectory::TopLevel, "rpc.cfg");

    QSettings settings(configpath, QSettings::IniFormat);

    /* Copy the contents of the configfile to the log */
    QStringList keys = settings.childKeys();
    foreach (const QString &key, settings.childKeys())
    {
        sText = QString("config_load: %1 = \"%2\"\n").arg(key, settings.value(key).toString());
        rpclog("%s", sText.toUtf8().constData());
    }
    
    config_get_string(settings, "model", "", model_name, 20);
        
    model = models_find_type(model_name, Model::RPCARM710);
    rpcemu_model_changed(model);
    
    // Set main memory.
    if ((machine.memory_flags & MemoryFlags::RAMFixed) == MemoryFlags::RAMFixed)
    {
        // Fixed main memory.
        configuration->mem_size = machine.ram_fixed_size;
    }
    else
    {
        // Configurable main memory.
        size = settings.value("mem_size", "16").toInt(&valid);
        if (valid)
        {
            valid = false;

            for (int i = 0; i < kSystemMemoryCapacityMaximum; i += 1)
            {
                if (kSystemMemoryCapacities[i] == size)
                {
                    configuration->mem_size = size;
                    
                    valid = true;
                    break;
                }
            }
        }
        
        if (!valid)
        {
            configuration->mem_size = 16;
        }
    }

    // Set video memory.
    if ((machine.memory_flags & MemoryFlags::VRAMNone) == MemoryFlags::VRAMNone)
    {
        // No VRAM.
        configuration->vram_size = 0;
    }
    else if ((machine.memory_flags & MemoryFlags::VRAMFixed) == MemoryFlags::VRAMFixed)
    {
        // Fixed VRAM.
        configuration->vram_size = machine.vram_fixed_size;
    }
    else
    {
        // Configurable VRAM.
        size = settings.value("vram_size", "8").toInt(&valid);
        
        if (valid)
        {
            valid = false;
            
            for (int i = 0; i < kVideoMemoryCapacityMaximum; i += 1)
            {
                if (kVideoMemoryCapacities[i] == size)
                {
                    configuration->vram_size = (size == 0 ? 0 : 8);
                    
                    valid = true;
                    break;
                }
            }
        }
        
        if (!valid)
        {
            configuration->vram_size = 8;
        }
    }

    configuration->sound_enabled = config_get_bool(settings, "sound_enabled", true);
    configuration->refresh_rate = settings.value("refresh_rate", "60").toInt();
    configuration->cdrom_enabled = config_get_bool(settings, "cdrom_enabled", false);
    configuration->cdrom_type = settings.value("cdrom_type", "0").toInt();

    sText = settings.value("cdrom_iso", "").toString();
    if (sText.length() >= PATH_MAX - 1)
    {
        // Path in config file longer then buffer
        rpclog("config_load: cdrom_iso path too long - ignored\n");
        configuration->iso_name[0] = '\0';
    }
    else
    {
        strncpy(configuration->iso_name, ba.constData(), PATH_MAX);
    }

    configuration->mouse_hack_on = config_get_bool(settings, "mouse_following", true);
    configuration->mouse_two_button = config_get_bool(settings, "mouse_twobutton", false);

    sText = settings.value("network_type", "off").toString();
    if (!QString::compare(sText, "off", Qt::CaseInsensitive))
    {
        configuration->network_type = NetworkType::Off;
    }
    else if (!QString::compare(sText, "nat", Qt::CaseInsensitive))
    {
        configuration->network_type = NetworkType::NAT;
    }
    else if (!QString::compare(sText, "iptunnelling", Qt::CaseInsensitive))
    {
        configuration->network_type = NetworkType::IPTunnelling;
    }
    else if (!QString::compare(sText, "ethernetbridging", Qt::CaseInsensitive))
    {
        configuration->network_type = NetworkType::EthernetBridging;
    }
    else
    {
        QByteArray ba = sText.toUtf8();
        rpclog("Unknown network_type '%s', defaulting to off\n", ba.data());
        configuration->network_type = NetworkType::Off;
    }

    config_get_string(settings, "username", "", configuration->user_name, 255);
    config_get_string(settings, "ipaddress", "", configuration->ip_address, 255);
    config_get_string(settings, "macaddress", "", configuration->mac_address, 255);
    config_get_string(settings, "bridgename", "", configuration->bridge_name, 255);
    config_get_string(settings, "network_capture", "", configuration->network_capture, PATH_MAX);

    configuration->cpu_idle = config_get_bool(settings, "cpu_idle", false);

    configuration->show_fullscreen_message = config_get_bool(settings, "show_fullscreen_message", true);

    configuration->confirm_reset = config_get_bool(settings, "confirm_reset", true);
    configuration->confirm_quit = config_get_bool(settings, "confirm_quit", true);

    configuration->show_dot_files = config_get_bool(settings, "show_dotfiles", false);
    configuration->show_system_files = config_get_bool(settings,"show_systemfiles", false);

    settings.beginGroup("lastDirectory");
    
    config_get_string(settings, "cdrom", "", configuration->last_cdrom_directory, PATH_MAX);
    config_get_string(settings, "floppy", "", configuration->last_floppy_directory, PATH_MAX);
    config_get_string(settings, "screenshot", "", configuration->last_screenshot_directory, PATH_MAX);
    
    settings.endGroup();

    config_hostfs_load(settings, configuration);
    config_nat_rules_load(settings);
}

/**
 * Store the user's most recently chosen configuration to disc, for use next
 * time the program starts.
 *
 * Called on program exit.
 */
void config_save(Configuration *configuration)
{
    char configpath[PATH_MAX];

    Path::makeFilePath(configpath, DataDirectory::TopLevel, "rpc.cfg");

    QSettings settings(configpath, QSettings::IniFormat);
    settings.clear();

    const char *model_name = models_get_name(machine.model);
    config_set_string(settings, "model", model_name);
    
    settings.setValue("mem_size", configuration->mem_size);
    settings.setValue("vram_size", configuration->vram_size);
    config_set_bool(settings, "sound_enabled", configuration->sound_enabled);
    settings.setValue("refresh_rate", configuration->refresh_rate);
    config_set_bool(settings, "cdrom_enabled", configuration->cdrom_enabled);
    settings.setValue("cdrom_type", configuration->cdrom_type);
    config_set_string(settings, "cdrom_iso", configuration->iso_name);
    config_set_bool(settings, "mouse_following", configuration->mouse_hack_on);
    config_set_bool(settings, "mouse_twobutton", configuration->mouse_two_button);

    switch (configuration->network_type)
    {
        case NetworkType::Off:
            config_set_string(settings, "network_type", "off");
            break;

        case NetworkType::NAT:
            config_set_string(settings, "network_type", "nat");
            break;

        case NetworkType::EthernetBridging:
            config_set_string(settings, "network_type", "ethernetbridging");
            break;

        case NetworkType::IPTunnelling:
            config_set_string(settings, "network_type", "iptunnelling");
            break;
    }
    
    config_set_string(settings, "username", configuration->user_name);
    config_set_string(settings, "ipaddress", configuration->ip_address);
    config_set_string(settings, "macaddress", configuration->mac_address);
    config_set_string(settings, "bridgename", configuration->bridge_name);

    if (strlen(configuration->network_capture) > 0)
    {
        config_set_string(settings, "network_capture", configuration->network_capture);
    }
    
    config_set_bool(settings, "cpu_idle", configuration->cpu_idle);
    config_set_bool(settings, "show_fullscreen_message", configuration->show_fullscreen_message);

    settings.beginGroup("lastDirectory");

    config_set_string(settings, "cdrom", configuration->last_cdrom_directory);
    config_set_string(settings, "floppy", configuration->last_floppy_directory);
    config_set_string(settings, "screenshot", configuration->last_screenshot_directory);
    
    settings.endGroup();

    config_set_bool(settings, "confirm_quit", configuration->confirm_quit);
    config_set_bool(settings, "confirm_reset", configuration->confirm_reset);

    config_set_bool(settings, "show_dotfiles", configuration->show_dot_files);
    config_set_bool(settings, "show_systemfiles", configuration->show_system_files);

    config_hostfs_save(settings, configuration);
    config_nat_rules_save(settings);
}
