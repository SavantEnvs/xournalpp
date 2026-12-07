// Fuzz the Xournal++ clipboard deserializer: the bytes another process puts on the X11 clipboard
// under the xournal target are fed to ObjectInputStream::read() and then decoded exactly like
// Control::clipboardPasteXournal() does (src/core/control/Control.cpp): version string, the
// EditSelection header, an element count, then Stroke/Image/TexImage/Text/Link readSerialized().
// The EditSelection/EditSelectionContents header is read field-by-field as their readSerialized()
// do, because those classes need a live MainWindow/XojPageView (GTK display) to construct.
#include <exception>
#include <memory>

#include "model/Element.h"
#include "model/Image.h"
#include "model/Link.h"
#include "model/Stroke.h"
#include "model/TexImage.h"
#include "model/Text.h"
#include "scratch.h"
#include "util/serializing/ObjectInputStream.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) {
    mayhem::quiet_logs();
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    ObjectInputStream in;
    if (!in.read(reinterpret_cast<const char*>(data), size)) {
        return 0;  // ClipboardHandler drops data that read() rejects
    }
    try {
        std::string version = in.readString();
        (void)version;
        // EditSelection::readSerialized
        in.readObject("EditSelection");
        for (int i = 0; i < 9; i++) (void)in.readDouble();
        // EditSelectionContents::readSerialized
        in.readObject("EditSelectionContents");
        for (int i = 0; i < 11; i++) (void)in.readDouble();
        in.endObject();
        in.endObject();

        int count = in.readInt();
        for (int i = 0; i < count; i++) {
            std::string name = in.getNextObjectName();
            std::unique_ptr<Element> element;
            if (name == "Stroke") {
                element = std::make_unique<Stroke>();
            } else if (name == "Image") {
                element = std::make_unique<Image>();
            } else if (name == "TexImage") {
                element = std::make_unique<TexImage>();
            } else if (name == "Text") {
                element = std::make_unique<Text>();
            } else if (name == "Link") {
                element = std::make_unique<Link>();
            } else {
                break;  // clipboardPasteXournal throws InputStreamException here
            }
            element->readSerialized(in);
            (void)element->getBoundingBox();
        }
    } catch (const std::exception&) {
        // InputStreamException is how the stream reports truncated/malformed data.
    }
    return 0;
}
