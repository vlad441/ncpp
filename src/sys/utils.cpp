#ifdef _WIN32 // ====== Windows System Headers ======

#if defined(USE_NPOLL) && (!defined(_WIN32_WINNT) || _WIN32_WINNT < 0x0600) //poll() for >= Windows Vista
#undef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif

#define WIN32_LEAN_AND_MEAN  // Исключает редко используемые компоненты из заголовков Windows
#define NOSERVICE            // Исключает API служб
#define NOMCX                // Исключает API модемов
#define NOIME                // Исключает API ввода символов (иероглифы и т.д.)
#define NOHELP               // Исключает старый WinHelp API
#define NOPROFILER           // Исключает функции профилирования производительности
#define NOTAPE               // Исключает API для работы с ленточными накопителями
#define NOKANJI           	 // Исключает поддержку Кандзи (японская кодировка)
//#define NOCOMM             // Исключает API последовательных (COM) портов
//#define NOSOUND            // Исключает старый звуковой API (PlaySound, etc.)
//#define NOATOM             // Исключает менеджер системных атомов
//#define NOCOLOR            // Исключает стандартные системные цвета

// #ifndef USE_GUI
// #define NOGDI 				 //Исключает весь GDI
// #endif

#include <windows.h>
// --- Net headers ---
#include <winsock2.h> // (includes <windows.h>)
#include <ws2tcpip.h>
#include <mswsock.h>  // for AcceptEx
// --- Other headers ---
#include <wchar.h> // for wcslen()
#if defined(__GNUC__) && __GNUC__ < 4
#include "gcc3_winxpdef.hpp"
#endif

//int setenv(const char* name, const char* value, int overwrite){ if(!overwrite && std::getenv(name) != nullptr) return 0; return _putenv_s(name, value); }

//namespace ncpp { typedef HMODULE LibHandle; } //Windows Dynamic Lib Loader 
#define DLIB_EXT ".dll" 
#define DLIB_LOAD(name) LoadLibraryA(name)
#define DLIB_FREE(handle) FreeLibrary(handle)
#define DGET_ADDR(handle, name) GetProcAddress(handle, name)

#else // ====== Linux System Headers ======
#include <unistd.h> // Linux POSIX API (write(), close(), getpid, _fd, etc...)
#include <sys/types.h> //pid_t, uid_t, gid_t, off_t
#include <sys/socket.h>
#include <netdb.h> // for getaddrinfo
#include <arpa/inet.h> // struct in_addr, inet_pton, inet_ntop
#include <spawn.h> // for posix_spawn
#include <signal.h> // signals kill, etc.
#include <sys/time.h> // time api: gettimeofday
#include <fcntl.h> // for socket descryptor settings (non-bloking mode, etc).
#include <dlfcn.h>
#include <sys/mman.h> //mmap, mprotect.
//namespace ncpp { typedef void* LibHandle; } //Linux Dynamic Lib Loader
#define DLIB_EXT ".so"
#define DLIB_LOAD(name) dlopen(name, RTLD_NOW) //RTLD_NOW, RTLD_LAZY
#define DLIB_FREE(handle) dlclose(handle)
#define DGET_ADDR(handle, name) dlsym(handle, name)
#endif //_WIN32

namespace ncpp {

#ifdef __cplusplus
void* sysMalloc(size_t size, bool exec=0);
bool sysMprotect(void* ptr, size_t len=4096, bool read=1, bool write=1, bool exec=1);
#else // for C
void* sysMalloc(size_t size, bool exec);
bool sysMprotect(void* ptr, size_t len, bool read, bool write, bool exec);
#endif
	
#ifdef _WIN32
    void* sysMalloc(size_t size, bool exec){ //static const PAGESZ = 4096; // SYSTEM_INFO si; GetSystemInfo(&si); //Запрос размера страницы памяти.
		DWORD flProtect=exec?(PAGE_EXECUTE_READWRITE):PAGE_READWRITE; void* ptr = VirtualAlloc(NULL, size, MEM_RESERVE | MEM_COMMIT, flProtect);
		#ifdef __cplusplus
		if(ptr==NULL){ Except("SysMalloc: VirtualAlloc() failed with error: -"); return NULL; } 
		#else
		if(ptr==NULL){ return NULL; } 
		#endif
		return ptr; } //DWORD err = GetLastError(); //+dtos(err)
    void sysFree(void* ptr){ if(!ptr) return; VirtualFree(ptr, 0, MEM_RELEASE); }
	
	bool sysMprotect(void* ptr, size_t len, bool read, bool write, bool exec){ DWORD prot = PAGE_NOACCESS;
		if(write){ 
			if(exec){ prot = (read) ? PAGE_EXECUTE_READWRITE : PAGE_EXECUTE_WRITECOPY; }
			else{ prot = (read) ? PAGE_READWRITE : PAGE_WRITECOPY; }
		}else if(exec){ prot = (read) ? PAGE_EXECUTE_READ : PAGE_EXECUTE; }else if(read){ prot = PAGE_READONLY; }
		SYSTEM_INFO sysInfo; GetSystemInfo(&sysInfo); unsigned int pageSz = sysInfo.dwPageSize;
		ptr = (void*)((uintptr_t)ptr & ~(pageSz - 1)); DWORD oldProt; if(!VirtualProtect(ptr, len, prot, &oldProt)) return false; return true; }
#else	
    void* sysMalloc(size_t size, bool exec){ //static const PGSIZE = 4096; //sysconf(_SC_PAGE_SIZE)
        size_t sz = size+sizeof(size_t); int prot=PROT_READ | PROT_WRITE; if(exec) prot |= PROT_EXEC; //use size+sizeof(void*);?
		void* ptr = mmap(NULL, sz, prot, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
		#ifdef __cplusplus
		if(ptr == MAP_FAILED){ Except("SysMalloc: mmap() failed with error: -"); return NULL; } //+dtos(errno)
		#else
		if(ptr == MAP_FAILED){ return NULL; }
		#endif
        *(size_t*)ptr = sz; return (char*)ptr+sizeof(size_t); }
    void sysFree(void* ptr){ if(!ptr) return; ptr = (char*)ptr-sizeof(size_t); munmap(ptr, *(size_t*)ptr); }
	
	bool sysMprotect(void* ptr, size_t len, bool read, bool write, bool exec){ int prot=0; 
		if(read) prot |= PROT_READ; if(write) prot |= PROT_WRITE; if(exec) prot |= PROT_EXEC; if(prot==0){ prot = PROT_NONE; }
		unsigned int pageSz = sysconf(_SC_PAGE_SIZE); ptr = (void*)((uintptr_t)ptr & ~(pageSz-1));
		if(mprotect(ptr, len, prot)!=0) return false; return true; }
#endif
	
#ifdef _WIN32
	struct _WString : Array<wchar_t> {
		_WString(const wchar_t* wptr, size_t len) : Array<wchar_t>(wptr, wptr+len){};
		_WString(const wchar_t* wptr) : Array<wchar_t>(wptr, wptr+wcslen(wptr)){};
		_WString(const void* begin, const void* end) : Array<wchar_t>((const wchar_t*)begin, (const wchar_t*)end){};
		_WString(size_t len=0) : Array<wchar_t>(len){}
		_WString(size_t len, wchar_t v) : Array<wchar_t>(len, v){}
		const wchar_t* c_str() const { return _ptr; } };

	long long _FtToUnixTime(FILETIME& ft, char type='s'){ ULARGE_INTEGER t; t.LowPart = ft.dwLowDateTime; t.HighPart = ft.dwHighDateTime;
		if(type=='u'||type=='m'){ return ((t.QuadPart - 116444736000000000ULL)/(type=='u'?10:10000)); }
		else{ return ((t.QuadPart - 116444736000000000ULL)/10000000LL); } }
	String _toUTF8(const wchar_t* wptr, size_t len, UINT codep=CP_UTF8){ size_t utf8Len = WideCharToMultiByte(codep, 0, wptr, len, NULL, 0, NULL, NULL);
		if(utf8Len == 0){ Except("Error in _toUTF8: "+dtos(GetLastError())+"\n"); return ""; }
		String utf8Str(utf8Len); WideCharToMultiByte(codep, 0, wptr, len, utf8Str.data(), utf8Len, NULL, NULL); return utf8Str; }
	String _toUTF8(const _WString& wstr){ return _toUTF8(wstr.c_str(), wstr.size()); }
	_WString _toWStr(const char* cptr, size_t len, UINT fromp=CP_UTF8){ size_t wideLen = MultiByteToWideChar(fromp, 0, cptr, len, NULL, 0);
		if(wideLen == 0){ Except("Error in _toWStr: "+dtos(GetLastError())+"\n"); return L""; }
		_WString wStr(wideLen+1); MultiByteToWideChar(fromp, 0, cptr, len, wStr.data(), wideLen+1); return wStr; }
	_WString _toWStr(const char* cstr){ return _toWStr(cstr, strlen(cstr)); }
	_WString _toWStr(const CString& utf8str){ return _toWStr(utf8str.c_str(), utf8str.size()); }
	String _OEMtoUTF8(const char* oemptr, size_t len=0){ if(len<=0){ len=strlen(oemptr); } return _toUTF8(_toWStr(oemptr, len, CP_OEMCP)); }
#else
#endif

//String getClipboardText(); / Buffer getClipboard();

long long GetTimestamp(char type='s'){ // type: s - secs, m - msecs, u - usecs
#if defined(_WIN32) && _WIN32_WINNT >= 0x0602
	FILETIME ft; GetSystemTimePreciseAsFileTime(&ft); return _FtToUnixTime(ft, type);
#elif _WIN32
	FILETIME ft; GetSystemTimeAsFileTime(&ft); return _FtToUnixTime(ft, type);
#else
	long long timestamp=0; struct timeval tv; gettimeofday(&tv, NULL); if(type=='u'){ timestamp = (long long)(tv.tv_sec) * 1000000 + tv.tv_usec; }
	else if(type=='m'){ timestamp = (long long)(tv.tv_sec)*1000 + tv.tv_usec/1000; }else{ timestamp = (long long)tv.tv_sec; } return timestamp;
#endif
}

unsigned long long xorshift128plus(){ static unsigned long long s[2]; static unsigned long long init=false;
	if(!init){ s[0] = GetTimestamp('m'); srand(s[0]); s[0]+=rand(); s[1] = s[0]+0x9e3779b97f4a7c15ULL; init=true; for(int i=0;i<5;i++){ xorshift128plus(); } }
	s[0] = s[1]; s[0] ^= s[0] << 23; s[1] ^= s[0] ^ (s[0] >> 17) ^ (s[1] >> 26); return s[1] + s[0]; }
double random(){ return (xorshift128plus() >> 11) * (1.0 / 9007199254740991.0); }
int randInt(int min, int max){ return min + (int)(random() * (max-min+1)); } //floor -> truncation
//int randInt2(int min, int max){ return min + xorshift128plus() % (max-min+1); } //Хуже качество распределения (modulo bias)
String randStr(size_t length, const CString& letters="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz1234567890"){
	String res; for(size_t i=0; i<length; ++i){res+=letters[floor(random()*letters.size())]; } return res; }	
Buffer Buffer::randBytes(int length){ Buffer buff(length); for(size_t i=0;i<buff.size();i++){ buff[i]=randInt(0,255); } return buff; }

/*struct Err { int code; virtual ~Err() noexcept {}
	Err() : code(0), _err("Unspecified error"){}
	Err(CString msg, int ecode=0) : code(ecode), _err(msg){}
	Err(int ecode) : code(ecode), _err("Code: "){ _err+=dtos(code); }
	virtual const char* what() const throw(){ return _err.c_str(); }
	private: String _err; };*/
	
#ifdef _WIN32
	//void Sleep(unsigned int msec){ ::Sleep(msec); }
	void usleep(unsigned int usec){
		#if _WIN32_WINNT >= 0x0A00 //>= Win10
			static __thread HANDLE hTimer=0; if(!hTimer) hTimer = CreateWaitableTimerEx(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
		#elif defined(__GNUC__) && __GNUC__ < 4 //GCC 3.4: error: thread-local storage not supported for this target
			static HANDLE hTimer=0; if(!hTimer) hTimer = CreateWaitableTimer(NULL, TRUE, NULL);
		#else
			static __thread HANDLE hTimer=0; if(!hTimer) hTimer = CreateWaitableTimer(NULL, TRUE, NULL);
		#endif
		if(!hTimer) return; LARGE_INTEGER liDueTime; liDueTime.QuadPart = -((LONGLONG)usec*10);
		if(SetWaitableTimer(hTimer, &liDueTime, 0, NULL, NULL, FALSE)){ WaitForSingleObject(hTimer, INFINITE); } //CloseHandle(hTimer);
	}
#else
    void Sleep(unsigned int msec){ if(msec<1000){ ::usleep(msec*1000); }
		else{ ::sleep(msec/1000); if((msec=msec%1000)>0) ::usleep(msec*1000); } }
#endif

namespace performance { static long long _start_usec=0;
	void start(){ _start_usec=GetTimestamp('u'); }
	double now(){ return (GetTimestamp('u')-_start_usec)/1000.0; } }
namespace perf = performance;

template <typename T, typename E = String>
struct Result { T data; E reason; bool ok; //int code; unsigned char _raw[sizeof(T)>sizeof(E) ? sizeof(T):sizeof(E)];
	Result(const T& data=T()) : ok(true), data(data){}
	Result(bool ok, const T& d, const E& r=E()) : ok(ok), data(d), reason(r){}
	//Result(bool ok, const E& reason) : ok(ok){ if(!ok){ this->reason=reason; }else{ data=reason; } }
	
	#if __cplusplus >= 201103L
	explicit operator bool() const { return ok; }
	explicit operator const T&() const { return data; }
	#else
	operator bool() const { return ok; }
	operator const T&() const { return data; }
	#endif
	
	//const T& data(); //getData()
	//const E& reason(); //getErr()
	
	static Result Ok(const T& data){ return Result::Resolve(data); }
	static Result Success(const T& data){ return Result::Resolve(data); }
	static Result Err(const E& reason){ return Result::Reject(reason); }
	
	static Result Resolve(const T& data){ Result r(true); r.data=data; return r; } //return Result(true, data, E());
	static Result Reject(const E& reason){ Result r(false); r.reason=reason; return r; } //return Result(false, T(), reason);
	
}; }
