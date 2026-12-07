// Fuzz the .xopp/.xoj document loader: the same LoadHandler::loadDocument() the app's File>Open,
// the CLI export (`xournalpp -p/-i`) and the command-line open use. The input is written to a
// private scratch dir as input.xopp (gzip XML, zip, or plain XML are all accepted by the loader).
#include <exception>

#include "control/xojfile/LoadHandler.h"
#include "model/Document.h"
#include "scratch.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) {
    mayhem::quiet_logs();
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    mayhem::ScratchFile f(data, size, "input.xopp");
    try {
        LoadHandler handler;
        auto doc = handler.loadDocument(f.file);
        if (doc) {
            (void)doc->getPageCount();
        }
    } catch (const std::exception&) {
        // loadDocument reports malformed files by throwing; that is the documented rejection path.
    }
    return 0;
}
