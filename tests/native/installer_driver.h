#ifndef BEAM_INSTALLER_DRIVER_H
#define BEAM_INSTALLER_DRIVER_H
#include <exec/ports.h>
#define QA_DRIVER_PORT "BEAM68.INSTALLER.DRIVER"
enum
{
    QA_DISARM = 0,
    QA_INSTALL,
    QA_UNINSTALL_KEEP,
    QA_UNINSTALL_REMOVE,
    QA_STOP
};
struct InstallerCommand
{
    struct Message message;
    int action, result;
    int level, cancel, destination, autostart; /* test plan, not user settings */
    char title[100];
};
#endif
