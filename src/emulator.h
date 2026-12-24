/*
  RPCEmu - An Acorn system emulator

  Copyright (C) 2016-2017 Peter Howkins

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
#ifndef EMULATOR_H
#define EMULATOR_H

#include <cstdint>

#include <QAtomicInt>
#include <QKeyEvent>
#include <QtCore>

#include "rpcemu.h"

/// Instruction counter shared between Emulator and GUI threads
extern QAtomicInt instruction_count;
extern QAtomicInt iomd_timer_count;  ///< IOMD timer counter shared between Emulator and GUI threads
extern QAtomicInt video_timer_count; ///< Video timer counter shared between Emulator and GUI threads

extern int mouse_captured;
extern Configuration *pconfig_copy;

extern void rpcemu_video_update(const uint32_t *buffer, int xsize, int ysize, int yl, int yh, int double_size, int host_xsize, int host_ysize);
extern void rpcemu_move_host_mouse(uint16_t x, uint16_t y);
extern void rpcemu_idle_process_events(void);
extern void rpcemu_send_nat_rule_to_gui(PortForwardRule rule);
extern uint64_t rpcemu_nsec_timer_ticks(void);

class Emulator : public QObject
{
    Q_OBJECT
  public:
    Emulator();

    void idle_process_events();

    int64_t get_elapsed_timer() const { return elapsed_timer.nsecsElapsed(); }

  signals:
    void finished();

    void video_flyback_signal();

    void key_press_signal(unsigned scan_code);

    void key_release_signal(unsigned scan_code);

#if defined(RPCEMU_PLATFORM_MACOS)
    void modifier_keys_changed_signal(unsigned long mask);
    void modifier_keys_reset_signal();
#endif /* RPCEMU_PLATFORM_MACOS */

    void mouse_move_signal(int x, int y);
    void mouse_move_relative_signal(int dx, int dy);
    void mouse_press_signal(int buttons);
    void mouse_release_signal(int buttons);
    void mouse_wheel_signal(int dy);

    // GUI actions
    void reset_signal();
    void exit_signal();
    void load_disc_0_signal(QString discname);
    void load_disc_1_signal(QString discname);
    void cpu_idle_signal();
    void cdrom_disabled_signal();
    void cdrom_empty_signal();
    void cdrom_load_iso_signal(const QString &discname);
    void cdrom_ioctl_signal();
    void cdrom_win_ioctl_signal(char drive_letter);
    void mouse_hack_signal();
    void mouse_twobutton_signal();
    void config_updated_signal(Configuration *new_config, Model new_model);
    void show_fullscreen_message_off_signal();
    void hostfs_updated_signal(Configuration *new_config);

#ifdef FEATURE_NETWORKING
    void network_config_updated_signal(NetworkType network_type, QString bridgename, QString ipaddress);
    void nat_rule_add_signal(PortForwardRule rule);
    void nat_rule_edit_signal(PortForwardRule old_rule, PortForwardRule new_rule);
    void nat_rule_remove_signal(PortForwardRule rule);
#endif /* FEATURE_NETWORKING */

  public slots:
    void mainemuloop();

    void video_flyback();

    void key_press(unsigned scan_code);

    void key_release(unsigned scan_code);

#if defined(RPCEMU_PLATFORM_MACOS)
    void modifier_keys_changed(unsigned long mask);
    void modifier_keys_reset();
#endif /* RPCEMU_PLATFORM_MACOS */

    void mouse_move(int x, int y);
    void mouse_move_relative(int dx, int dy);
    void mouse_press(int buttons);
    void mouse_release(int buttons);
    void mouse_wheel(int dy);

    // GUI actions
    void reset();
    void exit();
    void load_disc_0(QString discname);
    void load_disc_1(QString discname);
    void cpu_idle();
    void cdrom_disabled();
    void cdrom_empty();
    void cdrom_load_iso(QString discname);
    
#if defined(RPCEMU_PLATFORM_LINUX)
    void cdrom_ioctl();
#endif /* linux */
    
#if defined(RPCEMU_PLATFORM_WIN32)
    void cdrom_win_ioctl(char drive_letter);
#endif /* win32 */
    
    void mouse_hack();
    void mouse_twobutton();
    void config_updated(Configuration *new_config, Model new_model);
    void show_fullscreen_message_off();
    void hostfs_updated(Configuration *new_config);

#ifdef FEATURE_NETWORKING
    void network_config_updated(NetworkType network_type, QString bridgename, QString ipaddress);
    void nat_rule_add(PortForwardRule rule);
    void nat_rule_edit(PortForwardRule old_rule, PortForwardRule new_rule);
    void nat_rule_remove(PortForwardRule rule);
#endif

  private:
    QElapsedTimer elapsed_timer;
    int32_t video_timer_interval; ///< Interval between video timer events (in nanoseconds)
    qint64 iomd_timer_next;       ///< Time after which the IOMD timer should trigger
    qint64 video_timer_next;      ///< Time after which the video timer should trigger
};

#endif /* EMULATOR_H */
