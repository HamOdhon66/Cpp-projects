// vencrypt.cpp — folder encryptor
// AES-256-CBC + PBKDF2-HMAC-SHA256 (200k) + HMAC-SHA256. No dependencies.
//
// Build:
//   MSVC:  cl /std:c++17 /O2 /EHsc vencrypt.cpp
//   MinGW: g++ -std=c++17 -O2 vencrypt.cpp -o vencrypt.exe -static
//   Linux: g++ -std=c++17 -O2 vencrypt.cpp -o vencrypt
//
// Use:
//   vencrypt              encrypt the folder the exe sits in
//   vencrypt -d           decrypt the folder the exe sits in
//   vencrypt -d <folder>  decrypt a specific folder
//   vencrypt -h           help
//
// Password is built in: "odhon"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#ifdef _WIN32
  #include <windows.h>
#endif

namespace fs = std::filesystem;

// ===========================================================================
// the password
// ===========================================================================
static const char* PASSWORD = "odhon";

// ===========================================================================
// SHA-256
// ===========================================================================
struct Sha256 {
    uint32_t h[8]; uint64_t total; uint8_t buf[64]; size_t buflen;
    Sha256() { reset(); }
    void reset() {
        static const uint32_t iv[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,
                                       0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
        memcpy(h, iv, sizeof h); total = 0; buflen = 0;
    }
    static uint32_t rotr(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }
    void block(const uint8_t* p) {
        static const uint32_t k[64] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
        0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
        0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
        0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
        0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
        uint32_t w[64];
        for (int i = 0; i < 16; i++)
            w[i] = (uint32_t)p[i*4]<<24 | (uint32_t)p[i*4+1]<<16 | (uint32_t)p[i*4+2]<<8 | p[i*4+3];
        for (int i = 16; i < 64; i++) {
            uint32_t s0 = rotr(w[i-15],7) ^ rotr(w[i-15],18) ^ (w[i-15] >> 3);
            uint32_t s1 = rotr(w[i-2],17) ^ rotr(w[i-2],19) ^ (w[i-2] >> 10);
            w[i] = w[i-16] + s0 + w[i-7] + s1;
        }
        uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],hh=h[7];
        for (int i = 0; i < 64; i++) {
            uint32_t S1 = rotr(e,6) ^ rotr(e,11) ^ rotr(e,25);
            uint32_t ch = (e & f) ^ (~e & g);
            uint32_t t1 = hh + S1 + ch + k[i] + w[i];
            uint32_t S0 = rotr(a,2) ^ rotr(a,13) ^ rotr(a,22);
            uint32_t mj = (a & b) ^ (a & c) ^ (b & c);
            uint32_t t2 = S0 + mj;
            hh=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
        }
        h[0]+=a; h[1]+=b; h[2]+=c; h[3]+=d; h[4]+=e; h[5]+=f; h[6]+=g; h[7]+=hh;
    }
    void update(const uint8_t* p, size_t n) {
        total += n;
        while (n) {
            size_t take = std::min(n, sizeof buf - buflen);
            memcpy(buf + buflen, p, take);
            buflen += take; p += take; n -= take;
            if (buflen == 64) { block(buf); buflen = 0; }
        }
    }
    void final(uint8_t out[32]) {
        uint64_t bits = total * 8;
        uint8_t pad = 0x80; update(&pad, 1);
        uint8_t z = 0;
        while (buflen != 56) update(&z, 1);
        uint8_t len[8];
        for (int i = 0; i < 8; i++) len[i] = (uint8_t)(bits >> (56 - i*8));
        update(len, 8);
        for (int i = 0; i < 8; i++) {
            out[i*4]   = (uint8_t)(h[i] >> 24);
            out[i*4+1] = (uint8_t)(h[i] >> 16);
            out[i*4+2] = (uint8_t)(h[i] >> 8);
            out[i*4+3] = (uint8_t)(h[i]);
        }
    }
};

// ===========================================================================
// HMAC-SHA256
// ===========================================================================
struct Hmac {
    Sha256 in, out;
    Hmac(const uint8_t* key, size_t len) {
        uint8_t k[64]; memset(k, 0, 64);
        if (len > 64) { Sha256 t; t.update(key, len); t.final(k); }
        else memcpy(k, key, len);
        uint8_t ip[64], op[64];
        for (int i = 0; i < 64; i++) { ip[i] = k[i] ^ 0x36; op[i] = k[i] ^ 0x5c; }
        in.update(ip, 64); out.update(op, 64);
    }
    void update(const uint8_t* p, size_t n) { in.update(p, n); }
    void final(uint8_t tag[32]) {
        uint8_t inner[32]; in.final(inner);
        out.update(inner, 32); out.final(tag);
    }
};

// ===========================================================================
// PBKDF2-HMAC-SHA256
// ===========================================================================
static void pbkdf2(const std::string& pw, const uint8_t* salt, size_t saltlen,
                   uint32_t iters, uint8_t* out, size_t outlen) {
    size_t done = 0; uint32_t idx = 1;
    while (done < outlen) {
        Hmac h((const uint8_t*)pw.data(), pw.size());
        h.update(salt, saltlen);
        uint8_t bi[4] = {(uint8_t)(idx>>24),(uint8_t)(idx>>16),(uint8_t)(idx>>8),(uint8_t)idx};
        h.update(bi, 4);
        uint8_t u[32], t[32];
        h.final(u); memcpy(t, u, 32);
        for (uint32_t i = 1; i < iters; i++) {
            Hmac h2((const uint8_t*)pw.data(), pw.size());
            h2.update(u, 32); h2.final(u);
            for (int j = 0; j < 32; j++) t[j] ^= u[j];
        }
        size_t take = std::min<size_t>(32, outlen - done);
        memcpy(out + done, t, take);
        done += take; idx++;
    }
}

// ===========================================================================
// AES-256
// ===========================================================================
static const uint8_t SBOX[256] = {
0x63,0x7c,0x77,0x7b,0xf2,0x6b,0x6f,0xc5,0x30,0x01,0x67,0x2b,0xfe,0xd7,0xab,0x76,
0xca,0x82,0xc9,0x7d,0xfa,0x59,0x47,0xf0,0xad,0xd4,0xa2,0xaf,0x9c,0xa4,0x72,0xc0,
0xb7,0xfd,0x93,0x26,0x36,0x3f,0xf7,0xcc,0x34,0xa5,0xe5,0xf1,0x71,0xd8,0x31,0x15,
0x04,0xc7,0x23,0xc3,0x18,0x96,0x05,0x9a,0x07,0x12,0x80,0xe2,0xeb,0x27,0xb2,0x75,
0x09,0x83,0x2c,0x1a,0x1b,0x6e,0x5a,0xa0,0x52,0x3b,0xd6,0xb3,0x29,0xe3,0x2f,0x84,
0x53,0xd1,0x00,0xed,0x20,0xfc,0xb1,0x5b,0x6a,0xcb,0xbe,0x39,0x4a,0x4c,0x58,0xcf,
0xd0,0xef,0xaa,0xfb,0x43,0x4d,0x33,0x85,0x45,0xf9,0x02,0x7f,0x50,0x3c,0x9f,0xa8,
0x51,0xa3,0x40,0x8f,0x92,0x9d,0x38,0xf5,0xbc,0xb6,0xda,0x21,0x10,0xff,0xf3,0xd2,
0xcd,0x0c,0x13,0xec,0x5f,0x97,0x44,0x17,0xc4,0xa7,0x7e,0x3d,0x64,0x5d,0x19,0x73,
0x60,0x81,0x4f,0xdc,0x22,0x2a,0x90,0x88,0x46,0xee,0xb8,0x14,0xde,0x5e,0x0b,0xdb,
0xe0,0x32,0x3a,0x0a,0x49,0x06,0x24,0x5c,0xc2,0xd3,0xac,0x62,0x91,0x95,0xe4,0x79,
0xe7,0xc8,0x37,0x6d,0x8d,0xd5,0x4e,0xa9,0x6c,0x56,0xf4,0xea,0x65,0x7a,0xae,0x08,
0xba,0x78,0x25,0x2e,0x1c,0xa6,0xb4,0xc6,0xe8,0xdd,0x74,0x1f,0x4b,0xbd,0x8b,0x8a,
0x70,0x3e,0xb5,0x66,0x48,0x03,0xf6,0x0e,0x61,0x35,0x57,0xb9,0x86,0xc1,0x1d,0x9e,
0xe1,0xf8,0x98,0x11,0x69,0xd9,0x8e,0x94,0x9b,0x1e,0x87,0xe9,0xce,0x55,0x28,0xdf,
0x8c,0xa1,0x89,0x0d,0xbf,0xe6,0x42,0x68,0x41,0x99,0x2d,0x0f,0xb0,0x54,0xbb,0x16};

static const uint8_t RSBOX[256] = {
0x52,0x09,0x6a,0xd5,0x30,0x36,0xa5,0x38,0xbf,0x40,0xa3,0x9e,0x81,0xf3,0xd7,0xfb,
0x7c,0xe3,0x39,0x82,0x9b,0x2f,0xff,0x87,0x34,0x8e,0x43,0x44,0xc4,0xde,0xe9,0xcb,
0x54,0x7b,0x94,0x32,0xa6,0xc2,0x23,0x3d,0xee,0x4c,0x95,0x0b,0x42,0xfa,0xc3,0x4e,
0x08,0x2e,0xa1,0x66,0x28,0xd9,0x24,0xb2,0x76,0x5b,0xa2,0x49,0x6d,0x8b,0xd1,0x25,
0x72,0xf8,0xf6,0x64,0x86,0x68,0x98,0x16,0xd4,0xa4,0x5c,0xcc,0x5d,0x65,0xb6,0x92,
0x6c,0x70,0x48,0x50,0xfd,0xed,0xb9,0xda,0x5e,0x15,0x46,0x57,0xa7,0x8d,0x9d,0x84,
0x90,0xd8,0xab,0x00,0x8c,0xbc,0xd3,0x0a,0xf7,0xe4,0x58,0x05,0xb8,0xb3,0x45,0x06,
0xd0,0x2c,0x1e,0x8f,0xca,0x3f,0x0f,0x02,0xc1,0xaf,0xbd,0x03,0x01,0x13,0x8a,0x6b,
0x3a,0x91,0x11,0x41,0x4f,0x67,0xdc,0xea,0x97,0xf2,0xcf,0xce,0xf0,0xb4,0xe6,0x73,
0x96,0xac,0x74,0x22,0xe7,0xad,0x35,0x85,0xe2,0xf9,0x37,0xe8,0x1c,0x75,0xdf,0x6e,
0x47,0xf1,0x1a,0x71,0x1d,0x29,0xc5,0x89,0x6f,0xb7,0x62,0x0e,0xaa,0x18,0xbe,0x1b,
0xfc,0x56,0x3e,0x4b,0xc6,0xd2,0x79,0x20,0x9a,0xdb,0xc0,0xfe,0x78,0xcd,0x5a,0xf4,
0x1f,0xdd,0xa8,0x33,0x88,0x07,0xc7,0x31,0xb1,0x12,0x10,0x59,0x27,0x80,0xec,0x5f,
0x60,0x51,0x7f,0xa9,0x19,0xb5,0x4a,0x0d,0x2d,0xe5,0x7a,0x9f,0x93,0xc9,0x9c,0xef,
0xa0,0xe0,0x3b,0x4d,0xae,0x2a,0xf5,0xb0,0xc8,0xeb,0xbb,0x3c,0x83,0x53,0x99,0x61,
0x17,0x2b,0x04,0x7e,0xba,0x77,0xd6,0x26,0xe1,0x69,0x14,0x63,0x55,0x21,0x0c,0x7d};

static inline uint8_t xtime(uint8_t x) { return (uint8_t)((x << 1) ^ ((x >> 7) * 0x1b)); }
static inline uint8_t gmul(uint8_t a, uint8_t b) {
    uint8_t p = 0;
    for (int i = 0; i < 8; i++) {
        if (b & 1) p ^= a;
        uint8_t hi = a & 0x80;
        a <<= 1; if (hi) a ^= 0x1b;
        b >>= 1;
    }
    return p;
}

struct Aes256 {
    uint8_t rk[240];
    void expand(const uint8_t key[32]) {
        memcpy(rk, key, 32);
        int bytes = 32; uint8_t rcon = 1;
        while (bytes < 240) {
            uint8_t t[4]; memcpy(t, rk + bytes - 4, 4);
            if (bytes % 32 == 0) {
                uint8_t s = t[0]; t[0]=t[1]; t[1]=t[2]; t[2]=t[3]; t[3]=s;
                for (int i=0;i<4;i++) t[i] = SBOX[t[i]];
                t[0] ^= rcon; rcon = xtime(rcon);
            } else if (bytes % 32 == 16) {
                for (int i=0;i<4;i++) t[i] = SBOX[t[i]];
            }
            for (int i = 0; i < 4; i++) { rk[bytes] = rk[bytes-32] ^ t[i]; bytes++; }
        }
    }
    void ark(uint8_t* s, int r) const { for (int i=0;i<16;i++) s[i] ^= rk[r*16+i]; }
    static void sub(uint8_t* s)  { for (int i=0;i<16;i++) s[i] = SBOX[s[i]]; }
    static void isub(uint8_t* s) { for (int i=0;i<16;i++) s[i] = RSBOX[s[i]]; }
    static void sr(uint8_t* s) {
        uint8_t t;
        t=s[1]; s[1]=s[5]; s[5]=s[9]; s[9]=s[13]; s[13]=t;
        t=s[2]; s[2]=s[10]; s[10]=t; t=s[6]; s[6]=s[14]; s[14]=t;
        t=s[15]; s[15]=s[11]; s[11]=s[7]; s[7]=s[3]; s[3]=t;
    }
    static void isr(uint8_t* s) {
        uint8_t t;
        t=s[13]; s[13]=s[9]; s[9]=s[5]; s[5]=s[1]; s[1]=t;
        t=s[2]; s[2]=s[10]; s[10]=t; t=s[6]; s[6]=s[14]; s[14]=t;
        t=s[3]; s[3]=s[7]; s[7]=s[11]; s[11]=s[15]; s[15]=t;
    }
    static void mc(uint8_t* s) {
        for (int c = 0; c < 4; c++) {
            uint8_t* p = s + c*4;
            uint8_t a0=p[0],a1=p[1],a2=p[2],a3=p[3];
            p[0] = xtime(a0) ^ (xtime(a1)^a1) ^ a2 ^ a3;
            p[1] = a0 ^ xtime(a1) ^ (xtime(a2)^a2) ^ a3;
            p[2] = a0 ^ a1 ^ xtime(a2) ^ (xtime(a3)^a3);
            p[3] = (xtime(a0)^a0) ^ a1 ^ a2 ^ xtime(a3);
        }
    }
    static void imc(uint8_t* s) {
        for (int c = 0; c < 4; c++) {
            uint8_t* p = s + c*4;
            uint8_t a0=p[0],a1=p[1],a2=p[2],a3=p[3];
            p[0] = gmul(a0,14)^gmul(a1,11)^gmul(a2,13)^gmul(a3,9);
            p[1] = gmul(a0,9)^gmul(a1,14)^gmul(a2,11)^gmul(a3,13);
            p[2] = gmul(a0,13)^gmul(a1,9)^gmul(a2,14)^gmul(a3,11);
            p[3] = gmul(a0,11)^gmul(a1,13)^gmul(a2,9)^gmul(a3,14);
        }
    }
    void encrypt(uint8_t* s) const {
        ark(s,0);
        for (int r=1;r<14;r++){ sub(s); sr(s); mc(s); ark(s,r); }
        sub(s); sr(s); ark(s,14);
    }
    void decrypt(uint8_t* s) const {
        ark(s,14);
        for (int r=13;r>=1;r--){ isr(s); isub(s); ark(s,r); imc(s); }
        isr(s); isub(s); ark(s,0);
    }
};

struct CbcEnc {
    const Aes256& a; uint8_t iv[16];
    CbcEnc(const Aes256& c, const uint8_t* v) : a(c) { memcpy(iv, v, 16); }
    void run(uint8_t* d, size_t n) {
        for (size_t i = 0; i < n; i += 16) {
            for (int j=0;j<16;j++) d[i+j] ^= iv[j];
            a.encrypt(d + i);
            memcpy(iv, d + i, 16);
        }
    }
};
struct CbcDec {
    const Aes256& a; uint8_t iv[16];
    CbcDec(const Aes256& c, const uint8_t* v) : a(c) { memcpy(iv, v, 16); }
    void run(uint8_t* d, size_t n) {
        for (size_t i = 0; i < n; i += 16) {
            uint8_t ct[16]; memcpy(ct, d + i, 16);
            a.decrypt(d + i);
            for (int j=0;j<16;j++) d[i+j] ^= iv[j];
            memcpy(iv, ct, 16);
        }
    }
};

// ===========================================================================
// constants
// ===========================================================================
static const char* MAGIC = "VENCRYPT";
static const uint8_t VERSION = 1;
static const size_t HDR = 8 + 1 + 16 + 16;
static const size_t TAG = 32;
static const size_t CHUNK = 65536;
static const uint32_t ITERS = 200000;

// ===========================================================================
// self-test: FIPS-197 AES-256 vector + SHA-256("abc")
// ===========================================================================
static bool selfTest() {
    uint8_t key[32], pt[16];
    for (int i = 0; i < 32; i++) key[i] = (uint8_t)i;
    for (int i = 0; i < 16; i++) pt[i] = (uint8_t)(i * 0x11);
    static const uint8_t want[16] = {0x8e,0xa2,0xb7,0xca,0x51,0x67,0x45,0xbf,
                                     0xea,0xfc,0x49,0x90,0x4b,0x49,0x60,0x89};
    Aes256 a; a.expand(key); a.encrypt(pt);
    if (memcmp(pt, want, 16) != 0) return false;
    a.decrypt(pt);
    for (int i = 0; i < 16; i++) if (pt[i] != (uint8_t)(i * 0x11)) return false;

    static const uint8_t shawant[32] = {
        0xba,0x78,0x16,0xbf,0x8f,0x01,0xcf,0xea,0x41,0x41,0x40,0xde,0x5d,0xae,0x22,0x23,
        0xb0,0x03,0x61,0xa3,0x96,0x17,0x7a,0x9c,0xb4,0x10,0xff,0x61,0xf2,0x00,0x15,0xad};
    Sha256 s; const char* abc = "abc";
    s.update((const uint8_t*)abc, 3);
    uint8_t got[32]; s.final(got);
    if (memcmp(got, shawant, 32) != 0) return false;
    return true;
}

// ===========================================================================
// helpers
// ===========================================================================
static void rnd(uint8_t* p, size_t n) {
    static std::mt19937_64 g = [] {
        std::random_device rd;
        std::seed_seq s{rd(),rd(),rd(),rd(),rd(),rd(),rd(),rd()};
        return std::mt19937_64(s);
    }();
    for (size_t i = 0; i < n; i += 8) {
        uint64_t v = g();
        for (size_t j = 0; j < 8 && i + j < n; j++) p[i+j] = (uint8_t)(v >> (8*j));
    }
}

// directory the exe lives in
static fs::path exeDir() {
#ifdef _WIN32
    wchar_t buf[32768];
    DWORD n = GetModuleFileNameW(nullptr, buf, 32768);
    if (n > 0) return fs::path(std::wstring(buf, n)).parent_path();
#else
    std::error_code ec;
    auto p = fs::read_symlink("/proc/self/exe", ec);
    if (!ec) return p.parent_path();
#endif
    return fs::current_path();
}

static bool sameFile(const fs::path& a, const fs::path& b) {
    std::error_code ec;
    auto ca = fs::canonical(a, ec); if (ec) return false;
    auto cb = fs::canonical(b, ec); if (ec) return false;
    return ca == cb;
}

// ===========================================================================
// encrypt one file
// ===========================================================================
static bool encryptFile(const fs::path& src, const fs::path& self, const std::string& pw) {
    if (sameFile(src, self)) return false;

    fs::path dst = src; dst += ".venc";
    fs::path tmp = dst; tmp += ".tmp";

    std::ifstream in(src, std::ios::binary);
    if (!in) { std::cerr << "  ! cannot read " << src.string() << "\n"; return false; }
    std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
    if (!out) { std::cerr << "  ! cannot write " << tmp.string() << "\n"; return false; }

    uint8_t salt[16], iv[16];
    rnd(salt, 16); rnd(iv, 16);

    uint8_t key[32];
    pbkdf2(pw, salt, 16, ITERS, key, 32);

    uint8_t hdr[HDR];
    memcpy(hdr, MAGIC, 8); hdr[8] = VERSION;
    memcpy(hdr + 9, salt, 16);
    memcpy(hdr + 25, iv, 16);
    out.write((char*)hdr, HDR);

    Hmac mac(key, 32);
    mac.update(hdr, HDR);

    Aes256 aes; aes.expand(key);
    CbcEnc cbc(aes, iv);

    std::vector<uint8_t> buf(CHUNK + 16);
    bool ok = true;
    for (;;) {
        in.read((char*)buf.data(), CHUNK);
        size_t got = (size_t)in.gcount();
        if (got == CHUNK) {
            cbc.run(buf.data(), got);
            out.write((char*)buf.data(), got);
            mac.update(buf.data(), got);
            continue;
        }
        uint8_t pad = (uint8_t)(16 - (got % 16));
        memset(buf.data() + got, pad, pad);
        size_t total = got + pad;
        cbc.run(buf.data(), total);
        out.write((char*)buf.data(), total);
        mac.update(buf.data(), total);
        break;
    }

    uint8_t tag[32]; mac.final(tag);
    out.write((char*)tag, 32);
    out.flush();
    if (!out) ok = false;
    out.close(); in.close();

    if (!ok) { std::error_code ec; fs::remove(tmp, ec); return false; }

    std::error_code ec;
    fs::remove(dst, ec);
    fs::rename(tmp, dst, ec);
    if (ec) { std::cerr << "  ! rename failed for " << src.string() << "\n"; fs::remove(tmp, ec); return false; }
    fs::remove(src, ec);
    return true;
}

// ===========================================================================
// decrypt one file
// ===========================================================================
static bool decryptFile(const fs::path& src, const std::string& pw) {
    std::error_code ec;
    auto size = fs::file_size(src, ec);
    if (ec) return false;

    std::ifstream in(src, std::ios::binary);
    if (!in) return false;

    uint8_t hdr[HDR];
    in.read((char*)hdr, HDR);
    if (in.gcount() != (std::streamsize)HDR) return false;
    if (memcmp(hdr, MAGIC, 8) != 0 || hdr[8] != VERSION) return false;
    if (size < HDR + TAG + 16) return false;

    size_t clen = (size_t)(size - HDR - TAG);
    if (clen % 16 != 0) return false;

    uint8_t stored[32];
    in.seekg((std::streamoff)(size - TAG));
    in.read((char*)stored, 32);
    if (in.gcount() != 32) return false;

    uint8_t key[32];
    pbkdf2(pw, hdr + 9, 16, ITERS, key, 32);

    {   // verify HMAC before touching anything
        Hmac mac(key, 32);
        mac.update(hdr, HDR);
        std::vector<uint8_t> b(CHUNK);
        in.seekg((std::streamoff)HDR);
        size_t rem = clen;
        while (rem) {
            size_t want = std::min(CHUNK, rem);
            in.read((char*)b.data(), want);
            if ((size_t)in.gcount() != want) return false;
            mac.update(b.data(), want);
            rem -= want;
        }
        uint8_t tag[32]; mac.final(tag);
        uint8_t diff = 0;
        for (int i = 0; i < 32; i++) diff |= tag[i] ^ stored[i];
        if (diff != 0) return false;
    }

    fs::path dst = src; dst.replace_extension();
    fs::path tmp = dst; tmp += ".tmp";
    std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
    if (!out) return false;

    Aes256 aes; aes.expand(key);
    CbcDec cbc(aes, hdr + 25);

    std::vector<uint8_t> b(CHUNK);
    in.seekg((std::streamoff)HDR);
    size_t rem = clen;
    bool ok = true;

    while (rem) {
        size_t want = std::min(CHUNK, rem);
        in.read((char*)b.data(), want);
        if ((size_t)in.gcount() != want) { ok = false; break; }
        rem -= want;
        cbc.run(b.data(), want);
        if (rem == 0) {
            uint8_t pad = b[want - 1];
            if (pad < 1 || pad > 16 || pad > want) { ok = false; break; }
            for (int i = 0; i < pad; i++)
                if (b[want - 1 - i] != pad) { ok = false; break; }
            if (!ok) break;
            out.write((char*)b.data(), want - pad);
        } else {
            out.write((char*)b.data(), want);
        }
    }

    out.flush();
    if (!out) ok = false;
    out.close(); in.close();

    if (!ok) { fs::remove(tmp, ec); return false; }

    fs::remove(dst, ec);
    fs::rename(tmp, dst, ec);
    if (ec) { fs::remove(tmp, ec); return false; }
    fs::remove(src, ec);
    return true;
}

// ===========================================================================
int main(int argc, char** argv) {
    bool decrypt = false;
    std::string target;
    bool interactive = (argc == 1);

    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "-h" || a == "--help") {
            std::cout <<
                "vencrypt - AES-256 folder encryptor (password: odhon)\n\n"
                "  vencrypt                 encrypt the folder this exe is in\n"
                "  vencrypt -d              decrypt the folder this exe is in\n"
                "  vencrypt -d <folder>     decrypt a specific folder\n";
            return 0;
        } else if (a == "-d" || a == "--decrypt") {
            decrypt = true;
        } else {
            target = a;
        }
    }

    if (!selfTest()) {
        std::cerr << "Crypto self-test FAILED. Do not trust this build.\n";
        return 3;
    }

    std::error_code ec;
    fs::path dir = target.empty() ? exeDir() : fs::path(target);
    if (!fs::is_directory(dir, ec)) {
        std::cerr << "Not a folder: " << dir.string() << "\n";
        if (interactive) { std::cout << "\nPress Enter to close..."; std::cin.get(); }
        return 1;
    }

    std::vector<fs::path> files;
    for (auto it = fs::recursive_directory_iterator(dir,
             fs::directory_options::skip_permission_denied, ec);
         it != fs::recursive_directory_iterator(); it.increment(ec)) {
        if (ec) { ec.clear(); continue; }
        if (!it->is_regular_file(ec)) continue;
        auto p = it->path();
        bool isEnc = p.extension() == ".venc";
        if (decrypt ? isEnc : !isEnc) files.push_back(p);
    }

    std::cout << (decrypt ? "Decrypting " : "Encrypting ") << files.size()
              << " file(s) in " << fs::absolute(dir).string() << "\n\n";

    if (files.empty()) {
        std::cout << (decrypt ? "Nothing to decrypt.\n" : "Nothing to encrypt.\n");
        if (interactive) { std::cout << "\nPress Enter to close..."; std::cin.get(); }
        return 0;
    }

    // the password is baked in, no typing
    std::string pw = PASSWORD;

    fs::path self = exeDir() / fs::path(argv[0]).filename();

    size_t good = 0, bad = 0;
    for (auto& f : files) {
        if (sameFile(f, self)) continue;
        bool ok = decrypt ? decryptFile(f, pw) : encryptFile(f, self, pw);
        if (ok) { std::cout << "  ok  " << f.filename().string() << "\n"; good++; }
        else    { std::cerr << "  !   " << f.filename().string() << "\n"; bad++; }
    }

    std::cout << "\nDone. " << good << " ok, " << bad << " failed.\n";
    if (interactive) { std::cout << "\nPress Enter to close..."; std::cin.get(); }
    return bad == 0 ? 0 : 2;
}