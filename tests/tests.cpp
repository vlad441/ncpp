#ifdef NCPP_LIB_USE
#include "../include/ncpp.h"
#else
#include "../src/ncpp.cpp"
#endif
//include "malloc-debug.h"
//#define HIDE_TESTS_LOG

using namespace ncpp;
int tested=0, passed=0, warnings=0, errors=0; char color[2]; double TotalTime=0; String osver;
int warns=0, errs=0; String currtest, tresp;
Array<String> errsarr; Array<String> warnarr; bool logfile=false;
Console cons; //performance::start(); long long time1=performance::now();

//http::SaveStream("http://static.wikia.nocookie.net/test1666/images/c/c9/T8vlSlTOp3o.jpg/revision/latest?cb=20171017123525&path-prefix=ru", "./saved_stream");

#include "tests-header.h"

Console& rsetCons(){ cons.reset(); color[0]=0; return cons; }
void clog(const CString& str, bool endl=false){ cons << str << "\n"; }
void subm(){ if(currtest.empty()){ color[0]=0; performance::start(); return; } tested++; tresp="OK"; color[1]=2;
	if(errs>0){ tresp="--ERR--"; errsarr.push(currtest); color[1]=1; }
	else if(warns>0){ tresp="(WARN)"; warnarr.push(currtest); color[1]=3; passed++; }else{ passed++; }
	if(color[0]!=color[1]){ color[0]=color[1]; cons.setColor(color[0]); }
	warnings+=warns; warns=0; errors+=errs; errs=0; 
	cons << " " << currtest << " ... " << tresp << "\n"; 
	#ifdef NCPP_TESTS_FAST_FAIL
	if(errors>0) exit(1);
	#endif
}
void NextTest(const CString& str){ subm(); currtest=str; }

double TIME_DIFF(const CString& descr, long long oldtime){ cons.setColor(6) << descr; double delta=(GetTimestamp('u')-oldtime)/1000.0;
	cons.setColor(3) << dtos(delta, 3); cons.setColor(5) << " msec\n"; cons.reset(); return delta; }
	
// long long SHOW_BYTES(const CString& descr, long long bytes, char cnt=2, bool showbytes=false){ cons << descr; double value=0; String valStr; 
	// if(bytes<1024){ value=bytes; valStr=" B"; }
	// else if(bytes<1048576){ value=bytes/1024.0; valStr=" Kb"; }
	// else if(bytes<1073741824){ value=bytes/1048576.0; valStr=" Mb"; }
	// else if(bytes<1099511627776){ value=bytes/1073741824.0; valStr=" Gb"; }
	// else{ value=bytes/1099511627776.0; valStr=" Tb"; }
	// cons.setColor(3) << dtos(value, cnt); cons.reset() << valStr; 
	// if(showbytes){ cons << " (" << dtos(bytes, '\'') << " bytes)"; } cons << "\n"; return bytes; }
	
// String BytesToStr(long long bytes=-1, char cnt=2){
	// if(bytes<1024) return dtos(bytes)+" B";
	// if(bytes<1048576) return dtos(bytes/1024.0, cnt)+" Kb";
	// if(bytes<1073741824) return dtos(bytes/1048576.0, cnt)+" Mb";
	// if(bytes<1099511627776) return dtos(bytes/1073741824.0, cnt)+" Gb";
	// return dtos(bytes/1099511627776.0, cnt)+" Tb"; }

template <typename T1, typename T2> void TEST_EQ(const T1& v1, const T2& v2){ if(v1!=v2) errs++; }
template <typename T1, typename T2> void TEST_NE(const T1& v1, const T2& v2){ if(v1==v2) errs++; }
template <typename T1, typename T2> void TEST_EQ_W(const T1& v1, const T2& v2){ if(v1!=v2) warns++; }
template <typename T1, typename T2> void TEST_NE_W(const T1& v1, const T2& v2){ if(v1==v2) warns++; }

// void ARCH_SKIP(){ errs++; } //warns++;
// #if defined(__aarch64__) || defined(__arm64__) || defined(__riscv)
// #define ARM64_OR_RISC_V
// #endif

#include "units/module-base.cpp" //Module_Base_test();
void Sys_module_test();
#include "units/module-structs.cpp" //Module_Structs_test();
#include "units/module-crypto.cpp" //Module_Crypto_test();
#include "units/module-sys.cpp" //Module_Sys_test()();

#if defined(_WIN32) && _WIN32_WINNT >= 0x0600 // Win Vista
void __attribute__((constructor)) _init_chcp(){ SetConsoleOutputCP(CP_UTF8); SetConsoleCP(CP_UTF8); } //CP_UTF8=65001
#endif

void CLIArgs(int argc, char* argv[]){
	for(int i=1; i<argc; ++i){ String arg=argv[i]; //if(arg=="--name"&&i+1<argc){ params.myname=argv[i+1]; i++; }
		if(arg=="--log"){ logfile=true; } } }
	
String genStrResults(){ String res=NCPP_COMPILE_INFO; res << osver;
	res << "\n==== Tests Complete ==== " << "(Time: " << dtos(TotalTime, 3) << " msec)\n";
	res << " Tested|(Passed/Fail): " << tested << " | (" << passed << "/" << (tested-passed);
	res << "); Errors|Warnings: " << errors << " | " << warnings << "\n";
	if(warnings>0){ res << " Warnings pull: " << warnarr << "\n"; }
	if(errors>0){ res << " Errors pull: " << errsarr << "\n"; } return res; }

int main(int argc, char* argv[]){ CLIArgs(argc, argv); print(NCPP_COMPILE_INFO); _ncpp_check_ver(); print(osver=os_version()); //setInterval(_dbg_ShowAllocs, 1000);
	// === BEGIN TEST ===
	Module_Base_test();
	Module_Structs_test();
	Module_Crypto_test();
	Module_Sys_test();
	// === END TEST ===
	subm(); TotalTime = performance::now(); if(logfile) fs::writeFile("tests.log", genStrResults());
	
	cons.setColor(3) << "\n==== Tests Complete ==== "; cons.reset() << "(Time: "; cons.setColor(3) << dtos(TotalTime, 3); cons.reset() << " msec)\n";
	cons.reset() << " Tested|(Passed/Fail): "; cons.setColor(3) << tested; cons.reset() << " | ("; cons.setColor(2) << passed;
	cons.reset() << "/"; cons.setColor(1) << (tested-passed);
	cons.reset() << "); Errors|Warnings: "; cons.setColor(1) << errors; cons.reset() << " | "; cons.setColor(3) << warnings; cons.reset() << "\n";
	if(warnings>0){ cons << " Warnings pull: "; cons.setColor(3) << warnarr; cons.reset() << "\n"; /*return 2;*/ }
	if(errors>0){ cons << " Errors pull: "; cons.setColor(1) << errsarr; cons.reset() << "\n"; return 1; } return 0; }
