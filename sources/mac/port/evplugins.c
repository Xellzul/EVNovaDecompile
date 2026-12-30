#include "macport.h"
#include "gameutil.h"
#include "crashlog.h"

#if NOVA_VER <= 10010
/* skips "Icon\r" and files that lack a type or a creator */
#define WorthLogging(spec, info) \
    ((spec).name[0] != 0 && (spec).name[(spec).name[0]] != '.' && (spec).name[(spec).name[0]] != '\r' \
     && (spec).name[(spec).name[0]] != '\n' && (info).fdType != 0 && (info).fdCreator != 0)

#if NOVA_VER > 10004
short OpenEVPlugins(short refNum, ConstStr255Param folderName, OSType type, FILE *log)
#else
short OpenEVPlugins(short refNum, ConstStr255Param folderName, OSType type)
#endif
{
    FInfo info;
    Boolean isFolder;
    Boolean wasAliased;
    short vRefNum;
    int32_t dirID;
    FSSpec spec;
    Str255 name;
#if NOVA_VER > 10004
    char cName[255];
#endif
    OSErr result;
    OSErr err;
#if NOVA_VER > 10001
    Boolean logged;
#endif
    short pluginRef;
    CInfoPBRec *pb;

    result = noErr;
    err = GetPluginSubfolder(refNum, folderName, &dirID, &vRefNum);
    if (err == noErr) {
        name[0] = 0;
        pb = (CInfoPBRec *)NewPtrClear(sizeof(CInfoPBRec));
        if (pb != NULL) {
            pb->hFileInfo.ioFDirIndex = 0;
            pb->hFileInfo.ioCompletion = NULL;
            pb->hFileInfo.ioNamePtr = name;
            pb->hFileInfo.ioVRefNum = vRefNum;
            pb->hFileInfo.ioDirID = dirID;
            while (err == noErr) {
                pb->hFileInfo.ioDirID = dirID;
                pb->hFileInfo.ioCompletion = NULL;
                pb->hFileInfo.ioNamePtr = name;
                pb->hFileInfo.ioFDirIndex++;
                err = PBGetCatInfoSync(pb);
                if (err == noErr) {
                    spec.vRefNum = pb->hFileInfo.ioVRefNum;
                    spec.parID = dirID;
                    BlockMove(name, spec.name, name[0] + 1);
                    err = ResolveAliasFile(&spec, true, &isFolder, &wasAliased);
                    err = FSpGetFInfo(&spec, &info); /* BUG: one unreadable file ends the search */
                    if (isFolder)
                        err = noErr;
                    else if (info.fdType == type || type == kAnyPluginType) {
#if NOVA_VER > 10004
                        logged = false;
                        if (log != NULL && WorthLogging(spec, info)) {
                            logged = true;
                            strncpy(cName, (char *)&spec.name[1], spec.name[0]);
                            cName[spec.name[0]] = 0;
                            fprintf(log, "  %s", cName);
                            fflush(log);
                        }
                        pluginRef = FSpOpenResFile(&spec, fsCurPerm);
                        if (logged) {
                            if (pluginRef == -1)
                                fprintf(log, " - failed or has no resource fork");
                            fprintf(log, "\n");
                            fflush(log);
                        }
#elif NOVA_VER > 10001
                        logged = false;
                        if (WorthLogging(spec, info)) {
                            logged = true;
                            crashlog_print("  ");
                            crashlog_print_pstr(spec.name);
                            crashlog_print("  (");
                            crashlog_print_ostype(info.fdType);
                            crashlog_print("/");
                            crashlog_print_ostype(info.fdCreator);
                            crashlog_print(")");
                        }
                        pluginRef = FSpOpenResFile(&spec, fsRdWrPerm);
                        if (logged) {
                            if (pluginRef == -1)
                                crashlog_print(" - failed or has no resource fork");
                            crashlog_print("\n");
                        }
#else
                        pluginRef = FSpOpenResFile(&spec, fsRdWrPerm);
#endif
                    }
                }
            }
            DisposePtr((Ptr)pb);
        } else
            result = memFullErr;
    } else
        result = err;
    return result;
}

#if NOVA_VER > 10004
short CountEVPlugins(short refNum, ConstStr255Param folderName, OSType type, FILE *log)
#else
short CountEVPlugins(short refNum, ConstStr255Param folderName, OSType type)
#endif
{
    FInfo info;
    Boolean isFolder;
    Boolean wasAliased;
    short vRefNum;
    int32_t dirID;
    FSSpec spec;
    Str255 name;
#if NOVA_VER > 10004
    char cName[255];
#endif
    OSErr result;
    OSErr err;
    short count;
    CInfoPBRec *pb;

    result = noErr;
    count = 0;
    err = GetPluginSubfolder(refNum, folderName, &dirID, &vRefNum);
    if (err == noErr) {
        name[0] = 0;
        pb = (CInfoPBRec *)NewPtrClear(sizeof(CInfoPBRec));
        if (pb != NULL) {
            pb->hFileInfo.ioFDirIndex = 0;
            pb->hFileInfo.ioCompletion = NULL;
            pb->hFileInfo.ioNamePtr = name;
            pb->hFileInfo.ioVRefNum = vRefNum;
            pb->hFileInfo.ioDirID = dirID;
            while (err == noErr) {
                pb->hFileInfo.ioDirID = dirID;
                pb->hFileInfo.ioCompletion = NULL;
                pb->hFileInfo.ioNamePtr = name;
                pb->hFileInfo.ioFDirIndex++;
                err = PBGetCatInfoSync(pb);
                if (err == noErr) {
                    spec.vRefNum = pb->hFileInfo.ioVRefNum;
                    spec.parID = dirID;
                    BlockMove(name, spec.name, name[0] + 1);
                    err = ResolveAliasFile(&spec, true, &isFolder, &wasAliased);
                    err = FSpGetFInfo(&spec, &info); /* BUG: one unreadable file ends the search */
                    if (isFolder)
                        err = noErr;
                    else if (info.fdType == type || type == kAnyPluginType) {
                        count++;
#if NOVA_VER > 10004
                        if (log != NULL && WorthLogging(spec, info)) {
                            strncpy(cName, (char *)&spec.name[1], spec.name[0]);
                            cName[spec.name[0]] = 0;
                            fprintf(log, "  %s\n", cName);
                            fflush(log);
                        }
#endif
                    }
                }
            }
            DisposePtr((Ptr)pb);
        } else
            result = memFullErr;
    } else
        result = err;
    if (result == noErr)
        return count;
    return 0;
}

OSErr GetPluginSubfolder(short refNum, ConstStr255Param name, int32_t *dirID, short *vRefNum)
{
    FCBPBRec fcb;
    FSSpec spec;
    Boolean wasAliased;
    Boolean isFolder;
    Str255 fileName;
    CInfoPBRec *pb;
    OSErr err;

    fcb.ioRefNum = refNum;
    fcb.ioNamePtr = fileName;
    fcb.ioFCBIndx = 0;
    err = PBGetFCBInfoSync(&fcb);
    if (err == noErr) {
        fileName[0] = 0;
        pb = (CInfoPBRec *)NewPtrClear(sizeof(CInfoPBRec));
        if (pb != NULL) {
            spec.vRefNum = fcb.ioFCBVRefNum;
            spec.parID = fcb.ioFCBParID;
            BlockMove(name, spec.name, name[0] + 1);
            BlockMove(name, fileName, name[0] + 1);
            err = ResolveAliasFile(&spec, true, &isFolder, &wasAliased);
            if (err == noErr && wasAliased) {
                pb->dirInfo.ioNamePtr = spec.name;
                pb->dirInfo.ioVRefNum = spec.vRefNum;
                pb->dirInfo.ioDrDirID = spec.parID;
            } else {
                pb->dirInfo.ioNamePtr = fileName;
                pb->dirInfo.ioVRefNum = fcb.ioFCBVRefNum;
                pb->dirInfo.ioDrDirID = fcb.ioFCBParID;
            }
            pb->dirInfo.ioFDirIndex = 0;
            pb->dirInfo.ioCompletion = NULL;
            err = PBGetCatInfoSync(pb);
            if (err == noErr) {
                *dirID = pb->dirInfo.ioDrDirID;
                *vRefNum = pb->dirInfo.ioVRefNum;
            }
            DisposePtr((Ptr)pb);
        }
    }
    return err;
}
#else
// MAC: _OpenEVPlugins i386 0x000a40e7 ppc 0x000afb10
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

// MAC: _CountEVPlugins i386 0x000a41f1 ppc 0x000afc44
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
#endif
