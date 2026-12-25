// SPDX-License-Identifier: GPL-3.0-or-later
#include "display/MediaRename.h"
#include "display/MediaUploadState.h"
#include "lfs.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
using R=MediaRename::Result;

static int passed=0,failed=0;
static void check(bool b,const std::string& msg) {
    if(b)++passed;else{++failed;std::cerr<<"FAIL "<<msg<<"\n";}
}
static void require(bool b,const char* msg){if(!b)throw std::runtime_error(msg);}

// ESP8266 LittleFSImpl geometry/config, with RAM simulating NOR flash bits.
// "cut" rejects all metadata operations after N calls (before or after the
// selected whole operation). Re-mount a copy of the persistent bytes.
struct Flash {
    static constexpr uint32_t blockSize=8192,blockCount=253;
    std::vector<uint8_t> bytes=std::vector<uint8_t>(blockSize*blockCount,0xff);
    enum class CutMode { Before, After, Torn };
    int cut=-1,ops=0,progs=0,erases=0,syncs=0;
    CutMode mode=CutMode::Before;
    bool failed=false;
    static Flash& self(const lfs_config* c){return *static_cast<Flash*>(c->context);}
    static int read(const lfs_config* c,lfs_block_t b,lfs_off_t off,void* out,lfs_size_t size){
        auto& f=self(c);if(b>=blockCount||off+size>blockSize)return LFS_ERR_IO;
        memcpy(out,f.bytes.data()+b*blockSize+off,size);return 0;
    }
    bool before(){return failed||(cut>=0&&ops==cut&&mode==CutMode::Before&&(failed=true));}
    bool torn()const{return cut>=0&&ops==cut&&mode==CutMode::Torn;}
    int tornEnd(){++ops;failed=true;return LFS_ERR_IO;}
    int finish(){
        const int n=ops++;
        if(cut>=0&&n==cut&&mode==CutMode::After){failed=true;return LFS_ERR_IO;}
        return 0;
    }
    static int prog(const lfs_config* c,lfs_block_t b,lfs_off_t off,const void* in,lfs_size_t size){
        auto& f=self(c);if(f.before()||b>=blockCount||off+size>blockSize)return LFS_ERR_IO;
        const auto* src=static_cast<const uint8_t*>(in);auto* dst=f.bytes.data()+b*blockSize+off;
        ++f.progs;
        const bool torn=f.torn();
        if(torn)size/=2;
        for(unsigned i=0;i<size;++i){if((dst[i]&src[i])!=src[i])return LFS_ERR_CORRUPT;dst[i]&=src[i];}
        return torn?f.tornEnd():f.finish();
    }
    static int erase(const lfs_config* c,lfs_block_t b){
        auto& f=self(c);if(f.before()||b>=blockCount)return LFS_ERR_IO;
        ++f.erases;
        const bool torn=f.torn();
        std::fill_n(f.bytes.data()+b*blockSize,torn?blockSize/2:blockSize,0xff);
        return torn?f.tornEnd():f.finish();
    }
    static int sync(const lfs_config* c){
        auto& f=self(c);
        if(f.before())return LFS_ERR_IO;
        ++f.syncs;
        return f.torn()?f.tornEnd():f.finish();
    }
};
struct FS {
    Flash& flash;
    lfs_t fs{};
    lfs_config config{};
    alignas(8) std::array<uint8_t,64> readCache{},writeCache{},lookahead{};
    bool mounted=false;
    FS(Flash& f,bool format=false):flash(f){
        config.context=&f;config.read=Flash::read;config.prog=Flash::prog;config.erase=Flash::erase;config.sync=Flash::sync;
        config.read_size=64;config.prog_size=64;config.block_size=Flash::blockSize;config.block_count=Flash::blockCount;
        config.cache_size=64;config.lookahead_size=64;config.block_cycles=16;
        config.read_buffer=readCache.data();config.prog_buffer=writeCache.data();config.lookahead_buffer=lookahead.data();
        if(format)require(lfs_format(&fs,&config)==0,"format");
        require(lfs_mount(&fs,&config)==0,"mount");mounted=true;
    }
    ~FS(){if(mounted)lfs_unmount(&fs);}
    bool exists(const char* p){lfs_info info{};return lfs_stat(&fs,p,&info)==0;}
    bool regular(const char* p){lfs_info info{};return lfs_stat(&fs,p,&info)==0&&info.type==LFS_TYPE_REG;}
    bool rename(const char* a,const char* b){return lfs_rename(&fs,a,b)==0;}
    void mkdir(const char* p){require(lfs_mkdir(&fs,p)==0,"mkdir");}
    void put(const char* p,const std::vector<uint8_t>& bytes){
        lfs_file_t f{};require(lfs_file_open(&fs,&f,p,LFS_O_WRONLY|LFS_O_CREAT|LFS_O_TRUNC)==0,"file open write");
        require(lfs_file_write(&fs,&f,bytes.data(),bytes.size())==int(bytes.size()),"file write");
        require(lfs_file_close(&fs,&f)==0,"file close write");
    }
    std::vector<uint8_t> get(const char* p){
        lfs_file_t f{};require(lfs_file_open(&fs,&f,p,LFS_O_RDONLY)==0,"file open read");
        auto n=lfs_file_size(&fs,&f);require(n>=0,"size");
        std::vector<uint8_t> v(size_t(n),0);
        require(lfs_file_read(&fs,&f,v.data(),v.size())==n,"file read");
        require(lfs_file_close(&fs,&f)==0,"file close read");return v;
    }
};
static R move(FS& fs,const std::string& a,const std::string& b,bool active=false,bool weather=false){
    return MediaRename::run(fs,a.data(),a.size(),b.data(),b.size(),active,weather);
}
static std::vector<uint8_t> data(unsigned size,unsigned seed){
    std::vector<uint8_t> v(size);
    for(unsigned i=0;i<size;++i)v[i]=(i*157u+seed*79u+(i>>8))&255u;
    return v;
}
int main(){
    const auto one=data(20321,1),two=data(700,2),three=data(10011,3);
    Flash flash;
    {
        FS fs(flash,true);
        fs.mkdir("/gif");fs.mkdir("/gifs");
        fs.put(u8"/gif/Ёжик + 1.JPG",one);fs.put("/gif/conflict.jpg",two);
        fs.put("/gifs/legacy.jpg",three);fs.put("/gifs/hidden.jpg",two);
        fs.put("/gif/duplicate.gif",one);fs.put("/gifs/duplicate.gif",two);
        fs.mkdir("/gif/directory.jpg");
        fs.put("/keep.txt",three);
        int startOps=flash.ops;
        check(move(fs,u8"Ёжик + 1.JPG",u8"Ёжик + 1.JPG",true,true)==R::Success,"identity no-op active/assigned");
        check(move(fs,u8"Ёжик + 1.JPG","conflict.jpg")==R::DestinationExists,"canonical collision");
        check(move(fs,u8"Ёжик + 1.JPG","hidden.jpg")==R::DestinationExists,"legacy collision");
        check(move(fs,"duplicate.gif","unique.gif")==R::Ambiguous,"ambiguous duplicate source");
        check(move(fs,"directory.jpg","renamed.jpg")==R::NotFound,"directory not media");
        check(move(fs,"absent.jpg","renamed.jpg")==R::NotFound,"missing source");
        check(move(fs,u8"Ёжик + 1.JPG","renamed.gif")==R::DifferentType,"type change rejected");
        check(move(fs,u8"Ёжик + 1.JPG","../renamed.jpg")==R::InvalidName,"traversal rejected");
        check(move(fs,u8"Ёжик + 1.JPG",std::string("x.jpg\0/evil",11))==R::InvalidName,"embedded NUL rejected");
        check(move(fs,u8"Ёжик + 1.JPG","renamed.jpg",true,false)==R::Playing,"playing guarded");
        check(move(fs,u8"Ёжик + 1.JPG","renamed.jpg",false,true)==R::WeatherAssigned,"assigned guarded");
        check(flash.ops==startOps,"all guards/no-op caused no flash mutations");
        check(fs.get(u8"/gif/Ёжик + 1.JPG")==one&&fs.get("/gif/conflict.jpg")==two&&fs.get("/gifs/hidden.jpg")==two,"all colliding payloads preserved");
        check(fs.get("/gif/duplicate.gif")==one&&fs.get("/gifs/duplicate.gif")==two,"ambiguous copies preserved");
        check(move(fs,u8"Ёжик + 1.JPG",u8"Море + 7.jpeg")==R::Success,"Cyrillic plus rename");
        check(!fs.exists(u8"/gif/Ёжик + 1.JPG")&&fs.get(u8"/gif/Море + 7.jpeg")==one,"old path gone, exact new bytes");
        check(move(fs,u8"Море + 7.jpeg",u8"море + 7.jpeg")==R::Success,"case-only rename works");
        check(!fs.exists(u8"/gif/Море + 7.jpeg")&&fs.get(u8"/gif/море + 7.jpeg")==one,"case rename exact payload");
        check(move(fs,"legacy.jpg",u8"яяяяяяяяяяa.jpg")==R::Success,"legacy source maximum-byte rename");
        check(!fs.exists("/gifs/legacy.jpg")&&fs.get(u8"/gifs/яяяяяяяяяяa.jpg")==three,"legacy path retained");
        check(!fs.exists(u8"/gif/яяяяяяяяяяa.jpg")&&fs.get("/keep.txt")==three,"other directory and unrelated file unchanged");
    }
    // Test actual power-loss boundaries for a non-inline file rename. Capture
    // serialized flash state before rename then fault before/after each whole
    // prog/erase/sync callback, and midway through each operation. Not a real
    // device brownout: only these deterministic synthetic cut patterns.
    Flash base;
    {
        FS fs(base,true);fs.mkdir("/gif");fs.mkdir("/gifs");
        fs.put(u8"/gif/Фото + 1.jpg",one);fs.put("/gif/other.jpg",two);
    }
    auto sweep=[&](const Flash& source,const std::string& from,const std::string& to,
                   int operations,const std::string& scenario){
        const std::string oldPath="/gif/"+from,newPath="/gif/"+to;
        check(operations>0&&operations<200,scenario+" bounded metadata operations");
        using M=Flash::CutMode;
        for(M mode:{M::Before,M::After,M::Torn})for(int cut=0;cut<=operations+1;++cut){
            Flash f=source;f.ops=0;
            {
                FS fs(f);f.cut=cut;f.mode=mode;
                (void)move(fs,from,to);
            }
            // Remount persistent bytes from scratch with fault cleared.
            f.cut=-1;f.failed=false;f.ops=0;
            FS recovered(f);
            const bool oldExists=recovered.exists(oldPath.c_str());
            const bool newExists=recovered.exists(newPath.c_str());
            const std::string label=scenario+" fault "+std::to_string(cut)+(mode==M::Before?" before":mode==M::After?" after":" torn");
            check(oldExists!=newExists,label+" exactly one name");
            check((oldExists||newExists)&&recovered.get(oldExists?oldPath.c_str():newPath.c_str())==one,label+" payload intact");
            check(recovered.get("/gif/other.jpg")==two,label+" unrelated file intact");
        }
    };
    const std::string a=u8"Фото + 1.jpg",b=u8"Фото + 2.jpeg";
    Flash clean=base;clean.ops=0;
    {
        FS fs(clean);require(move(fs,a,b)==R::Success,"clean reference rename");
    }
    const int operations=clean.ops;
    sweep(base,a,b,operations,"fresh simple rename");

    // Force metadata log compaction by repeated non-copying renames. Capture
    // a snapshot immediately before the first rename that actually erases
    // flash, so the fault matrix covers metadata compaction too.
    Flash rolling=base,compactBase;
    std::string compactFrom,compactTo,from=a,to=b;
    int compactOperations=0;
    for(unsigned i=0;i<2048&&!compactOperations;++i){
        Flash before=rolling;
        {
            FS fs(rolling);require(move(fs,from,to)==R::Success,"stress rename");
        }
        if(rolling.erases>before.erases){
            compactBase=std::move(before);compactFrom=from;compactTo=to;
            compactOperations=rolling.ops-compactBase.ops;
        }
        std::swap(from,to);
    }
    check(compactOperations>0,"compaction erase boundary found");
    if(compactOperations)sweep(compactBase,compactFrom,compactTo,compactOperations,"metadata compaction rename");
    // Actual staged upload replacement (rename over existing destination), not
    // just the non-overwriting rename API. Faults must leave either exact old
    // or exact new file. Request-abort cleanup may safely remove .incoming.
    Flash uploadBase;
    {
        FS fs(uploadBase,true);fs.mkdir("/gif");
        fs.put("/gif/replace.jpg",one);fs.put("/gif/other.jpg",two);
        fs.put("/gif/.incoming",three);
        MediaUploadState state;state.start();state.limit=three.size();
        require(state.commitWrite(three.size(),three.size())&&state.finish(three.size()),"staged upload reference");
        check(state.readyToPublish(fs.get("/gif/.incoming").size()),"staged file exact before rename");
    }
    Flash uploadClean=uploadBase;uploadClean.ops=0;
    {
        FS fs(uploadClean);require(fs.rename("/gif/.incoming","/gif/replace.jpg"),"atomic replacement reference");
        check(fs.get("/gif/replace.jpg")==three&&!fs.exists("/gif/.incoming"),"atomic replacement bytes and consumed temp");
    }
    const int uploadOperations=uploadClean.ops;
    check(uploadOperations>0&&uploadOperations<200,"bounded replacement metadata operations");
    for(auto mode:{Flash::CutMode::Before,Flash::CutMode::After,Flash::CutMode::Torn})for(int cut=0;cut<=uploadOperations+1;++cut){
        Flash f=uploadBase;f.ops=0;
        {
            FS fs(f);f.cut=cut;f.mode=mode;
            (void)fs.rename("/gif/.incoming","/gif/replace.jpg");
        }
        f.cut=-1;f.failed=false;f.ops=0;
        FS recovered(f);
        const std::string label="staged replacement fault "+std::to_string(cut);
        const bool present=recovered.exists("/gif/replace.jpg");
        check(present,label+" destination never absent");
        if(present){
            const auto v=recovered.get("/gif/replace.jpg");
            check(v==one||v==three,label+" exact old/new payload");
            if(recovered.exists("/gif/.incoming"))
                require(lfs_remove(&recovered.fs,"/gif/.incoming")==0,"abandoned stage cleanup");
            check(recovered.get("/gif/replace.jpg")==v,label+" cleanup cannot destroy destination");
        }else{check(false,"missing destination data");check(false,"missing cleanup data");}
        check(recovered.get("/gif/other.jpg")==two,label+" neighbor intact");
    }
    std::cout<<passed<<" PASS / "<<failed<<" FAIL; real LittleFS rename program/erase/sync boundaries="
             <<operations<<" simple, "<<compactOperations<<" compaction, "<<uploadOperations<<" upload replacement\n";
    return failed?1:0;
}
