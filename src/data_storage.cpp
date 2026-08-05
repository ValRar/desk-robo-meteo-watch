#include "data_storage.h"

void data_storage::begin()
{
    EEPROM.begin(EEPROM_SIZE);
}
void data_storage::erase(size_t address)
{
    EEPROM.write(address, 0);
    EEPROM.commit();
}