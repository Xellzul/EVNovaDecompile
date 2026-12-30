/* the file tool on the File Manager */
#include "burgertypes.h"
#include "burger.h"
#include "ambrosia.h"
#include "burgerplat.h"
#include "atfiletool.h"

#define kClassicDomain -32762 /* newer than our Folders.h */
/* ioVAtrb and ioFlAttrib */
#define kVolumeLocked  0x8000UL
#define kFileLocked    0x01UL
#define kFileIsFolder  0x10UL

#line 68
int32_t _FT_PathGoTo(FolderSpec **spec, int32_t folder)
{
    int32_t err;
    short vRefNum;
    int32_t dirID;
    ProcessSerialNumber process;
    ProcessInfoRec info;
    FSSpec appSpec;
    Str255 name;

    err = 0;
    vRefNum = 0;
    dirID = 0;
    ASSERT(spec != 0);
#line 85
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    switch (folder) {
    case kFolderDocuments:
        if (FindFolder(kOnSystemDisk, kDocumentsFolderType, kDontCreateFolder, &vRefNum, &dirID) != noErr) {
#line 93
            THROW_ERR_REMAP(FindFolder(kOnSystemDisk, kSystemFolderType, kDontCreateFolder, &vRefNum, &dirID));
            dirID = fsRtDirID;
        }
        THROW_ERR(_FT_PathGoToMacFSStub(spec, vRefNum, dirID));
        break;
    case kFolderTemporary:
#line 102
        THROW_ERR_REMAP(FindFolder(kOnSystemDisk, kTemporaryFolderType, kCreateFolder, &vRefNum, &dirID));
        THROW_ERR(_FT_PathGoToMacFSStub(spec, vRefNum, dirID));
        break;
#if TARGET_API_MAC_CARBON
    case kFolderAppData:
        if (SystemMacOSXOrLater()) {
#line 111
            THROW_ERR_REMAP(FindFolder(kClassicDomain, kPreferencesFolderType, kCreateFolder, &vRefNum, &dirID));
            THROW_ERR(_FT_PathGoToMacFSStub(spec, vRefNum, dirID));
            break;
        }
#if NOVA_VER > 10006
    case kFolderShared:
        if (SystemMacOSXOrLater()) {
            THROW_ERR_REMAP(FindFolder(kLocalDomain, kPreferencesFolderType, kCreateFolder, &vRefNum,
                                       &dirID));
            THROW_ERR(_FT_PathGoToMacFSStub(spec, vRefNum, dirID));
            break;
        }
#endif
    case kFolderUserData:
#else
#if NOVA_VER > 10006
    case kFolderShared:
#endif
    case kFolderAppData:
    case kFolderUserData:
#endif
#line 120
        THROW_ERR_REMAP(FindFolder(kOnSystemDisk, kPreferencesFolderType, kCreateFolder, &vRefNum, &dirID));
        THROW_ERR(_FT_PathGoToMacFSStub(spec, vRefNum, dirID));
        break;
    case kFolderApplication:
        process.highLongOfPSN = 0;
        process.lowLongOfPSN = kCurrentProcess;
        info.processInfoLength = sizeof(ProcessInfoRec);
        info.processName = name;
        info.processAppSpec = &appSpec;
#line 136
        THROW_ERR_AS(GetProcessInformation(&process, &info), kFTErrUnexpected);

        THROW_ERR(_FT_PathGoToMacFSStub(spec, appSpec.vRefNum, appSpec.parID));
        break;
    default:
#line 144
        ASSERT_FAIL(kATErrBadState);
        break;
    }
done:
    return err;
}

#line 156
int32_t _FT_PathGoToVolume(FolderSpec **spec, ULong index)
{
    int32_t err;
    HParamBlockRec pb;
    Str255 name;

    err = 0;
    ASSERT(spec != 0);
#line 167
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    MemoryClear(&pb, sizeof(HParamBlockRec));
    pb.volumeParam.ioVolIndex = index;
    pb.volumeParam.ioNamePtr = name;
    pb.volumeParam.ioVRefNum = 0;
    if (PBHGetVInfoSync(&pb) == 0) {
#line 176
        THROW_ERR(_FT_PathGoToMacFSStub(spec, pb.volumeParam.ioVRefNum, fsRtDirID));
    } else {
        pb.volumeParam.ioVolIndex = index - 1;
        pb.volumeParam.ioNamePtr = name;
        pb.volumeParam.ioVRefNum = 0;


        THROW_ERR_REMAP(PBHGetVInfoSync(&pb));
        err = kFTErrFileNotFound;
    }
done:
    return err;
}

#line 196
int32_t _FT_PathGoToVolumeName(FolderSpec **spec, const unsigned char *volume)
{
    int32_t err;
    HParamBlockRec pb;
    Str255 name;

    err = 0;
    ASSERT(spec != 0);
    ASSERT(volume != 0);
    ASSERT(volume[0] != 0);
#line 209
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    PStringCopy(name, volume);
    PStringAppend(name, (unsigned char *)"\001:"); /* its closing 0 is in 1.0.0 */
    MemoryClear(&pb, sizeof(HParamBlockRec));
    pb.volumeParam.ioVolIndex = -1;
    pb.volumeParam.ioNamePtr = name;
    pb.volumeParam.ioVRefNum = 0;
#line 219
    THROW_ERR_REMAP(PBHGetVInfoSync(&pb));

    THROW_ERR(_FT_PathGoToMacFSStub(spec, pb.volumeParam.ioVRefNum, fsRtDirID));
done:
    return err;
}

#line 231
int32_t _FT_PathGoToParent(FolderSpec **spec, unsigned char *leaf)
{
    int32_t err;
    CInfoPBRec pb;
    Str255 name;

    err = 0;
    ASSERT(spec != 0);
#line 242
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
#line 246
    ASSERT_STATE(!(IS_FILE_SPEC(spec) || HAS_NAMES(spec)));

    ASSERT_STATE(IndirectGetSize((void **)spec) == sizeof(FolderSpec) + 1);
    if (leaf != 0)
        PStringCopy(leaf, (*spec)->spec.name);
#line 255
    THROW_IF((*spec)->spec.parID == fsRtParID, kFTErrPathNotFound);
    MemoryClear(&pb, sizeof(CInfoPBRec));
    pb.dirInfo.ioVRefNum = (*spec)->spec.vRefNum;
    pb.dirInfo.ioDrDirID = (*spec)->spec.parID;
    pb.dirInfo.ioNamePtr = name;
    pb.dirInfo.ioFDirIndex = -1;


    THROW_ERR_REMAP(PBGetCatInfoSync(&pb));
    (*spec)->spec.vRefNum = pb.dirInfo.ioVRefNum;
    (*spec)->spec.parID = pb.dirInfo.ioDrParID;
    PStringCopy((*spec)->spec.name, name);
done:
    if (err != 0 && leaf != 0)
        *leaf = 0;
    return err;
}

#line 285
int32_t _FT_PathGoToChild(FolderSpec **spec, unsigned char *child, unsigned char last)
{
    int32_t err;
    CInfoPBRec pb;
    Str255 name;

    err = 0;
    ASSERT(spec != 0);
    ASSERT(child != 0);
#line 297
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
#line 301
    ASSERT_STATE(!(IS_FILE_SPEC(spec) || HAS_NAMES(spec)));

    ASSERT_STATE(IndirectGetSize((void **)spec) == sizeof(FolderSpec) + 1);
    MemoryClear(&pb, sizeof(CInfoPBRec));
    pb.dirInfo.ioVRefNum = (*spec)->spec.vRefNum;
    pb.dirInfo.ioDrDirID = (*spec)->spec.parID;
    pb.dirInfo.ioNamePtr = PStringCopy(name, (*spec)->spec.name);
    pb.dirInfo.ioFDirIndex = 0;


    THROW_ERR_REMAP(PBGetCatInfoSync(&pb));
    if ((pb.hFileInfo.ioFlAttrib & ioDirMask) != 0) {
        pb.dirInfo.ioNamePtr = child;
        pb.dirInfo.ioFDirIndex = 0;
        err = PBGetCatInfoSync(&pb);
        if (err != 0) {
            if (!last || err != fnfErr)
#line 321
                TRACE(err);
            err = _FT_RemapError(err);
            goto done;
        }
        (*spec)->spec.vRefNum = pb.dirInfo.ioVRefNum;
        (*spec)->spec.parID = pb.dirInfo.ioDrParID;
        PStringCopy((*spec)->spec.name, child);
    } else {
#line 333
        THROW_ERR(_FT_PathAppend(spec, child));
    }
done:
    return err;
}

#line 604
unsigned char _FT_IsPathAFile(FolderSpec **spec)
{
    unsigned char isFile;
    int32_t err;
    CInfoPBRec pb;
    Str255 name;

    isFile = 0;
    ASSERT(spec != 0);
#line 616
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    MemoryClear(&pb, sizeof(CInfoPBRec));
    pb.dirInfo.ioVRefNum = (*spec)->spec.vRefNum;
    pb.dirInfo.ioDrDirID = (*spec)->spec.parID;
    pb.dirInfo.ioNamePtr = PStringCopy(name, (*spec)->spec.name);


    THROW_ERR_REMAP(PBGetCatInfoSync(&pb));
    isFile = pb.hFileInfo.ioFlAttrib & ioDirMask ? false : true;
done:
    return isFile;
}

#line 631
int32_t _FT_PathValidate(FolderSpec **spec)
{
    int32_t err;
#if NOVA_VER > 10008
    int32_t diff;
#endif
    int32_t index;
    HParamBlockRec pb;
    Str255 name;

    err = 0;
    ASSERT(spec != 0);
#line 646
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    MemoryClear(&pb, sizeof(HParamBlockRec));
    if ((*spec)->spec.vRefNum != 0) {
        pb.volumeParam.ioVRefNum = (*spec)->spec.vRefNum;
        pb.volumeParam.ioNamePtr = name;
        pb.volumeParam.ioVolIndex = 0;
#if NOVA_VER <= 10008
        if (PBHGetVInfoSync(&pb) != 0 || (*spec)->volumeDate != pb.volumeParam.ioVCrDate)
            (*spec)->spec.vRefNum = 0;
#else
        if (PBHGetVInfoSync(&pb) != 0) {
            (*spec)->spec.vRefNum = 0;
        } else {
            diff = (*spec)->volumeDate - pb.volumeParam.ioVCrDate;
            if (diff < 0)
                diff = -diff;
            if (diff > kSecondsPerDay || (diff % 15) * 60 != 0) /* BUG: seconds are compared: % (15 * 60) is meant */
                (*spec)->spec.vRefNum = 0;
        }
#endif
    }
    for (index = 1; (*spec)->spec.vRefNum == 0; index++) {
        pb.volumeParam.ioVRefNum = 0;
        pb.volumeParam.ioNamePtr = name;
        pb.volumeParam.ioVolIndex = index;
#line 667
        THROW_ERR_AS(PBHGetVInfoSync(&pb), kFTErrNoVolume);
#if NOVA_VER <= 10008
        if ((*spec)->volumeDate == pb.volumeParam.ioVCrDate)
#else
        diff = (*spec)->volumeDate - pb.volumeParam.ioVCrDate;
        if (diff < 0)
            diff = -diff;
        if (diff < kSecondsPerDay && (diff % 15) * 60 == 0) /* BUG: seconds are compared: % (15 * 60) is meant */
#endif
            (*spec)->spec.vRefNum = pb.volumeParam.ioVRefNum;
    }
done:
    return err;
}

#line 813
int32_t _FT_PathGoToMacFSStub(FolderSpec **spec, short vRefNum, int32_t dirID)
{
    int32_t err;
    Str255 name;
    CInfoPBRec pb;
    HParamBlockRec vol;

    err = 0;
    ASSERT(spec != 0);
    ASSERT(vRefNum != 0);
    ASSERT(dirID != 0);
#line 827
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    MemoryClear(&vol, sizeof(HParamBlockRec));
    vol.volumeParam.ioVRefNum = vRefNum;
    vol.volumeParam.ioNamePtr = name;
    vol.volumeParam.ioVolIndex = 0;
#line 835
    THROW_ERR_REMAP(PBHGetVInfoSync(&vol));
    MemoryClear(&pb, sizeof(CInfoPBRec));
    pb.dirInfo.ioVRefNum = vRefNum;
    pb.dirInfo.ioDrDirID = dirID;
    pb.dirInfo.ioNamePtr = name;
    pb.dirInfo.ioFDirIndex = -1;


    THROW_ERR_REMAP(PBGetCatInfoSync(&pb));


    THROW_ERR(_FT_PathReset(spec));
    (*spec)->volumeDate = vol.volumeParam.ioVCrDate;
    (*spec)->spec.vRefNum = pb.dirInfo.ioVRefNum;
    (*spec)->spec.parID = pb.dirInfo.ioDrParID;
    PStringCopy((*spec)->spec.name, name);
done:
    return err;
}

#line 929
int32_t _FT_FileCreate(FolderSpec **spec, FTFileInfo *info)
{
    int32_t err;
    unsigned char created;
    short refNum;
    int32_t count;
    FSSpec fs;
    CInfoPBRec pb;
    Str255 name;

    err = 0;
    created = 0;
    refNum = 0;
    ASSERT(spec != 0);
    ASSERT(info != 0);
    ASSERT(info->name[0] != 0);
#line 948
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    MemoryClear(&pb, sizeof(CInfoPBRec));
    pb.dirInfo.ioVRefNum = (*spec)->spec.vRefNum;
    pb.dirInfo.ioDrDirID = (*spec)->spec.parID;
    pb.dirInfo.ioNamePtr = PStringCopy(name, (*spec)->spec.name);
    pb.dirInfo.ioFDirIndex = 0;


    THROW_ERR_REMAP(PBGetCatInfoSync(&pb));
#line 960
    ASSERT_STATE(pb.hFileInfo.ioFlAttrib & ioDirMask);
    fs.vRefNum = pb.dirInfo.ioVRefNum;
    fs.parID = pb.dirInfo.ioDrDirID;
#line 966
    THROW_ERR(_FT_PathNameInput(fs.name, info->name, 255)); /* BUG: fs.name holds 63 */
    if (info->flags[kFTInfoFolder]) {
#line 971
        THROW_ERR_REMAP(FSpDirCreate(&fs, smSystemScript, &count));
        (*spec)->spec = fs;
        created = 1;
    } else {
#line 978
        THROW_ERR_REMAP(FSpCreate(&fs, info->creator, info->type, smSystemScript));
        (*spec)->spec = fs;
        created = 1;
    }
    MemoryClear(&pb, sizeof(CInfoPBRec));
    pb.dirInfo.ioVRefNum = (*spec)->spec.vRefNum;
    pb.dirInfo.ioDrDirID = (*spec)->spec.parID;
    pb.dirInfo.ioNamePtr = PStringCopy(name, (*spec)->spec.name);
    pb.dirInfo.ioFDirIndex = 0;


    THROW_ERR_REMAP(PBGetCatInfoSync(&pb));
    if (info->flags[kFTInfoWritable])
        pb.hFileInfo.ioFlAttrib &= ~kFileLocked;
    else
        pb.hFileInfo.ioFlAttrib |= kFileLocked;
    if (info->flags[kFTInfoHidden])
        pb.hFileInfo.ioFlFndrInfo.fdFlags |= kIsInvisible;
    else
        pb.hFileInfo.ioFlFndrInfo.fdFlags &= ~kIsInvisible;
    pb.dirInfo.ioVRefNum = (*spec)->spec.vRefNum;
    pb.dirInfo.ioDrDirID = (*spec)->spec.parID;
    pb.dirInfo.ioNamePtr = name;
    pb.dirInfo.ioFDirIndex = 0;
#line 1001
    THROW_ERR_REMAP(PBSetCatInfoSync(&pb));
    if (!info->flags[kFTInfoFolder] && info->size != 0) {
        fs = (*spec)->spec;
#line 1007
        THROW_ERR_REMAP(FSpOpenDF(&fs, fsRdWrPerm, &refNum));
        count = info->size;
        AllocContig(refNum, &count);
#line 1013
        THROW_ERR_REMAP(SetEOF(refNum, info->size));
    }
done:


    if (refNum != 0)
        TRACE_ERR(_FT_RemapError(FSClose(refNum)));
    if (err != 0 && created)
        _FT_FileDelete(spec);
    return err;
}

#line 1030
int32_t _FT_FileDelete(FolderSpec **spec)
{
    int32_t err;
    FSSpec fs;

    err = 0;
    ASSERT(spec != 0);
#line 1040
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    fs = (*spec)->spec;


    THROW_ERR_REMAP(FSpDelete(&fs));
done:
    return err;
}

#line 1057
int32_t _FT_FileGetDates(FolderSpec **spec, ULong *created, ULong *modified)
{
    int32_t err;
    CInfoPBRec pb;
    Str255 name;

    err = 0;
    ASSERT(spec != 0);
    ASSERT(created != 0);
    ASSERT(modified != 0);
    *created = *modified = 0;
    MemoryClear(&pb, sizeof(CInfoPBRec));
    pb.dirInfo.ioVRefNum = (*spec)->spec.vRefNum;
    pb.dirInfo.ioDrDirID = (*spec)->spec.parID;
    pb.dirInfo.ioNamePtr = PStringCopy(name, (*spec)->spec.name);
    pb.dirInfo.ioFDirIndex = 0;
#line 1080
    THROW_ERR_REMAP(PBGetCatInfoSync(&pb));
    *created = pb.hFileInfo.ioFlCrDat - kSecondsTo1970;
    *modified = pb.hFileInfo.ioFlMdDat - kSecondsTo1970;
done:
    return err;
}

#line 1097
int32_t _FT_FileGetFlags(FolderSpec **spec, FTFileInfo *info, unsigned char checkArchive)
{
    int32_t err;
    ULong count;
    Str255 name;
    CInfoPBRec pb;
    HParamBlockRec vol;

    ASSERT(spec != 0);
#line 1109
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    if (info != 0)
        MemoryClear(info, sizeof(FTFileInfo));
    MemoryClear(&vol, sizeof(HParamBlockRec));
    vol.volumeParam.ioVolIndex = 0;
    vol.volumeParam.ioNamePtr = name;
    vol.volumeParam.ioVRefNum = (*spec)->spec.vRefNum;
    err = PBHGetVInfoSync(&vol);
    if (info == 0 && err != 0) {
        err = _FT_RemapError(err);
        goto done;
    }
#line 1124
    THROW_ERR_REMAP(err);
    MemoryClear(&pb, sizeof(CInfoPBRec));
    pb.dirInfo.ioVRefNum = (*spec)->spec.vRefNum;
    pb.dirInfo.ioDrDirID = (*spec)->spec.parID;
    pb.dirInfo.ioNamePtr = PStringCopy(name, (*spec)->spec.name);
    pb.dirInfo.ioFDirIndex = 0;
    err = PBGetCatInfoSync(&pb);
    if (info == 0 && err != 0) {
        err = _FT_RemapError(err);
        goto done;
    }


    THROW_ERR_REMAP(err);
    if (info == 0)
        goto done;
    _FT_PathNameOutput(info->name, pb.hFileInfo.ioNamePtr);
    info->flags[kFTInfoReadable] = 1;
    (pb.hFileInfo.ioACUser & kioACUserNoSeeFilesMask) ? false : true; /* BUG: the read permission is worked out and dropped */
    info->flags[kFTInfoWritable] = ((vol.volumeParam.ioVAtrb & kVolumeLocked) /* BUG: the hardware lock is not asked */
                                    || (pb.hFileInfo.ioFlAttrib & kFileLocked)
                                    || (pb.hFileInfo.ioACUser & kioACUserNoMakeChangesMask)) ? false : true;
    info->flags[kFTInfoFolder] = pb.hFileInfo.ioFlAttrib & kFileIsFolder ? true : false;
    info->flags[kFTInfoHidden] = pb.hFileInfo.ioFlFndrInfo.fdFlags & kIsInvisible ? true : false;
    if (checkArchive && !info->flags[kFTInfoFolder]) {
        if (_FT_FileIsChunky(spec, &count))
            info->flags[kFTInfoArchive] = 1;
    }
    if (info->flags[kFTInfoArchive]) {
        info->flags[kFTInfoFolder] = 1;
        info->size = count;
        info->created = pb.dirInfo.ioDrCrDat - kSecondsTo1970;
        info->modified = pb.dirInfo.ioDrMdDat - kSecondsTo1970;
    } else if (info->flags[kFTInfoFolder]) {
        info->size = pb.dirInfo.ioDrNmFls;
        info->created = pb.dirInfo.ioDrCrDat - kSecondsTo1970;
        info->modified = pb.dirInfo.ioDrMdDat - kSecondsTo1970;
    } else {
        info->size = pb.hFileInfo.ioFlLgLen;
        info->created = pb.dirInfo.ioDrCrDat - kSecondsTo1970;
        info->modified = pb.dirInfo.ioDrMdDat - kSecondsTo1970;
        info->type = pb.hFileInfo.ioFlFndrInfo.fdType;
        info->creator = pb.hFileInfo.ioFlFndrInfo.fdCreator;
    }
done:
    return err;
}

#line 1192
int32_t _FT_FileSetFlags(FolderSpec **spec, FTFileInfo *info)
{
    int32_t err;
    FileTypeMap map;
    CInfoPBRec pb;
    Str255 newName;
    HParamBlockRec rename;
    Str255 name;

    err = 0;
    ASSERT(spec != 0);
    ASSERT(info != 0);
    ASSERT(info->name[0] != 0);
#line 1208
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    MemoryClear(&pb, sizeof(CInfoPBRec));
    pb.dirInfo.ioVRefNum = (*spec)->spec.vRefNum;
    pb.dirInfo.ioDrDirID = (*spec)->spec.parID;
    pb.dirInfo.ioNamePtr = PStringCopy(name, (*spec)->spec.name);
    pb.dirInfo.ioFDirIndex = 0;


    THROW_ERR_REMAP(PBGetCatInfoSync(&pb));
#line 1220
    THROW_ERR(_FT_PathNameInput(newName, info->name, 255));
    if (!EqualString(name, newName, 1, 1)) {
        MemoryClear(&rename, sizeof(HParamBlockRec));
        rename.ioParam.ioNamePtr = name;
        rename.ioParam.ioVRefNum = pb.dirInfo.ioVRefNum;
        rename.fileParam.ioDirID = pb.dirInfo.ioDrParID;
        rename.ioParam.ioMisc = (Ptr)newName;
        THROW_ERR_REMAP(PBHRenameSync(&rename));
        PStringCopy((*spec)->spec.name, newName);
    }
    if (info->flags[kFTInfoWritable])
        pb.hFileInfo.ioFlAttrib &= ~kFileLocked;
    else
        pb.hFileInfo.ioFlAttrib |= kFileLocked;
    if (info->flags[kFTInfoHidden])
        pb.hFileInfo.ioFlFndrInfo.fdFlags |= kIsInvisible;
    else
        pb.hFileInfo.ioFlFndrInfo.fdFlags &= ~kIsInvisible;
    if (!info->flags[kFTInfoFolder] && (pb.hFileInfo.ioFlAttrib & kFileIsFolder) == 0) {
        if (info->type == 0 || info->creator == 0)
            _FT_FileTypesLookup(info->name, 0, &map);
        pb.hFileInfo.ioFlFndrInfo.fdType = info->type != 0 ? info->type : map.type;
        pb.hFileInfo.ioFlFndrInfo.fdCreator = info->creator != 0 ? info->creator : map.creator;
    }
    pb.dirInfo.ioVRefNum = (*spec)->spec.vRefNum;
    pb.dirInfo.ioDrDirID = (*spec)->spec.parID;
    pb.dirInfo.ioNamePtr = newName;
    pb.dirInfo.ioFDirIndex = 0;
#line 1251
    THROW_ERR_REMAP(PBSetCatInfoSync(&pb));
done:
    return err;
}

#if TARGET_API_MAC_CARBON
int32_t _FT_FileIndex(FolderSpec **spec, ULong index, FTFileInfo *info, FTDirEntry *out, unsigned char flags)
{
    int32_t err;
    FolderSpec **child;
    CInfoPBRec pb;
    Str255 name;

    child = 0;
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    if (info != 0)
        MemoryClear(info, sizeof(FTFileInfo));
    if (out != 0)
        MemoryClear(out, sizeof(FTDirEntry));
    MemoryClear(&pb, sizeof(CInfoPBRec));
    pb.dirInfo.ioVRefNum = (*spec)->spec.vRefNum;
    pb.dirInfo.ioDrDirID = (*spec)->spec.parID;
    pb.dirInfo.ioNamePtr = PStringCopy(name, (*spec)->spec.name);
    pb.dirInfo.ioFDirIndex = 0;
    THROW_ERR_REMAP(PBGetCatInfoSync(&pb));
    pb.dirInfo.ioNamePtr = name;
    pb.dirInfo.ioFDirIndex = index + 1;
    if ((err = PBGetCatInfoSync(&pb)) != 0) {
        if (err != fnfErr) {
            err = _FT_RemapError(err);
            goto done;
        }
        if (index != 0) {
            pb.dirInfo.ioNamePtr = name;
            pb.dirInfo.ioFDirIndex = index;
            THROW_ERR_REMAP(PBGetCatInfoSync(&pb));
        }
        THROW(kFTErrFileNotFound);
    }
    if (info != 0) {
        THROW_ERR(_FT_PathModify(spec, 0, &child, 0));
        (*child)->spec.vRefNum = pb.dirInfo.ioVRefNum;
        (*child)->spec.parID = pb.dirInfo.ioDrParID;
        BlockMoveData(name, (*child)->spec.name, name[0] + 1);
        THROW_ERR(_FT_FileGetFlags(child, info, flags));
    }
    if (out != 0) {
        out->vRefNum = pb.dirInfo.ioVRefNum;
        out->id = pb.dirInfo.ioDrDirID;
    }
done:
    if (child != 0)
        _FT_PathDispose(child);
    return err;
}
#endif

#line 1435
FTFile *_FT_IsFileOpen(FolderSpec **spec)
{
    FTLink *link;
    int32_t err;
    CInfoPBRec pb;
    Str255 name;

    link = 0;
    ASSERT(spec != 0);
#line 1447
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    MemoryClear(&pb, sizeof(CInfoPBRec));
    pb.dirInfo.ioVRefNum = (*spec)->spec.vRefNum;
    pb.dirInfo.ioDrDirID = (*spec)->spec.parID;
    pb.dirInfo.ioNamePtr = PStringCopy(name, (*spec)->spec.name);
    pb.dirInfo.ioFDirIndex = 0;


    THROW_ERR_REMAP(PBGetCatInfoSync(&pb));
    for (link = &gFT_FileList; link->next != 0; link = &link->next->link) {
        if (link->next->vRefNum == pb.dirInfo.ioVRefNum && link->next->dirID == pb.hFileInfo.ioDirID)
            break;
    }
done:
    return link != 0 ? link->next : 0;
}

#line 1470
int32_t _FT_FileOpen(FolderSpec **spec, unsigned char write, FTFile *file)
{
    int32_t err;
    Str255 name;
    CInfoPBRec pb;
    FSSpec fs;

    err = 0;
    ASSERT(spec != 0);
    ASSERT(file != 0);
#line 1483
    ASSERT_STATE(IndirectGetSize((void **)spec) > sizeof(FolderSpec));
    fs = (*spec)->spec;
#line 1488
    THROW_ERR_REMAP(FSpOpenDF(&fs, write ? fsRdWrPerm : fsRdPerm, &file->refNum));
#ifdef AT_DEBUG
    P2CStringCopy(file->name, (*spec)->spec.name);
#endif
    MemoryClear(&pb, sizeof(CInfoPBRec));
    pb.dirInfo.ioVRefNum = (*spec)->spec.vRefNum;
    pb.dirInfo.ioDrDirID = (*spec)->spec.parID;
    pb.dirInfo.ioNamePtr = PStringCopy(name, (*spec)->spec.name);
    pb.dirInfo.ioFDirIndex = 0;
#line 1507
    THROW_ERR_REMAP(PBGetCatInfoSync(&pb));
    file->vRefNum = pb.dirInfo.ioVRefNum;
    file->dirID = pb.hFileInfo.ioDirID;
    file->position = 0;
#line 1516
    THROW_ERR_REMAP(GetEOF(file->refNum, (int32_t *)&file->size));
    file->mode = write;
    file->procs = gFT_FileHooks;
done:
    if (err != 0 && file->refNum != 0)
        _FT_FileClose(file);
    return err;
}

#line 1532
int32_t _FT_FileClose(FTFile *file)
{
    int32_t err;

    err = 0;
    ASSERT(file != 0);


    ASSERT_STATE(file->refCount == 0);
    if (file->refNum != 0)
#line 1552
        THROW_ERR_REMAP(FSClose(file->refNum));
    file->refNum = 0;
    file->vRefNum = 0;
    file->dirID = 0;
done:
    return err;
}

#line 1566
int32_t _FT_FileFlush(FTFile *file)
{
    int32_t err;
    ParamBlockRec pb;

    err = 0;
    ASSERT(file != 0);


    ASSERT_STATE(file->refCount != 0);
    ASSERT_STATE(file->refNum != 0);
    MemoryClear(&pb, sizeof(ParamBlockRec));
    pb.ioParam.ioRefNum = file->refNum;
#line 1582
    THROW_ERR_REMAP(PBFlushFileSync(&pb));
done:
    return err;
}

#line 1593
int32_t _FT_FileRead(FTFile *file, ULong count, void *buffer)
{
    int32_t err;
    int32_t n;

    err = 0;
    ASSERT(file != 0);

    ASSERT(count == 0 || buffer != 0);


    ASSERT_STATE(file->refCount != 0);
    ASSERT_STATE(file->refNum != 0);

#ifdef AT_DEBUG

    THROW_ERR_REMAP(GetEOF(file->refNum, &n));

    ASSERT_STATE(n >= 0 && file->size == n);
    THROW_ERR_REMAP(GetFPos(file->refNum, &n));

    ASSERT_STATE(n >= 0 && file->position == n);
#endif



    THROW_IF(file->position + count > file->size, kFTErrPastEnd);
    n = count;


    THROW_ERR_REMAP(FSRead(file->refNum, &n, buffer));
    THROW_IF(n != count, kFTErrUnexpected);

    file->position += count;
done:
    return err;
}

#line 1636
int32_t _FT_FileWrite(FTFile *file, ULong count, const void *buffer)
{
    int32_t err;
    int32_t n;
    FCBPBRec pb;

    err = 0;
    ASSERT(file != 0);

    ASSERT(count == 0 || buffer != 0);


    ASSERT_STATE(file->refCount != 0);
    ASSERT_STATE(file->refNum != 0);

    ASSERT_STATE(file->mode != 0);

#ifdef AT_DEBUG


    THROW_ERR_REMAP(GetEOF(file->refNum, &n));

    ASSERT_STATE(n >= 0 && file->size == n);
    THROW_ERR_REMAP(GetFPos(file->refNum, &n));

    ASSERT_STATE(n >= 0 && file->position == n);
#endif

    if (file->size < file->position + count) {
        MemoryClear(&pb, sizeof(FCBPBRec));
        pb.ioFCBIndx = 0;
        pb.ioVRefNum = 0;
        pb.ioRefNum = file->refNum;

#line 1674
        THROW_ERR_REMAP(PBGetFCBInfoSync(&pb));
        if (file->position + count > pb.ioFCBPLen) {

            n = file->position + count - pb.ioFCBPLen;
            err = AllocContig(file->refNum, &n);
            if (err == dskFulErr) {

                TRACE_MSG("Unable to allocate contiguous, trying non-contig");
                n = file->position + count - pb.ioFCBPLen - n;
                err = Allocate(file->refNum, &n);
            }


            THROW_ERR_REMAP(err);
        }
    }

    n = count;


    THROW_ERR_REMAP(FSWrite(file->refNum, &n, buffer));
    THROW_IF(n != count, kFTErrUnexpected);
    if (file->size < file->position + count)
        file->size = file->position + count;
    file->position += count;
done:
    return err;
}

#line 1710
int32_t _FT_FileGetEOF(FTFile *file, ULong *size)
{
    int32_t err;
    int32_t n;

    err = 0;
    ASSERT(file != 0);
    ASSERT(size != 0);


    ASSERT_STATE(file->refCount != 0);
    ASSERT_STATE(file->refNum != 0);

    *size = file->size;


#ifdef AT_DEBUG

    THROW_ERR_REMAP(GetEOF(file->refNum, &n));

    ASSERT_STATE(n >= 0 && file->size == n);
    THROW_ERR_REMAP(GetFPos(file->refNum, &n));

    ASSERT_STATE(n >= 0 && file->position == n);
#endif
done:
    return err;
}

#line 1744
int32_t _FT_FileSetEOF(FTFile *file, ULong size)
{
    int32_t err;
    int32_t n;
    FCBPBRec pb;

    err = 0;
    ASSERT(file != 0);


    ASSERT_STATE(file->refCount != 0);
    ASSERT_STATE(file->refNum != 0);

    ASSERT_STATE(file->mode != 0);
#ifdef AT_DEBUG


    THROW_ERR_REMAP(GetEOF(file->refNum, &n));

    ASSERT_STATE(n >= 0 && file->size == n);
    THROW_ERR_REMAP(GetFPos(file->refNum, &n));

    ASSERT_STATE(n >= 0 && file->position == n);
#endif

    if (size > file->size) {
        MemoryClear(&pb, sizeof(FCBPBRec));
        pb.ioFCBIndx = 0;
        pb.ioVRefNum = 0;
        pb.ioRefNum = file->refNum;

#line 1778
        THROW_ERR_REMAP(PBGetFCBInfoSync(&pb));

        if (size > pb.ioFCBPLen) {
            n = size - pb.ioFCBPLen;
            err = AllocContig(file->refNum, &n);
            if (err == dskFulErr) {

                TRACE_MSG("Unable to alloc contiguous, trying non-contiguous");
                THROW_ERR_REMAP(PBGetFCBInfoSync(&pb));
                n = size - pb.ioFCBPLen;
                err = Allocate(file->refNum, &n);
            }


            THROW_ERR_REMAP(err);
        }


        THROW_ERR_REMAP(SetEOF(file->refNum, size));
        file->size = size;
    } else if (size < file->size) {


        THROW_ERR_REMAP(SetEOF(file->refNum, size));
        file->size = size;

        if (file->position > size) {


            THROW_ERR_REMAP(SetFPos(file->refNum, fsFromLEOF, 0));
            file->position = size;
        }
    }
done:
    return err;
}

#line 1820
int32_t _FT_FileGetMark(FTFile *file, ULong *position)
{
    int32_t err;
    int32_t n;

    err = 0;
    ASSERT(file != 0);
    ASSERT(position != 0);


    ASSERT_STATE(file->refCount != 0);
    ASSERT_STATE(file->refNum != 0);

    ASSERT_STATE(file->position <= file->size);

    *position = file->position;

#ifdef AT_DEBUG



    THROW_ERR_REMAP(GetEOF(file->refNum, &n));

    ASSERT_STATE(n >= 0 && file->size == n);
    THROW_ERR_REMAP(GetFPos(file->refNum, &n));

    ASSERT_STATE(n >= 0 && file->position == n);
#endif
done:
    return err;
}

#line 1859
int32_t _FT_FileSetMark(FTFile *file, ULong position)
{
    int32_t err;
    int32_t n;

    err = 0;
    ASSERT(file != 0);


    ASSERT_STATE(file->refCount != 0);
    ASSERT_STATE(file->refNum != 0);

    ASSERT_STATE(file->position <= file->size);
#ifdef AT_DEBUG


    THROW_ERR_REMAP(GetEOF(file->refNum, &n));

    ASSERT_STATE(n >= 0 && file->size == n);
    THROW_ERR_REMAP(GetFPos(file->refNum, &n));

    ASSERT_STATE(n >= 0 && file->position == n);
#endif



    THROW_ERR_REMAP(SetFPos(file->refNum, fsFromStart, position));
    file->position = position;
done:
    return err;
}

int32_t _FT_RemapError(int32_t err)
{
    switch (err) {
    case noErr:
        err = 0;
        break;
    case userCanceledErr:
        err = kATErrCancelled;
        break;
    case fsRnErr:
    case bdNamErr:
        err = kFTErrBadName;
        break;
    case nsvErr:
    case fnfErr:
    case nsDrvErr:
    case dirNFErr:
    case fidNotFound:
    case badFidErr:
        err = kFTErrFileNotFound;
        break;
    case dupFNErr:
    case fidExists:
        err = kFTErrExists;
        break;
    case notAFileErr:
        err = kFTErrIsFolder;
        break;
    case fBsyErr:
    case opWrErr:
        err = kFTErrBusy;
        break;
    case wPrErr:
    case fLckdErr:
    case vLckdErr:
    case permErr:
    case wrPermErr:
        err = kFTErrPermission;
        break;
    case eofErr:
    case posErr:
    case gfpErr:
    case fileBoundsErr:
        err = kFTErrPastEnd;
        break;
    case dirFulErr:
        err = kFTErrDiskFull;
        break;
    case volOffLinErr:
    case volGoneErr:
        err = kFTErrNoVolume;
        break;
    case tmfoErr:
    case tmwdoErr:
        err = kFTErrTooManyFiles;
        break;
    case mFulErr:
        err = kATErrNoMemory;
        break;
    case mapReadErr:
    case resAttrErr:
    case rmvRefFailed:
    case rmvResFailed:
    case addRefFailed:
    case addResFailed:
    case inputOutOfBounds:
    case writingPastEnd:
    case resourceInMemory:
        err = kFTErrUnexpected;
        break;
    case resFNotFound:
    case resNotFound:
        err = kFTErrFileNotFound;
        break;
    case CantDecompress:
    case badExtResource:
        err = kFTErrBadResource;
        break;
#if NOVA_VER > 10000
    case afpAccessDenied:
        err = kFTErrPermission;
        break;
#endif
    default:
        err = kFTErrUnexpected;
        break;
    }
    return err;
}
