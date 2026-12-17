#pragma once
// Platform-independent input validation and Windows argument quoting.
constexpr int CAP=32768, PATHCAP=2048;
inline int len(const wchar_t*s) {
    int n=0;
    while(s[n])n++;
    return n;
}
inline bool append(wchar_t*d,int cap,const wchar_t*s) {
    int n=len(d);
    while(*s) {
        if(n>=cap-1)return false;
        d[n++]=*s++;
        d[n]=0;
    }
    return true;
}
inline void copy(wchar_t*d,int cap,const wchar_t*s) {
    d[0]=0;
    append(d,cap,s);
}
inline wchar_t lower(wchar_t c) {
    return c>=L'A'&&c<=L'Z'?c+32:c;
}
inline bool starts(const wchar_t*s,const wchar_t*p) {
    while(*p) {
        if(lower(*s++)!=lower(*p++))return false;
    }
    return true;
}
inline bool equals(const wchar_t*a,const wchar_t*b) {
    return starts(a,b)&&len(a)==len(b);
}
inline bool validUrl(const wchar_t*s) {
    if(!starts(s,L"https://"))return false;
    const wchar_t*p=s+8,*q=p;
    while(*q&&*q!=L'/'&&*q!=L'?'&&*q!=L'#')q++;
    if(q==p||!*q)return false;
    for(auto t=s; *t; t++)if(*t<=32||*t==127||*t==L'"'||*t==L'\\')return false;
    const wchar_t* allowed[]= {
        L"youtube.com",L"youtu.be",L"tiktok.com",L"instagram.com"
    };
    for(auto a:allowed) {
        int n=len(a);
        if(q-p>=n) {
            const wchar_t*tail=q-n;
            bool ok=true;
            for(int i=0; i<n; i++)if(lower(tail[i])!=a[i])ok=false;
            if(ok&&(tail==p||tail[-1]==L'.')) {
                for(auto t=p; t<q; t++) {
                    wchar_t c=lower(*t);
                    if(!((c>=L'a'&&c<=L'z')||(c>=L'0'&&c<=L'9')||c==L'.'||c==L'-'))return false;
                }
                return true;
            }
        }
    }
    return false;
}
inline void trim(wchar_t*s) {
    int a=0,b=len(s);
    while(a<b&&s[a]<=32)a++;
    while(b>a&&s[b-1]<=32)b--;
    for(int i=a; i<b; i++)s[i-a]=s[i];
    s[b-a]=0;
}
// Windows CRT argument quoting: double backslashes before quotes and the closing quote.
inline bool arg(wchar_t*cmd,const wchar_t*s) {
    if(len(cmd)&&!append(cmd,CAP,L" "))return false;
    if(!append(cmd,CAP,L"\""))return false;
    while(*s) {
        int sl=0;
        while(*s==L'\\') {
            sl++;
            s++;
        }
        int count=sl;
        if(*s==L'"'||!*s)count=sl*2+(*s==L'"');
        while(count--)if(!append(cmd,CAP,L"\\"))return false;
        if(*s) {
            wchar_t one[]= {
                *s++,0
            };
            if(!append(cmd,CAP,one))return false;
        }
    }
    return append(cmd,CAP,L"\"");
}
