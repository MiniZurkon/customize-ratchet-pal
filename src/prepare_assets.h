/* The installable mod uses the same embedded Python as OpenRAC's extractor. */
#ifdef CUSTOMIZE_CROSS_ABI
#include "win_abi.h"
#else
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

enum { PATH_CAPACITY = 32768 };
static wchar_t launcher_dir[PATH_CAPACITY], interpreter[PATH_CAPACITY];
static wchar_t script_path[PATH_CAPACITY], command_line[PATH_CAPACITY];
static char plugins_utf8[PATH_CAPACITY];

static unsigned path_length(const wchar_t *s) {
    unsigned n=0;
    while (s[n]) ++n;
    return n;
}
static int join_path(wchar_t *out,const wchar_t *base,const wchar_t *tail) {
    unsigned a=path_length(base), b=path_length(tail);
    if (a+b>=PATH_CAPACITY) return 0;
    if(out!=base) for(unsigned i=0;i<a;++i) out[i]=base[i];
    for(unsigned i=0;i<=b;++i) out[a+i]=tail[i];
    return 1;
}
static int file_exists(const wchar_t *path) {
    DWORD attr=GetFileAttributesW(path);
    return attr!=0xffffffffu && !(attr&16u);
}
static int bundled_at(const wchar_t *root) {
    if(!join_path(interpreter,root,L"\\STANDALONE") || !file_exists(interpreter)) return 0;
    return join_path(interpreter,root,L"\\python\\python.exe") && file_exists(interpreter);
}
static int parent_folder(wchar_t *path) {
    unsigned n=path_length(path);
    while(n && path[n-1]!=L'\\' && path[n-1]!=L'/') --n;
    if(n<=3) return 0;
    path[n-1]=0;
    return 1;
}
static int bundled_in_parents(void) {
    do {
        if(bundled_at(launcher_dir)) return 1;
    } while(parent_folder(launcher_dir));
    return 0;
}
static int find_interpreter(void) {
    DWORD n=GetModuleFileNameW(0,launcher_dir,PATH_CAPACITY);
    if(n && n<PATH_CAPACITY && parent_folder(launcher_dir) && bundled_in_parents()) return 1;
    n=GetCurrentDirectoryW(PATH_CAPACITY,launcher_dir);
    if(n && n<PATH_CAPACITY && bundled_in_parents()) return 1;
    const wchar_t *vars[]={L"OPENRAC_INSTALLED_COPY",L"LOCALAPPDATA",L"ProgramFiles",L"ProgramW6432"};
    for(unsigned i=0;i<4;i++) {
        n=GetEnvironmentVariableW(vars[i],launcher_dir,PATH_CAPACITY);
        if(n && n<PATH_CAPACITY &&
           (!i || join_path(launcher_dir,launcher_dir,L"\\OpenRAC Launcher\\openrac")) &&
           bundled_at(launcher_dir)) return 1;
    }
    return 0;
}
static const char *prepare_assets(void) {
    if(api->plugins_folder(plugins_utf8,sizeof(plugins_utf8))<=0 ||
       !MultiByteToWideChar(65001,8,plugins_utf8,-1,script_path,PATH_CAPACITY) ||
       !join_path(script_path,script_path,L"\\customize-ratchet-pal\\assets\\setup\\prepare.py") ||
       !file_exists(script_path))
        return "Cannot locate assets/setup/prepare.py in the installed Customize Ratchet folder.";
    if(!find_interpreter())
        return "Cannot find the OpenRAC Launcher's bundled Python. Check the launcher installation or set OPENRAC_INSTALLED_COPY to its openrac folder.";
    /* Both paths are files, so neither can end in a slash or contain a quote. */
    if(!join_path(command_line,L"\"",interpreter) ||
       !join_path(command_line,command_line,L"\" -I -B \"") ||
       !join_path(command_line,command_line,script_path) ||
       !join_path(command_line,command_line,L"\""))
        return "The installed mod path is too long to start asset preparation.";
    STARTUPINFOW startup={.cb=sizeof(startup)};
    PROCESS_INFORMATION process={0};
    if(!CreateProcessW(interpreter,command_line,0,0,0,0x08000000u,0,0,&startup,&process))
        return "Could not start OpenRAC's Python to prepare the cosmetic models.";
    CloseHandle(process.hThread);
    DWORD code=1;
    int success=WaitForSingleObject(process.hProcess,0xffffffffu)==0 &&
                GetExitCodeProcess(process.hProcess,&code) && code==0;
    CloseHandle(process.hProcess);
    return success ? 0 : "Could not prepare PAL cosmetics. See assets/setup-error.txt in the mod folder and check your PAL extraction.";
}
