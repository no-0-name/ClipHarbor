// ClipHarbor 1.3 | Native Windows desktop application
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>
#include <shellapi.h>
#include <ole2.h>
#include "text.hpp"
#include "bootstrap.hpp"
void join(WCHAR*d,const WCHAR*a,const WCHAR*b) {
    copy(d,PATHCAP,a);
    append(d,PATHCAP,L"\\");
    append(d,PATHCAP,b);
}
bool exists(const WCHAR*p) {
    DWORD a=GetFileAttributesW(p);
    return a!=0xffffffff&&!(a&16);
}
bool isdir(const WCHAR*p) {
    DWORD a=GetFileAttributesW(p);
    return a!=0xffffffff&&(a&16);
}
constexpr DWORD rgb(int r,int g,int b) {
    return r|(g<<8)|(b<<16);
}
// Application state (owned by the Win32 UI thread).
HINSTANCE instance;
HWND win,header,sub,urlEdit,pathEdit,formatBox,go,cancel,openFolder,update,browse,status,progress,logBox;
HFONT normal,titleFont,smallFont;
HBRUSH bg,headBg,white;
int dpi=96;
bool busy=false,cancelled=false;
int stage=0,mode=0;
HANDLE process=nullptr,pipeRead=nullptr,job=nullptr,mutex=nullptr;
WCHAR fallback[PATHCAP],local[PATHCAP],cache[PATHCAP],ini[PATHCAP],yt[PATHCAP],ff[PATHCAP],probe[PATHCAP],deno[PATHCAP],ps[PATHCAP],target[PATHCAP],url[4096],cmd[CAP],temp[PATHCAP],wideLine[8192];
char line[8192],chunk[8192];
int lineN=0;
int logChars=0;
int sc(int a) {
    return (a*dpi+48)/96;
}
HWND control(const WCHAR*cls,const WCHAR*txt,DWORD style,int x,int y,int w,int h,int id=0,DWORD ex=0,HFONT font=nullptr) {
    HWND c=CreateWindowExW(ex,cls,txt,0x50000000|style,sc(x),sc(y),sc(w),sc(h),win,(HMENU)(ULONG_PTR)id,instance,nullptr);
    SendMessageW(c,0x30,(WPARAM)(font?font:normal),1);
    return c;
}
void setStatus(const WCHAR*s) {
    SetWindowTextW(status,s);
}
void log(const WCHAR*s) {
    if(logChars>65000) {
        SetWindowTextW(logBox,L"");
        logChars=0;
    }
    SendMessageW(logBox,0xB1,(WPARAM)-1,-1);
    SendMessageW(logBox,0xC2,0,(LPARAM)s);
    SendMessageW(logBox,0xC2,0,(LPARAM)L"\r\n");
    SendMessageW(logBox,0xB7,0,0);
    logChars+=len(s)+2;
}
void clearLog() {
    SetWindowTextW(logBox,L"");
    logChars=0;
}
void setBusy(bool v) {
    busy=v;
    HWND list[]= {
        urlEdit,pathEdit,formatBox,go,update,browse,openFolder
    };
    for(auto c:list)EnableWindow(c,!v);
    EnableWindow(cancel,v);
}
void bar(int n) {
    SendMessageW(progress,0x402,n,0);
}
void error(const WCHAR*s) {
    setStatus(s);
    log(s);
}
void logNumber(const WCHAR* label,DWORD n) {
    WCHAR text[128], digits[16];
    int i=0;
    do {
        digits[i++]=(WCHAR)(L'0'+n%10);
        n/=10;
    } while(n);
    copy(text,128,label);
    while(i) {
        WCHAR ch[]= {
            digits[--i],0
        };
        append(text,128,ch);
    }
    log(text);
}
// Child-process lifecycle and pipe capture.
void closeProcess() {
    if(process) {
        CloseHandle(process);
        process=nullptr;
    }
    if(pipeRead) {
        CloseHandle(pipeRead);
        pipeRead=nullptr;
    }
    if(job) {
        CloseHandle(job);
        job=nullptr;
    }
}
// Job object owns the whole child process tree, including ffmpeg; cancellation does not leave it running.
bool launch(const WCHAR*app) {
    SECURITY_ATTRIBUTES sa= {
        sizeof(sa),nullptr,1
    };
    HANDLE wr=nullptr,rd=nullptr;
    if(!CreatePipe(&rd,&wr,&sa,0))return false;
    if(!SetHandleInformation(rd,1,0)) {
        CloseHandle(rd);
        CloseHandle(wr);
        return false;
    }
    HANDLE input=CreateFileW(L"NUL",0x80000000,3,&sa,3,0x80,nullptr);
    if(input==(HANDLE)-1) {
        CloseHandle(rd);
        CloseHandle(wr);
        return false;
    }
    HANDLE j=CreateJobObjectW(nullptr,nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits= {
    };
    limits.BasicLimitInformation.LimitFlags=0x2000;
    if(!j||!SetInformationJobObject(j,(JOBOBJECTINFOCLASS)9,&limits,sizeof(limits))) {
        if(j)CloseHandle(j);
        CloseHandle(rd);
        CloseHandle(wr);
        CloseHandle(input);
        return false;
    }
    STARTUPINFOW si= {
    };
    si.cb=sizeof(si);
    si.dwFlags=0x100|1;
    si.wShowWindow=0;
    si.hStdInput=input;
    si.hStdOutput=wr;
    si.hStdError=wr;
    PROCESS_INFORMATION pi= {
    };
    BOOL ok=CreateProcessW(app,cmd,nullptr,nullptr,1,0x08000004,nullptr,cache,&si,&pi);
    const DWORD code = ok ? 0 : GetLastError();
    CloseHandle(wr);
    CloseHandle(input);
    if(!ok) {
        CloseHandle(rd);
        CloseHandle(j);
        logNumber(L"CreateProcessW: код Windows ",code);
        return false;
    }
    if(!AssignProcessToJobObject(j,pi.hProcess)||ResumeThread(pi.hThread)==0xffffffff) {
        TerminateProcess(pi.hProcess,1);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        CloseHandle(rd);
        CloseHandle(j);
        return false;
    }
    CloseHandle(pi.hThread);
    process=pi.hProcess;
    pipeRead=rd;
    job=j;
    lineN=0;
    return true;
}
// PowerShell is used only for the fixed, auditable bootstrap. No user URL or path is interpolated.
// Dependency preparation and yt-dlp arguments.
WCHAR script[CAP];
bool youtubeUrl() {
    if(!starts(url,L"https://"))return false;
    const WCHAR*p=url+8;
    const WCHAR*q=p;
    while(*q&&*q!=L'/'&&*q!=L'?'&&*q!=L'#')q++;
    const WCHAR* names[]= {
        L"youtube.com",L"youtu.be"
    };
    for(auto name:names) {
        int n=len(name);
        if(q-p>=n&&starts(q-n,name)&&((q-p==n)||q[-n-1]==L'.'))return true;
    }
    return false;
}
bool toolsReady() {
    return exists(yt)&&exists(ff)&&exists(probe)&&(!youtubeUrl()||exists(deno));
}
bool setup(bool refresh) {
    cmd[0]=0;
    copy(script,CAP,refresh?L"$refresh=$true; ":L"$refresh=$false; ");
    append(script,CAP,youtubeUrl()?L"$needDeno=$true; ":L"$needDeno=$false; ");
    if(!append(script,CAP,bootstrap)||!arg(cmd,ps)||!arg(cmd,L"-NoLogo")||!arg(cmd,L"-NoProfile")||!arg(cmd,L"-NonInteractive")||!arg(cmd,L"-Command")||!arg(cmd,script))return false;
    stage=refresh?3:1;
    setStatus(L"Подготовка компонентов — требуется интернет");
    log(L"Загрузка портативных компонентов. Это выполняется один раз.");
    return launch(ps);
}
bool startDownload() {
    cmd[0]=0;
    arg(cmd,yt);
    const WCHAR*common[]= {
        L"--ignore-config",L"--no-plugin-dirs",L"--color",L"never",L"--no-playlist",L"--playlist-items",L"1",L"--no-overwrites",L"--windows-filenames",L"--newline",L"--progress",L"--encoding",L"utf-8",L"--socket-timeout",L"30",L"--retries",L"3",L"--ffmpeg-location",cache,L"--no-js-runtimes"
    };
    for(auto a:common)arg(cmd,a);
    if(youtubeUrl()) {
        arg(cmd,L"--js-runtimes");
        copy(temp,PATHCAP,L"deno:");
        append(temp,PATHCAP,deno);
        arg(cmd,temp);
    }
    arg(cmd,L"--paths");
    arg(cmd,target);
    arg(cmd,L"--output");
    arg(cmd,L"%(title).140B [%(id)s].%(ext)s");
    if(mode<=1) {
        arg(cmd,L"-f");
        arg(cmd,mode==0?L"bv*[ext=mp4]+ba[ext=m4a]/b[ext=mp4]/bv*+ba/b":L"bv*[height<=1080][ext=mp4]+ba[ext=m4a]/b[height<=1080][ext=mp4]/bv*[height<=1080]+ba/b[height<=1080]");
        arg(cmd,L"--merge-output-format");
        arg(cmd,L"mp4");
        arg(cmd,L"--recode-video");
        arg(cmd,L"mp4");
    } else {
        arg(cmd,L"-x");
        arg(cmd,L"--audio-format");
        arg(cmd,mode==2?L"mp3":L"m4a");
        arg(cmd,L"--audio-quality");
        arg(cmd,L"0");
    }
    arg(cmd,L"--");
    arg(cmd,url);
    stage=2;
    bar(0);
    setStatus(L"Получение медиа…");
    log(L"Запущена загрузка выбранного формата.");
    return launch(yt);
}
// Timer-driven output parsing; never blocks the UI on a download.
void showLine() {
    if(!lineN)return;
    int n=MultiByteToWideChar(65001,0,line,lineN,wideLine,8191);
    if(!n)n=MultiByteToWideChar(0,0,line,lineN,wideLine,8191);
    wideLine[n>0?n:0]=0;
    lineN=0;
    if(!n)return;
    log(wideLine);
    if(starts(wideLine,L"GET "))bar(0);
    if(starts(wideLine,L"[download]")||starts(wideLine,L"[setup]")) {
        bool preparing=starts(wideLine,L"[setup]");
        const WCHAR*p=wideLine+(preparing?7:10);
        while(*p==L' ')p++;
        int value=0;
        bool digits=false;
        while(*p>=L'0'&&*p<=L'9') {
            digits=true;
            value=value*10+*p++-L'0';
            if(value>100)break;
        }
        if(digits&&value<=100&&(*p==L'%'||(!preparing&&*p==L'.'))) {
            bar(value);
            setStatus(preparing?L"Загрузка компонентов…":L"Загрузка медиа…");
        }
    } else if(starts(wideLine,L"[Merger]")||starts(wideLine,L"[ExtractAudio]")||starts(wideLine,L"[VideoConvertor]"))setStatus(L"Конвертация / объединение дорожек…");
}
void drain() {
    if(!pipeRead)return;
    for(int loops=0; loops<24; loops++) {
        DWORD avail=0,got=0;
        if(!PeekNamedPipe(pipeRead,nullptr,0,nullptr,&avail,nullptr)||!avail)return;
        if(!ReadFile(pipeRead,chunk,avail>sizeof(chunk)?sizeof(chunk):avail,&got,nullptr)||!got)return;
        for(DWORD i=0; i<got; i++) {
            char c=chunk[i];
            if(c=='\n'||c=='\r') {
                showLine();
            } else {
                if(lineN>=8190)showLine();
                line[lineN++]=c;
            }
        }
    }
}
void finishTick() {
    if(!process)return;
    drain();
    if(WaitForSingleObject(process,0)!=0)return;
    drain();
    showLine();
    DWORD code=1;
    GetExitCodeProcess(process,&code);
    int old=stage;
    closeProcess();
    logNumber(L"Код завершения процесса: ",code);
    if(cancelled) {
        setStatus(L"Остановлено. Можно повторить загрузку.");
        log(L"Операция отменена.");
        bar(0);
    } else if(code==0&&old==1&&toolsReady()) {
        if(startDownload())return;
        error(L"Не удалось запустить загрузчик.");
    } else if(code==0&&old==2) {
        bar(100);
        setStatus(L"Готово — проверьте выбранную папку");
        log(L"Загрузка завершена успешно.");
    } else if(code==0&&old==3&&toolsReady()) {
        bar(100);
        setStatus(L"Компоненты готовы к работе");
    } else {
        bar(0);
        error(old==2?L"Не удалось скачать. Подробности в журнале ниже.":L"Ошибка подготовки. Подробности и резервный вариант — в журнале.");
    }
    setBusy(false);
    stage=0;
}
// Input validation and user commands.
bool absoluteFolder() {
    if(!target[0])return false;
    DWORD n=GetFullPathNameW(target,PATHCAP,temp,nullptr);
    if(!n||n>=PATHCAP)return false;
    copy(target,PATHCAP,temp);
    return true;
}
void begin(bool refresh) {
    if(busy)return;
    if(!refresh) {
        GetWindowTextW(urlEdit,url,4096);
        trim(url);
        if(!validUrl(url)) {
            MessageBoxW(win,L"Вставьте HTTPS-ссылку на YouTube, TikTok или Instagram.",L"Проверьте ссылку",0x30);
            SetFocus(urlEdit);
            return;
        }
        GetWindowTextW(pathEdit,target,PATHCAP);
        trim(target);
        if(!absoluteFolder()||!isdir(target)) {
            MessageBoxW(win,L"Выберите существующую папку для сохранения.",L"Проверьте папку",0x30);
            return;
        }
        SetWindowTextW(pathEdit,target);
        mode=(int)SendMessageW(formatBox,0x147,0,0);
        if(mode<0||mode>3)mode=0;
        WritePrivateProfileStringW(L"Settings",L"Folder",target,ini);
        const WCHAR* m[]= {
            L"0",L"1",L"2",L"3"
        };
        WritePrivateProfileStringW(L"Settings",L"Format",m[mode],ini);
    }
    if(!toolsReady()||refresh) {
        if(MessageBoxW(win,L"Приложение загрузит недостающие портативные компоненты (yt-dlp, FFmpeg, Deno только для YouTube). Возможна загрузка до 300 МБ. Компоненты сохранятся в LocalAppData\\ClipHarbor. Продолжить?",L"Подготовка компонентов",0x24)!=6)return;
    }
    clearLog();
    bar(0);
    cancelled=false;
    setBusy(true);
    bool ok=(refresh||!toolsReady())?setup(refresh):startDownload();
    if(!ok) {
        error(L"Не удалось запустить процесс. Проверьте защиту Windows и доступ к папке.");
        setBusy(false);
        stage=0;
    }
}
void chooseFolder() {
    WCHAR display[260]= {
    };
    BROWSEINFOW bi= {
    };
    bi.hwndOwner=win;
    bi.pszDisplayName=display;
    bi.lpszTitle=L"Выберите папку для сохранения медиа";
    bi.ulFlags=0x41;
    auto p=SHBrowseForFolderW(&bi);
    if(p) {
        WCHAR selected[260]= {
        };
        if(SHGetPathFromIDListW(p,selected)) {
            SetWindowTextW(pathEdit,selected);
            WritePrivateProfileStringW(L"Settings",L"Folder",selected,ini);
        }
        CoTaskMemFree(p);
    }
}
// Native controls and window message handling.
void createUI() {
    normal=CreateFontW(-sc(15),0,0,0,400,0,0,0,1,0,0,5,0,L"Segoe UI");
    titleFont=CreateFontW(-sc(29),0,0,0,600,0,0,0,1,0,0,5,0,L"Segoe UI");
    smallFont=CreateFontW(-sc(13),0,0,0,400,0,0,0,1,0,0,5,0,L"Segoe UI");
    header=control(L"STATIC",L"   ClipHarbor   /   Media Downloader",0,0,0,704,50,0,0,titleFont);
    sub=control(L"STATIC",L"    YOUTUBE SHORTS   /   TIKTOK   /   INSTAGRAM REELS",0,0,50,704,27,0,0,smallFont);
    control(L"STATIC",L"01  Ссылка на видео",0,24,94,650,22);
    urlEdit=control(L"EDIT",L"",0x10080,24,119,656,30,101,0x200);
    SendMessageW(urlEdit,0xC5,4095,0);
    SendMessageW(urlEdit,0x1501,0,(LPARAM)L"https://www.youtube.com/shorts/…");
    control(L"STATIC",L"02  Папка сохранения",0,24,163,650,22);
    pathEdit=control(L"EDIT",L"",0x10080,24,188,532,30,102,0x200);
    SendMessageW(pathEdit,0xC5,PATHCAP-1,0);
    browse=control(L"BUTTON",L"Обзор…",0x10000,568,188,112,30,103);
    control(L"STATIC",L"03  Формат файла",0,24,232,650,22);
    formatBox=control(L"COMBOBOX",L"",0x10000|0x200|3|0x200000,24,257,656,200,104);
    const WCHAR* formats[]= {
        L"MP4  —  видео, лучшее качество",L"MP4  —  видео, до 1080p",L"MP3  —  только звук",L"M4A  —  только звук"
    };
    for(auto f:formats)SendMessageW(formatBox,0x143,0,(LPARAM)f);
    go=control(L"BUTTON",L"Скачать",0x10001,24,304,230,38,105);
    cancel=control(L"BUTTON",L"Отмена",0x10000,264,304,102,38,106);
    openFolder=control(L"BUTTON",L"Открыть папку",0x10000,376,304,142,38,107);
    update=control(L"BUTTON",L"Обновить yt-dlp",0x10000,528,304,152,38,108);
    EnableWindow(cancel,0);
    status=control(L"STATIC",toolsReady()?L"Готово к загрузке":L"Готово. При первой загрузке потребуется подготовка компонентов.",0,24,361,656,25);
    progress=control(L"msctls_progress32",L"",1,24,389,656,15);
    SendMessageW(progress,0x406,0,100);
    control(L"STATIC",L"ЖУРНАЛ  /  ход загрузки и диагностика",0,24,419,656,21,0,0,smallFont);
    logBox=control(L"EDIT",L"",0x10000|0x200000|0x1000|0x800|0x40|4,24,443,656,119,109,0x200,smallFont);
    SendMessageW(logBox,0xC5,100000,0);
    control(L"STATIC",L"Только доступные материалы, на скачивание которых у вас есть разрешение.",0,24,574,656,21,0,0,smallFont);
    fallback[0]=0;
    GetEnvironmentVariableW(L"USERPROFILE",fallback,PATHCAP);
    if(fallback[0])append(fallback,PATHCAP,L"\\Downloads");
    if(!isdir(fallback)) {
        GetEnvironmentVariableW(L"USERPROFILE",fallback,PATHCAP);
    }
    GetPrivateProfileStringW(L"Settings",L"Folder",fallback,target,PATHCAP,ini);
    if(!isdir(target))copy(target,PATHCAP,fallback);
    SetWindowTextW(pathEdit,target);
    WCHAR m[8]= {
    };
    GetPrivateProfileStringW(L"Settings",L"Format",L"0",m,8,ini);
    int k=m[0]-L'0';
    SendMessageW(formatBox,0x14E,k>=0&&k<=3?k:0,0);
    log(L"Вставьте ссылку, выберите формат и нажмите «Скачать».");
    SetTimer(win,1,100,nullptr);
    SetFocus(urlEdit);
}
LRESULT CALLBACK wndProc(HWND h,UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg) {
        case 1:win=h;
        createUI();
        return 0;
        case 0x111:switch((int)(wp&0xffff)) {
            case 103:if(!busy)chooseFolder();
            return 0;
            case 105:case 1:begin(false);
            return 0;
            case 106:if(busy&&job) {
                cancelled=true;
                TerminateJobObject(job,1);
                setStatus(L"Остановка…");
                EnableWindow(cancel,0);
            }
            return 0;
            case 107:if(!busy) {
                GetWindowTextW(pathEdit,target,PATHCAP);
                trim(target);
                if(isdir(target))ShellExecuteW(win,L"open",target,nullptr,nullptr,1);
                else MessageBoxW(win,L"Папка не найдена.",L"ClipHarbor",0x30);
            }
            return 0;
            case 108:begin(true);
            return 0;
        }
        break;
        case 0x113:finishTick();
        return 0;
        case 0x138: {
            HDC dc=(HDC)wp;
            HWND child=(HWND)lp;
            if(child==header||child==sub) {
                SetTextColor(dc,child==header?rgb(255,255,255):rgb(164,210,229));
                SetBkColor(dc,rgb(20,39,58));
                return (LRESULT)headBg;
            }
            if(child==logBox) {
                SetTextColor(dc,rgb(41,58,77));
                SetBkColor(dc,rgb(255,255,255));
                return (LRESULT)white;
            }
            SetTextColor(dc,rgb(38,54,69));
            SetBkColor(dc,rgb(243,246,250));
            return (LRESULT)bg;
        }
        case 0x133: {
            HDC dc=(HDC)wp;
            SetTextColor(dc,rgb(38,54,69));
            SetBkColor(dc,rgb(255,255,255));
            return (LRESULT)white;
        }
        case 0x10:if(busy&&MessageBoxW(h,L"Остановить текущую операцию и закрыть приложение?",L"ClipHarbor",0x24)!=6)return 0;
        if(job)TerminateJobObject(job,1);
        DestroyWindow(h);
        return 0;
        case 2:KillTimer(h,1);
        closeProcess();
        DeleteObject(normal);
        DeleteObject(titleFont);
        DeleteObject(smallFont);
        DeleteObject(bg);
        DeleteObject(headBg);
        DeleteObject(white);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h,msg,wp,lp);
}
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    instance=GetModuleHandleW(nullptr);
    mutex=CreateMutexW(nullptr,0,L"Local\\ClipHarbor.SingleInstance.v1");
    if(!mutex||GetLastError()==183) {
        MessageBoxW(nullptr,L"ClipHarbor уже запущен или не удалось создать экземпляр.",L"ClipHarbor",0x30);
        ExitProcess(1);
    }
    local[0]=0;
    DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",local,PATHCAP);
    if(!n||n>=PATHCAP-40) {
        MessageBoxW(nullptr,L"Не удалось найти LocalAppData.",L"ClipHarbor",0x10);
        ExitProcess(1);
    }
    join(cache,local,L"ClipHarbor");
    if(!CreateDirectoryW(cache,nullptr)&&!isdir(cache)) {
        MessageBoxW(nullptr,L"Не удалось создать папку компонентов.",L"ClipHarbor",0x10);
        ExitProcess(1);
    }
    join(ini,cache,L"settings.ini");
    if(!exists(ini)) {
        HANDLE f=CreateFileW(ini,0x40000000,0,nullptr,1,0x80,nullptr);
        if(f!=(HANDLE)-1) {
            const WORD bom=0xfeff;
            DWORD written=0;
            WriteFile(f,&bom,2,&written,nullptr);
            CloseHandle(f);
        }
    }
    join(yt,cache,L"yt-dlp.exe");
    join(ff,cache,L"ffmpeg.exe");
    join(probe,cache,L"ffprobe.exe");
    join(deno,cache,L"deno.exe");
    if(!GetSystemDirectoryW(ps,PATHCAP)||!append(ps,PATHCAP,L"\\WindowsPowerShell\\v1.0\\powershell.exe"))ExitProcess(1);
    SetProcessDPIAware();
    HDC dc=GetDC(nullptr);
    if(dc) {
        int v=GetDeviceCaps(dc,88);
        if(v>0)dpi=v;
        ReleaseDC(nullptr,dc);
    }
    OleInitialize(nullptr);
    INITCOMMONCONTROLSEX ic= {
        sizeof(ic),0x20
    };
    InitCommonControlsEx(&ic);
    bg=CreateSolidBrush(rgb(243,246,250));
    headBg=CreateSolidBrush(rgb(20,39,58));
    white=CreateSolidBrush(rgb(255,255,255));
    WNDCLASSEXW wc= {
    };
    wc.cbSize=sizeof(wc);
    wc.lpfnWndProc=wndProc;
    wc.hInstance=instance;
    wc.hIcon=LoadIconW(instance,(const WCHAR*)101);
    if(!wc.hIcon)wc.hIcon=LoadIconW(nullptr,(const WCHAR*)32512);
    wc.hIconSm=wc.hIcon;
    wc.hCursor=LoadCursorW(nullptr,(const WCHAR*)32512);
    wc.hbrBackground=bg;
    wc.lpszClassName=L"ClipHarborNative";
    if(!RegisterClassExW(&wc))ExitProcess(1);
    DWORD style=0x00CA0000;
    RECT r= {
        0,0,sc(704),sc(608)
    };
    AdjustWindowRectEx(&r,style,0,0);
    int width=r.right-r.left,height=r.bottom-r.top;
    int x=(GetSystemMetrics(0)-width)/2,y=(GetSystemMetrics(1)-height)/2;
    win=CreateWindowExW(0,wc.lpszClassName,L"ClipHarbor 1.3 — видео и звук",style,x>0?x:0,y>0?y:0,width,height,nullptr,nullptr,instance,nullptr);
    if(!win) {
        MessageBoxW(nullptr,L"Не удалось создать главное окно.",L"ClipHarbor",0x10);
        ExitProcess(1);
    }
    ShowWindow(win,5);
    UpdateWindow(win);
    MSG msg= {
    };
    while(GetMessageW(&msg,nullptr,0,0)>0) {
        if(!IsDialogMessageW(win,&msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    OleUninitialize();
    CloseHandle(mutex);
    ExitProcess(0);
}