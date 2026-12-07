// Fuzz the xournalpp-thumbnailer path: XojPreviewExtractor::readFile() opens a .xopp/.xoj (zip or
// gzip), scans for the <preview> tag and base64-decodes the PNG. File managers run this on any
// .xopp they list, without the user opening it.
#include "scratch.h"
#include "util/XojPreviewExtractor.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) {
    mayhem::quiet_logs();
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    mayhem::ScratchFile f(data, size, "input.xopp");
    XojPreviewExtractor extractor;
    if (extractor.readFile(f.file) == PREVIEW_RESULT_IMAGE_READ) {
        gsize len = 0;
        unsigned char* png = extractor.getData(len);
        volatile unsigned char sink = 0;
        for (gsize i = 0; png && i < len; i++) sink ^= png[i];
        (void)sink;
    }
    return 0;
}
