// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cerrno>
#include <cstdio>
#include <filesystem>
#include <initializer_list>
#include <string>
#include <system_error>

namespace desktop {

struct FilePart {
    const void *data;
    std::size_t size;
};

// The caller holds the destination lock. Never truncate or remove an
// existing temporary path, even if a previous run left one behind.
inline bool publishFile(const std::filesystem::path &path,std::initializer_list<FilePart> parts,
                        std::error_code &error) {
    for(int attempt=0;attempt<32;++attempt) {
        auto pending=path;
        pending+=".tmp";
        if(attempt)pending+="."+std::to_string(attempt);
#ifdef _WIN32
        auto *file=::_wfopen(pending.c_str(),L"wbx");
#else
        auto *file=std::fopen(pending.c_str(),"wbx");
#endif
        if(!file) {
            if(errno==EEXIST || errno==EISDIR)continue;
            error={errno,std::generic_category()};
            return false;
        }
        error.clear();
        for(const auto &part:parts) {
            if(part.size && std::fwrite(part.data,1,part.size,file)!=part.size) {
                error=std::make_error_code(std::errc::io_error);
                break;
            }
        }
        // A buffered write can first report a full disk at close.
        const bool failed=std::ferror(file)!=0;
        if(std::fclose(file)!=0 || failed)error=std::make_error_code(std::errc::io_error);
        if(!error)std::filesystem::rename(pending,path,error);
        if(!error)return true;
        std::error_code ignored;
        std::filesystem::remove(pending,ignored);
        return false;
    }
    error=std::make_error_code(std::errc::file_exists);
    return false;
}

} // namespace desktop
