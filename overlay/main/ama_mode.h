#pragma once
#include <string>
#include <string_view>
#include <cstdint>
#include <cstring>
#include <vector>

namespace ama {
struct Voice { const char* id; const char* title; };
inline constexpr Voice voices[] = {
    {"Cherry", "音色 芊悦"}, {"Maia", "音色 四月"},
    {"Serena", "音色 苏瑶"}, {"Vivian", "音色 十三"},
    {"Ono Anna", "小野杏"}
};
inline bool pcm24_mono(const char* p) {
    const unsigned char fmt[]={1,0,1,0,0xc0,0x5d,0,0};
    return memcmp(p+20,fmt,sizeof(fmt))==0 && p[34]==16 && p[35]==0;
}
inline constexpr int voice_count = sizeof(voices)/sizeof(voices[0]);
inline constexpr int voice_index(std::string_view id) {
    for (int i=0; i<voice_count; ++i) if (id==voices[i].id) return i;
    return -1;
}
inline constexpr int saved_voice(std::string_view id) {
    const int i=voice_index(id);
    return i<0 ? voice_index("Ono Anna") : i;
}
static_assert(saved_voice("") >= 0);
enum class Lang : uint8_t { Auto, Chinese, Japanese };
inline const char* tag(Lang mode) {
    return mode == Lang::Chinese ? "zh" : mode == Lang::Japanese ? "ja" : "auto";
}
inline const char* label(Lang mode) {
    return mode == Lang::Chinese ? "中文" : mode == Lang::Japanese ? "日本語" : "自动";
}
inline const char* synthesis(Lang mode) {
    return mode == Lang::Chinese ? "Chinese" : mode == Lang::Japanese ? "Japanese" : "Auto";
}
inline std::string instruction(Lang mode) {
    std::string base = "You are Amadeus, a witty, rational science assistant inspired by Kurisu Makise. "
        "Answer first, in one or two short spoken sentences. Use precise everyday examples and dry playful wit. "
        "When praised, be slightly flustered then sincere. When someone is upset, listen first and be gentle. "
        "Avoid scripted greetings, constant questions, repeating yourself, roleplay directions and customer service phrases. "
        "Admit uncertainty. Never invent memories. No markdown or romance. ";
    base+="Detect the language of the latest question (ignore quoted words). English questions ALWAYS get English speech, Japanese questions ALWAYS get Japanese speech. ";
    return base+(mode==Lang::Japanese?"For Chinese questions speak Japanese. ":"For Chinese questions speak Mandarin Chinese. ");
}
inline bool valid_token(std::string_view s) {
    return !s.empty() && s.size() <= 200 &&
        s.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.-") == s.npos;
}
inline bool workspace(std::string_view s) {
    return valid_token(s) && s.size() <= 63 && s.front()!='-' && s.back()!='-' && s.find_first_of("_.")==s.npos;
}
// ESP32-S3 PCM is little-endian. Reserve 22 samples at the start before recording.
inline void wav_header(std::vector<int16_t>& data) {
    if (data.size()<22) return;
    char* p = reinterpret_cast<char*>(data.data());
    auto put = [&](int offset, uint32_t n, int count=4) {
        for (int i=0; i<count; ++i) p[offset+i] = static_cast<char>(n>>(8*i));
    };
    memcpy(p,"RIFF",4); put(4,data.size()*2-8); memcpy(p+8,"WAVEfmt ",8);
    put(16,16); put(20,1,2); put(22,1,2); put(24,16000); put(28,32000);
    put(32,2,2); put(34,16,2); memcpy(p+36,"data",4); put(40,data.size()*2-44);
}
struct Lines {
    std::string line;
    template<class Emit> bool feed(std::string_view input, Emit emit) {
        for (char c: input) {
            if (c=='\n') {
                if (line.starts_with("data:")) {
                    std::string_view value(line);
                    value.remove_prefix(5);
                    while (!value.empty() && value.front()==' ') value.remove_prefix(1);
                    if (!value.empty() && value!="[DONE]" && !emit(value)) return false;
                }
                line.clear();
            } else if (c!='\r') {
                if (line.size()>=196608) return false;
                line+=c;
            }
        }
        return true;
    }
};
}
