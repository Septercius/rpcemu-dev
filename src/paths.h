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

#ifndef PATHS_H
#define PATHS_H

#include <stdbool.h>

class QDir;

enum class DataDirectory
{
    TopLevel = 0,
    NetRom = 1,
    PoduleRom = 2,
    Rom = 3
};

class Path
{
    
public:
    static void append(char *buffer, const char *path);
    
    static bool directoryExists(const char *path);
    static bool fileExists(const char *path);
    
    static const char* extension(const char *path);
    static const char* fileName(const char *path);
    
    static void join(char *buffer, const char *left, const char *right);
    
    static void makeAbsolute(char *buffer, const char *path);
    static void makeDirectoryPath(char *buffer, DataDirectory directory);
    static void makeFilePath(char *buffer, DataDirectory directory, const char *fileName);
    static void makeHostFSPath(char *buffer, const char *path);
    static void makeHostFSPath(char *buffer, const char *left, const char *right);
    
private:
    
    static QDir resolvePath(DataDirectory directory);

};

#endif
