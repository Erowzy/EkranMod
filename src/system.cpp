#include "system.hpp"
#include <windows.h>
#include <shlobj.h>
#include <winhttp.h>
#include <bcrypt.h>
#include <thread>

namespace ekran {
using std::string;
namespace {
wstring settingsPath() {
    wchar_t dir[MAX_PATH]{};
    if (FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,SHGFP_TYPE_CURRENT,dir))) return {};
    wstring root=wstring(dir)+L"\\EkranModu";
    if (!CreateDirectoryW(root.c_str(),nullptr) && GetLastError()!=ERROR_ALREADY_EXISTS) return {};
    return root+L"\\settings.json";
}
bool writeNew(const wstring& path,const string& data) {
    auto file=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if (file==INVALID_HANDLE_VALUE) return false;
    DWORD count=0;
    bool ok=WriteFile(file,data.data(),DWORD(data.size()),&count,nullptr) &&
        count==data.size() && FlushFileBuffers(file);
    CloseHandle(file);
    if (!ok) DeleteFileW(path.c_str());
    return ok;
}
wstring suffix() {
    return L"."+to_wstring(GetCurrentProcessId())+L"."+to_wstring(GetTickCount64());
}
struct Http {
    HINTERNET handle;
    ~Http() { if (handle) WinHttpCloseHandle(handle); }
    operator HINTERNET() const { return handle; }
};
// Follow a single HTTPS redirect to GitHub's release asset host. Never send
// credentials, application settings, monitor names or profile data.
bool get(const wstring& host,const wstring& path,unsigned limit,string& body,bool allowRedirect=false) {
    Http session{WinHttpOpen(L"EkranModu (github.com/Erowzy/EkranMod)",
        WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,nullptr,nullptr,0)};
    if (!session || !WinHttpSetTimeouts(session,5000,7000,10000,15000)) return false;
    Http connection{WinHttpConnect(session,host.c_str(),INTERNET_DEFAULT_HTTPS_PORT,0)};
    if (!connection) return false;
    Http request{WinHttpOpenRequest(connection,L"GET",path.c_str(),nullptr,nullptr,nullptr,
        WINHTTP_FLAG_SECURE|WINHTTP_FLAG_REFRESH)};
    DWORD disable=WINHTTP_DISABLE_REDIRECTS|WINHTTP_DISABLE_COOKIES|WINHTTP_DISABLE_AUTHENTICATION;
    if (!request || !WinHttpSetOption(request,WINHTTP_OPTION_DISABLE_FEATURE,&disable,sizeof(disable)) ||
        !WinHttpSendRequest(request,nullptr,0,nullptr,0,0,0) || !WinHttpReceiveResponse(request,nullptr)) return false;
    DWORD status=0,size=sizeof(status);
    if (!WinHttpQueryHeaders(request,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,
        &status,&size,nullptr)) return false;
    if (allowRedirect && (status==302 || status==307 || status==303)) {
        wchar_t url[8192]{};
        size=sizeof(url);
        if (!WinHttpQueryHeaders(request,WINHTTP_QUERY_LOCATION,nullptr,url,&size,nullptr)) return false;
        const wstring prefix=L"https://release-assets.githubusercontent.com/";
        wstring location=url;
        if (location.compare(0,prefix.size(),prefix)!=0) return false;
        return get(L"release-assets.githubusercontent.com",location.substr(prefix.size()-1),limit,body);
    }
    if (status!=200) return false;
    char buffer[16384];
    body.clear();
    for (;;) {
        DWORD n=0;
        if (!WinHttpReadData(request,buffer,sizeof(buffer),&n)) return false;
        if (!n) return !body.empty();
        if (body.size()+n>limit) return false;
        body.append(buffer,n);
    }
}
bool matchesResource(const wstring& path,Version expected) {
    DWORD unused=0;
    DWORD size=GetFileVersionInfoSizeW(path.c_str(),&unused);
    if (!size || size>maxExe) return false;
    vector<BYTE> info(size);
    VS_FIXEDFILEINFO* v=nullptr;
    UINT length=0;
    if (!GetFileVersionInfoW(path.c_str(),0,size,info.data()) ||
        !VerQueryValueW(info.data(),L"\\",reinterpret_cast<void**>(&v),&length) ||
        !v || length<sizeof(*v) || v->dwSignature!=VS_FFI_SIGNATURE || v->dwFileType!=VFT_APP) return false;
    return Version{HIWORD(v->dwFileVersionMS),LOWORD(v->dwFileVersionMS),HIWORD(v->dwFileVersionLS)}==expected
        && LOWORD(v->dwFileVersionLS)==0;
}
void runJob(Job& job,bool download) {
    string bytes;
    if (!get(L"api.github.com",L"/repos/Erowzy/EkranMod/releases/latest",1024*1024,bytes)) {
        job.error=L"GitHub’a ulaşılamadı. Bağlantını kontrol edip tekrar dene.";
        return;
    }
    auto latest=readRelease(bytes);
    if (!latest) {
        job.error=L"GitHub sürüm bilgileri doğrulanamadı. Daha sonra tekrar dene.";
        return;
    }
    job.result.release=*latest;
    if (!download || latest->version<=currentVersion) return;
    wstring path(latest->path.begin(),latest->path.end());
    if (!get(L"github.com",path,latest->size,job.result.exe,true)) {
        job.error=L"Yeni sürüm indirilemedi. Tekrar dene.";
    } else if (!validPackage(job.result)) {
        job.error=L"Dosya boyutu veya SHA-256 eşleşmedi. Güncelleme iptal edildi.";
    }
    if (!job.error.empty()) job.result.exe.clear();
}
} // namespace

bool loadSettings(Settings& settings) {
    wstring path=settingsPath();
    if (path.empty()) return false;
    auto file=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
    if (file==INVALID_HANDLE_VALUE) return GetLastError()==ERROR_FILE_NOT_FOUND;
    LARGE_INTEGER size{};
    bool ok=GetFileSizeEx(file,&size) && size.QuadPart>0 && size.QuadPart<=256*1024;
    DWORD count=0;
    string bytes(ok?size_t(size.QuadPart):0,0);
    ok=ok && ReadFile(file,bytes.data(),DWORD(bytes.size()),&count,nullptr) && count==bytes.size();
    CloseHandle(file);
    return ok && decode(bytes,settings);
}
bool saveSettings(const Settings& settings) {
    wstring path=settingsPath();
    if (path.empty()) return false;
    wstring temp=path+suffix()+L".tmp";
    try {
        auto bytes=encode(settings);
        Settings check;
        if (!decode(bytes,check) || !writeNew(temp,bytes)) return false;
    } catch (const std::exception&) { return false; }
    if (MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) return true;
    DeleteFileW(temp.c_str());
    return false;
}
std::shared_ptr<Job> startJob(bool download) {
    auto job=std::make_shared<Job>();
    try {
        std::thread([job,download] {
            try { runJob(*job,download); }
            catch (...) { job->error=L"Güncelleme denetlenemedi."; }
            job->done=true;
        }).detach();
    } catch (...) {
        job->error=L"Güncelleme başlatılamadı.";
        job->done=true;
    }
    return job;
}
bool validPackage(const Package& p) {
    if (p.release.version<=currentVersion || p.exe.size()!=p.release.size ||
        p.exe.size()<1024 || p.exe.size()>maxExe || p.exe.compare(0,2,"MZ")!=0) return false;
    BCRYPT_ALG_HANDLE algorithm=nullptr;
    BYTE hash[32]{};
    if (BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0) return false;
    auto status=BCryptHash(algorithm,nullptr,0,reinterpret_cast<PUCHAR>(const_cast<char*>(p.exe.data())),
        ULONG(p.exe.size()),hash,sizeof(hash));
    BCryptCloseAlgorithmProvider(algorithm,0);
    if (status<0) return false;
    string digest;
    const string hex="0123456789abcdef";
    for (BYTE c:hash) { digest+=hex[c>>4]; digest+=hex[c&15]; }
    return digest==p.release.digest;
}

wstring install(const Package& p,bool restart) {
    // Called only after closing the UI and resolving any pending display change.
    if (!validPackage(p)) return L"Güncelleme doğrulanamadı.";
    wchar_t path[32768]{};
    DWORD n=GetModuleFileNameW(nullptr,path,32768);
    if (!n || n>=32768) return L"Programın konumu okunamadı.";
    wstring target=path, temp=target+suffix()+L".exe", backup=target+L"."+versionText(currentVersion)+L".bak";
    if (GetFileAttributesW(backup.c_str())!=INVALID_FILE_ATTRIBUTES) backup+=suffix();
    const wstring locked=L"Güncelleme kaydedilemedi. Programı yazma iznin olan bir klasöre taşıyıp tekrar dene.";
    if (!writeNew(temp,p.exe)) return locked;
    if (!matchesResource(temp,p.release.version)) {
        DeleteFileW(temp.c_str());
        return L"İndirilen uygulamanın dosya sürümü uyuşmuyor.";
    }
    auto move=[](const wstring& from,const wstring& to) {
        return MoveFileExW(from.c_str(),to.c_str(),MOVEFILE_WRITE_THROUGH)!=FALSE;
    };
    // The running image may be renamed but cannot be overwritten on Windows.
    // Never replace an unrelated file. Retain the previous image for recovery.
    if (!move(target,backup)) {
        DeleteFileW(temp.c_str());
        return locked;
    }
    bool replaced=move(temp,target);
    if (replaced && !restart) return {};
    if (replaced) {
        STARTUPINFOW startup{};
        startup.cb=sizeof(startup);
        PROCESS_INFORMATION process{};
        if (CreateProcessW(target.c_str(),nullptr,nullptr,nullptr,FALSE,0,nullptr,nullptr,&startup,&process)) {
            CloseHandle(process.hThread);
            bool running=WaitForSingleObject(process.hProcess,1500)!=WAIT_OBJECT_0;
            CloseHandle(process.hProcess);
            if (running) return {};
        }
        if (!move(target,temp)) return L"Yeniden başlatılamadı. Önceki sürümün yedeği\n"+backup;
    }
    if (!move(backup,target)) return L"Geri yükleme başarısız. Önceki sürümün yedeği\n"+backup;
    DeleteFileW(temp.c_str());
    return L"Güncelleme tamamlanamadı. Önceki sürüm geri yüklendi.";
}
} // namespace ekran
