/*
  RPCEmu - An Acorn system emulator

  Copyright (C) 2005-2010 Sarah Walker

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

/* Main loop
   Should be platform independent */
#include <cassert>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <unistd.h>

#ifdef RPCEMU_PLATFORM_WIN32
#undef UNICODE
#include <windows.h>
#endif /* RPCEMU_PLATFORM_WIN32 */

#include "arm.h"
#include "cdrom-iso.h"
#include "cmos.h"
#include "cp15.h"
#include "disc-adf.h"
#include "disc-hfe.h"
#include "disc-mfm-common.h"
#include "disc.h"
#include "emulator.h"
#include "fdc.h"
#include "hostfs.h"
#include "i8042.h"
#include "ide.h"
#include "iomd.h"
#include "keyboard.h"
#include "mem.h"
#include "models.h"
#include "platform-common.h"
#include "podulerom.h"
#include "podules.h"
#include "romload.h"
#include "rpcemu.h"
#include "settings.h"
#include "sound.h"
#include "superio.h"
#include "version.h"
#include "vidc20.h"

#ifdef RPCEMU_PLATFORM_MACOS
#include "preferences-macosx.h"
#endif /* RPCEMU_PLATFORM_MACOS */

#ifdef FEATURE_NETWORKING
#include "network.h"
#include "network-nat.h"
#endif /* FEATURE_NETWORKING */

char discname[2][260] = { "boot.adf", "notboot.adf" };

/* Performance measuring variables */
int updatemips = 0; /**< bool of whether to update the mips speed in the program title bar */
Perf perf = {
    0.0f, /* mips */
    0.0f, /* mhz */
    0.0f, /* tlb_sec */
    0.0f, /* flush_sec */
    0,    /* mips_count */
    0.0f  /* mips_total */
};

int drawscre = 0;
int terminating = 0;

static FILE *arclog; /* Log file handle */

static int cycles;

#ifdef _DEBUG
/**
 * UNIMPLEMENTEDFL
 *
 * Used to report sections of code that have not been implemented yet.
 * Do not use this function directly. Use the macro UNIMPLEMENTED() instead.
 *
 * @param file    File function is called from
 * @param line    Line function is called from
 * @param section Section code is missing from eg. "IOMD register" or
 *                "HostFS filecore message"
 * @param format  Section specific information
 * @param ...     Section specific information variable arguments
 */
void UNIMPLEMENTEDFL(const char *file, unsigned line, const char *section, const char *format, ...)
{
    char buffer[1024];
    va_list arg_list;

    assert(file);
    assert(section);
    assert(format);

    va_start(arg_list, format);
    vsprintf(buffer, 1024, format, arg_list);
    va_end(arg_list);

    rpclog("UNIMPLEMENTED: %s: %s(%u): %s\n", section, file, line, buffer);

    fprintf(stderr, "UNIMPLEMENTED: %s: %s(%u): %s\n", section, file, line, buffer);
}
#endif /* _DEBUG */

/**
 * Write a message to the RPCEmu log file rpclog.txt
 *
 * @param format printf style format of message
 * @param ...    format specific arguments
 */
void rpclog(const char *format, ...)
{
    va_list arg_list;

    assert(format);

    if (arclog == NULL)
    {
        arclog = fopen(rpcemu_get_log_path(), "wt");
        if (arclog == NULL)
        {
            return;
        }
    }

    va_start(arg_list, format);
    vfprintf(arclog, format, arg_list);
    va_end(arg_list);

    fflush(arclog);
}

/**
 * Reinitialise all emulated subsystems based on current configuration. This
 * is equivalent to resetting the emulated hardware.
 *
 * Called from within the GUI code when the user has made
 * a change to their preferred configuration, or when the user picks 'Reset'
 * from the menu.
 */
void resetrpc(void)
{
    rpclog("RPCEmu: Machine reset\n");

    mem_reset(configuration.mem_size, configuration.vram_size);
    cp15_reset();
    arm_reset();
    keyboard_reset();
    iomd_reset();

    reseti2c();
    resetide();
    superio_reset();
    i8042_reset();
    cmos_reset();
    podules_reset();
    podulerom_reset(); // must be called after podules_reset()
    hostfs_reset();

#ifdef FEATURE_NETWORKING
    network_reset();

    if (configuration.network_type != NetworkType::Off)
    {
        network_init();
    }
#endif /* FEATURE_NETWORKING */

    cycles = 0;

    rpclog("RPCEmu: Machine reset complete\n");
}

/**
 * Log additional information about the build and environment.
 */
void rpcemu_log_information(void)
{
    char cwd[1024];
    time_t now;
    char buffer[22];
    struct tm *tm_info;

    /* Time and date of this run */
    time(&now);
    tm_info = localtime(&now);
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", tm_info);
    rpclog("localtime: %s\n", buffer);
    tm_info = gmtime(&now);
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", tm_info);
    rpclog("   gmtime: %s\n", buffer);

    /* Log version and build type */
    rpclog("RPCEmu " VERSION " [");
    if (arm_is_dynarec())
    {
        rpclog("DYNAREC");
    }
    else
    {
        rpclog("INTERPRETER");
    }

#if defined(_DEBUG)
    rpclog(" DEBUG");
#else
    rpclog(" NO_DEBUG");
#endif
    rpclog("]\n");

    /* Log 32 or 64-bit */
    rpclog("Build: %lu-bit binary\n", (unsigned long) sizeof(void *) * 8);

    /* Log Compiler */
    /* Clang must be tested before GCC because Clang also defines __GNUC__ */
#if defined __clang__ && defined __VERSION__
    rpclog("Compiler: Clang version " __VERSION__ "\n");
#elif defined __GNUC__ && defined __VERSION__
    rpclog("Compiler: GCC version " __VERSION__ "\n");
#endif
    /* Log details of Operating System */
    rpcemu_log_os();

    /* Log details of Platform (qt) */
    rpcemu_log_platform();

    /* Log working directory */
    if (getcwd(cwd, sizeof(cwd)) != NULL)
    {
        rpclog("Working Directory: %s\n", cwd);
    }
}

/**
 * Set the initial state of all emulated subsystems. Load disc images, CMOS
 * and configuration.
 *
 * Called from each platform's code on program startup.
 *
 * @return Always 0
 */
void rpcemu_start(void)
{
    mem_init();
    cp15_init();
    arm_init();
    loadroms();
    cmos_init();
    fdc_init();
    adf_init();
    hfe_init();
    mfm_init();
    fdc_image_load("boot.adf", 0);
    fdc_image_load("notboot.adf", 1);
    initvideo();

    sound_init();

    initcodeblocks();
    iso_init();
    if (configuration.cdrom_type == 2) /* ISO */
    {
        iso_open(configuration.iso_name);
    }
    initpodulerom();

    /* Other components are initialised in the same way as the hardware
       being reset */
    resetrpc();
}

/**
 * Execute a chunk of ARM instructions. This is the main entry point for the
 * emulation of the virtual hardware.
 *
 * Called repeatedly from within each platform's main loop.
 */
void execrpcemu(void)
{
    cycles += 20000;

    while (cycles > 0)
    {
        cycles -= arm_exec();

        if (kcallback)
        {
            kcallback--;
            if (kcallback <= 0)
            {
                kcallback = 0;
                keyboard_callback_rpcemu();
            }
        }
        if (mcallback)
        {
            mcallback -= 10;
            if (mcallback <= 0)
            {
                mcallback = 0;
                mouse_ps2_callback();
            }
        }
        if (fdccallback)
        {
            fdccallback -= 100;
            if (fdccallback <= 0)
            {
                fdccallback = 0;
                fdc_callback();
            }
        }
        if (idecallback)
        {
            idecallback -= 10;
            if (idecallback <= 0)
            {
                idecallback = 0;
                callbackide();
            }
        }
        if (motoron)
        {
            disc_poll();
        }
    }

    if (drawscre > 0)
    {
        drawscr();
        drawscre--;
        if (drawscre > 5)
        {
            drawscre = 0;
        }
    }
}

/**
 * Attempt to reduce CPU usage by checking for pending interrupts, running
 * any callbacks, and then sleeping for a short period of time.
 *
 * Called when RISC OS calls "Portable_Idle" SWI.
 */
void rpcemu_idle(void)
{
    /* Loop while no interrupts pending */
    while (!arm.event)
    {
        /* Run down any callback timers */
        if (kcallback)
        {
            kcallback--;
            if (kcallback <= 0)
            {
                kcallback = 0;
                keyboard_callback_rpcemu();
            }
        }
        if (mcallback)
        {
            mcallback -= 10;
            if (mcallback <= 0)
            {
                mcallback = 0;
                mouse_ps2_callback();
            }
        }
        if (fdccallback)
        {
            fdccallback -= 100;
            if (fdccallback <= 0)
            {
                fdccallback = 0;
                fdc_callback();
            }
        }
        if (idecallback)
        {
            idecallback -= 10;
            if (idecallback <= 0)
            {
                idecallback = 0;
                callbackide();
            }
        }
        if (motoron)
        {
            /* Not much point putting a counter here */
            iomd.irqa.status |= IOMD_IRQA_FLOPPY_INDEX;
            updateirqs();
        }
        /* Sleep if no interrupts pending */
        if (!arm.event)
        {
#ifdef RPCEMU_PLATFORM_WINDOWS
            Sleep(1);
#else
            struct timespec tm;

            tm.tv_sec = 0;
            tm.tv_nsec = 1000000;
            nanosleep(&tm, NULL);
#endif
        }
        /* Run other periodic actions */
        if (!arm.event)
        {
            if (drawscre > 0)
            {
                drawscr();
                drawscre--;
                if (drawscre > 5)
                {
                    drawscre = 0;
                }
            }
            rpcemu_idle_process_events();
        }
    }
}

/**
 * Finalise the subsystems, save floppy disc images, CMOS and configuration.
 *
 * Called from each platform's code on program closing.
 */
void endrpcemu(void)
{
    sound_thread_close();
    closevideo();
    iomd_end();
    fdc_image_save(discname[0], 0);
    fdc_image_save(discname[1], 1);
    free(vram);
    free(ram00);
    free(ram01);
    free(rom);
    savecmos();
    config_save(&configuration);

#ifdef FEATURE_NETWORKING
    network_reset();
#endif /* FEATURE_NETWORKING */
}

/**
 * Called whenever the user's chosen model is changed
 *
 * Caches details of the model in the machine struct
 *
 * @param model New model being selected
 */
void rpcemu_model_changed(Model model)
{
    /* Cache details from the models[] array into the machine struct for speed of lookup */
    const ModelDetails *details = models_find(model);
    
    machine.model = details->model;
    machine.arm_architecture = details->arm_architecture;
    machine.cpu_model = details->cpu_model;
    machine.i2c_devices = details->i2c_devices;
    machine.iomd_type = details->iomd_type;
    machine.memory_flags = details->memory_flags;
    machine.mouse_controller = details->mouse_controller;
    machine.mouse_type = details->mouse_type;
    machine.ram_fixed_size = details->ram_fixed_size;
    machine.super_type = details->super_type;
    machine.vram_fixed_size = details->vram_fixed_size;
}

/**
 * Load an .adf disc image into the specified drive. Save the previous disc
 * image before loading new.
 *
 * @param drive    RPC Drive number, 0 or 1
 * @param filename Full filepath of new .adf to load
 */
void rpcemu_floppy_load(int drive, const char *filename)
{
    assert(drive == 0 || drive == 1);
    assert(filename);
    assert(*filename);

    fdc_image_save(discname[drive], drive);

    if (strlen(filename) > sizeof(discname[drive]) - 1)
    {
        // New disc image path too long
        error("Disc image disc path \'%s\' too long", filename);
    }
    else
    {
        strcpy(discname[drive], filename);
        fdc_image_load(discname[drive], drive);
    }
}

/**
 * Test whether the changes in configuration would require an emulated
 * machine reset
 *
 * Called from GUI thread, is thread safe due to only reading the emulator
 * state
 *
 * @thread GUI
 * @param new_config New configuration values
 * @param new_model New configuration values
 * @returns Bool of whether emulated machine reset required
 */
bool rpcemu_config_is_reset_required(const Configuration *new_config, Model new_model)
{
    bool needs_reset = false;
    assert(new_config);

    if (machine.model != new_model)
    {
        needs_reset = true;
    }

    if (configuration.mem_size != new_config->mem_size)
    {
        needs_reset = true;
    }

    /* vram size has changed on a machine without fixed vram size */
    if ((machine.memory_flags & MemoryFlags::VRAMVariable) == MemoryFlags::VRAMVariable && configuration.vram_size != new_config->vram_size)
    {
        needs_reset = true;
    }

    if (configuration.network_type != new_config->network_type)
    {
        needs_reset = true;
    }

    // TODO Various network, MAC/IP/bridgename changes will also cause reset

    return needs_reset;
}

/**
 * Tests whether the changes in HostFS configuration would require an emulated
 * machine reset.
 *
 * Called from GUI thread, is thread safe due to only reading the emulator
 * state
 *
 * @thread GUI
 * @param new_config New configuration values
 * @returns Bool of whether emulated machine reset required
 */
bool rpcemu_hostfs_is_reset_required(const Configuration *new_config)
{
    bool shouldReset = false;
    assert(new_config);

    for (int i = 0; i <= kHostFSDriveMaximum; i++)
    {
        HostFSDrive *oldDrive = &configuration.hostfs_drive[i];
        const HostFSDrive *newDrive = &new_config->hostfs_drive[i];

        // Has the enabled flag changed?
        if (oldDrive->enabled != newDrive->enabled)
        {
            shouldReset = true;
            break;
        }

        if (!newDrive->enabled)
        {
            continue;
        }

        // Has the drive name changed?
        if (strcasecmp(oldDrive->drive_name, newDrive->drive_name) != 0)
        {
            shouldReset = true;
            break;
        }

        // Has the host path changed?
        if (strcasecmp(oldDrive->host_path, newDrive->host_path) != 0)
        {
            shouldReset = true;
            break;
        }
    }

    return shouldReset;
}

/**
 * Apply a new configuration and reset the emulator is required
 *
 * @thread emulator
 * @param new_config the new configuration
 * @param new_model the new configuration
 */
void rpcemu_config_apply_new_settings(Configuration *new_config, Model new_model)
{
    bool needs_reset = false;
    bool sound_changed = false;

    /* Sound state changed? */
    if ((configuration.sound_enabled && !new_config->sound_enabled) || (new_config->sound_enabled && !configuration.sound_enabled))
    {
        sound_changed = true;
    }

    /* Changed machine we're emulating? */
    if (new_model != machine.model)
    {
        rpcemu_model_changed(new_model);
        needs_reset = true;
    }
    
    // Override the memory size if it is fixed.
    if ((machine.memory_flags & MemoryFlags::RAMFixed) == MemoryFlags::RAMFixed)
    {
        new_config->mem_size = machine.ram_fixed_size;
    }

    // Override the VRAM where it is absent or fixed.
    if ((machine.memory_flags & MemoryFlags::VRAMNone) == MemoryFlags::VRAMNone)
    {
        // No VRAM.
        new_config->vram_size = 0;
    }
    else if ((machine.memory_flags & MemoryFlags::VRAMFixed) == MemoryFlags::VRAMFixed)
    {
        // Fixed level of VRAM.
        new_config->vram_size = machine.vram_fixed_size;
    }

    if (new_config->mem_size != configuration.mem_size)
    {
        needs_reset = true;
    }

    if (new_config->vram_size != configuration.vram_size)
    {
        needs_reset = true;
    }

    /* Copy new settings over */
    memcpy(&configuration, new_config, sizeof(Configuration));

    // Save the settings to the rpc.cfg file
    config_save(&configuration);

    if (sound_changed)
    {
        if (configuration.sound_enabled)
        {
            sound_restart();
        }
        else
        {
            sound_pause();
        }
    }

    /* Reset the machine after the config variables have been set to their new values */
    if (needs_reset)
    {
        resetrpc();
    }
}

/* Apply a new HostFS configuration and reset the emulator if required.
 * @thread emulator
 * @param new_config the new configuration
 */
void rpcemu_config_apply_new_hostfs(Configuration *new_config)
{
    bool shouldReset = false;

    for (int i = 0; i <= kHostFSDriveMaximum; i++)
    {
        HostFSDrive *oldDrive = &configuration.hostfs_drive[i];
        HostFSDrive *newDrive = &new_config->hostfs_drive[i];

        // Has the enabled flag changed?
        if (oldDrive->enabled != newDrive->enabled)
        {
            shouldReset = true;
            break;
        }

        if (!newDrive->enabled)
        {
            continue;
        }

        // Has the drive name changed?
        if (strcasecmp(oldDrive->drive_name, newDrive->drive_name) != 0)
        {
            shouldReset = true;
            break;
        }

        // Has the host path changed?
        if (strcasecmp(oldDrive->host_path, newDrive->host_path) != 0)
        {
            shouldReset = true;
            break;
        }
    }

    /* Copy the new settings over. */
    memcpy(&configuration, new_config, sizeof(Configuration));

    // Save the settings to the rpc.cfg file
    config_save(&configuration);

    // Trigger a reset if needed.
    if (shouldReset)
    {
        resetrpc();
    }
}

/**
 * Add a forwarding rule to the NAT
 *
 * @param type      TCP or UDP
 * @param emu_port  port number on emulated machine
 * @param host_port port number on host machine
 */
void rpcemu_nat_forward_add(PortForwardRule rule)
{
    int i;

    rpclog("Config: Adding NAT forwarding rule %d %u %u\n", rule.protocol, rule.emulator_port, rule.host_port);

    // Detect duplicate rules
    for (i = 0; i < kPortForwardMaximum; i++)
    {
        if (port_forward_rules[i].protocol == rule.protocol && port_forward_rules[i].emulator_port == rule.emulator_port)
        {
            rpclog("Config: Discarding duplicate NAT forwarding rule for type %d emulator_port %u\n", rule.protocol, rule.emulator_port);
            return;
        }
        if (port_forward_rules[i].protocol == rule.protocol && port_forward_rules[i].host_port == rule.host_port)
        {
            rpclog("Config: Discarding duplicate NAT forwarding rule for type %d host_port %u\n", rule.protocol, rule.host_port);
            return;
        }
    }

    // Find an empty slot and fill it in
    for (i = 0; i < kPortForwardMaximum; i++)
    {
        if (port_forward_rules[i].protocol == PortForwardProtocol::None)
        {
            port_forward_rules[i] = rule;
            return;
        }
    }

    // No slot found for rule
    rpclog("Config: Ran out of space for NAT port forward rules\n");
}

/**
 * Remove a forwarding rule in the NAT
 *
 * @param type      TCP or UDP
 * @param emu_port  port number on emulated machine
 * @param host_port port number on host machine
 */
void rpcemu_nat_forward_remove(PortForwardRule rule)
{
    int i;

    for (i = 0; i < kPortForwardMaximum; i++)
    {
        if (port_forward_rules[i].protocol == rule.protocol && port_forward_rules[i].emulator_port == rule.emulator_port && port_forward_rules[i].host_port == rule.host_port)
        {
            port_forward_rules[i].protocol = PortForwardProtocol::None;
            port_forward_rules[i].emulator_port = 0;
            port_forward_rules[i].host_port = 0;

            return;
        }
    }

    // rule not found, should be impossible
    assert(0);
}
