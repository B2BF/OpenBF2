// The reservedSlots console object: the commands reservedSlots.con is made of (addNick) plus
// load, save, clear, list, removeNick and configFile. Every binding is gated on the singleton
// being published (ELF ConsoleClass348..354 in the gameLogic TU). [CHOSEN] Binding file placement.

#include "../../Core/ConsoleObjectMacro.h"
#include "ServerSettings.h"
#include <string>

namespace dice {
namespace hfe {

namespace {

const char* const kReservedSlotsConsoleTag = "hfe.reservedslots";

bool reservedSlotsLoad()                              { return reservedSlots->load(); }
bool reservedSlotsSave()                              { return reservedSlots->save(); }
void reservedSlotsClear()                             { reservedSlots->clear(); }
std::string reservedSlotsList()                       { return reservedSlots->list(); }
void reservedSlotsAddNick(const std::string& nick)    { reservedSlots->addNick(nick); }
void reservedSlotsRemoveNick(const std::string& nick) { reservedSlots->removeNick(nick); }
std::string reservedSlotsGetConfigFile()              { return reservedSlots->getConfigFile(); }
void reservedSlotsSetConfigFile(const std::string& p) { reservedSlots->setConfigFile(p); }

} // namespace

// SetConsoleClassDefaults("reservedSlots", ...) - end-user access, like maplist.
BF2_CONSOLE_OBJECT("reservedSlots", 1, 0)

BF2_CONSOLE_METHOD_0_RET_ACTIVE(load, reservedSlotsLoad, bool, reservedSlots != 0,
                                kReservedSlotsConsoleTag)
BF2_CONSOLE_METHOD_0_RET_ACTIVE(save, reservedSlotsSave, bool, reservedSlots != 0,
                                kReservedSlotsConsoleTag)
BF2_CONSOLE_PROPERTY_FN(configFile, std::string, reservedSlots != 0,
                        reservedSlotsGetConfigFile(), reservedSlotsSetConfigFile,
                        kReservedSlotsConsoleTag)
BF2_CONSOLE_METHOD_1_ACTIVE(addNick, reservedSlotsAddNick, reservedSlots != 0, std::string,
                            kReservedSlotsConsoleTag)
BF2_CONSOLE_METHOD_1_ACTIVE(removeNick, reservedSlotsRemoveNick, reservedSlots != 0, std::string,
                            kReservedSlotsConsoleTag)
BF2_CONSOLE_METHOD_0_ACTIVE(clear, reservedSlotsClear, reservedSlots != 0,
                            kReservedSlotsConsoleTag)
BF2_CONSOLE_METHOD_0_RET_ACTIVE(list, reservedSlotsList, std::string, reservedSlots != 0,
                                kReservedSlotsConsoleTag)

// Handed to the console registry by ModuleGame::init alongside the map list.
ConsoleObjectList& reservedSlotsConsoleObjects()
{
    return consoleBindingList(kReservedSlotsConsoleTag);
}

} // namespace hfe
} // namespace dice
