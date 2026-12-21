#ifndef MULTI_HOSTFS_MACOSX_H
#define MULTI_HOSTFS_MACOSX_H

#include <cstdint>

enum OBJECT_TYPE
{
    OBJECT_TYPE_NOT_FOUND = 0,
    OBJECT_TYPE_FILE = 1,
    OBJECT_TYPE_DIRECTORY = 2,
};

struct risc_os_object_info
{
    uint32_t type;
    uint32_t load;
    uint32_t exec;
    uint32_t length;
    uint32_t attribs;
};

extern int hostfs_is_dotfile_platform(const char *hostPath);
extern int hostfs_is_systemfile_platform(const char *hostPath);

extern void hostfs_object_set_timestamp_platform(const char *host_path, uint32_t load, uint32_t exec);
extern void hostfs_read_object_info_platform(const char *host_pathname, risc_os_object_info *object_info);

#endif
