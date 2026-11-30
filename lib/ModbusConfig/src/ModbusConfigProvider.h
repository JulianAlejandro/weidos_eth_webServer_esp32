#pragma once

#include <cstddef>

#include "ConfigTypes.h"
#include "IConfigSource.h"
#include "IConfigStore.h"
#include "IConfigValidator.h"
#include "ModbusConfig.h"

class ModbusConfigProvider {
public:
    static constexpr size_t MAX_SOURCES = 4;

    ModbusConfigProvider(IConfigStore& store,
                         IConfigValidator& validator,
                         const ModbusConfig& defaults,
                         const ConfigRequirements& requirements);

    bool addSource(IConfigSource* source);
    ConfigLoadResult load();

    const ModbusConfig& current() const { return _current; }

private:
    IConfigSource* _sources[MAX_SOURCES];
    size_t _sourceCount;
    IConfigStore& _store;
    IConfigValidator& _validator;
    ModbusConfig _defaults;
    ModbusConfig _current;
    ConfigRequirements _requirements;
};
