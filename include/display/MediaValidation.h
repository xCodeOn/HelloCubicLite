// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// The filename fits conservative ESP8266 FS path-length budgets.
namespace MediaValidation {
enum class Kind : uint8_t { Invalid, Gif, Jpeg };
struct ImageInfo { Kind kind = Kind::Invalid; uint16_t width = 0, height = 0; };
constexpr size_t MaxName = 25;
constexpr size_t MaxBytes = 1800000;
constexpr size_t MaxFiles = 64;
inline char lower(char c) { return c >= 'A' && c <= 'Z' ? char(c + 32) : c; }
inline bool suffix(const char* s, size_t n, const char* end) {
    const size_t k = strlen(end);
    if (n <= k) return false;
    for (size_t i = 0; i < k; ++i) if (lower(s[n-k+i]) != end[i]) return false;
    return true;
}
// Accept exactly ASCII Latin letters/digits and safe punctuation, plus UTF-8
// Russian А-Я, а-я, Ё/ё. Count bytes rather than glyphs (LittleFS path budget).
// Two-byte UTF-8 sequences are checked in their unique canonical form; controls,
// embedded NUL, separators, percent escapes and all other Unicode are rejected.
inline Kind filenameKind(const char* s, size_t n) {
    if (!s || n == 0 || n > MaxName || s[0] == '.' || s[0] == ' ') return Kind::Invalid;
    for (size_t i = 0; i < n; ++i) {
        const auto c = static_cast<uint8_t>(s[i]);
        if(c==0xD0 || c==0xD1) {
            if(i+1>=n)return Kind::Invalid;
            const auto v=static_cast<uint8_t>(s[++i]);
            const bool russian=(c==0xD0 && (v==0x81 || (v>=0x90 && v<=0xBF))) ||
                               (c==0xD1 && (v==0x91 || (v>=0x80 && v<=0x8F)));
            if(!russian)return Kind::Invalid;
            continue;
        }
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
              c == '_' || c == '-' || c == '+' || c == '.' || c == ' ' || c == '(' || c == ')'))
            return Kind::Invalid;
        if(c=='.' && i+1<n && s[i+1]=='.')return Kind::Invalid;
    }
    return suffix(s,n,".gif") ? Kind::Gif :
           (suffix(s,n,".jpg") || suffix(s,n,".jpeg")) ? Kind::Jpeg : Kind::Invalid;
}
inline Kind filenameKind(const char* s) {
    return s ? filenameKind(s,strlen(s)) : Kind::Invalid;
}
inline bool sizeOk(unsigned w, unsigned h, unsigned limit = 240) {
    return w > 0 && h > 0 && w <= limit && h <= limit;
}
// R must expose size(), position(), byte() (-1=EOF), skip(size_t), seek(size_t).
template<class R> bool read(R& r, uint8_t* d, size_t n) {
    while (n--) { int b = r.byte(); if (b < 0) return false; *d++ = uint8_t(b); }
    return true;
}
inline unsigned le(const uint8_t* v) { return unsigned(v[0]) | (unsigned(v[1]) << 8); }
inline unsigned be(const uint8_t* v) { return (unsigned(v[0]) << 8) | unsigned(v[1]); }
template<class R> bool blocks(R& r, bool& nonempty) {
    nonempty = false;
    for (;;) {
        int n = r.byte();
        if (n < 0) return false;
        if (n == 0) return true;
        nonempty = true;
        if (!r.skip(size_t(n))) return false;
    }
}
template<class R> bool parseGif(R& r, ImageInfo& info) {
    uint8_t h[13];
    if (!read(r,h,sizeof(h)) ||
        (memcmp(h,"GIF87a",6) != 0 && memcmp(h,"GIF89a",6) != 0)) return false;
    const unsigned w = le(h+6), ht = le(h+8);
    if (!sizeOk(w,ht)) return false;
    const bool global = (h[10] & 0x80) != 0;
    if (global && !r.skip(3u << ((h[10] & 7) + 1))) return false;
    unsigned frames = 0;
    for (;;) {
        int marker = r.byte();
        if (marker == 0x3B) {
            if (frames && r.position()==r.size()) {
                info = {Kind::Gif,uint16_t(w),uint16_t(ht)}; return true;
            }
            return false;
        }
        if (marker == 0x21) {
            int label = r.byte();
            if (label < 0 || label == 0x01) return false; // plain-text graphics not supported
            if (label == 0xF9) {
                uint8_t gc[6];
                if (!read(r,gc,sizeof(gc)) || gc[0]!=4 || gc[5]!=0 || ((gc[1]>>2)&7)>2)
                    return false; // disposal 3 requires a prior-frame buffer, unavailable on ESP8266
            } else {
                bool any; if (!blocks(r,any)) return false;
            }
            continue;
        }
        if (marker != 0x2C || ++frames > 4096) return false;
        uint8_t f[9]; if (!read(r,f,sizeof(f))) return false;
        const unsigned x=le(f), y=le(f+2), fw=le(f+4), fh=le(f+6);
        if (!sizeOk(fw,fh) || x+fw>w || y+fh>ht) return false;
        const bool local = (f[8] & 0x80)!=0;
        if (!global && !local) return false;
        if (local && !r.skip(3u << ((f[8]&7)+1))) return false;
        const int bits=r.byte(); if(bits<2 || bits>8) return false;
        bool any; if (!blocks(r,any) || !any) return false;
    }
}
// Strict baseline 8-bit JPEG container scan. Progressive/lossless SOF and
// malformed segment lengths/truncation fail closed before decoder invocation.
template<class R> bool parseJpeg(R& r, ImageInfo& info) {
    if (r.byte()!=0xFF || r.byte()!=0xD8) return false;
    bool sawSof=false, sawScan=false;
    unsigned w=0,h=0;
    int marker=-1;
    for (;;) {
        if(marker < 0) {
            if (r.byte()!=0xFF) return false;
            do {marker=r.byte();} while(marker==0xFF);
        }
        if(marker == 0xD9) {
            if(sawSof && sawScan && r.position()==r.size()) {
                info={Kind::Jpeg,uint16_t(w),uint16_t(h)}; return true;
            }
            return false;
        }
        if(marker<0 || marker==0 || marker==0xD8 || marker==1 || (marker>=0xD0 && marker<=0xD7)) return false;
        uint8_t len[2]; if(!read(r,len,2)) return false;
        unsigned n=be(len); if(n<2) return false; n-=2;
        if(marker == 0xC0) {
            uint8_t sof[6]; if(sawSof || n<6 || !read(r,sof,6)) return false;
            h=be(sof+1); w=be(sof+3);
            // TJpgDec supports grayscale or standard 3-component baseline.
            if(sof[0]!=8 || !sizeOk(w,h) || (sof[5]!=1 && sof[5]!=3) || n!=6u+3u*sof[5]) return false;
            if(!r.skip(n-6)) return false;
            sawSof=true;
        } else if(marker>=0xC0 && marker<=0xCF && marker!=0xC4 && marker!=0xC8 && marker!=0xCC) {
            return false;
        } else if(marker==0xDA) {
            if(!sawSof || sawScan || n<4 || !r.skip(n)) return false;
            sawScan=true;
            size_t entropy=0;
            // Seek the marker after byte-stuffed entropy data and restart markers.
            for (;;) {
                int b=r.byte(); if(b<0) return false;
                if(b!=0xFF) {++entropy; continue;}
                int m; do {m=r.byte();} while(m==0xFF);
                if(m<0) return false;
                if(m==0 || (m>=0xD0 && m<=0xD7)) {++entropy; continue;}
                marker=m; break;
            }
            if(!entropy) return false;
            continue;
        } else {
            if(!r.skip(n)) return false;
        }
        marker=-1;
    }
}
template<class R> bool parse(R& r, Kind kind, ImageInfo& info) {
    info={};
    if(kind==Kind::Invalid||!r.size()||r.size()>MaxBytes||!r.seek(0))return false;
    return kind==Kind::Gif ? parseGif(r,info) : parseJpeg(r,info);
}
} // namespace MediaValidation
