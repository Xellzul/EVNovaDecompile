/* the license of every login: its path, and its writing as the superuser through Authorization Services and
   /usr/bin/tee */
#include <Security/Authorization.h>
#include <Security/AuthorizationTags.h>
#include "rt3_private.h"

#define kMaxUtf8Growth 5

// i386 0x000d5ed0 ppc 0x000e0fa4
char *GetPathToSystemPreferences(const char *name)
{
    CFURLRef folderURL = 0;
    CFURLRef fileURL = 0;
    CFStringRef nameString = 0;
    CFStringRef pathString = 0;
    char *path = 0;
    unsigned long length;
    unsigned long size = 1;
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

// i386 0x000d607f ppc 0x000e1130
long WriteToFileAsSuperUser(char *path, const void *data, long size)
{
    long err = 0;
    AuthorizationRef authRef = 0;
    AuthorizationItem item = { kAuthorizationRightExecute, 0, 0, 0 };
    AuthorizationRights rights;
    const char *tool = "/usr/bin/tee";
    char *args[2] = { "", 0 };
    FILE *pipe = 0;

    rights.count = 1;
    rights.items = &item;
    args[0] = path;
    THROW_ERR(AuthorizationCreate(0, 0, 0, &authRef));
    THROW_ERR(AuthorizationCopyRights(authRef, &rights, 0,
                                      kAuthorizationFlagInteractionAllowed | kAuthorizationFlagExtendRights
                                          | kAuthorizationFlagPreAuthorize, 0));
    THROW_ERR(AuthorizationExecuteWithPrivileges(authRef, tool, 0, args, &pipe));
    if ((long)fwrite(data, 1, size, pipe) < size)
        err = -1;
done:
    if (pipe != 0)
        fclose(pipe);
    if (authRef != 0)
        AuthorizationFree(authRef, 0);
    if (err == errAuthorizationCanceled)
        err = kATErrCancelled;
    return err;
}
