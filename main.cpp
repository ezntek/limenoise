#include <cctype>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <ostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include "common.hpp"

extern "C" {
#include "miniaudio.h"
}

using std::runtime_error, std::string, std::vector;

constexpr auto TWO_PI = 2.0f * static_cast<f32>(M_PI);

struct SineState {
    f32 phase;
    f32 freq;
    f32 sample_rate;
};

struct Note {
    f32 note;
    f32 duration;

    string to_string() const {
        using std::to_string;
        return "Note(" + to_string(note) + ", " + to_string(duration) + ")";
    }
};
std::ostream& operator<<(std::ostream& os, const Note& s) {
    return os << s.to_string();
}

auto data_callback(ma_device* device, void* output, const void* input, ma_uint32 frame_count) -> void {
    using std::sinf;

    (void)input;

    SineState* state = static_cast<SineState*>(device->pUserData);
    f32* out = static_cast<f32*>(output);
    const f32 phase_inc = TWO_PI * state->freq / state->sample_rate;

    for (auto i = 0; i < frame_count; ++i) {
        out[i] = sinf(state->phase);
        state->phase += phase_inc;

        if (state->phase >= TWO_PI)
            state->phase -= TWO_PI;
    }
}

constexpr u32 DEFAULT_PAUSE_TIME = 250;
static SineState ss{};

auto wait(f32 time = 1.0f) -> void {
    std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<u32>(DEFAULT_PAUSE_TIME * time)));
}

auto play(f32 freq, f32 time = 1.0f) -> void {
    ss.freq = freq;
    wait(time);
}

auto note(i8 index) -> f32 {
    auto i = static_cast<double>(index) / 12;
    return 261.625f * std::pow(2, i);
}

auto parse_line(const string& n, int lineno = 0) -> Note {
    static const std::unordered_map<string, int> note_map = {
        {"C",  0 },
        {"C#", 1 },
        {"D",  2 },
        {"D#", 3 },
        {"E",  4 },
        {"F",  5 },
        {"F#", 6 },
        {"G",  7 },
        {"G#", 8 },
        {"A",  9 },
        {"A#", 10},
        {"B",  11},
    };

    string linetxt{};
    if (lineno) {
        linetxt = "line ";
        linetxt += std::to_string(lineno);
        linetxt += ": ";
    }

    if (n.size() == 0)
        throw runtime_error(linetxt + "invalid note (empty)");

    usize cur = 0;
    f32 duration = 1;
    i32 octave = 4;
    i32 note_offset;
    string note_s(1, n[cur++]);

    if (cur < n.size() && n[cur] == '#') {
        note_s += '#';
        cur++;
    }

    if (cur < n.size() && note_s != "-" && isdigit(n[cur])) {
        char octave_c = n[cur++];
        if (isdigit(octave_c)) {
            octave = octave_c - '0';
        }
    }

    if (cur < n.size()) {
        // we still have the comma
        if (n[cur] != ',')
            throw runtime_error(linetxt + "invalid note: invalid syntax");

        // skip past comma
        if (++cur != n.size()) {
            string sub = n.substr(cur, n.size() - cur);
            try {
                duration = std::stof(sub);
            } catch (const std::invalid_argument& err) {
                throw runtime_error(linetxt + "duration after comma is invalid");
            }
        }
    }

    if (note_s == "-")
        return {0.0f, duration};

    auto hm_it = note_map.find(note_s);
    if (hm_it == note_map.end())
        throw runtime_error(linetxt + "invalid note (cannot identify note \"" + note_s + "\")");
    else
        note_offset = hm_it->second;

    note_offset += (octave - 4) * 12;

    return {note(note_offset), duration};
}

auto parse_track() -> vector<Note> {
    vector<Note> res{};
    string line{};

    for (int lineno = 1; std::cin >> line; lineno++) {
        if (!line.size())
            continue;

        res.push_back(parse_line(line, lineno));
    }

    return res;
}

auto main() -> int {
    ma_device_config config{};
    ma_device device{};

    config = ma_device_config_init(ma_device_type_playback);
    config.playback.format = ma_format_f32;
    config.playback.channels = 1;
    config.sampleRate = 48 * 1000;
    config.dataCallback = data_callback;
    config.pUserData = &ss;
    ss.sample_rate = config.sampleRate;

    if (ma_device_init(NULL, &config, &device) != MA_SUCCESS)
        throw runtime_error("failed to open playback device");

    ss.sample_rate = static_cast<f32>(device.sampleRate);

    auto notes = parse_track();

    ss.freq = 1;
    ma_device_start(&device);

    for (const Note& n : notes) {
        std::cout << n << '\n';
        play(n.note, n.duration);
    }

    ma_device_uninit(&device);

    return 0;
}
