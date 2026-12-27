#undef NDEBUG
#include "../src/data.hpp"
#include <cassert>
#include <iostream>

using namespace ekran;
using std::string;
static string replace(string text,const string& a,const string& b) {
    size_t i=0;
    while ((i=text.find(a,i))!=string::npos) {
        text.replace(i,a.size(),b);
        i+=b.size();
    }
    return text;
}
int main() {
    Settings a,b;
    a.automatic=false;
    a.profiles.push_back({L"Özel “Oyun”",2560,1440,200,165,true});
    auto text=encode(a);
    assert(decode(text,b) && b.profiles.size()==3 && b.check && !b.automatic);
    assert(b.profiles.back().title==a.profiles.back().title && b.profiles.back().hz==165);
    assert(encode(b)==text);
    for (auto bad:{"201","-1","null","true","1.5","4294967296"})
        assert(!decode(replace(text,"200",bad),b) && encode(b)==text);
    assert(!decode("{",b) && encode(b)==text);
    assert(!profileError(a.profiles,2,reset).empty());
    assert(!profileError(a.profiles,2,{L" ",1280,720,110}).empty());
    a.profiles.resize(1);
    a.check=false;
    assert(decode(encode(a),b) && b.profiles.size()==1 && !b.check);
    assert(b.profiles[0].title==reset.title);

    const string good=R"({"tag_name":"v1.10.0","prerelease":false,"draft":false,"assets":[
        {"name":"EkranModu.exe","size":345000,"state":"uploaded",
        "browser_download_url":"https://github.com/Erowzy/EkranMod/releases/download/v1.10.0/EkranModu.exe",
        "digest":"sha256:0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"}]})";
    auto newer=readRelease(good);
    assert(newer && newer->version>currentVersion && newer->size==345000 && newer->digest.size()==64);
    auto equal=readRelease(replace(good,"v1.10.0","v1.2.0"));
    auto older=readRelease(replace(good,"v1.10.0","v1.1.9"));
    assert(equal && equal->version==currentVersion && !equal->size);
    assert(older && older->version<currentVersion && !older->size);
    for (auto bad:{"v0","1.10.0","v1.10.0-rc","v1.10.0/other","v1.10.0.","v1.10.00","v1.10.65536"})
        assert(!readRelease(replace(good,"v1.10.0",bad)));
    for (auto bad:{"false","uploaded","sha256:","github.com","Erowzy","EkranModu.exe","345000","abcdef"})
        assert(!readRelease(replace(good,bad,"null")));
    assert(!readRelease(replace(good,"345000","33554432")));
    assert(!readRelease(replace(good,"false","true")));
    assert(!readRelease("not JSON"));
    std::cout<<"Settings and release metadata tests passed.\n";
}
