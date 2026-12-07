// Writes the fuzz_clipboard seeds (mayhem/fuzz_clipboard/testsuite): the byte streams
// ClipboardHandler::copy() puts on the clipboard (version string, EditSelection::serialize(), the
// element count, then each element's serialize()), built with the project's own ObjectOutputStream.
// Not built by build.sh; compile it like a harness (without the fuzzer engine) and run by hand:
//   gen_clipboard_seeds <outdir>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

#include <cairo-pdf.h>
#include <cairo.h>

#include "model/Image.h"
#include "model/Link.h"
#include "model/Point.h"
#include "model/Stroke.h"
#include "model/TexImage.h"
#include "model/Text.h"
#include "util/serializing/BinObjectEncoding.h"
#include "util/serializing/ObjectOutputStream.h"

static void header(ObjectOutputStream& out) {
    out.writeString("Xournal++ 1.3.0");  // ClipboardHandler::copy() writes PROJECT_STRING first
    out.writeObject("EditSelection");
    for (int i = 0; i < 9; i++) out.writeDouble(10.0 * i);
    out.writeObject("EditSelectionContents");
    for (int i = 0; i < 11; i++) out.writeDouble(1.5 * i);
    out.endObject();
    out.endObject();
}

static void save(const std::string& dir, const std::string& name, ObjectOutputStream& out) {
    GString* s = out.stealData();
    std::ofstream(dir + "/" + name, std::ios::binary).write(s->str, s->len);
    g_string_free(s, true);
}

static cairo_status_t append(void* closure, const unsigned char* data, unsigned int len) {
    static_cast<std::string*>(closure)->append(reinterpret_cast<const char*>(data), len);
    return CAIRO_STATUS_SUCCESS;
}

static void draw(cairo_t* cr) {
    cairo_set_source_rgb(cr, 0.8, 0.1, 0.1);
    cairo_rectangle(cr, 1, 1, 4, 3);
    cairo_fill(cr);
}

// A small PNG, the bytes Image::writeImage/readImage carry.
static std::string make_png() {
    std::string png;
    cairo_surface_t* s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, 8, 6);
    cairo_t* cr = cairo_create(s);
    draw(cr);
    cairo_destroy(cr);
    cairo_surface_write_to_png_stream(s, append, &png);
    cairo_surface_destroy(s);
    return png;
}

// A one-page PDF, the LaTeX output TexImage::loadData() hands to poppler.
static std::string make_pdf() {
    std::string pdf;
    cairo_surface_t* s = cairo_pdf_surface_create_for_stream(append, &pdf, 20, 12);
    cairo_t* cr = cairo_create(s);
    draw(cr);
    cairo_destroy(cr);
    cairo_surface_finish(s);
    cairo_surface_destroy(s);
    return pdf;
}

int main(int argc, char** argv) {
    std::string dir = argc > 1 ? argv[1] : ".";
    Stroke stroke;
    stroke.setWidth(2.5);
    for (int i = 0; i < 8; i++) stroke.addPoint(Point(i * 3.0, i * 2.0, 0.5));
    Text text;
    text.setText("Hello Xournal++");
    Link link;
    link.setText("example");
    link.setUrl("https://example.org/");
    const std::string png = make_png();
    Image image;
    image.setImage(std::string(png));
    TexImage texPdf;
    texPdf.setText("$x^2$");
    texPdf.loadData(make_pdf());
    TexImage texPng;  // the deprecated PNG form TexImage::loadData() still accepts
    texPng.setText("$y$");
    texPng.loadData(std::string(png));
    {
        ObjectOutputStream out(new BinObjectEncoding);
        header(out);
        out.writeInt(1);
        stroke.serialize(out);
        save(dir, "stroke.bin", out);
    }
    {
        ObjectOutputStream out(new BinObjectEncoding);
        header(out);
        out.writeInt(3);
        stroke.serialize(out);
        text.serialize(out);
        link.serialize(out);
        save(dir, "mixed.bin", out);
    }
    {
        ObjectOutputStream out(new BinObjectEncoding);
        header(out);
        out.writeInt(1);
        text.serialize(out);
        save(dir, "text.bin", out);
    }
    {
        ObjectOutputStream out(new BinObjectEncoding);
        header(out);
        out.writeInt(1);
        image.serialize(out);
        save(dir, "image.bin", out);
    }
    {
        ObjectOutputStream out(new BinObjectEncoding);
        header(out);
        out.writeInt(1);
        texPdf.serialize(out);
        save(dir, "teximage_pdf.bin", out);
    }
    {
        ObjectOutputStream out(new BinObjectEncoding);
        header(out);
        out.writeInt(1);
        texPng.serialize(out);
        save(dir, "teximage_png.bin", out);
    }
    {
        ObjectOutputStream out(new BinObjectEncoding);
        header(out);
        out.writeInt(5);
        stroke.serialize(out);
        image.serialize(out);
        texPdf.serialize(out);
        text.serialize(out);
        link.serialize(out);
        save(dir, "all.bin", out);
    }
    return 0;
}
