#include "InstalledMemory.h"
#include "PageWidgets.h"
#include <windows.h>
#include <cmath>

QString InstalledMemory::nominalLabel(quint64 fallbackAddressableBytes)
{
    ULONGLONG installedKiB = 0;
    if (!GetPhysicallyInstalledSystemMemory(&installedKiB) || !installedKiB)
        return PageWidgets::bytes(fallbackAddressableBytes);

    const double nominalGB = static_cast<double>(installedKiB) / (1024.0 * 1024.0);
    const int decimals = std::abs(nominalGB - std::round(nominalGB)) < 0.01 ? 0 : 1;
    return QString::number(nominalGB, 'f', decimals) + " GB";
}
