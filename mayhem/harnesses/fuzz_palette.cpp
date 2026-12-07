// Fuzz the GIMP palette (.gpl) loader, Palette::load() — palettes are files users share and drop
// into their palette directory. parseErrorDialog() (GTK UI) is not called.
#include <exception>

#include "gui/toolbarMenubar/model/ColorPalette.h"
#include "scratch.h"

extern "C" int LLVMFuzzerInitialize(int*, char***) {
    mayhem::quiet_logs();
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    mayhem::ScratchFile f(data, size, "input.gpl");
    Palette palette{f.file};
    try {
        palette.load();
        volatile uint32_t sink = 0;
        for (size_t i = 0; i < palette.size(); i++) {
            sink ^= static_cast<uint32_t>(palette.getColorAt(i).getColor());
            (void)palette.getColorAt(i).getName();
        }
        (void)sink;
    } catch (const std::exception&) {
        // load() throws std::invalid_argument / ios failures on malformed palettes.
    }
    return 0;
}
