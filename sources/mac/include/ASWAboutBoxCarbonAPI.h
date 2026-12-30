/* Ambrosia's about box, a private framework of the app bundle */
#ifndef ASWABOUTBOXCARBONAPI_H
#define ASWABOUTBOXCARBONAPI_H

// MAC: _ASWAboutBoxLoadPrivateFrameworkBundle i386 0x000cc3d7 ppc 0x000d7f3c
static void ASWAboutBoxLoadPrivateFrameworkBundle(CFStringRef name, CFBundleRef *outBundle)
{
    CFBundleRef mainBundle;
    CFURLRef frameworksURL;
    CFURLRef bundleURL;

    if (outBundle != NULL) {
        *outBundle = NULL;
        mainBundle = CFBundleGetMainBundle();
        if (mainBundle != NULL) {
            frameworksURL = CFBundleCopyPrivateFrameworksURL(mainBundle);
            if (frameworksURL != NULL) {
                bundleURL = CFURLCreateCopyAppendingPathComponent(kCFAllocatorSystemDefault, frameworksURL,
                                                                  name, false);
                if (bundleURL != NULL) {
                    *outBundle = CFBundleCreate(kCFAllocatorSystemDefault, bundleURL);
                    if (*outBundle != NULL && !CFBundleLoadExecutable(*outBundle)) {
                        CFRelease(*outBundle);
                        *outBundle = NULL;
                    }
                    CFRelease(bundleURL);
                }
                CFRelease(frameworksURL);
            }
        }
    }
}

#endif
