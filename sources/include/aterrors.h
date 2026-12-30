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

/* the sound tool */
enum {
    kSTErrUnexpected = -7400,
    kSTErrNoDevice = -7401,
    kSTErrNoDriver = -7402,
    kSTErrVolumeFailed = -7403,
    kSTErrBadFormat = -7404,
    kSTErrBadData = -7405
};

/* the interface tool */
enum {
    kITErrUnexpected = -8400,
    kITErrNotInterface = -8401,
    kITErrOpenURL = -8402,
    kITErrInvalidData = -8404,
    kITErrNoIndex = -8405,
    kITErrNoUnicode = -8406
};

#endif
