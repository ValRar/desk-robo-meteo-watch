#ifndef DATA_STORAGE_H
#define DATA_STORAGE_H

#include <EEPROM.h>

#define EEPROM_SIZE 512
#define VALIDATION_BYTE 0x46

namespace data_storage
{
    template <typename T>
    struct Packed {
        char validation_byte;
        T data;
    };
    void begin();
    template <typename T>
    bool read(size_t address, T*buf)
    {
        Packed<T> packed;
        EEPROM.readBytes(address, &packed, sizeof(packed));
        if (packed.validation_byte != VALIDATION_BYTE) {
            return false;
        }
        memcpy(buf, &packed.data, sizeof(T));
        return true;
    }
    template <typename T>
    size_t write(size_t address, T*buf) {
        Packed<T> packed;
        packed.validation_byte = VALIDATION_BYTE;
        memcpy(&packed.data, buf, sizeof(T));
        size_t result = EEPROM.writeBytes(address, &packed, sizeof(packed));
        EEPROM.commit();
        return result;
    }
    void erase(size_t address);
} // namespace data

#endif
