#pragma once
#include <QString>
#include <QtGlobal>

namespace InstalledMemory {
// Windows reports this installed capacity in 1024-byte KiB; the label uses
// the nominal RAM size advertised for the installed modules.
QString nominalLabel(quint64 fallbackAddressableBytes);
}
