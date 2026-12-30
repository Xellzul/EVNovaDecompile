/* the license of every login: its path, and its writing as the superuser through Authorization
   Services and /usr/bin/tee; CarbonLib lacks both, so all but 1.1.1 find the functions by name */
#if NOVA_VER > 10010
#include <Security/Authorization.h>
#include <Security/AuthorizationTags.h>
#include "../rt3/rt3_mac.h"
#endif
#include "burgertypes.h"
#include "burgerplat.h"
#include "burger.h"
#include "aterrors.h"
#include <stdio.h>
#include "atassert.h"

#if NOVA_VER > 10010 || TARGET_API_MAC_CARBON
#define kMaxUtf8Growth 5

#if NOVA_VER <= 10010
#include <CFBundle.h>
#include <CFString.h>
#include <CFURL.h>
#include <Files.h>
#include <Folders.h>
#include <MacErrors.h>

/* Universal Interfaces 3.3.2 lack Security.framework's names and kCFStringEncodingUTF8 */
#define kAuthorizationRightExecute          "system.privilege.admin"
#define kAuthorizationFlagInteractionAllowed 0x1
#define kAuthorizationFlagExtendRights      0x2
#define kAuthorizationFlagPreAuthorize      0x10
#define errAuthorizationCanceled            -60006
#define kCFStringEncodingUTF8               0x08000100

typedef struct AuthorizationItem {
    const char *name;
    ULong valueLength;
    void *value;
    ULong flags;
} AuthorizationItem;

typedef struct AuthorizationRights {
    ULong count;
    AuthorizationItem *items;
} AuthorizationRights;

typedef void *AuthorizationRef;

static OSStatus (*AuthorizationCreate)(const AuthorizationRights *rights, const void *environment,
                                       ULong flags, AuthorizationRef *authRef) = 0;
static OSStatus (*AuthorizationCopyRights)(AuthorizationRef authRef, const AuthorizationRights *rights,
                                           const void *environment, ULong flags,
                                           AuthorizationRights **authorized) = 0;
static OSStatus (*AuthorizationExecuteWithPrivileges)(AuthorizationRef authRef, const char *tool,
                                                      ULong options, char *const *args, FILE **pipe) = 0;
static OSStatus (*AuthorizationFree)(AuthorizationRef authRef, ULong flags) = 0;
static ULong (*sFwrite)(const void *data, ULong size, ULong count, FILE *file) = 0;
static int32_t (*sFclose)(FILE *file) = 0;

static void *_FindBundleSymbol(CFStringRef bundleName, CFStringRef symbolName)
{
    static FSRef folderRef;
    static unsigned char folderValid;
    OSStatus err;
    CFBundleRef bundle;
    CFURLRef url;
    CFURLRef base;
    void *symbol;

    err = 0;
    bundle = 0;
    url = 0;
    base = 0;
    symbol = 0;
    if (!folderValid) {
        THROW_ERR(FSFindFolder(kOnAppropriateDisk, kFrameworksFolderType, kCreateFolder, &folderRef));
        folderValid = 1;
    }
    THROW_IF((base = CFURLCreateFromFSRef(0, &folderRef)) == 0, coreFoundationUnknownErr);
    THROW_IF((url = CFURLCreateCopyAppendingPathComponent(0, base, bundleName, false)) == 0,
             coreFoundationUnknownErr);
    THROW_IF((bundle = CFBundleCreate(0, url)) == 0, coreFoundationUnknownErr);
    THROW_IF(!CFBundleLoadExecutable(bundle), coreFoundationUnknownErr);
    THROW_IF((symbol = CFBundleGetFunctionPointerForName(bundle, symbolName)) == 0, cfragNoSymbolErr);
done:
    if (CFRelease != 0) {
        if (base != 0)
            CFRelease(base);
        if (url != 0)
            CFRelease(url);
        if (err != 0 && bundle != 0)
            CFRelease(bundle);
    }
    return symbol;
}
#endif

// MAC: _GetPathToSystemPreferences i386 0x000d5ed0 ppc 0x000e0fa4
char *GetPathToSystemPreferences(const char *name)
{
    CFURLRef folderURL = 0;
    CFURLRef fileURL = 0;
    CFStringRef nameString = 0;
    CFStringRef pathString = 0;
    char *path = 0;
    uint32_t length;
    uint32_t size = 1;
    FSRef folder;

    if (FSFindFolder(kLocalDomain, kPreferencesFolderType, kCreateFolder, &folder) == 0) {
        if ((folderURL = CFURLCreateFromFSRef(0, &folder)) != 0
            && (nameString = CFStringCreateWithCString(0, name, kCFStringEncodingASCII)) != 0
            && (fileURL = CFURLCreateCopyAppendingPathComponent(0, folderURL, nameString, false)) != 0
            && (pathString = CFURLCopyFileSystemPath(fileURL, kCFURLPOSIXPathStyle)) != 0) {
            length = CFStringGetLength(pathString);
            do {
                size += length;
                if (path != 0) {
                    MemoryDeallocate(path);
                    path = 0;
                }
                if (size > length + kMaxUtf8Growth) /* BUG: no second try for a path of more than 4 characters */
                    break;
                path = MemoryAllocate(size);
                if (path == 0)
                    break;
            } while (!CFStringGetCString(pathString, path, size, kCFStringEncodingUTF8));
        }
    }
    if (folderURL != 0)
        CFRelease(folderURL);
    if (fileURL != 0)
        CFRelease(fileURL);
    if (nameString != 0)
        CFRelease(nameString);
    if (pathString != 0)
        CFRelease(pathString);
    return path;
}

// MAC: _WriteToFileAsSuperUser i386 0x000d607f ppc 0x000e1130
int32_t WriteToFileAsSuperUser(char *path, const void *data, int32_t size)
{
    int32_t err = 0;
    AuthorizationRef authRef = 0;
    AuthorizationItem item = { kAuthorizationRightExecute, 0, 0, 0 };
    AuthorizationRights rights;
    const char *tool = "/usr/bin/tee";
    char *args[2] = { "", 0 };
    FILE *pipe = 0;

    rights.count = 1;
    rights.items = &item;
    args[0] = path;
#if NOVA_VER <= 10010
    AuthorizationCreate = _FindBundleSymbol(CFSTR("Security.framework"), CFSTR("AuthorizationCreate"));
    THROW_IF(AuthorizationCreate == 0, kATErrNoMemory);
    AuthorizationCopyRights = _FindBundleSymbol(CFSTR("Security.framework"),
                                                CFSTR("AuthorizationCopyRights"));
    THROW_IF(AuthorizationCopyRights == 0, kATErrNoMemory);
    AuthorizationExecuteWithPrivileges = _FindBundleSymbol(CFSTR("Security.framework"),
                                                           CFSTR("AuthorizationExecuteWithPrivileges"));
    THROW_IF(AuthorizationExecuteWithPrivileges == 0, kATErrNoMemory);
    AuthorizationFree = _FindBundleSymbol(CFSTR("Security.framework"), CFSTR("AuthorizationFree"));
    THROW_IF(AuthorizationFree == 0, kATErrNoMemory);
    sFwrite = _FindBundleSymbol(CFSTR("System.framework"), CFSTR("fwrite"));
    THROW_IF(sFwrite == 0, kATErrNoMemory);
    sFclose = _FindBundleSymbol(CFSTR("System.framework"), CFSTR("fclose"));
    THROW_IF(sFclose == 0, kATErrNoMemory);
#endif
    THROW_ERR(AuthorizationCreate(0, 0, 0, &authRef));
    THROW_ERR(AuthorizationCopyRights(authRef, &rights, 0,
                                      kAuthorizationFlagInteractionAllowed | kAuthorizationFlagExtendRights
                                          | kAuthorizationFlagPreAuthorize, 0));
    THROW_ERR(AuthorizationExecuteWithPrivileges(authRef, tool, 0, args, &pipe));
#if NOVA_VER <= 10010
    if ((int32_t)sFwrite(data, 1, size, pipe) < size)
        err = -1;
#else
    if ((int32_t)fwrite(data, 1, size, pipe) < size)
        err = -1;
#endif
done:
#if NOVA_VER <= 10010
    if (sFclose != 0 && pipe != 0)
        sFclose(pipe);
    if (AuthorizationFree != 0 && authRef != 0)
        AuthorizationFree(authRef, 0);
#else
    if (pipe != 0)
        fclose(pipe);
    if (authRef != 0)
        AuthorizationFree(authRef, 0);
#endif
    if (err == errAuthorizationCanceled)
        err = kATErrCancelled;
    return err;
}

#if NOVA_VER <= 10010
AT_FUNC unsigned char RT3_CanSetSystemLicense(void)
{
    int32_t (*geteuid)(void);

    if (SystemMacOSXOrLater()) {
        geteuid = _FindBundleSymbol(CFSTR("System.framework"), CFSTR("geteuid"));
        if (geteuid != 0 && geteuid() == 0)
            return 1;
    }
    return 0;
}
#endif
#endif
