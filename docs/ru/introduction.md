[![en](https://img.shields.io/badge/docs-%F0%9F%93%84%20EN-lightgrey)](../en/introduction.md)

Документация **ncpp** v0.0.1-0 (Node C++).

[Структура](#структура)
[Начало работы](#начало-работы)
- [Компилятор](#компилятор)
- [Параметры сборки](#параметры-сборки)
- [Примеры](#примеры)

## Структура

- [Base](module-base.md)
	- [Array](base-Array.md) (≈ `std::vector<T>`)
	- [String](base-String.md) (≈ `std::string`)
	- [Buffer](base-Buffer.md) (≈ `Array<unsigned char>`)
	- [HashMap](base-HashMap.md) (≈ `std::unordered_map<T>`)
- System
	- [utils](sys-utils.md)
	- [fs](sys-fs.md)
	- [info](sys-info.md)
	- [process](sys-process.md)
	- [Date](sys-Date.md)
	- [thread](sys-thread.md)
	- [Console](sys-Console.md)
	- mk-input
- Net
	- [Socket](net-Socket.md)
	- [http](net-http.md)
	- [unixsocket](net-unixsocket.md)
	- [server](net-server.md)
	- [WebSocket](net-WebSocket.md)
- Structs
	- [Object](structs-Object.md)
	- [BigInt](structs-BigInt.md)
- [Crypto](module-crypto.md)
- [GUI](module-gui.md)
- [Experimental](module-experimental.md)
	- (Экспериментальные компоненты призваны исследовать различные возможности, а потому могут быть не стабильны до тех пор, пока не будут должным образом интегрированы в основную ветку)

## Начало работы

### Компилятор

#### Windows
Для Windows вы можете использовать готовые сборки компиляторов [GCC](https://gcc.gnu.org/releases.html)/[Clang](https://releases.llvm.org/), например:
 * [TDM-GCC project](https://jmeubank.github.io/tdm-gcc/) (Поддержка `multilib`: 32 bit + 64 bit сборка)
 * * [TDM-GCC 10.3.0 installer](https://sourceforge.net/projects/tdm-gcc/files/v10.3.0-tdm64-1/tdm64-gcc-10.3.0.exe)
 * * [TDM-GCC 4.9.2 installer](https://sourceforge.net/projects/tdm-gcc/files/TDM-GCC%20Installer/Previous/1.1309.0/tdm64-gcc-4.9.2-3.exe)
 * * [sourceforge.net tdm-gcc/files](https://sourceforge.net/projects/tdm-gcc/files)
 * [MinGW-w64 project](https://www.mingw-w64.org/downloads) (`multilib` отключен: 32 bit и 64 bit поставляются отдельно)
 * * [niXman/mingw-builds-binaries](https://github.com/niXman/mingw-builds-binaries/releases)
 * * * [MinGW-w64 15.2.0](https://github.com/niXman/mingw-builds-binaries/releases/tag/15.2.0-rt_v13-rev1) / [MinGW-w64 11.2.0](https://github.com/niXman/mingw-builds-binaries/releases/tag/11.2.0-rt_v9-rev1)
 * * [sourceforge.net mingw-w64/files](https://sourceforge.net/projects/mingw-w64/files)
 * * * [i686 MinGW-w64 8.1.0](https://sourceforge.net/projects/mingw-w64/files/Toolchains%20targetting%20Win32/Personal%20Builds/mingw-builds/8.1.0/threads-posix/dwarf/) / [x86_64 MinGW-w64 8.1.0](https://sourceforge.net/projects/mingw-w64/files/Toolchains%20targetting%20Win64/Personal%20Builds/mingw-builds/8.1.0/threads-posix/seh/)
 * [Clang releases](https://releases.llvm.org/)
 * * [mstorsjo/llvm-mingw](https://github.com/mstorsjo/llvm-mingw/releases) (Есть поддержка `multilib`)
 * * * [Clang 21.1.8](https://github.com/mstorsjo/llvm-mingw/releases/tag/20251216) / [Clang 9.0.0](https://github.com/mstorsjo/llvm-mingw/releases/tag/20190920) / [Clang 8.0.0](https://github.com/mstorsjo/llvm-mingw/releases/tag/20181017)
 * * [Clang 3.7.0](https://releases.llvm.org/download.html#3.7.0) ([x32](https://releases.llvm.org/3.7.0/LLVM-3.7.0-win32.exe)/[x64](https://releases.llvm.org/3.7.0/LLVM-3.7.0-win64.exe))
 * Dev-C++ IDE
 * * [Dev-Cpp 5.11 (TDM-GCC 4.9.2) installer](https://soft.mydiv.net/win/dlfile280771_c13ad-DEV-C.html/Dev-Cpp-5.11-TDM-GCC-4.9.2-Setup.exe)
 * * [Dev-C++ 4.9.9.2 (gcc 3.4.2) installer](https://sourceforge.net/projects/dev-cpp/files/Binaries/Dev-C++%204.9.9.2/) (только для очень старых систем)
 * [vlad441/gcc_mini_builds](https://github.com/vlad441/gcc_mini_builds/releases)
 * * (Минимизованные версии сборок с вырезанными библиотеками для экстра-малых программ)
 
#### Linux
Для Linux вы можете использовать пакетные менеджеры вашей системы для установки GCC/Clang, например:
* Debian-based (Debian/Ubuntu/Mint/Kali/SteamOS/Raspberry/PopOS/etc.):
* * GCC:   `apt install g++ -y --no-install-recommends`
* * Clang: `apt install clang -y --no-install-recommends`
* * Clang dev: `apt install clang libclang-rt-dev -y --no-install-recommends`
* RHEL-based (Fedora/CentOS/Alma/Rocky/Oracle/Amazon/etc): 
* * GCC:   `dnf install -y --setopt=install_weak_deps=False gcc-c++` / `yum install -y gcc-c++`
* * Clang: `dnf install -y --setopt=install_weak_deps=False clang`   / `yum install -y clang`
* Arch-based (Arch/Manjaro/EndeavourOS/sysresccd/etc.):
* * GCC:   `pacman -S --needed --noconfirm gcc`
* * Clang: `pacman -S --needed --noconfirm clang`
```bash
alias apt-update="pacman -Sy"
alias apt-upgrade="pacman -Syu"
alias apt-install="pacman -S --needed"
alias apt-install-y="pacman -S --needed --noconfirm"
alias apt-remove="pacman -Rs"
alias apt-purge="pacman -Rsn"
alias apt-autoremove="pacman -Qdtq | pacman -Rns -"
alias apt-clean="pacman -Sc"
```

### Параметры сборки
Скрипты `make.bat` и `make.sh` представляют собой идентичную функцию `Unity Build` сборки для систем `Windows`/`Linix` соответственно.

Они имеют свои дополнительные _необязательные_ DSL аргументы при сборке:
```bash
make.sh [Компилятор] [Версия C++] [Архитектура/Разрядность] [Режим сборки] [Имя точки входа (без расширения)]
#Примеры
make.sh project441
make.sh С++11 example
make.sh GCC С++98 x32 proj2
make.sh CLANG С++17 x64 GUI main
make.sh RISCV64 EXP main
```
- **Компиляторы**: `GCC`, `CLANG`, `MSVC` (только для `Windows`)
- **Версии С++**: `C++98`, `C++11`, `C++17`, `C++23`
- **Разрядность**: `x32`, `x64`.
- - **Кросс-компиляция** (Только `Linux`): `ARM`/`ARM32`, `RISCV`/`RISCV32`, `I386`
- **Режимы сборки**:
    - `LIB`: Режим сборки через статическую библиотеку `ncpp.a`
    - `LIB_SO`: Режим сборки через динамическую библиотеку `ncpp.dll`/`ncpp.so`
	- `LIB_DLL`: Алиас для `LIB_SO`
    - `FAST`: Использовать агрессивные `-O3` оптимизации под текущую нативную архитектуру.
    - `SAN`: Включить санитайзеры `ASan` и `UBSan` в бинарный файл.
    - `DBG`: Использовать флаги `-0g` для режима отладки.
	- `MUSL`: (Только Linux) Использовать линковку с `musl` для проекта (может требоваться пакет `musl-tools` для вызова `musl-gcc`)
    - `GUI`: Включить модули для использования системной графики (`GDI`/`X11`) с динамической линковкой.
    - `SGUI`: Выполнить `GUI` с статической линковкой.
    - `GL`: Включить возможность использовать расширеную графику (OpenGL/Vulkan)
    - `EXP`: Включить экспериментальные компоненты
	- `NOCRT`: Режим сборки без стандартных библиотек `-nostdlib`
    - `DEF`: Режим по умолчанию. Указывать явно не требуется (обычно опускается).
- **Имя точки входа**: Название вашего файла исходного когда, исключая `.cpp` расширение (`proj1.cpp` -> `proj1`). По умолчанию используется `example`

Поддерживается указание только одного из режимов. Режимы сборки последовательно подключают реалазации в следующем порядке: 
`(Минимальная реализация) DEF -> GUI -> GL -> EXP (Максимальная реализация)`.

Если у вас кастомный пусть к вашему компилятору или если его нет в переменных средах вашей системы, вы можете вручную указать полный путь к компилятору в параметре `gccpath` в начале скрипта.

### Предопределённые макросы
 - `NCPP_VER` - строка с версией библиотеки
 
Макросы, вырезающие часть реализации:
 - `NCPP_BASE_ONLY` - включить только модуль `Base`.
 - `NCPP_SYS_ONLY` - включить только модули `Base` + `System`.
 - `NOUSE_NET` - исключить модуль сети `Net`.
 - `NOUSE_OBJECT` - исключить реализацию `ncpp::Object` вместе с реализациями `JSON/CBOR/BSON`.
 - `NOUSE_MEDIA` - исключить реализации мультмедиа (Изображения, Аудио, etc.)
 - `NOUSE_CRYPTO` - исключить реализации криптографии.
 - `NOUSE_GL` - не включать реализацию расширеной графики (OpenGL/Vulkan) при включении модуля `GUI`.
 
Иные макросы:
 - `USE_GUI` - включить реализацию графического интерфейса (модуль `GUI`).
 - `USE_EXPERIMENTAL` - включить экспериментальные реализации.
 
### Примеры

**HTTP сервер:**
```cpp
#include "src/ncpp.cpp"
using namespace ncpp;
int port = 3000; HTTPServer srv(port);

void onReq(http::Req& req, http::Res& res){ print("[Request]: "); print(req.method); print(" "); print(req.url); print("\n");
	res.end("The example HTTP response\n<br>by ncpp Project"); }

void onConnect(TCPSocket& socket){ print("[] New connection: "); print(socket.destAddr.toString()); print("\n"); }
void onClose(TCPSocket& socket){ print("[] Closed connection: "); print(socket.destAddr.toString()); print("\n"); }

int main(int argc, char* argv[]){ srv.onRequest=onReq; srv.onConnect=onConnect; srv.onClose=onClose;
	print("HTTP server runned on port: "); print(port); print("\n"); srv.run(); }
```

**TCP сервер:**
```cpp
#include "src/ncpp.cpp"
using namespace ncpp;
int port = 3000; TCPServer srv(port);

void onConnect(TCPSocket& socket){ print("[] New connection: "); print(socket.destAddr.toString()); print("\n"); }
void onClose(TCPSocket& socket){ print("[] Closed connection: "); print(socket.destAddr.toString()); print("\n"); }

void onData(TCPSocket& socket, const Buffer& data){ print("[Data]: "); print(data.toString()); print("\n"); 
	socket.send("My response to you, client"); }

int main(int argc, char* argv[]){ srv.onData=onData; srv.onConnect=onConnect; srv.onClose=onClose;
	print("TCPServer runned on port: "); print(port); print("\n"); srv.run(); }
```

**TCP клиент:**
```cpp
#include "src/ncpp.cpp"
using namespace ncpp;
String ip="127.0.0.1"; int port = 3000; TCPSocket sock;

int main(int argc, char* argv[]){
	if(!sock.connect(ip, port)){ print("[Error] Socket not connected to server"); return 1; }
	print("[#] Socket Connected.\n"); sock.send("Hello, Server."); print("[#] Socket sent message.\n"); 
	Buffer resp = sock.recv(); print("[Server][Data]: "); print(resp.toString()); print("\n"); }
```

**Хеширование:**
```cpp
#include "src/ncpp.cpp"
using namespace ncpp;

int main(int argc, char* argv[]){
	print("Hashed Simple v1: "); print(crypto::SHA256("sha256").digest().toHex()); print("\n");
	print("Hashed Simple v2: "); print(crypto::SHA256::hash("sha256").toHex()); print("\n");
	print("Hashed Update:    "); print(crypto::SHA256().update("sha").update("256").digest().toHex()); print("\n"); }
```

**SHA256 checksum:**
```cpp
#include "src/ncpp.cpp"
using namespace ncpp;
void TIME_DIFF(const CString& descr, long long oldtime){ print(descr); print(dtos((GetTimestamp('u')-oldtime)/1000.0, 3)); print(" msec\n"); }

int main(int argc, char* argv[]){ print("SHA256 checksum | powered by ncpp Project\n\n");
	print("Input file path: "); String fname = readline(); print("\n -- File Size: "); print(dtos(fs::stat(fname).size, '\'')); print(" Bytes\n");
	long long time = GetTimestamp('u'); print(" -- Checking hash...\n");
	crypto::SHA256 sha256; Buffer hash = crypto::checksum(sha256, fname);
	TIME_DIFF(" -- Hashing Time: ", time); print("Hash: "); print(hash.toHex()); print("\n"); }
```

**Object (JSON):**
```cpp
#include "src/ncpp.cpp"
using namespace ncpp;

int main(int argc, char* argv[]){
	Object obj; obj["str"]="txt"; obj["double"]=12.334; obj["int"]=13;
	obj["int64"].set((long long)41);
	obj["obj"]=Object(); 
	obj["obj"]["buff"]=Buffer(3,1); 
	obj["obj"]["deep"]=Object(); 
	obj["obj"]["deep"]["state"]=true;
	print(obj.cout(3)); print("\n\n");
	print("JSON: "); print(JSON::stringify(obj)); print("\n"); }
```

**Информация об ОС:**
```cpp
#include "src/ncpp.cpp"
using namespace ncpp;

int main(int argc, char* argv[]){ print(system::info()); print("\n"); }
```