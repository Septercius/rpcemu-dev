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

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <QDir>
#include <QFileInfo>

#ifdef _MSC_VER
#define PATH_MAX 1024
#endif

#include "paths.h"
#include "platform-common.h"
#include "rpcemu.h"

constexpr char kNameNetRom[] = "netroms";
constexpr char kNamePoduleRom[] = "poduleroms";
constexpr char kNameRom[] = "roms";

bool Path::directoryExists(const char *path)
{
    QDir dir(path);
    return dir.exists();
}

bool Path::fileExists(const char *path)
{
    QFileInfo info(path);
    return info.exists() && info.isFile();
}

const char *Path::extension(const char *path)
{
    QFileInfo info(path);
    
    QString extension = info.suffix();
    QByteArray ba = extension.toUtf8();
    
    char *buffer = strdup(ba.data());
    return buffer;
}

const char *Path::fileName(const char *path)
{
    QFileInfo info(path);

    QString fileName = info.fileName();
    QByteArray ba = fileName.toUtf8();

    char *buffer = strdup(ba.data());
    return buffer;
}

void Path::makeAbsolute(char *buffer, const char *path)
{
    QString p = QDir::fromNativeSeparators(path);
    QDir dir(p);
    QString absolutePath;

    if (dir.isRelative())
    {
#ifdef RPCEMU_PLATFORM_MACOS
        // Paths on the Mac are relative to the data directory.
        QDir root(rpcemu_get_datadir());
        QDir fullPath = root.absoluteFilePath(dir.path());

        absolutePath = fullPath.absolutePath();
#else
        // Paths on other platforms are relative to wherever the application is running.
        dir.makeAbsolute();
        absolutePath = dir.absolutePath();
#endif /* RPCEMU_PLATFORM_MACOS */
    }
    else
    {
        absolutePath = dir.absolutePath();
    }

    QString nativePath = QDir::toNativeSeparators(absolutePath);
    QByteArray ba = nativePath.toUtf8();
    
    strncpy(buffer, ba.constData(), PATH_MAX);
}

void Path::makeDirectoryPath(char *buffer, DataDirectory directory)
{
    QDir dir = Path::resolvePath(directory);
    
    QString fullPath = dir.absolutePath();
    QByteArray ba = fullPath.toUtf8();
    
    strncpy(buffer, ba.constData(), PATH_MAX);
}

void Path::makeFilePath(char *buffer, DataDirectory directory, const char *fileName)
{
    QDir dir = Path::resolvePath(directory);
    
    QString fullPath = dir.absoluteFilePath(fileName);
    QByteArray ba = fullPath.toUtf8();
    
    strncpy(buffer, ba.constData(), PATH_MAX);
}

void Path::makeHostFSPath(char *buffer, const char *path)
{
    QDir dir(buffer);
    QString fullPath = dir.absoluteFilePath(path);
    
    QByteArray ba = fullPath.toUtf8();
    char *data = ba.data();

    strcpy(buffer, data);
}

void Path::makeHostFSPath(char *buffer, const char *left, const char *right)
{
    QDir dir(left);
    QString fullPath = dir.absoluteFilePath(right);

    QByteArray ba = fullPath.toUtf8();
    char *data = ba.data();

    strcpy(buffer, data);
}

QDir Path::resolvePath(DataDirectory directory)
{
    QDir dataDir = QDir(rpcemu_get_datadir());
    
    if (directory == DataDirectory::TopLevel)
    {
        return dataDir;
    }
    else if (directory == DataDirectory::NetRom)
    {
        QString fullPath = dataDir.absoluteFilePath(kNameNetRom);
        return QDir(fullPath);
    }
    else if (directory == DataDirectory::PoduleRom)
    {
        QString fullPath = dataDir.absoluteFilePath(kNamePoduleRom);
        return QDir(fullPath);
    }
    else if (directory == DataDirectory::Rom)
    {
        QString fullPath = dataDir.absoluteFilePath(kNameRom);
        return QDir(fullPath);
    }

    assert(0);
}
