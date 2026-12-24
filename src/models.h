#ifndef MODELS_H
#define MODELS_H

#include <cstdint>
#include <type_traits>

#include "enum-operators.h"

constexpr int kModelMaximum = 7;

/** ARM architecture type */
enum class ARMArchitecture
{
    V3,
    V4
};

/** The type of processor configured */
enum class CPUModel
{
    ARM610,
    ARM710,
    SA110,
    ARM7500,
    ARM7500FE,
    ARM810
};

/* I2C devices */
enum class I2CDevices
{
    PCF8583 = (1 << 0),
    SPD_DIMM0 = (1 << 1)
};

/** The type of IOMD chip */
enum class IOMDType
{
    IOMD,
    ARM7500,
    ARM7500FE,
    IOMD2
};

/** Memory flags */
enum class MemoryFlags
{
    RAMFixed = (1 << 0),
    RAMVariable = (1 << 1),
    VRAMNone = (1 << 2),
    VRAMFixed = (1 << 3),
    VRAMVariable = (1 << 4)
};

/** Selection of models that the emulator can emulate. */
enum class Model
{
    RPCARM610,
    RPCARM710,
    RPCSA110,
    A7000,
    A7000Plus,
    RPCARM810,
    Phoebe
};

/* Type of mouse controller */
enum class MouseController
{
    I8042,
    IOMD
};

/* Type of mouse */
enum class MouseType
{
    PS2,
    Quadrature
};

/** The type of networking configured */
enum class NetworkType
{
    Off,
    NAT,
    EthernetBridging,
    IPTunnelling,
};

/** The type of SuperIO chip */
enum class SuperIOType
{
    FDC37C665GT,
    FDC37C672
};

/** Structure to hold details about a model that the emulator can emulate */
struct ModelDetails
{
    Model model;                            /**< Model code */
    const char *display_name;               /**< String displayed in the UI */
    const char *name;                       /**< String used in the Config file to select model */
    ARMArchitecture arm_architecture;       /**< ARM architecture version */
    CPUModel cpu_model;                     /**< CPU used in this model */
    IOMDType iomd_type;                     /**< IOMD used in this model */
    MouseController mouse_controller;       /**< Type of mouse controller */
    MouseType mouse_type;                   /**< Type of mouse in this model */
    SuperIOType super_type;                 /**< SuperIO chip used in this model */
    I2CDevices i2c_devices;                  /**< Bitfield of devices on the I2C bus */
    MemoryFlags memory_flags;               /**< Flags for memory */
    int ram_fixed_size;                     /**< Fixed RAM size (in megabytes) */
    int vram_fixed_size;                    /**< Fixed VRAM size (in megabytes) */
};

extern const ModelDetails models[]; /**< array of details of models the emulator can emulate */

extern ModelDetails machine; /**< The details of the current model being emulated */

extern const char *models_get_name(Model model);
extern Model models_find_type(const char *name, Model defaultModel);
extern const ModelDetails *models_find(Model model);

ENUM_OPERATOR_AND(I2CDevices)
ENUM_OPERATOR_AND_EQUALS(I2CDevices)
ENUM_OPERATOR_NOT(I2CDevices)
ENUM_OPERATOR_OR(I2CDevices)
ENUM_OPERATOR_OR_EQUALS(I2CDevices)

ENUM_OPERATOR_AND(MemoryFlags)
ENUM_OPERATOR_AND_EQUALS(MemoryFlags)
ENUM_OPERATOR_NOT(MemoryFlags)
ENUM_OPERATOR_OR(MemoryFlags)
ENUM_OPERATOR_OR_EQUALS(MemoryFlags)

#endif
