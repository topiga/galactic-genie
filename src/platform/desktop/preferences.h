// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <filesystem>
#include <array>
#include <algorithm>
#include <fstream>
#include <string>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

namespace desktop {
struct Preferences {
    int music=100, effects=100, humanCiv=1, aiCiv=3, population=75;
    bool explored=false, conquest=true;
    int campaignDifficulty=3;
    std::array<int,8> completedMissions{};
    bool valid() const {
        return music>=0 && music<=100 && effects>=0 && effects<=100 &&
               humanCiv>=1 && humanCiv<=8 && aiCiv>=1 && aiCiv<=8 &&
               population>=25 && population<=200 && population%25==0 && campaignDifficulty>=1 && campaignDifficulty<=3 &&
               std::all_of(completedMissions.begin(),completedMissions.end(),[](int count){return count>=0 && count<=12;});
    }
};
inline bool readPreferences(const std::filesystem::path &path,Preferences &out) {
    std::ifstream file(path);Preferences parsed;int version=0,explored=0,conquest=0;
    if(!(file>>version>>parsed.music>>parsed.effects>>parsed.humanCiv>>parsed.aiCiv>>parsed.population>>explored) ||
       (version<1 || version>3) || (explored!=0 && explored!=1)) return false;
    if(version>=2 && (!(file>>conquest) || (conquest!=0 && conquest!=1))) return false;
    if(version==3) {
        if(!(file>>parsed.campaignDifficulty)) return false;
        for(auto &count:parsed.completedMissions) if(!(file>>count)) return false;
    }
    file>>std::ws;if(!file.eof() || !parsed.valid()) return false;
    parsed.conquest=conquest!=0;parsed.explored=explored!=0;out=parsed;return true;
}
// Keep the lock on a separate inode because publishing settings replaces the data file.
class PreferencesLock {
public:
    explicit PreferencesLock(std::filesystem::path path) {
        path += ".lock";
#ifdef _WIN32
        handle_ = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        OVERLAPPED range{};
        if (handle_ != INVALID_HANDLE_VALUE)
            acquired_ = LockFileEx(handle_, LOCKFILE_EXCLUSIVE_LOCK, 0, 1, 0, &range) != 0;
#else
        fd_ = ::open(path.c_str(), O_CREAT | O_RDWR | O_CLOEXEC, 0600);
        if (fd_ >= 0) {
            int result;
            do { result = ::flock(fd_, LOCK_EX); } while (result < 0 && errno == EINTR);
            acquired_ = result == 0;
        }
#endif
    }
    PreferencesLock(const PreferencesLock &) = delete;
    PreferencesLock &operator=(const PreferencesLock &) = delete;
    ~PreferencesLock() {
#ifdef _WIN32
        if (handle_ != INVALID_HANDLE_VALUE) CloseHandle(handle_);
#else
        if (fd_ >= 0) ::close(fd_);
#endif
    }
    bool acquired() const { return acquired_; }
private:
    bool acquired_ = false;
#ifdef _WIN32
    HANDLE handle_ = INVALID_HANDLE_VALUE;
#else
    int fd_ = -1;
#endif
};
inline bool writePreferences(const std::filesystem::path &path,const Preferences &settings,std::string &error) {
    if(!settings.valid()) {error="Invalid settings";return false;}
    PreferencesLock lock(path);
    if (!lock.acquired()) { error="Cannot lock settings: "+path.string(); return false; }
    Preferences saved;
    readPreferences(path,saved);
    auto pending=path;
    pending += ".tmp";
    {
        std::ofstream file(pending,std::ios::trunc);
        file<<3<<' '<<settings.music<<' '<<settings.effects<<' '<<settings.humanCiv<<' '
            <<settings.aiCiv<<' '<<settings.population<<' '<<int(settings.explored)<<' '<<int(settings.conquest)<<' '<<settings.campaignDifficulty;
        for (size_t i=0; i<settings.completedMissions.size(); ++i)
            file<<' '<<(std::max)(settings.completedMissions[i], saved.completedMissions[i]);
        file<<'\n';
        file.close();
        if(!file) {error="Cannot write settings: "+path.string();std::error_code ec;std::filesystem::remove(pending,ec);return false;}
    }
    std::error_code ec;std::filesystem::rename(pending,path,ec);
    if(ec) {error="Cannot replace settings: "+ec.message();std::filesystem::remove(pending,ec);return false;}
    return true;
}
}
