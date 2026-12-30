/* AmbrosiaTools' error codes and the texts its debug builds report for them; the first number of a
   library is its general failure */
#ifndef ATERRORS_H
#define ATERRORS_H

/* AmbrosiaTools: any part */
enum {
    kATErrUnexpected = -7000,
    kATErrBadParameter = -7001,
    kATErrBadState = -7002,
    kATErrUnsupported = -7003,
    kATErrNoMemory = -7004,
    kATErrNotFound = -7005,
    kATErrDuplicate = -7006,
    kATErrCancelled = -7007,
    kATErrTimedOut = -7008,
    kATErrBadEncoding = -7009,
    kATErrNoResult = -7010
};

#define kATErrUnexpectedText   "Unexpected library error"
#define kATErrBadParameterText "Bad function parameter"
#define kATErrBadStateText     "Unexpected operation or state"
#define kATErrUnsupportedText  "Operation not supported yet"
#define kATErrNoMemoryText     "Unable to allocate memory"
#define kATErrNotFoundText     "Object doesn't exist"
#define kATErrDuplicateText    "Object already exists"
#define kATErrCancelledText    "Operation was cancelled"
#define kATErrTimedOutText     "Operation timed out"
#define kATErrBadEncodingText  "Unsupported text encoding"
#define kATErrNoResultText     "Nothing was returned"

/* the network */
enum {
    kNetErrUnexpected = -7100,
    kNetErrNoStack = -7101,
    kNetErrOpenFailed = -7102,
    kNetErrBindFailed = -7103,
    kNetErrNameFailed = -7104,
    kNetErrConnectFailed = -7105,
    kNetErrReceiveFailed = -7107,
    kNetErrNoAddress = -7108,
    kNetErrNotOpen = -7109,
    kNetErrRefused = -7110
};

#define kNetErrUnexpectedText    "Unexpected network error"
#define kNetErrNoStackText       "Network protocol is not available"
#define kNetErrOpenFailedText    "Unable to open network endpoint"
#define kNetErrBindFailedText    "Unable to use that network port"
#define kNetErrNameFailedText    "Unable to register network name"
#define kNetErrConnectFailedText "Unable to connect to that address"
#define kNetErrReceiveFailedText "Unable to receive network data"
#define kNetErrNoAddressText     "Can't find that network address"
#define kNetErrNotOpenText       "Network connection is not open"
#define kNetErrRefusedText       "Network connection was refused"

/* the file tool */
enum {
    kFTErrUnexpected = -7200,
    kFTErrBadName = -7201,
    kFTErrPathNotFound = -7202,
    kFTErrFileNotFound = -7203,
    kFTErrExists = -7204,
    kFTErrIsFolder = -7205,
    kFTErrBadChunk = -7206,
    kFTErrBusy = -7208,
    kFTErrPermission = -7209,
    kFTErrPastEnd = -7210,
    kFTErrDiskFull = -7211,
    kFTErrNoVolume = -7212,
    kFTErrTooManyFiles = -7213,
    kFTErrIsRoot = -7214,
    kFTErrBadResource = -7215
};

#define kFTErrUnexpectedText   "Unexpected filesystem error"
#define kFTErrBadNameText      "Illegal file name specified"
#define kFTErrPathNotFoundText "Unable to follow specified path"
#define kFTErrFileNotFoundText "Can't find that file/folder"
#define kFTErrExistsText       "File/folder already exists"
#define kFTErrIsFolderText     "Specified file is a folder"
#define kFTErrBadChunkText     "Chunk operation on invalid data"
#define kFTErrBusyText         "File is already in use"
#define kFTErrPermissionText   "Can't open with those permissions"
#define kFTErrPastEndText      "Can't read past end of file"
#define kFTErrDiskFullText     "Disk is full"
#define kFTErrNoVolumeText     "Disk has been unmounted"
#define kFTErrTooManyFilesText "Too many open files"
#define kFTErrIsRootText       "Can't open root of virtual filesystem"
#define kFTErrBadResourceText  "Unable to read that resource"

/* the drawing tool */
enum {
    kDTErrInternal = -7300,
    kDTErrNotImage = -7301,
    kDTErrBadImage = -7302,
    kDTErrBadDepth = -7303,
    kDTErrLocked = -7305,
    kDTErrNoPrinter = -7350,
    kDTErrPrintStart = -7351,
    kDTErrPrintFailed = -7352,
    kDTErrPrinterBusy = -7353
};

#define kDTErrInternalText    "Internal Image Error"
#define kDTErrNotImageText    "Not an image File"
#define kDTErrBadImageText    "Invalid image file"
#define kDTErrBadDepthText    "Invalid pixel depth"
#define kDTErrLockedText      "Cannot modify locked image"
#define kDTErrPrintFailedText "Unable to print"

/* the sound tool */
enum {
    kSTErrUnexpected = -7400,
    kSTErrNoDevice = -7401,
    kSTErrNoDriver = -7402,
    kSTErrVolumeFailed = -7403,
    kSTErrBadFormat = -7404,
    kSTErrBadData = -7405
};

#define kSTErrUnexpectedText   "Unexpected sound error"
#define kSTErrNoDeviceText     "No sound output device"
#define kSTErrNoDriverText     "Unable to load the sound driver"
#define kSTErrVolumeFailedText "Unable to access the sound volume"
#define kSTErrBadFormatText    0 /* these two texts are unknown */
#define kSTErrBadDataText      0

/* the video tool */
enum {
    kVTErrUnexpected = -8300,
    kVTErrBusy = -8301
};

#define kVTErrUnexpectedText "Unexpected video error"
#define kVTErrBusyText       "Display is in use"

/* the interface tool */
enum {
    kITErrUnexpected = -8400,
    kITErrNotInterface = -8401,
    kITErrOpenURL = -8402,
    kITErrInvalidData = -8404,
    kITErrNoIndex = -8405,
    kITErrNoUnicode = -8406
};

#define kITErrUnexpectedText   "Unexpected interface error"
#define kITErrNotInterfaceText "Not a valid interface file"
#define kITErrOpenURLText      "Unable to load indicated page or URL"
#define kITErrInvalidDataText  "User has entered invalid data on page"
#define kITErrNoIndexText      "No index file in that directory"
#define kITErrNoUnicodeText    "Unicode interface files are not supported"

#endif
