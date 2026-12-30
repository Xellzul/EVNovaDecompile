/* the start fragment that FATCarbon Merge 1.5.1 of Eric Allen Grant puts into a merged program, written after its machine code */
#include <CodeFragments.h>

typedef pascal OSErr (*GetSharedLibraryProc)(ConstStr63Param name, CFragArchitecture arch, CFragLoadOptions options,
                                      CFragConnectionID *connection, Ptr *mainAddr, Str255 message);

/* GetSharedLibrary of CarbonCore.vlib and of CFMPriv_CarbonCore; the link knows one library by a name, so the two get theirs back after it */
extern pascal OSErr GetSharedLibCore(ConstStr63Param name, CFragArchitecture arch, CFragLoadOptions options,
                                     CFragConnectionID *connection, Ptr *mainAddr, Str255 message);
extern pascal OSErr GetSharedLibPriv(ConstStr63Param name, CFragArchitecture arch, CFragLoadOptions options,
                                     CFragConnectionID *connection, Ptr *mainAddr, Str255 message);

static CFragConnectionID connection;
static Ptr mainAddr;
/* FATCarbon Merge writes the two names over the beginning of its notice, whose letters have the high bit set */
enum { kCarbonFragment, kClassicFragment };
static unsigned char names[2][64] = {
    "\016EV Nova.carbon\000\260\260\261\240\305\362\351\343\240\301\354\354\345\356\240\307\362\341\356\364\256\240\240\301\354\354\240\362\351\347\350\364\363\240\362\345\363\345\362\366\345\344\256\240\240\306\301",
    "\013EV Nova.ppc\306\301\324\303\341\362\342\357\356\240\315\345\362\347\345\240\341\362\345\240\364\362\341\344\345\355\341\362\353\363\240\357\346\240\305\362\351\343\240\301\354\354\345\356\240\307\362\341\356\364\256"
};

OSErr Initialize(CFragInitBlockPtr block)
{
    GetSharedLibraryProc proc;
    unsigned char *name;
    Str255 message;

    if (GetSharedLibrary) {
        proc = GetSharedLibrary;
        name = names[kClassicFragment];
    } else if (GetSharedLibPriv) {
        proc = GetSharedLibPriv;
        name = names[kCarbonFragment];
    } else if (GetSharedLibCore) {
        proc = GetSharedLibCore;
        name = names[kCarbonFragment];
    } else
        return cfragNoLibraryErr;
    return (*proc)(name, kPowerPCCFragArch, kReferenceCFrag, &connection, &mainAddr, message);
}

void main(void)
{
    (*(void (*)(void))mainAddr)();
}

void Terminate(void)
{
    if (CloseConnection)
        CloseConnection(&connection);
}
