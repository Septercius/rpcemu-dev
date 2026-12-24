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

/* Main header file */

#ifndef RPCEMU_H
#define RPCEMU_H

#include <climits>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "configuration.h"
#include "iomd.h"
#include "superio.h"

/* URLs used for the help menu weblinks */
#define URL_MANUAL "http://www.marutan.net/rpcemu/manual/"
#define URL_WEBSITE "http://www.marutan.net/rpcemu/"

#if !defined(_DEBUG) && !defined(NDEBUG)
#define NDEBUG
#endif

/* If we're not using GNU C, elide __attribute__ */
#ifndef __GNUC__
#define __attribute__(x) /*NOTHING*/
#endif

extern void rpcemu_nat_forward_add(PortForwardRule rule);
extern void rpcemu_nat_forward_remove(PortForwardRule rule);

extern uint32_t inscount;

extern void fatal(const char *format, ...) __attribute__((format(printf, 1, 2))) __attribute__((noreturn));
extern void error(const char *format, ...) __attribute__((format(printf, 1, 2)));

extern void updateirqs(void);

extern void sound_thread_wakeup(void);
extern void sound_thread_start(void);
extern void sound_thread_close(void);

/* Additional logging functions (optional) */
extern void rpcemu_log_platform(void);

/* rpcemu.c */
extern void rpcemu_prestart(void);
extern void rpcemu_start(void);
extern void execrpcemu(void);
extern void rpcemu_idle(void);
extern void endrpcemu(void);
extern void resetrpc(void);
extern void rpcemu_floppy_load(int drive, const char *filename);
extern void rpclog(const char *format, ...) __attribute__((format(printf, 1, 2)));
extern void rpcemu_model_changed(Model model);
extern bool rpcemu_config_is_reset_required(const Configuration *new_config, Model new_model);
extern void rpcemu_config_apply_new_settings(Configuration *new_config, Model new_model);

extern void rpcemu_log_information();

extern bool rpcemu_hostfs_is_reset_required(const Configuration *new_config);
extern void rpcemu_config_apply_new_hostfs(Configuration *new_config);

extern int drawscre;
extern int terminating;
extern char discname[2][260];

/* Performance measuring variables */
extern int updatemips;
struct Perf
{
    float mips;
    float mhz;
    float tlb_sec;
    float flush_sec;
    uint32_t mips_count;
    float mips_total;
};
extern Perf perf;

/* UNIMPLEMENTED requires variable argument macros
   GCC extension or C99 */
#if defined(_DEBUG) && (defined(__GNUC__) || __STDC_VERSION__ >= 199901L)
/**
 * UNIMPLEMENTED
 *
 * Used to report sections of code that have not been implemented yet
 *
 * @param section Section code is missing from eg. "IOMD register" or
 *                "HostFS filecore message"
 * @param format  Section specific information
 * @param ...     Section specific information variable arguments
 */
#define UNIMPLEMENTED(section, format, args...) UNIMPLEMENTEDFL(__FILE__, __LINE__, (section), (format), ##args)

void UNIMPLEMENTEDFL(const char *file, unsigned line, const char *section, const char *format, ...) __attribute__((format(printf, 4, 5)));
#else
/* This function has no corresponding body, the compiler
   is clever enough to use it to swallow the arguments to
   debugging calls */
void unimplemented_null(const char *section, const char *format, ...) __attribute__((format(printf, 2, 3)));

#define UNIMPLEMENTED 1 ? (void) 0 : (void) unimplemented_null

#endif

/* Acknowledge and prevent -Wunused-parameter warnings on functions
 * where the parameter is part of more generic API */
#define NOT_USED(arg) (void) arg

#endif
