// Fuzz the CLI export path `xournalpp --create-pdf=out.pdf input.xopp`: load the document like
// XournalMain's loadDocumentOrExit() (LoadHandler::loadDocument), then render every page and
// layer to a PDF with ExportHelper::exportPdf() (the cairo backend; QPDF is not built). This
// reaches the view/painters (strokes, text, images, TeX, backgrounds) on top of the loader.
// XournalMain's exportPdf() wrapper std::exit()s on failure, so ExportHelper is called directly.
#include <exception>

#include "control/ExportHelper.h"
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
        LoadHandler loader;
        auto doc = loader.loadDocument(f.file);
        if (!doc) {
            return 0;
        }
        // XournalMain's throwIfMissingPdfFileName(): with a background export, a missing PDF
        // background aborts the CLI before any rendering.
        if (!loader.getMissingPdfFilename().empty()) {
            return 0;
        }
        ExportHelper::exportPdf(doc.get(), f.dir / "output.pdf", nullptr, nullptr, EXPORT_BACKGROUND_ALL, false,
                                PdfExportBackend::CAIRO);
    } catch (const std::exception&) {
        // load/export failures are reported by throwing (XournalMain turns them into exit codes).
    }
    return 0;
}
