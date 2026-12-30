/* Ambrosia's Sparkle update bridge, a private framework of the app bundle */
#ifndef ASWCARBONSPARKLEBRIDGE_H
#define ASWCARBONSPARKLEBRIDGE_H

// MAC: _ASWSparkleLoadPrivateFrameworkBundle i386 0x000cc321 ppc 0x000d7e68
static void ASWSparkleLoadPrivateFrameworkBundle(CFStringRef name, CFBundleRef mainBundle,
                                                 CFBundleRef *outBundle)
{
    CFURLRef frameworksURL;
    CFURLRef bundleURL;

    if (outBundle != NULL) {
        *outBundle = NULL;
        if (mainBundle == NULL)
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
