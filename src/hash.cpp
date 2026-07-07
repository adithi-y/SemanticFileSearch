// Simple SHA256 implementation pulled down to a single-file helper.
#include "include/hash.hpp"
#include <fstream>
#include <vector>
#include <sstream>
#include <cstdint>

// Small SHA256 implementation adapted for embedding here.
// For brevity and portability we use a tiny public-domain implementation.
// Implementation source: adapted from https://github.com/amosnier/sha-2 (public domain)

typedef unsigned int uint32;
typedef unsigned long long uint64;

static const uint32 k[64] = {
  0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
  0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
  0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
  0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
  0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
  0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
  0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
  0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
};

static inline uint32 rotr(uint32 x, uint32 n){ return (x >> n) | (x << (32-n)); }

static void sha256_process_block(const uint8_t* block, uint32 H[8]){
    uint32 w[64];
    for (int i=0;i<16;i++){
        w[i] = (uint32)block[i*4]<<24 | (uint32)block[i*4+1]<<16 | (uint32)block[i*4+2]<<8 | (uint32)block[i*4+3];
    }
    for (int i=16;i<64;i++){
        uint32 s0 = rotr(w[i-15],7) ^ rotr(w[i-15],18) ^ (w[i-15]>>3);
        uint32 s1 = rotr(w[i-2],17) ^ rotr(w[i-2],19) ^ (w[i-2]>>10);
        w[i] = w[i-16] + s0 + w[i-7] + s1;
    }

    uint32 a = H[0], b=H[1], c=H[2], d=H[3], e=H[4], f=H[5], g=H[6], h=H[7];
    for (int i=0;i<64;i++){
        uint32 S1 = rotr(e,6) ^ rotr(e,11) ^ rotr(e,25);
        uint32 ch = (e & f) ^ ((~e) & g);
        uint32 temp1 = h + S1 + ch + k[i] + w[i];
        uint32 S0 = rotr(a,2) ^ rotr(a,13) ^ rotr(a,22);
        uint32 maj = (a & b) ^ (a & c) ^ (b & c);
        uint32 temp2 = S0 + maj;

        h = g; g = f; f = e; e = d + temp1; d = c; c = b; b = a; a = temp1 + temp2;
    }

    H[0]+=a; H[1]+=b; H[2]+=c; H[3]+=d; H[4]+=e; H[5]+=f; H[6]+=g; H[7]+=h;
}

std::string sha256_from_file(const std::string& path){
    std::ifstream ifs(path, std::ios::binary);
    if(!ifs) return std::string();
    std::vector<uint8_t> data{std::istreambuf_iterator<char>(ifs), std::istreambuf_iterator<char>()};

    uint64 bitlen = (uint64)data.size() * 8;
    data.push_back(0x80);
    while ((data.size() % 64) != 56) data.push_back(0x00);
    for (int i=7;i>=0;i--) data.push_back((bitlen >> (i*8)) & 0xFF);

    uint32 H[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};

    for (size_t i=0;i<data.size(); i+=64) sha256_process_block(&data[i], H);

    std::ostringstream oss;
    for (int i=0;i<8;i++){
        oss<<std::hex;
        uint32 v = H[i];
        for (int b=3;b>=0;b--){
            uint32 byte = (v >> (b*8)) & 0xFF;
            oss.width(2); oss.fill('0'); oss<<std::nouppercase<< (unsigned int)byte;
        }
    }
    return oss.str();
}
