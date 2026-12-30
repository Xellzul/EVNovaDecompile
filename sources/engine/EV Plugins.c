/* opens every plug-in file of a folder */
#include "gameutil.h"
#include "crashlog.h"
#include "game.h"

// i386 0x000a40e7 ppc 0x000afb10
short OpenEVPlugins(FSRef folder, OSType type)
{
    FSIterator iterator;
    ItemCount count;
    FSCatalogInfo catalogInfo;
    FInfo info;
    FSRef ref;
    OSErr err;

    count = 1;
    err = FSOpenIterator(&folder, kFSIterateFlat, &iterator);
    require_noerr(err, bail);
    while (err == noErr && count != 0) {
        err = FSGetCatalogInfoBulk(iterator, 1, &count, NULL, kFSCatInfoFinderInfo, &catalogInfo, &ref, NULL, NULL);
        if (err == noErr && count == 1) {
            info = *(FInfo *)catalogInfo.finderInfo;
            if (info.fdType == type || type == kAnyPluginType) {
                if (EVOpenResourceFile(&ref, fsRdPerm) == -1)
                    crashlog_print(" - failed or has no resource fork");
                crashlog_print("\n");
            }
        }
    }
    FSCloseIterator(iterator);
    return err;
bail:
    return err;
}

// i386 0x000a41f1 ppc 0x000afc44
short CountEVPlugins(FSRef folder, OSType type)
{
    FSIterator iterator;
    ItemCount count;
    FSCatalogInfo catalogInfo;
    FInfo info;
    FSRef ref;
    OSErr err;
    int total;

    total = 0;
    count = 1;
    err = FSOpenIterator(&folder, kFSIterateFlat, &iterator);
    require_noerr(err, bail);
    while (err == noErr && count != 0) {
        err = FSGetCatalogInfoBulk(iterator, 1, &count, NULL, kFSCatInfoFinderInfo, &catalogInfo, &ref, NULL, NULL);
        if (err == noErr && count == 1) {
            info = *(FInfo *)catalogInfo.finderInfo;
            if (info.fdType == type || type == kAnyPluginType)
                total++;
        }
    }
    FSCloseIterator(iterator);
    return total;
bail:
    return 0;
}
