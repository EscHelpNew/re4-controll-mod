#pragma once
#include "reticle.hpp"
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace re5::fps_fx {
using Address=std::uintptr_t;
struct View {
    Address actor=0, weapon=0, command=0, stage=0;
    std::uint64_t frame=0, generation=0, presentation_epoch=0;
    std::uint32_t view=0, serial=0, room=0;
    std::int32_t stage_index=-1;
    Matrix world_d{}, inverse_d{};
};
inline bool same(const View& a,const View& b){
    return a.actor==b.actor && a.weapon==b.weapon && a.command==b.command && a.stage==b.stage
        && a.frame==b.frame && a.generation==b.generation && a.presentation_epoch==b.presentation_epoch
        && a.view==b.view && a.serial==b.serial && a.room==b.room && a.stage_index==b.stage_index
        && !std::memcmp(&a.world_d,&b.world_d,sizeof(Matrix)) && !std::memcmp(&a.inverse_d,&b.inverse_d,sizeof(Matrix));
}
inline bool rigid(const Matrix& d,const Matrix& inv){
    for(const Matrix* matrix:{&d,&inv}){
        for(const auto& row:matrix->m) for(float v:row) if(!std::isfinite(v))return false;
        for(unsigned i=0;i<4;++i)if(matrix->m[i][3]!=(i==3?1.f:0.f))return false;
        for(unsigned i=0;i<3;++i) for(unsigned j=0;j<3;++j){
            double dot=0;
            for(unsigned k=0;k<3;++k)dot+=double(matrix->m[i][k])*matrix->m[j][k];
            if(std::abs(dot-(i==j))>.002)return false;
        }
    }
    const auto& m=d.m;
    const double det=m[0][0]*(m[1][1]*m[2][2]-m[1][2]*m[2][1])
                    -m[0][1]*(m[1][0]*m[2][2]-m[1][2]*m[2][0])
                    +m[0][2]*(m[1][0]*m[2][1]-m[1][1]*m[2][0]);
    if(det<=0)return false;
    for(unsigned i=0;i<4;++i) for(unsigned j=0;j<4;++j){
        double v=0;
        for(unsigned k=0;k<4;++k)v+=double(m[i][k])*inv.m[k][j];
        if(std::abs(v-(i==j))>(i==3?.05:.002))return false;
    }
    return true;
}
inline bool displace(void* position,const Matrix& d){
    float src[3],dst[3];std::memcpy(src,position,sizeof(src));
    for(unsigned k=0;k<3;++k){
        dst[k]=float(double(src[0])*d.m[0][k]+double(src[1])*d.m[1][k]+double(src[2])*d.m[2][k]+d.m[3][k]);
        if(!std::isfinite(dst[k]))return false;
    }
    std::memcpy(position,dst,sizeof(dst));return true;
}

using Digest=std::array<std::uint8_t,32>;
// RE5's exlaunch module has no linked crypto library. Both authenticated resource bodies
// are a multiple of four bytes; standard SHA-256 padding also handles arbitrary byte input.
inline std::uint32_t ror(std::uint32_t v,unsigned n){return (v>>n)|(v<<(32-n));}
inline void compress(std::uint32_t (&s)[8],const std::uint8_t* block){
    constexpr std::uint32_t k[]={
      0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
      0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
      0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
      0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
      0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
      0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
      0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
      0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
    std::uint32_t w[64];
    for(unsigned i=0;i<16;++i){
        const auto* p=block+i*4;
        w[i]=std::uint32_t(p[0])<<24|std::uint32_t(p[1])<<16|std::uint32_t(p[2])<<8|p[3];
    }
    for(unsigned i=16;i<64;++i){
        const auto a=w[i-15],b=w[i-2];
        w[i]=w[i-16]+(ror(a,7)^ror(a,18)^(a>>3))+w[i-7]+(ror(b,17)^ror(b,19)^(b>>10));
    }
    auto a=s[0],b=s[1],c=s[2],d=s[3],e=s[4],f=s[5],g=s[6],h=s[7];
    for(unsigned i=0;i<64;++i){
        const auto t=h+(ror(e,6)^ror(e,11)^ror(e,25))+((e&f)^(~e&g))+k[i]+w[i];
        const auto u=(ror(a,2)^ror(a,13)^ror(a,22))+((a&b)^(a&c)^(b&c));
        h=g;g=f;f=e;e=d+t;d=c;c=b;b=a;a=t+u;
    }
    s[0]+=a;s[1]+=b;s[2]+=c;s[3]+=d;s[4]+=e;s[5]+=f;s[6]+=g;s[7]+=h;
}
class Sha256 {
    std::uint32_t state[8]={0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    std::uint8_t block[64]{};
    std::uint64_t total=0;
public:
    void update(const std::uint8_t* bytes,std::size_t size){
        if(!size)return;
        auto pending=std::size_t(total%64);
        total+=size;
        if(pending){
            const auto left=64-pending,take=size<left?size:left;
            std::memcpy(block+pending,bytes,take);pending+=take;bytes+=take;size-=take;
            if(pending<64)return;
            compress(state,block);
        }
        while(size>=64){compress(state,bytes);bytes+=64;size-=64;}
        if(size)std::memcpy(block,bytes,size);
    }
    Digest finish(){
        const auto bits=total*8;
        const auto remaining=std::size_t(total%64);
        std::uint8_t tail[128]{};
        std::memcpy(tail,block,remaining);tail[remaining]=0x80;
        const unsigned end=remaining<56?64:128;
        for(unsigned i=0;i<8;++i)tail[end-i-1]=std::uint8_t(bits>>(8*i));
        compress(state,tail);if(end==128)compress(state,tail+64);
        Digest out{};
        for(unsigned i=0;i<32;++i)out[i]=std::uint8_t(state[i/4]>>(24-8*(i%4)));
        return out;
    }
};
inline Digest sha256(const std::uint8_t* bytes,std::size_t size){
    Sha256 hash;
    hash.update(bytes,size);
    return hash.finish();
}

using Cell=std::array<std::uint16_t,4>;
inline bool flash_cell(unsigned row,const Cell& uv){
    if(uv[1]!=768 || uv[2]!=128)return false;
    if(row==2)return uv[3]==128 && (uv[0]==0 || uv[0]==128);
    return row==3 && uv[3]==256 && (uv[0]==384 || uv[0]==512);
}
}
