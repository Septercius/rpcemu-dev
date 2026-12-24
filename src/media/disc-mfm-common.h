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

#ifndef DISC_MFM_COMMON_H
#define DISC_MFM_COMMON_H

struct mfm_t
{
    uint8_t track_data[2][65536]; /*[side][byte]*/
    int track_len[3];
    int track_index[3];

    int sector, track, side, drive, density;

    int in_read, in_write, in_readaddr, in_format;
    int sync_required;
    uint64_t buffer;
    int pos, revs;
    int indextime_blank;
    int pollbytesleft, pollbitsleft, ddidbitsleft;
    int readidpoll, readdatapoll, writedatapoll;
    int rw_write;
    int nextsector;
    uint8_t sectordat[1026];
    uint16_t crc;
    int lastdat[2], sectorcrc[2];
    int sectorsize, fdc_sectorsize;
    int last_bit;

    int write_protected;
    void (*writeback)(int drive);
};

extern void mfm_init(void);
extern void mfm_common_poll(mfm_t *mfm);
extern void mfm_readsector(mfm_t *mfm, int drive, int sector, int track, int side, int density);
extern void mfm_writesector(mfm_t *mfm, int drive, int sector, int track, int side, int density);
extern void mfm_readaddress(mfm_t *mfm, int drive, int track, int side, int density);
extern void mfm_format(mfm_t *mfm, int drive, int track, int side, int density);
extern void mfm_stop(mfm_t *mfm);

#endif

