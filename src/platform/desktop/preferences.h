// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <filesystem>
#include <array>
#include <algorithm>
#include <fstream>
#include <cstdio>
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
inline bool parsePreferences(std::istream &file,int version,Preferences &out) {
    Preferences parsed;int explored=0,conquest=0;
    if(!(file>>parsed.music>>parsed.effects>>parsed.humanCiv>>parsed.aiCiv>>parsed.population>>explored) ||
       (version<1 || version>3) || (explored!=0 && explored!=1)) return false;
    if(version>=2 && (!(file>>conquest) || (conquest!=0 && conquest!=1))) return false;
    if(version==3) {
        if(!(file>>parsed.campaignDifficulty)) return false;
        for(auto &count:parsed.completedMissions) if(!(file>>count)) return false;
    }
    file>>std::ws;if(!file.eof() || !parsed.valid()) return false;
    parsed.conquest=conquest!=0;parsed.explored=explored!=0;out=parsed;return true;
}
inline bool readPreferences(const std::filesystem::path &path,Preferences &out) {
    std::ifstream file(path);int version=0;
    return (file>>version) && parsePreferences(file,version,out);
}
enum class PreferencesState { Missing, Loaded, Recovered, Invalid };
inline std::filesystem::path preferencesBackup(std::filesystem::path path) {
    path+=".gg-recovery";
    return path;
}
inline PreferencesState loadPreferences(const std::filesystem::path &path,Preferences &out) {
    // Deleting settings deliberately starts fresh. Never use an older copy
    // to downgrade a profile from a newer build or replace an unreadable file.
    std::error_code ec;
    if(!std::filesystem::exists(path,ec) && !ec)return PreferencesState::Missing;
    if(!std::filesystem::is_regular_file(path,ec))return PreferencesState::Invalid;
    std::ifstream file(path);int version=0;
    if(!file)return PreferencesState::Invalid;
    if(file>>version) {
        if(version<1 || version>3)return PreferencesState::Invalid;
        if(parsePreferences(file,version,out))return PreferencesState::Loaded;
    } else if(!file.eof() || version!=0)return PreferencesState::Invalid;
    if(file.bad() || !readPreferences(preferencesBackup(path),out))return PreferencesState::Invalid;
    return PreferencesState::Recovered;
}
// Keep the lock on a separate inode because publishing settings replaces the data file.
class PreferencesLock {
public:
    enum class Mode { Wait, Try };
    explicit PreferencesLock(std::filesystem::path path, Mode mode=Mode::Wait) {
        path += ".lock";
#ifdef _WIN32
        handle_ = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        OVERLAPPED range{};
        if (handle_ != INVALID_HANDLE_VALUE)
            acquired_ = LockFileEx(handle_, LOCKFILE_EXCLUSIVE_LOCK |
                (mode==Mode::Try ? LOCKFILE_FAIL_IMMEDIATELY : 0), 0, 1, 0, &range) != 0;
#else
        fd_ = ::open(path.c_str(), O_CREAT | O_RDWR | O_CLOEXEC, 0600);
        if (fd_ >= 0) {
            int result;
            do { result = ::flock(fd_, LOCK_EX | (mode==Mode::Try ? LOCK_NB : 0)); } while (result < 0 && errno == EINTR);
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
inline bool publishPreferences(const std::filesystem::path &path,const Preferences &settings,std::string &error) {
    auto pending=path;
    pending += ".tmp";
    {
        std::ofstream file(pending,std::ios::trunc);
        file<<3<<' '<<settings.music<<' '<<settings.effects<<' '<<settings.humanCiv<<' '
            <<settings.aiCiv<<' '<<settings.population<<' '<<int(settings.explored)<<' '<<int(settings.conquest)<<' '<<settings.campaignDifficulty;
        for(int count:settings.completedMissions)file<<' '<<count;
        file<<'\n';
        file.close();
        if(!file) {error="Cannot write settings: "+path.string();std::error_code ec;std::filesystem::remove(pending,ec);return false;}
    }
    std::error_code ec;std::filesystem::rename(pending,path,ec);
    if(ec) {error="Cannot replace settings: "+ec.message();std::filesystem::remove(pending,ec);return false;}
    return true;
}
inline bool writePreferences(const std::filesystem::path &path,Preferences settings,std::string &error) {
    if(!settings.valid()) {error="Invalid settings";return false;}
    PreferencesLock lock(path);
    if(!lock.acquired()) {error="Cannot lock settings: "+path.string();return false;}
    Preferences saved;
    if(loadPreferences(path,saved)==PreferencesState::Invalid) {
        error="Cannot safely update the existing settings file: "+path.string();
        return false;
    }
    for(size_t i=0;i<settings.completedMissions.size();++i)
        settings.completedMissions[i]=(std::max)(settings.completedMissions[i],saved.completedMissions[i]);
    if(!publishPreferences(path,settings,error))return false;
    // Keep the most recent unlock, including the last mission in a campaign.
    // A backup failure must not invalidate a successfully published profile.
    std::string warning;
    if(!publishPreferences(preferencesBackup(path),settings,warning))
        std::fprintf(stderr,"Settings backup failed: %s\n",warning.c_str());
    return true;
}
}
