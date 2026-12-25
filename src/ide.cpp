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

/* IDE emulation */

#define _LARGEFILE_SOURCE
#define _LARGEFILE64_SOURCE
#define _GNU_SOURCE

#include <cerrno>
#include <cinttypes>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include <sys/types.h>

#include "arm.h"
#include "drive-limits.h"
#include "ide.h"
#include "iomd.h"
#include "mem.h"
#include "paths.h"
#include "platform-file.h"
#include "rpcemu.h"
#include "vidc20.h"

/* Sector limit. */
constexpr int kIDESectorLimit = 0x0FFFFFFF;

/* String lengths for the identify block. */
constexpr int kIdentifyLengthFirmware = 8;
constexpr int kIdentifyLengthModelNumber = 40;
constexpr int kIdentifyLengthSerialNumber = 20;

/* Status register bit descriptions. */
constexpr int kATAStatus_Error = (1 << 0);
constexpr int kATAStatus_DataRequest = (1 << 3);
constexpr int kATAStatus_DeviceReady = (1 << 6);
constexpr int kATAStatus_Busy = (1 << 7);

/* Error register bit descriptions. */
constexpr int kATAError_Abort = (1 << 2);
constexpr int kATAError_MediaChangeRequested = (1 << 3);

/* ATA commands. */
constexpr int kATACommand_SoftReset = 0x08;
constexpr int kATACommand_Recalibrate = 0x10;
constexpr int kATACommand_ReadSectors28 = 0x20;
constexpr int kATACommand_WriteSectors28 = 0x30;
constexpr int kATACommand_VerifySectors28 = 0x40;
constexpr int kATACommand_Format = 0x50;
constexpr int kATACommand_Seek = 0x70;
constexpr int kATACommand_InitialiseDeviceParameters = 0x91;
constexpr int kATACommand_Packet = 0xA0;
constexpr int kATACommand_IdentifyPacketDevice = 0xA1;
constexpr int kATACommand_Idle = 0xE3;
constexpr int kATACommand_IdentifyDevice = 0xEC;

/* ATA device diagnostics. */
constexpr unsigned char kATADeviceDiagnostic_ZeroFailOnePass = 0x00;
constexpr unsigned char kATADeviceDiagnostic_ZeroPassOnePass = 0x01;
constexpr unsigned char kATADeviceDiagnostic_ZeroFailOneFail = 0x80;
constexpr unsigned char kATADeviceDiagnostic_ZeroPassOneFail = 0x81;

/* Offsets into the identify block. */
constexpr int kATAIdentifyOffset_GeneralConfiguration = 0;
constexpr int kATAIdentifyOffset_Cylinders = 1;
constexpr int kATAIdentifyOffset_Heads = 3;
constexpr int kATAIdentifyOffset_Sectors = 6;
constexpr int kATAIdentifyOffset_SerialNumber = 10;
constexpr int kATAIdentifyOffset_Firmware = 23;
constexpr int kATAIdentifyOffset_ModelNumber = 27;
constexpr int kATAIdentifyOffset_Capabilities49 = 49;
constexpr int kATAIdentifyOffset_Capabilities50 = 50;
constexpr int kATAIdentifyOffset_FieldsValid = 53;
constexpr int kATAIdentifyOffset_CurrentCylinders = 54;
constexpr int kATAIdentifyOffset_CurrentHeads = 55;
constexpr int kATAIdentifyOffset_CurrentSectors = 56;
constexpr int kATAIdentifyOffset_SectorCapacityLow = 57;
constexpr int kATAIdentifyOffset_SectorCapacityHigh = 58;
constexpr int kATAIdentifyOffset_AddressableSectorsLow = 60;
constexpr int kATAIdentifyOffset_AddressableSectorsHigh = 61;
constexpr int kATAIdentifyOffset_VersionMajor = 80;
constexpr int kATAIdentifyOffset_VersionMinor = 81;
constexpr int kATAIdentifyOffset_Features82 = 82;
constexpr int kATAIdentifyOffset_Features83 = 83;
constexpr int kATAIdentifyOffset_Features84 = 84;
constexpr int kATAIdentifyOffset_Features85 = 85;
constexpr int kATAIdentifyOffset_Features87 = 87;
constexpr int kATAIdentifyOffset_UltraDMAModes = 88;
constexpr int kATAIdentifyOffset_HardwareResetResult = 93;

/* ATA features (word 82 of identify block). */
constexpr int kATAIdentifyFeature82Flags_SupportsDeviceReset = (1 << 9);

/* ATA features (word 83 of identify block). */
constexpr int kATAIdentifyFeature83Flags_Mandatory = (1 << 14);

/* ATA features (word 84 of identify block). */
constexpr int kATAIdentifyFeature84Flags_Mandatory = (1 << 14);

/* ATA features (word 85 of identify block). */
constexpr int kATAIdentifyFeature85Flags_SupportsDeviceReset = (1 << 9);

/* ATA features (word 87 of identify block). */
constexpr int kATAIdentifyFeature87Flags_Mandatory = (1 << 14);

/* ATA capabilities (word 49 of identify block). */
constexpr int kATAIdentifyCapability49Flags_Mandatory = (1 << 9);

/* ATA capabilities (word 50 of identify block). */
constexpr int kATAIdentifyCapability50Flags_Mandatory = (1 << 9);

/* General configurations for the identify block. */
constexpr int kATAIdentifyConfiguration_ATADevice = (1 << 15);
constexpr int kATAIdentifyConfiguration_Removable = (1 << 7);

/* Major version numbers for the identify block. */
constexpr int kATAIdentifyMajorVersion_7 = (1 << 7);

/* Minor version numbers for the identify block. */
constexpr int kATAIdentifyMinorVersion_ATA1532D = 0x21;

/* Ultra DMA modes for the identify block. */
constexpr int kATAUltraDMAMode_6 = (1 << 6);

/* Hardware reset results for the identify block. */
constexpr int kATAHardwareResetResult_Mandatory = (1 << 14);

/* ATAPI commands. */
constexpr int kATAPICommand_TestUnitReady = 0x00;
constexpr int kATAPICommand_RequestSense = 0x03;
constexpr int kATAPICommand_Inquiry = 0x12;
constexpr int kATAPICommand_StartStopUnit = 0x1B;
constexpr int kATAPICommand_Seek10 = 0x2B;
constexpr int kATAPICommand_ReadSubChannel = 0x42;
constexpr int kATAPICommand_ReadTOCPMAATIP = 0x43;
constexpr int kATAPICommand_ReadHeader = 0x44;
constexpr int kATAPICommand_PauseResume = 0x4B;
constexpr int kATAPICommand_ModeSelect10 = 0x55;
constexpr int kATAPICommand_ModeSense10 = 0x5A;
constexpr int kATAPICommand_PlayAudio12 = 0xA5;
constexpr int kATAPICommand_SetSpeed = 0xBB;
constexpr int kATAPICommand_ReadCD = 0xBE;
constexpr int kATAPICommand_SendDVDStructure = 0xAD;

/* ATAPI page codes for mode sense/set. */
constexpr int kATAPIModePageCode_RWError = 0x01;
constexpr int kATAPIModePageCode_CDRom = 0x0D;
constexpr int kATAPIModePageCode_Capabilities = 0x2A;
constexpr int kATAPIModePageCode_All = 0x3F;

/* ATAPI sense keys. */
constexpr int kATAPISenseKey_None = 0;
constexpr int kATAPISenseKey_NotReady = 2;
constexpr int kATAPISenseKey_IllegalRequest = 5;
constexpr int kATAPISenseKey_UnitAttention  = 6;

/* ATAPI additional sense codes. */
constexpr int kATAPIAdditionalSenseCode_IllegalOpCode = 0x20;
constexpr int kATAPIAdditionalSenseCode_MediumNotPresent = 0x3A;

/* CD-ROM speed (600KB/sec data, 706KB/sec raw). */
constexpr int kATAPISpeed_CDROM = 706;

ATAPI *atapi;
int idecallback = 0;

static void callreadcd(void);
static void atapicommand(void);

static struct
{
    uint8_t atastat;
    unsigned char error;
    int secount, sector, cylinder, head, drive, cylprecomp;
    unsigned char command;
    unsigned char fdisk;
    int pos;
    int packlen;
    int spt[2], hpc[2];
    int packetstatus;
    int cdpos, cdlen;
    unsigned char asc;
    int discchanged;
    int reset;
    FILE *hdfile[2];
    int skip512[2];
    int lba_cmd[2];
    uint16_t buffer[65536];
} ide;

static inline void ide_irq_raise(void)
{
    iomd.irqb.status |= IOMD_IRQB_IDE;
    updateirqs();
}

static inline void ide_irq_lower(void)
{
    iomd.irqb.status &= ~IOMD_IRQB_IDE;
    updateirqs();
}

static unsigned char ide_get_diagnostics(void)
{
    bool hasZero = (ide.hdfile[0] != nullptr);
    bool hasOne = (ide.hdfile[1] != nullptr);
    
    if (!hasZero && hasOne)
    {
        // Drive 5 only.
        return kATADeviceDiagnostic_ZeroFailOnePass;
    }
    else if (hasZero && !hasOne)
    {
        // Drive 4 only.
        return kATADeviceDiagnostic_ZeroPassOneFail;
    }
    else if (hasZero && hasOne)
    {
        // Both drive 4 and 5.
        return kATADeviceDiagnostic_ZeroPassOnePass;
    }
    
    // Neither drive is present.
    return kATADeviceDiagnostic_ZeroFailOneFail;
}

/**
 * Copy a string into a buffer, padding with spaces, and placing characters as
 * if they were packed into 16-bit values, stored little-endian.
 *
 * @param buf Destination buffer
 * @param offset Offset into the buffer
 * @param src Source string
 * @param len Length of destination buffer to fill in. Strings shorter than
 *            this length will be padded with spaces.
 */
static void ide_padstr(uint16_t *buf, int offset, const char *src, int len)
{
    int i, v;
    char *str = (char *) (buf + offset);

    for (i = 0; i < len; i++)
    {
        if (*src != '\0')
        {
            v = *src++;
        }
        else
        {
            v = ' ';
        }
        str[i ^ 1] = v;
    }
}

/**
 * Copy a string into a buffer, padding with spaces. Does not add string
 * terminator.
 *
 * @param buf      Destination buffer
 * @param buf_size Size of destination buffer to fill in. Strings shorter than
 *                 this length will be padded with spaces.
 * @param src      Source string
 */
static void ide_padstr8(uint8_t *buf, int buf_size, const char *src)
{
    int i;

    for (i = 0; i < buf_size; i++)
    {
        if (*src != '\0')
        {
            buf[i] = *src++;
        }
        else
        {
            buf[i] = ' ';
        }
    }
}

/**
 * Fill in ide.buffer with the output of the "IDENTIFY DEVICE" command
 */
static void ide_identify(void)
{
    uint32_t total_sectors = kIDEGeometryCylinders * kIDEGeometryHeads * kIDEGeometrySectors;
    if (total_sectors > kIDESectorLimit)
    {
        total_sectors = kIDESectorLimit;
    }
    
    memset(ide.buffer, 0, 512);
    
    ide.buffer[kATAIdentifyOffset_GeneralConfiguration] = kATAIdentifyConfiguration_ATADevice;
    ide.buffer[kATAIdentifyOffset_Cylinders] = kIDEGeometryCylinders;
    ide.buffer[kATAIdentifyOffset_Heads] = kIDEGeometryHeads;
    ide.buffer[kATAIdentifyOffset_Sectors] = kIDEGeometrySectors;
    ide.buffer[kATAIdentifyOffset_Capabilities49] = kATAIdentifyCapability49Flags_Mandatory;
    ide.buffer[kATAIdentifyOffset_Capabilities50] = kATAIdentifyCapability50Flags_Mandatory;
    ide.buffer[kATAIdentifyOffset_CurrentCylinders] = kIDEGeometryCylinders;
    ide.buffer[kATAIdentifyOffset_CurrentHeads] = kIDEGeometryHeads;
    ide.buffer[kATAIdentifyOffset_CurrentSectors] = kIDEGeometrySectors;
    ide.buffer[kATAIdentifyOffset_SectorCapacityLow] = (total_sectors & 0xFFFF);
    ide.buffer[kATAIdentifyOffset_SectorCapacityHigh] = (total_sectors >> 16) & 0xFFFF;
    ide.buffer[kATAIdentifyOffset_AddressableSectorsLow] = (total_sectors & 0xFFFF);
    ide.buffer[kATAIdentifyOffset_AddressableSectorsHigh] = (total_sectors >> 16) & 0xFFFF;
    ide.buffer[kATAIdentifyOffset_VersionMajor] = kATAIdentifyMajorVersion_7;
    ide.buffer[kATAIdentifyOffset_VersionMinor] = kATAIdentifyMinorVersion_ATA1532D;
    ide.buffer[kATAIdentifyOffset_Features82] = kATAIdentifyFeature82Flags_SupportsDeviceReset;
    ide.buffer[kATAIdentifyOffset_Features83] = kATAIdentifyFeature83Flags_Mandatory;
    ide.buffer[kATAIdentifyOffset_Features84] = kATAIdentifyFeature84Flags_Mandatory;
    ide.buffer[kATAIdentifyOffset_Features85] = kATAIdentifyFeature85Flags_SupportsDeviceReset;
    ide.buffer[kATAIdentifyOffset_Features87] = kATAIdentifyFeature87Flags_Mandatory;
    ide.buffer[kATAIdentifyOffset_UltraDMAModes] = kATAUltraDMAMode_6;
    ide.buffer[kATAIdentifyOffset_HardwareResetResult] = kATAHardwareResetResult_Mandatory;
    
    ide_padstr(ide.buffer, kATAIdentifyOffset_SerialNumber, "", kIdentifyLengthSerialNumber);
    ide_padstr(ide.buffer, kATAIdentifyOffset_Firmware, "v1.0", kIdentifyLengthFirmware);
    ide_padstr(ide.buffer, kATAIdentifyOffset_ModelNumber, "RPCEmuHD", kIdentifyLengthModelNumber);

}

/**
 * Fill in ide.buffer with the output of the "IDENTIFY PACKET DEVICE" command
 */
static void ide_atapi_identify(void)
{
    memset(ide.buffer, 0, 512);
    
    ide.buffer[kATAIdentifyOffset_GeneralConfiguration] = kATAIdentifyConfiguration_ATADevice | kATAIdentifyConfiguration_Removable;
    ide.buffer[kATAIdentifyOffset_Capabilities49] = kATAIdentifyCapability49Flags_Mandatory;
    ide.buffer[kATAIdentifyOffset_Capabilities50] = kATAIdentifyCapability50Flags_Mandatory;
    
    ide_padstr(ide.buffer, kATAIdentifyOffset_SerialNumber, "", kIdentifyLengthSerialNumber);
    ide_padstr(ide.buffer, kATAIdentifyOffset_Firmware, "v1.0", kIdentifyLengthFirmware);
    ide_padstr(ide.buffer, kATAIdentifyOffset_ModelNumber, "RPCEmuCD", kIdentifyLengthModelNumber);
}

/**
 * Fill in ide.buffer with the output of the ATAPI "MODE SENSE" command
 *
 * @param pos Offset within the buffer to start filling in data
 *
 * @return Offset within the buffer after the end of the data
 */
static uint32_t ide_atapi_mode_sense(uint32_t pos)
{
    uint8_t *buf = (uint8_t *) ide.buffer;

    /* &01 - Read error recovery */
    buf[pos++] = kATAPIModePageCode_RWError;
    buf[pos++] = 6; /* Page length */
    buf[pos++] = 0; /* Error recovery parameters */
    buf[pos++] = 3; /* Read retry count */
    buf[pos++] = 0; /* Reserved */
    buf[pos++] = 0; /* Reserved */
    buf[pos++] = 0; /* Reserved */
    buf[pos++] = 0; /* Reserved */

    /* &0D - CD-ROM Parameters */
    buf[pos++] = kATAPIModePageCode_CDRom;
    buf[pos++] = 6; /* Page length */
    buf[pos++] = 0; /* Reserved */
    buf[pos++] = 1; /* Inactivity time multiplier *NEEDED BY RISCOS* value is a guess */
    buf[pos++] = 0;
    buf[pos++] = 60; /* MSF settings */
    buf[pos++] = 0;
    buf[pos++] = 75; /* MSF settings */

    /* &2A - CD-ROM capabilities and mechanical status */
    buf[pos++] = kATAPIModePageCode_Capabilities;
    buf[pos++] = 0x12; /* Page length */
    buf[pos++] = 0;
    buf[pos++] = 0; /* CD-R methods */
    buf[pos++] = 1; /* Supports audio play, not multisession */
    buf[pos++] = 0; /* Some other stuff not supported */
    buf[pos++] = 0; /* Some other stuff not supported (lock state + eject) */
    buf[pos++] = 0; /* Some other stuff not supported */
    buf[pos++] = (uint8_t) (kATAPISpeed_CDROM >> 8);
    buf[pos++] = (uint8_t) kATAPISpeed_CDROM; /* Maximum speed */
    buf[pos++] = 0;
    buf[pos++] = 2; /* Number of audio levels - on and off only */
    buf[pos++] = 0;
    buf[pos++] = 0; /* Buffer size - none */
    buf[pos++] = (uint8_t) (kATAPISpeed_CDROM >> 8);
    buf[pos++] = (uint8_t) kATAPISpeed_CDROM; /* Current speed */
    buf[pos++] = 0;                     /* Reserved */
    buf[pos++] = 0;                     /* Drive digital format */
    buf[pos++] = 0;                     /* Reserved */
    buf[pos++] = 0;                     /* Reserved */

    return pos;
}

/**
 * Return the sector offset for the current register values
 */
static off64_t ide_get_sector(void)
{
    if (ide.lba_cmd[ide.drive] && !ide.skip512[ide.drive])
    {
        // Logical block addressing (LBA).
        // From ATA-3, head is bits 27:24, cylinder is 23:8, sector is 7:0
        return (off64_t) ((ide.head << 24) | (ide.cylinder << 8) | ide.sector);
    }
    else
    {
        // Cylinder/head/sector addressing (CHS).
        const int heads = ide.hpc[ide.drive];
        const int sectors = ide.spt[ide.drive];
        const int skip = ide.skip512[ide.drive];

        return ((((off64_t) ide.cylinder * heads) + ide.head) * sectors) + (ide.sector - 1) + skip;
    }
}

/**
 * Returns a boolean indicating whether a drive is a CD-ROM.
 */
static inline bool ide_drive_is_cdrom(void)
{
    return (ide.drive == 1 && configuration.cdrom_enabled);
}

/**
 * Returns a boolean indicating whether a drive is ready.
 */
static inline bool ide_drive_ready(void)
{
    // Do not allow drive 1 if the CD drive is enabled.
    if (configuration.cdrom_enabled && ide.drive == 1)
    {
        return false;
    }
    
    return ide.hdfile[ide.drive] != nullptr;
}

/**
 * Move to the next sector using CHS addressing
 */
static void ide_next_sector(void)
{
    if (ide.lba_cmd[ide.drive] && !ide.skip512[ide.drive])
    {
        // LBA Addressing
        uint32_t lba = (ide.head << 24) | (ide.cylinder << 8) | ide.sector;
        lba++;
        ide.head = (lba >> 24) & 0xf;
        ide.cylinder = (lba >> 8) & 0xffff;
        ide.sector = lba & 0xff;
    }
    else
    {
        // CHS Addressing
        ide.sector++;
        if (ide.sector == (ide.spt[ide.drive] + 1))
        {
            ide.sector = 1;
            ide.head++;
            if (ide.head == ide.hpc[ide.drive])
            {
                ide.head = 0;
                ide.cylinder++;
            }
        }
    }
}

/**
 * Given an open harddisc image, attempt to use a heuristic to determine
 * if the image is one of the 'bugged' (offset by 512 bytes/1 sector)
 * and also fill in the sectors per track and heads per cylinder values from
 * the image file (or use defaults if not valid)
 *
 * @param fh Open file handle
 * @param d drive number
 */
static void ide_image_set_spt_hpc_skip512(FILE *fh, int d)
{
    int log2_sec_size;

    ide.skip512[d] = 0;

    // Check wrong offset first
    fseeko64(fh, 0xfc0, SEEK_SET);
    log2_sec_size = getc(ide.hdfile[d]);
    ide.spt[d] = getc(ide.hdfile[d]);
    ide.hpc[d] = getc(ide.hdfile[d]);

    if ((ide.spt[d] == 0 || ide.spt[d] == EOF) || (ide.hpc[d] == 0 || ide.hpc[d] == EOF))
    {
        // Check the correct offset
        fseeko64(ide.hdfile[d], 0xdc0, SEEK_SET);
        log2_sec_size = getc(ide.hdfile[d]);
        ide.spt[d] = getc(ide.hdfile[d]);
        ide.hpc[d] = getc(ide.hdfile[d]);
        if ((ide.spt[d] == 0 || ide.spt[d] == EOF) || (ide.hpc[d] == 0 || ide.hpc[d] == EOF))
        {
            // Nothing found at either location, set sensible defaults
            ide.spt[d] = 63;
            ide.hpc[d] = 16;
        }
    }
    else
    {
        ide.skip512[d] = 1;
    }
    rpclog("IDE: drive %d: log2_sec_size %d, spt %d, hpc %d\n", d, log2_sec_size, ide.spt[d], ide.hpc[d]);
}

/**
 * Prepare a hard disc image, open the file and attach it to the IDE device
 *
 * @param d drive number 0 or 1
 * @param filename file containing HD image (relative to datadir)
 */
static void loadhd(int d, const char *filename)
{
    char imagepath[PATH_MAX];
    
    Path::makeFilePath(imagepath, DataDirectory::TopLevel, filename);

    if (ide.hdfile[d] == NULL)
    {
        /* Try to open existing hard disk image */
        ide.hdfile[d] = fopen64(imagepath, "rb+");
        if (ide.hdfile[d] == NULL)
        {
            /* Failed to open existing hard disk image */
            if (errno == ENOENT)
            {
                /* Failed because it does not exist,
                   so try to create new file */
                ide.hdfile[d] = fopen64(imagepath, "wb+");
                if (ide.hdfile[d] == NULL)
                {
                    fatal("Cannot create file '%s': %s", imagepath, strerror(errno));
                }
            }
            else
            {
                /* Failed for another reason */
                fatal("Cannot open file '%s': %s", imagepath, strerror(errno));
            }
        }
    }

    fseeko64(ide.hdfile[d], 0, SEEK_END);
    const off64_t filesize = ftello64(ide.hdfile[d]);

    ide_image_set_spt_hpc_skip512(ide.hdfile[d], d);

    rpclog("IDE: Loaded file '%s' as IDE disc %d, size %" PRId64 " MB (%" PRId64 ")%s\n", filename, d, (int64_t) filesize / 1024 / 1024, (int64_t) filesize, ide.skip512[d] ? ", BUG 512b Skip enabled" : "");
}

void resetide(void)
{
    int d;

    /* Close hard disk image files (if previously open) */
    for (d = 0; d < 2; d++)
    {
        if (ide.hdfile[d] != NULL)
        {
            fclose(ide.hdfile[d]);
            ide.hdfile[d] = NULL;
        }
    }

    ide.atastat = kATAStatus_DeviceReady;
    idecallback = 0;
    loadhd(0, "hd4.hdf");
    if (!configuration.cdrom_enabled)
    {
        loadhd(1, "hd5.hdf");
    }
}

void writeidew(uint16_t val)
{
#ifdef _RPCEMU_BIG_ENDIAN
    val = (val >> 8) | (val << 8);
#endif
    ide.buffer[ide.pos >> 1] = val;
    ide.pos += 2;

    if (ide.packetstatus == 4)
    {
        if (ide.pos >= (ide.packlen + 2))
        {
            ide.packetstatus = 5;
            idecallback = 6;
            ide_irq_lower();
        }
        return;
    }
    else if (ide.packetstatus == 5)
    {
        return;
    }
    else if (ide.command == kATACommand_Packet && ide.pos >= 0xC)
    {
        ide.pos = 0;
        ide.atastat = kATAStatus_Busy;
        ide.packetstatus = 1;
        idecallback = 60;
    }
    else if (ide.pos >= 512)
    {
        ide.pos = 0;
        ide.atastat = kATAStatus_Busy;
        idecallback = 0;
        callbackide();
    }
}

void writeide(uint16_t addr, uint8_t val)
{
    uint8_t *idebufferb = (uint8_t *) ide.buffer;

    switch (addr)
    {
        case 0x1F0: 
            /* Data */
            idebufferb[ide.pos++] = val;
            if (ide.pos >= 512)
            {
                ide.pos = 0;
                ide.atastat = kATAStatus_Busy;
                idecallback = 1000;
            }
            break;

        case 0x1F1: 
            /* Features */
            ide.cylprecomp = val;
            break;

        case 0x1F2: 
            /* Sector count */
            ide.secount = val;
            break;

        case 0x1F3: 
            /* Sector */
            ide.sector = val;
            break;

        case 0x1F4: 
            /* Cylinder low */
            ide.cylinder = (ide.cylinder & 0xFF00) | val;
            break;

        case 0x1F5: 
            /* Cylinder high */
            ide.cylinder = (ide.cylinder & 0xFF) | (val << 8);
            break;

        case 0x1F6: 
            /* Drive/head */
            ide.head = val & 0xF;
            if (((val >> 4) & 1) != ide.drive)
            {
                idecallback = 0;
                ide.atastat = kATAStatus_DeviceReady;
                ide.error = 0;
                ide.secount = 1;
                ide.sector = 1;
                ide.head = 0;
                ide.cylinder = 0;
                ide.cylprecomp = 0;
                ide.reset = 0;
                ide.command = 0;
                ide.packetstatus = 0;
                ide.packlen = 0;
                ide.cdlen = ide.cdpos = ide.pos = 0;
                memset(ide.buffer, 0, 512);
                ide_irq_lower();
            }
            ide.drive = (val >> 4) & 1;
            if (ide.lba_cmd[ide.drive] != (val & 0x40))
            {
                // prm bit 6 is LBA addressing flag, per command
                ide.lba_cmd[ide.drive] = val & 0x40;
                rpclog("IDE: drive %d command using %s\n", ide.drive, ide.lba_cmd[ide.drive] ? "LBA mode" : "CHS mode");
            }
            ide.pos = 0;
            ide.atastat = kATAStatus_DeviceReady;
            break;

        case 0x1F7: 
            /* Command register */
            ide.command = val;
            ide.error = 0;
            switch (val)
            {
                case kATACommand_SoftReset:
                    ide.atastat = kATAStatus_DeviceReady;
                    idecallback = 100;
                    break;

                case kATACommand_Recalibrate:
                case kATACommand_Seek:
                    ide.atastat = kATAStatus_DeviceReady;
                    idecallback = 100;
                    break;

                case kATACommand_ReadSectors28:
                    // This command in particular seems to cause disc error 22 on RISC OS 5, so process it immediately.
                    ide.atastat = kATAStatus_Busy;
                    idecallback = 0;
                    callbackide();
                    break;

                case kATACommand_WriteSectors28:
                    ide.atastat = kATAStatus_DataRequest;
                    ide.pos = 0;
                    break;

                case kATACommand_VerifySectors28:
                    ide.atastat = kATAStatus_Busy;
                    idecallback = 0;
                    callbackide();
                    break;

                case kATACommand_Format:
                    ide.atastat = kATAStatus_DataRequest;
                    idecallback = 0;
                    callbackide();
                    break;

                case kATACommand_InitialiseDeviceParameters:
                    ide.atastat = kATAStatus_Busy;
                    idecallback = 0;
                    callbackide();
                    break;

                case kATACommand_IdentifyPacketDevice:
                case kATACommand_Idle:
                    ide.atastat = kATAStatus_Busy;
                    idecallback = 200;
                    break;

                case kATACommand_IdentifyDevice:
                    ide.atastat = kATAStatus_Busy;
                    idecallback = 200;
                    break;

                case kATACommand_Packet:
                    ide.packetstatus = 0;
                    ide.atastat = kATAStatus_Busy;
                    idecallback = 30;
                    ide.pos = 0;
                    break;
                    
                default:
                    ide.atastat = kATAStatus_DeviceReady | kATAStatus_Error;
                    ide.error = kATAError_Abort;
                    ide_irq_raise();
                    break;
                    
            }
            break;

        case 0x3F6: 
            /* Device control */
            if ((ide.fdisk & 4) && !(val & 4))
            {
                idecallback = 500;
                ide.reset = 1;
                ide.atastat = kATAStatus_Busy;
            }
            ide.fdisk = val;
            break;
    }
}

uint8_t readide(uint16_t addr)
{
    const uint8_t *idebufferb = (const uint8_t *) ide.buffer;
    uint8_t temp;

    switch (addr)
    {
        case 0x1F0: 
            /* Data */
            temp = idebufferb[ide.pos++];
            if (ide.pos >= 512)
            {
                ide.pos = 0;
                ide.atastat = kATAStatus_DeviceReady;
            }
            return temp;

        case 0x1F1: 
            /* Error */
            return ide.error;

        case 0x1F2: 
            /* Sector count */
            return (uint8_t) ide.secount;

        case 0x1F3: 
            /* Sector */
            return (uint8_t) ide.sector;

        case 0x1F4:
            /* Cylinder low */
            return (uint8_t) (ide.cylinder & 0xFF);

        case 0x1F5: 
            /* Cylinder high */
            return (uint8_t) (ide.cylinder >> 8);

        case 0x1F6:
            /* Drive/head */
            return (uint8_t) (ide.head | (ide.drive << 4));

        case 0x1F7: 
            /* Status */
            ide_irq_lower();
            return ide.atastat;

        case 0x3F6:
            /* Alternate status */
            return ide.atastat;
    }
    
    return 0;
}

uint16_t readidew(void)
{
    uint16_t result;

    result = ide.buffer[ide.pos >> 1];
#ifdef _RPCEMU_BIG_ENDIAN
    result = (result >> 8) | (result << 8);
#endif
    ide.pos += 2;
    if ((ide.pos >= 512 && ide.command != kATACommand_Packet) || (ide.command == kATACommand_Packet && ide.pos >= ide.packlen))
    {
        ide.pos = 0;
        if (ide.command == kATACommand_Packet && ide.packetstatus == 6)
        {
            callreadcd();
        }
        else
        {
            ide.atastat = kATAStatus_DeviceReady;
            ide.packetstatus = 0;
            if (ide.command == kATACommand_ReadSectors28)
            {
                ide.secount--;
                if (ide.secount)
                {
                    ide_next_sector();
                    ide.atastat = kATAStatus_Busy;
                    idecallback = 0;
                    callbackide();
                }
            }
        }
    }
    return result;
}

static void ide_abort_command(void)
{
    ide.atastat = kATAStatus_DeviceReady | kATAStatus_Error;
    ide.error = kATAError_Abort;
    ide_irq_raise();
}

static void ide_device_control_reset(void)
{
    ide.atastat = kATAStatus_DeviceReady;
    ide.secount = 1;
    ide.sector = 1;
    ide.head = 0;
    ide.cylinder = 0;
    ide.reset = 0;
    ide.error = 0;
    
    // Post-3.71 versions of RISC OS automatically detect IDE hard drives, instead of using *Configure IDEDiscs.
    // This relies on the value in the error register following a reset.
    // This was ignored in previous versions, but needs to be correct for ADFS hard drives to show in RISC OS 5.
    // See: table 28 of T13/1699-D or table 8 of X3T13/2008D.
    
    ide.error = ide_get_diagnostics();
}

static void ide_command_device_soft_reset(void)
{
    ide.atastat = kATAStatus_DeviceReady;
    ide.error = 1;
    ide.secount = ide.sector = 1;
    
    if (ide_drive_is_cdrom())
    {
        ide.cylinder = 0xEB14;
    }
    else
    {
        ide.cylinder = 0;
    }
    ide_irq_raise();
}

static void ide_command_recalibrate_or_seek(void)
{
    if (ide_drive_is_cdrom())
    {
        ide_abort_command();
        return;
    }
    ide.atastat = kATAStatus_DeviceReady;
    ide_irq_raise();
}

static void ide_command_read_sectors_28(void)
{
    if (ide_drive_is_cdrom())
    {
        ide_abort_command();
        return;
    }
    
    off64_t addr = ide_get_sector() * 512;
    
    fseeko64(ide.hdfile[ide.drive], addr, SEEK_SET);
    if (fread(ide.buffer, 1, 512, ide.hdfile[ide.drive]) != 512)
    {
        // Beyond current extent of file - return zero data
        memset(ide.buffer, 0, 512);
    }
    
    ide.pos = 0;
    ide.atastat = kATAStatus_DataRequest;
    ide_irq_raise();
}

static void ide_command_write_sectors_28(void)
{
    if (ide_drive_is_cdrom())
    {
        ide_abort_command();
        return;
    }
    
    off64_t addr = ide_get_sector() * 512;
    
    fseeko64(ide.hdfile[ide.drive], addr, SEEK_SET);
    fwrite(ide.buffer, 512, 1, ide.hdfile[ide.drive]);
    fflush(ide.hdfile[ide.drive]);
    
    ide_irq_raise();
    
    ide.secount--;
    
    if (ide.secount != 0)
    {
        ide.atastat = kATAStatus_DataRequest;
        ide.pos = 0;
        ide_next_sector();
    }
    else
    {
        ide.atastat = kATAStatus_DeviceReady;
    }
}

static void ide_command_verify_28(void)
{
    if (ide_drive_is_cdrom())
    {
        ide_abort_command();
        return;
    }
    
    ide.pos = 0;
    ide.atastat = kATAStatus_DeviceReady;
    ide_irq_raise();
}

static void ide_command_format(void)
{
    if (ide_drive_is_cdrom())
    {
        ide_abort_command();
        return;
    }
    
    off64_t addr = ide_get_sector() * 512;
    
    fseeko64(ide.hdfile[ide.drive], addr, SEEK_SET);
    
    memset(ide.buffer, 0, 512);
    
    for (int c = 0; c < ide.secount; c++)
    {
        fwrite(ide.buffer, 512, 1, ide.hdfile[ide.drive]);
    }
    
    fflush(ide.hdfile[ide.drive]);
    
    ide.atastat = kATAStatus_DeviceReady;
    ide_irq_raise();
}

static void ata_command_initialise_device_parameters(void)
{
    if (ide_drive_is_cdrom())
    {
        ide_abort_command();
        return;
    }
    
    ide.spt[ide.drive] = ide.secount;
    ide.hpc[ide.drive] = ide.head + 1;
    ide.atastat = kATAStatus_DeviceReady;
    ide_irq_raise();
}

static void ata_command_identify_packet_device(void)
{
    if (ide_drive_is_cdrom())
    {
        ide_atapi_identify();
        ide.pos = 0;
        ide.error = 0;
        ide.atastat = kATAStatus_DataRequest;
        ide_irq_raise();
        
        return;
    }
    
    ide_abort_command();
}

static void ide_command_idle(void)
{
    ide_abort_command();
}

static void ide_command_identify(void)
{
    if (ide_drive_is_cdrom())
    {
        ide.secount = 1;
        ide.sector = 1;
        ide.cylinder = 0xEB14;
        ide.drive = 0;
        ide.head = 0;
        
        ide_abort_command();
        return;
    }
    
    ide_identify();
    ide.pos = 0;
    ide.atastat = kATAStatus_DataRequest;
    ide_irq_raise();
}

static void ide_command_packet(void)
{
    if (!ide.packetstatus)
    {
        ide.pos = 0;
        ide.error = (uint8_t) ((ide.secount & 0xF8) | 1);
        ide.atastat = kATAStatus_DataRequest;
        ide_irq_raise();
    }
    else if (ide.packetstatus == 1)
    {
        ide.atastat = kATAStatus_Busy;
        atapicommand();
    }
    else if (ide.packetstatus == 2)
    {
        ide.atastat = kATAStatus_DeviceReady;
        ide_irq_raise();
    }
    else if (ide.packetstatus == 3)
    {
        ide.atastat = kATAStatus_DataRequest;
        ide_irq_raise();
        ide.packetstatus = 0xFF;
    }
    else if (ide.packetstatus == 4)
    {
        ide.atastat = kATAStatus_DataRequest;
        ide_irq_raise();
        ide.pos = 2;
    }
    else if (ide.packetstatus == 5)
    {
        atapicommand();
    }
    else if (ide.packetstatus == 6)
    {
        /* Read CD callback */
        ide.atastat = kATAStatus_DataRequest;
        ide_irq_raise();
    }
    else if (ide.packetstatus == 0x80)
    {
        /* Error callback */
        ide.atastat = kATAStatus_DeviceReady | kATAStatus_Error;
        ide_irq_raise();
    }
}

void callbackide(void)
{
    if (ide.reset)
    {
        // A reset triggered by writing to the device control address.
        ide_device_control_reset();
        return;
    }
    
    switch (ide.command)
    {
        case kATACommand_SoftReset:
            ide_command_device_soft_reset();
            break;

        case kATACommand_Recalibrate:
        case kATACommand_Seek:
            ide_command_recalibrate_or_seek();
            break;

        case kATACommand_ReadSectors28:
            ide_command_read_sectors_28();
            break;

        case kATACommand_WriteSectors28:
            ide_command_write_sectors_28();
            break;

        case kATACommand_VerifySectors28:
            ide_command_verify_28();
            break;

        case kATACommand_Format:
            ide_command_format();
            break;

        case kATACommand_InitialiseDeviceParameters:
            ata_command_initialise_device_parameters();
            break;

        case kATACommand_IdentifyPacketDevice:
            ata_command_identify_packet_device();
            break;

        case kATACommand_Idle:
            ide_command_idle();
            break;

        case kATACommand_IdentifyDevice:
            ide_command_identify();
            break;

        case kATACommand_Packet:
            ide_command_packet();
            break;
            
    }
}

/*ATAPI CD-ROM emulation
  This mostly seems to work. It is implemented only on Windows at the moment as
  I haven't had time to implement any interfaces for it in the generic gui.
  It mostly depends on driver files - cdrom-iso.c for ISO image files (in theory
  on any platform) and cdrom-ioctl.c for Win32 IOCTL access. There's an ATAPI
  interface defined in ide.h.
  There are a couple of bugs in the CD audio handling.
  */

static void atapi_notready(void)
{
    ide.atastat = kATAStatus_DeviceReady | kATAStatus_Error;
    ide.error = (kATAPISenseKey_NotReady << 4) | kATAError_Abort;
    if (ide.discchanged)
    {
        ide.error |= kATAError_MediaChangeRequested;
    }
    ide.discchanged = 0;
    ide.asc = kATAPIAdditionalSenseCode_MediumNotPresent;
    ide.packetstatus = 0x80;
    idecallback = 50;
}

void atapi_discchanged(void)
{
    ide.discchanged = 1;
}

static void atapicommand(void)
{
    uint8_t *idebufferb = (uint8_t *) ide.buffer;
    int c;
    int len;
    int msf;
    int pos = 0;
    msf = idebufferb[1] & 2;

    switch (idebufferb[0])
    {
        case kATAPICommand_TestUnitReady:
            if (!atapi->ready())
            {
                atapi_notready();
                return;
            }
            ide.packetstatus = 2;
            idecallback = 50;
            break;

        case kATAPICommand_RequestSense:
            /*Will return 18 bytes of 0*/
            memset(idebufferb, 0, 512);
            ide.packetstatus = 3;
            ide.cylinder = 18;
            ide.secount = 2;
            ide.pos = 0;
            idecallback = 60;
            ide.packlen = 18;
            break;

        case kATAPICommand_SetSpeed:
            ide.packetstatus = 2;
            idecallback = 50;
            break;

        case kATAPICommand_ReadTOCPMAATIP:
            if (!atapi->ready())
            {
                atapi_notready();
                return;
            }
            len = atapi->readtoc(idebufferb, idebufferb[6], msf);
            ide.packetstatus = 3;
            ide.cylinder = len;
            ide.secount = 2;
            ide.pos = 0;
            idecallback = 60;
            ide.packlen = len;
            break;

        case kATAPICommand_ReadCD:
            if (!atapi->ready())
            {
                atapi_notready();
                return;
            }
            if (idebufferb[9] != 0x10)
            {
                rpclog("Bad flags bits %02X\n", idebufferb[9]);
                exit(-1);
            }
            ide.cdlen = (idebufferb[6] << 16) | (idebufferb[7] << 8) | idebufferb[8];
            ide.cdpos = (idebufferb[2] << 24) | (idebufferb[3] << 16) | (idebufferb[4] << 8) | idebufferb[5];
            atapi->readsector(idebufferb, ide.cdpos);

            ide.cdpos++;
            ide.cdlen--;
            if (ide.cdlen >= 0)
            {
                ide.packetstatus = 6;
            }
            else
            {
                ide.packetstatus = 3;
            }
            ide.cylinder = 2048;
            ide.secount = 2;
            ide.pos = 0;
            idecallback = 60;
            ide.packlen = 2048;
            return;

        case kATAPICommand_ReadHeader:
            if (!atapi->ready())
            {
                atapi_notready();
                return;
            }
            if (msf)
            {
                rpclog("Read Header MSF!\n");
                exit(-1);
            }
            for (c = 0; c < 4; c++)
            {
                idebufferb[c + 4] = idebufferb[c + 2];
            }
            idebufferb[0] = 1; /*2048 bytes user data*/
            idebufferb[1] = idebufferb[2] = idebufferb[3] = 0;

            ide.packetstatus = 3;
            ide.cylinder = 8;
            ide.secount = 2;
            ide.pos = 0;
            idecallback = 60;
            ide.packlen = 8;
            return;

        case kATAPICommand_ModeSense10:
            if (!atapi->ready())
            {
                atapi_notready();
                return;
            }
            if (idebufferb[2] != kATAPIModePageCode_All)
            {
                rpclog("Bad mode sense - not 3F\n");
                rpclog("Packet data :\n");
                for (c = 0; c < 12; c++)
                {
                    rpclog("%02X\n", idebufferb[c]);
                }
                exit(-1);
            }
            len = (idebufferb[8] | (idebufferb[7] << 8));
            for (c = 0; c < len; c++)
            {
                idebufferb[c] = 0;
            }
            /*Set mode parameter header - bytes 0 & 1 are data length (filled out later),
              byte 2 is media type*/
            idebufferb[2] = 1; /*120mm data CD-ROM*/

            len = ide_atapi_mode_sense(8);

            idebufferb[0] = len >> 8;
            idebufferb[1] = len & 255;
            ide.packetstatus = 3;
            ide.cylinder = len;
            ide.secount = 2;
            ide.pos = 0;
            idecallback = 60;
            ide.packlen = len;
            return;

        case kATAPICommand_ModeSelect10:
            if (!atapi->ready())
            {
                atapi_notready();
                return;
            }
            if (ide.packetstatus == 5)
            {
                ide.atastat = 0;
                ide_irq_raise();
                ide.packetstatus = 0xFF;
                ide.pos = 0;
            }
            else
            {
                len = (idebufferb[7] << 8) | idebufferb[8];
                ide.packetstatus = 4;
                ide.cylinder = len;
                ide.secount = 2;
                ide.pos = 0;
                idecallback = 6;
                ide.packlen = len;
            }
            return;

        case kATAPICommand_PlayAudio12:
            if (!atapi->ready())
            {
                atapi_notready();
                return;
            }
            /* This is apparently deprecated in the ATAPI spec, and apparently
              has been since 1995 (!). Hence I'm having to guess most of it. */
            pos = (idebufferb[3] << 16) | (idebufferb[4] << 8) | idebufferb[5];
            len = (idebufferb[7] << 16) | (idebufferb[8] << 8) | idebufferb[9];
            atapi->playaudio(pos, len);
            ide.packetstatus = 2;
            idecallback = 50;
            break;

        case kATAPICommand_ReadSubChannel:
            if (!atapi->ready())
            {
                atapi_notready();
                return;
            }
            if (idebufferb[3] != 1)
            {
                rpclog("Bad read subchannel!\n");
                rpclog("Packet data :\n");
                for (c = 0; c < 12; c++)
                {
                    rpclog("%02X\n", idebufferb[c]);
                }
                arm_dump();
                exit(-1);
            }
            pos = 0;
            idebufferb[pos++] = 0;
            idebufferb[pos++] = 0; /*Audio status*/
            idebufferb[pos++] = 0;
            idebufferb[pos++] = 0; /*Subchannel length*/
            idebufferb[pos++] = 1; /*Format code*/
            idebufferb[1] = atapi->getcurrentsubchannel(&idebufferb[5], msf);
            len = 11 + 5;
            ide.packetstatus = 3;
            ide.cylinder = len;
            ide.secount = 2;
            ide.pos = 0;
            idecallback = 60;
            ide.packlen = len;
            break;

        case kATAPICommand_StartStopUnit:
            if (idebufferb[4] != 2 && idebufferb[4] != 3 && idebufferb[4])
            {
                rpclog("Bad start/stop unit command\n");
                rpclog("Packet data :\n");
                for (c = 0; c < 12; c++)
                {
                    rpclog("%02X\n", idebufferb[c]);
                }
                exit(-1);
            }
            if (!idebufferb[4])
            {
                atapi->stop();
            }
            else if (idebufferb[4] == 2)
            {
                atapi->eject();
            }
            else
            {
                atapi->load();
            }
            ide.packetstatus = 2;
            idecallback = 50;
            break;

        case kATAPICommand_Inquiry:
            idebufferb[0] = 5; /*CD-ROM*/
            idebufferb[1] = 0;
            idebufferb[2] = 0;
            idebufferb[3] = 0;
            idebufferb[4] = 31;
            idebufferb[5] = 0;
            idebufferb[6] = 0;
            idebufferb[7] = 0;
            ide_padstr8(idebufferb + 8, 8, "RPCEmu");     /* Vendor */
            ide_padstr8(idebufferb + 16, 16, "RPCEmuCD"); /* Product */
            ide_padstr8(idebufferb + 32, 4, "v1.0");      /* Revision */

            len = 36;
            ide.packetstatus = 3;
            ide.cylinder = len;
            ide.secount = 2;
            ide.pos = 0;
            idecallback = 60;
            ide.packlen = len;
            break;

        case kATAPICommand_PauseResume:
            if (!atapi->ready())
            {
                atapi_notready();
                return;
            }
            if (idebufferb[8] & 1)
            {
                atapi->resume();
            }
            else
            {
                atapi->pause();
            }
            ide.packetstatus = 2;
            idecallback = 50;
            break;

        case kATAPICommand_Seek10:
            if (!atapi->ready())
            {
                atapi_notready();
                return;
            }
            pos = (idebufferb[3] << 16) | (idebufferb[4] << 8) | idebufferb[5];
            atapi->seek(pos);
            ide.packetstatus = 2;
            idecallback = 50;
            break;

        case kATAPICommand_SendDVDStructure:
        default:
            ide.atastat = kATAStatus_DeviceReady | kATAStatus_Error;
            ide.error = (kATAPISenseKey_IllegalRequest << 4) | kATAError_Abort;
            if (ide.discchanged)
            {
                ide.error |= kATAError_MediaChangeRequested;
            }
            ide.discchanged = 0;
            ide.asc = kATAPIAdditionalSenseCode_IllegalOpCode;
            ide.packetstatus = 0x80;
            idecallback = 50;
            break;
            
    }
}

static void callreadcd(void)
{
    ide_irq_lower();
    if (ide.cdlen <= 0)
    {
        ide.packetstatus = 2;
        idecallback = 20;
        return;
    }
    ide.atastat = kATAStatus_Busy;

    atapi->readsector((uint8_t *) ide.buffer, ide.cdpos);

    ide.cdpos++;
    ide.cdlen--;
    ide.packetstatus = 6;
    ide.cylinder = 2048;
    ide.secount = 2;
    ide.pos = 0;
    idecallback = 60;
    ide.packlen = 2048;
}
