#include "recovery/FileCarver.h"
#include "recovery/FileValidator.h"
#include "recovery/ConfidenceScorer.h"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <unistd.h>
using namespace core::recovery;
namespace {
void check(bool ok, const char* label) {
    if (!ok) throw std::runtime_error(label);
    std::cout << "PASS " << label << '\n';
}
struct Temp {
    std::filesystem::path dir;
    Temp() { char pattern[]="/tmp/resecure-carve-XXXXXX"; auto p=mkdtemp(pattern); if(!p) throw std::runtime_error("mkdtemp"); dir=p; }
    ~Temp() { std::error_code ec; std::filesystem::remove_all(dir,ec); }
    std::string write(const std::string& bytes) {
        auto p=dir/"fixture.img"; std::ofstream f(p,std::ios::binary|std::ios::trunc);
        f.write(bytes.data(), static_cast<std::streamsize>(bytes.size())); f.close();
        if(!f) throw std::runtime_error("fixture write");
        return p.string();
    }
};
void put(std::string& s,size_t offset,uint32_t n,size_t count) { for(size_t i=0;i<count;++i) s[offset+i]=static_cast<char>((n>>(8*i))&255); }
std::string zip() {
    std::string local(31,'\0'), central(47,'\0'), eocd(22,'\0');
    local.replace(0,4,"PK\x03\x04"); put(local,26,1,2); local[30]='a';
    central.replace(0,4,"PK\x01\x02"); put(central,28,1,2); central[46]='a';
    eocd.replace(0,4,"PK\x05\x06"); put(eocd,8,1,2); put(eocd,10,1,2); put(eocd,12,47,4); put(eocd,16,31,4); put(eocd,20,3,2);
    return local+central+eocd+"abc";
}
}
int main() { try {
    Temp temp; FileCarver carver; FileValidator validator; ConfidenceScorer scorer;
    constexpr size_t block=4*1024*1024;
    const std::string jpeg="\xFF\xD8\xFF" "test" "\xFF\xD9";
    const std::string pdf="%PDF-1.7\n%%EOF";
    for(const auto& f : {jpeg,pdf,zip()}) {
        auto p=temp.write(std::string(block-1,'x')+f);
        auto hits=carver.scan(p);
        check(hits.size()==1 && hits[0].offsetStart==block-1, "split header found exactly once");
        validator.validate(hits[0],p);
        check(hits[0].offsetEnd==block-1+f.size(), "candidate end bounded and comment retained");
        check(hits[0].validationState==ValidationState::PARTIAL,"heuristic validation not overstated");
        scorer.score(hits[0],p);
        check(hits[0].confidence==ConfidenceLevel::LOW,"partial candidate remains low confidence");
    }
    for(const auto& f : {jpeg,pdf}) {
        size_t head=f==jpeg?3:5, foot=f==jpeg?2:5;
        auto p=temp.write(f.substr(0,head)+std::string(block-1,'x')+f.substr(f.size()-foot));
        auto hits=carver.scan(p);
        check(hits.size()==1 && hits[0].offsetEnd==head+block-1+foot,"split footer detected");
    }
    auto p=temp.write(std::string("PK\x03\x04")+std::string(block-1,'x')+"PK\x05\x06"+std::string(18,'\0'));
    auto splitZip=carver.scan(p);
    check(splitZip.size()==1 && splitZip[0].offsetEnd==4+block-1+22,"split ZIP EOCD detected");
    p=temp.write("PK\x03\x04" "text" "PK\x05\x06");
    check(carver.scan(p).empty(),"truncated EOCD not emitted");
    auto z=zip(); z.resize(z.size()-1); p=temp.write(z); auto hits=carver.scan(p);
    check(hits.size()==1,"truncated comment fixture carved"); validator.validate(hits[0],p);
    check(hits[0].validationState==ValidationState::CORRUPT,"truncated ZIP comment rejected");
    z=zip(); z[31]='X'; p=temp.write(z); hits=carver.scan(p); validator.validate(hits.at(0),p);
    check(hits[0].validationState==ValidationState::CORRUPT,"invalid central directory rejected");
    z=zip(); put(z,78+16,0x80000000u,4); p=temp.write(z); hits=carver.scan(p); validator.validate(hits.at(0),p);
    check(hits[0].validationState==ValidationState::CORRUPT,"high-bit ZIP offset rejected");
    p=temp.write(pdf); hits=carver.scan(p); auto c=hits.at(0); c.offsetEnd+=1; validator.validate(c,p);
    check(c.validationState==ValidationState::CORRUPT,"out-of-range candidate rejected");
    c=hits.at(0); c.sourceImagePath="different"; validator.validate(c,p);
    check(c.validationState==ValidationState::CORRUPT,"source mismatch rejected");
    c=hits.at(0); scorer.score(c,p);
    check(c.confidence==ConfidenceLevel::UNVERIFIED,"unverified candidate cannot gain confidence");
    check(carver.scan(temp.dir.string()).empty(),"nonregular input refused");
    p=temp.write("nothing"); check(carver.scan(p).empty(),"no markers yields no candidates");
    p=temp.write("abcdef"); RawImageReader raw(p); char data[8]{};
    check(raw && raw.size()==6,"raw reader records regular file size");
    check(raw.read(4,data,sizeof data)==2 && std::string(data,2)=="ef","raw reader bounds reads at EOF");
    check(raw.read(0,data,3)==3 && std::string(data,3)=="abc","raw reader uses independent positional reads");
    check(raw.read(6,data,1)==0 && raw.read(7,data,1)==-1,"raw reader distinguishes EOF and invalid offset");
    auto link=temp.dir/"link.img"; std::filesystem::create_symlink(p,link);
    check(!RawImageReader(link.string()) && carver.scan(link.string()).empty(),"raw reader refuses symlink input");
    auto fifo=temp.dir/"pipe";
    check(::mkfifo(fifo.c_str(),0600)==0 && !RawImageReader(fifo.string()),"raw reader refuses FIFO without blocking");

    return 0;
} catch(const std::exception& e) { std::cerr<<"FAIL "<<e.what()<<'\n'; return 1; } }
