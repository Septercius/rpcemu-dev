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

#ifndef DISC_H
#define DISC_H

struct disc_funcs
{
    void (*seek)(int drive, int track);
    void (*readsector)(int drive, int sector, int track, int side, int density);
    void (*writesector)(int drive, int sector, int track, int side, int density);
    void (*readaddress)(int drive, int track, int side, int density);
    void (*format)(int drive, int track, int side, int density);
    void (*stop)();
    void (*poll)();
    void (*close)(int drive);
};

extern disc_funcs *drive_funcs[2];

extern void disc_set_drivesel(int drive);
extern void disc_poll(void);
extern int disc_get_current_track(int drive);
extern void disc_seek(int drive, int track);
extern void disc_readsector(int drive, int sector, int track, int side, int density);
extern void disc_writesector(int drive, int sector, int track, int side, int density);
extern void disc_readaddress(int drive, int track, int side, int density);
extern void disc_format(int drive, int track, int side, int density);
extern void disc_stop(int drive);

#endif
