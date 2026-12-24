#include <cstdlib>

#include "models.h"
#include "rpcemu.h"

ModelDetails machine; /**< The details of the current machine being emulated */

/** Array of details of models the emulator can emulate */
const ModelDetails models[] = {
    { Model::A7000, "A7000", "A7000", ARMArchitecture::V3, CPUModel::ARM7500, IOMDType::ARM7500, MouseController::IOMD, MouseType::PS2, SuperIOType::FDC37C665GT, I2CDevices::PCF8583, MemoryFlags::RAMVariable | MemoryFlags::VRAMNone, 0, 0 },
    { Model::A7000Plus, "A7000+ (experimental)", "A7000+", ARMArchitecture::V3, CPUModel::ARM7500FE, IOMDType::ARM7500FE, MouseController::IOMD, MouseType::PS2, SuperIOType::FDC37C665GT, I2CDevices::PCF8583, MemoryFlags::RAMVariable | MemoryFlags::VRAMNone, 0, 0 },
    { Model::RPCARM610, "Risc PC - ARM610", "RPC610", ARMArchitecture::V3, CPUModel::ARM610, IOMDType::IOMD, MouseController::IOMD, MouseType::Quadrature, SuperIOType::FDC37C665GT, I2CDevices::PCF8583, MemoryFlags::RAMVariable | MemoryFlags::VRAMVariable, 0, 0 },
    { Model::RPCARM710, "Risc PC - ARM710", "RPC710", ARMArchitecture::V3, CPUModel::ARM710, IOMDType::IOMD, MouseController::IOMD, MouseType::Quadrature, SuperIOType::FDC37C665GT, I2CDevices::PCF8583, MemoryFlags::RAMVariable | MemoryFlags::VRAMVariable, 0, 0 },
    { Model::RPCARM810, "Risc PC - ARM810 (experimental)", "RPC810", ARMArchitecture::V4, CPUModel::ARM810, IOMDType::IOMD, MouseController::IOMD, MouseType::Quadrature, SuperIOType::FDC37C665GT, I2CDevices::PCF8583, MemoryFlags::RAMVariable | MemoryFlags::VRAMVariable, 0, 0 },
    { Model::RPCSA110, "Risc PC - StrongARM", "RPCSA", ARMArchitecture::V4, CPUModel::SA110, IOMDType::IOMD, MouseController::IOMD, MouseType::Quadrature, SuperIOType::FDC37C665GT, I2CDevices::PCF8583, MemoryFlags::RAMVariable | MemoryFlags::VRAMVariable, 0, 0 },
    { Model::Phoebe, "Phoebe (Risc PC2)", "Phoebe", ARMArchitecture::V4, CPUModel::SA110, IOMDType::IOMD2, MouseController::I8042, MouseType::PS2, SuperIOType::FDC37C672, I2CDevices::PCF8583 | I2CDevices::SPD_DIMM0, MemoryFlags::RAMFixed | MemoryFlags::VRAMFixed, 256, 4 }
};

const char *models_get_name(Model model)
{
    for (int i = 0; i < kModelMaximum; i += 1)
    {
        if (models[i].model == model)
        {
            return models[i].name;
        }
    }
    
    return NULL;
}

Model models_find_type(const char *name, Model defaultModel)
{
    for (int i = 0; i < kModelMaximum; i += 1)
    {
        if (strcasecmp(models[i].name, name) == 0)
        {
            return models[i].model;
        }
    }
    
    return defaultModel;
}


const ModelDetails *models_find(Model model)
{
    for (int i = 0; i < kModelMaximum; i += 1)
    {
        if (models[i].model == model)
        {
            return &models[i];
        }
    }
    
    fatal("Model %d not found", model);
}
