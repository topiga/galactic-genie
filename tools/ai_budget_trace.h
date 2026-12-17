// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "../src/engine/ai_military_scheduler.h"
#include <charconv>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

inline bool parseUint32(std::string_view value,uint32_t &out) {
    if(value.empty()) return false;
    const char *end=value.data()+value.size();
    const auto parsed=std::from_chars(value.data(),end,out);
    return parsed.ec==std::errc{} && parsed.ptr==end;
}

// Diagnostic clock. Equal numbers of calls always consume equal virtual time.
class FixedAiBudgetClock {
    uint32_t readsPerMs_,phase_;
    uint64_t reads_=0;
public:
    explicit FixedAiBudgetClock(uint32_t rate,uint32_t phase=0):readsPerMs_(rate),phase_(phase) {
        if(!rate) throw std::invalid_argument("Expected a positive AI clock rate");
        if(phase>=rate) throw std::invalid_argument("Clock phase must be less than the read rate");
    }
    // Shift the first millisecond boundary without counting fictional reads.
    uint32_t read() { return uint32_t((reads_++ + phase_)/readsPerMs_); }
    uint64_t reads() const { return reads_; }
};

// A trace belongs to one seed. Adjacent reads of the same host millisecond share a record.
class AiBudgetTrace {
    // Publish only after END and a successful close. Concurrent writers own separate staging paths.
    struct Recording {
        std::filesystem::path destination, directory, staged;

        void prepare(const char *path) {
            destination=path;
            if(destination.filename().empty() || std::filesystem::is_directory(destination))
                throw std::runtime_error("Expected a file path for the AI clock trace");
            for(unsigned suffix=0;;++suffix) {
                auto candidate=destination;
                candidate+=".pending-"+std::to_string(suffix);
                if(std::filesystem::create_directory(candidate)) {
                    directory=std::move(candidate);
                    staged=directory/"trace";
                    return;
                }
            }
        }

        ~Recording() {
            if(directory.empty()) return;
            std::error_code ignored;
            std::filesystem::remove(staged,ignored);
            std::filesystem::remove(directory,ignored);
        }
    } recording_;

    std::ifstream input_;
    std::ofstream output_;
    uint32_t time_=0, count_=0;

    void flushRun() {
        if(count_) output_ << time_ << ' ' << count_ << '\n';
    }
public:
    AiBudgetTrace(const char *path,uint32_t seed,bool record) {
        const std::string header="GG_AI_CLOCK_V1 " + std::to_string(seed);
        if(record) {
            output_.exceptions(std::ios::badbit | std::ios::failbit);
            recording_.prepare(path);
            output_.open(recording_.staged);
            output_ << header << '\n';
        } else {
            // Windows text streams write CRLF. Read bytes consistently and accept
            // exactly one optional carriage return, keeping the seed check strict.
            input_.open(path,std::ios::binary);
            std::string line;
            if(!std::getline(input_,line) || (line!=header && line!=header+'\r'))
                throw std::runtime_error("AI clock trace header or seed mismatch");
        }
    }

    uint32_t read() {
        if(output_.is_open()) {
            const uint32_t now=swgb::aiHostMilliseconds();
            if(time_!=now || count_==UINT32_MAX) {
                flushRun();
                time_=now;
                count_=0;
            }
            ++count_;
        } else {
            if(!count_) {
                std::string time,count;
                if(!(input_>>time>>count) || !parseUint32(time,time_) || !parseUint32(count,count_) || !count_)
                    throw std::runtime_error("AI clock trace malformed or exhausted");
            }
            --count_;
        }
        return time_;
    }

    void finish() {
        if(output_.is_open()) {
            flushRun();
            output_ << "END\n";
            output_.close();
            std::filesystem::rename(recording_.staged,recording_.destination);
        } else {
            std::string end,extra;
            if(count_ || !(input_>>end) || end!="END" || input_>>extra || !input_.eof() || input_.bad())
                throw std::runtime_error("Incomplete or unused AI clock trace");
        }
    }
};
