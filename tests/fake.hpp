#pragma once
#include "../src/profiles.hpp"
namespace ekran::tests {
struct Fake : Backend {
    vector<Screen> list{
        {L"a",L"Ekran 1  ·  AOC 24G2",true,{1920,1080,144},{100,0,200,1,{}}},
        {L"b",L"Ekran 2  ·  Dell S2421",false,{1920,1080,75},{100,0,200,1,{}}}
    };
    wstring noMode, failMode, failTest, failColor, ignoreColor, loseDevice;
    int writes=0, checks=0;
    bool failedOnce=false, reverseOrder=false;
    vector<Screen> scan() override {
        if (reverseOrder) std::reverse(list.begin(),list.end());
        return list;
    }
    vector<Mode> modes(const wstring& key) override {
        if (key==noMode) return {};
        return {{1440,1080,60},{1440,1080,75},{1440,1080,144},
                {1920,1080,75},{1920,1080,144},{1920,1080,60}};
    }
    wstring setMode(const wstring& key, Mode target, bool test) override {
        if (test) {
            ++checks;
            return key==failTest?L"Test başarısız.":L"";
        }
        ++writes;
        for (auto& s:list) if (s.key==key) {
            if (key==failMode && !failedOnce) {
                failedOnce=true;
                return L"Çözünürlük hatası.";
            }
            s.mode=target;
            s.color.value=100;
            if (key==loseDevice) s.key=L"new";
            return {};
        }
        return L"Monitör yok.";
    }
    wstring setColor(const wstring& key,int value) override {
        ++writes;
        for (auto& s:list) if (s.key==key) {
            if (key==failColor && !failedOnce) {
                failedOnce=true;
                return L"AMD hatası.";
            }
            if (key!=ignoreColor) s.color.value=value;
            return {};
        }
        return L"Monitör yok.";
    }
    void settle() override {}
};
}
