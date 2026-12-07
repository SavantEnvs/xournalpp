// Per-input scratch file helper shared by the file-path harnesses.
// Each input gets a fresh private directory under $TMPDIR (loaders resolve attachments next to
// the input file, so nothing from an earlier input is visible) and it is removed afterwards.
#pragma once
#include <glib.h>
#include <glib/gstdio.h>

#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

namespace mayhem {
inline void quiet_logs() {
    // LoadHandler & co. g_warning() on every malformed input; silencing it only saves time.
    g_log_set_default_handler([](const gchar*, GLogLevelFlags, const gchar*, gpointer) {}, nullptr);
}

struct ScratchFile {
    std::filesystem::path dir, file;
    ScratchFile(const uint8_t* data, size_t size, const char* name) {
        const char* t = getenv("TMPDIR");
        std::string tmpl = std::string(t && *t ? t : "/tmp") + "/xoppfuzz-XXXXXX";
        char* d = g_mkdtemp(tmpl.data());
        if (!d) abort();
        dir = d;
        file = dir / name;
        std::ofstream(file, std::ios::binary).write(reinterpret_cast<const char*>(data), size);
    }
    ~ScratchFile() {
        std::error_code ec;
        std::filesystem::remove_all(dir, ec);
    }
};
}  // namespace mayhem
