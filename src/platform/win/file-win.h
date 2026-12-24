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

#ifndef FILE_WIN_H
#define FILE_WIN_H

#ifdef _MSC_VER // Microsoft Visual Studio
#define fseeko64(_a, _b, _c) fseek(_a, (long) _b, _c)
__declspec(dllimport) void __stdcall Sleep(unsigned long dwMilliseconds);
#endif
#define sleep(x) Sleep(x)

#endif
