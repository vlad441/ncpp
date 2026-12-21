#include "../src/ncpp.cpp"
using namespace ncpp;
using namespace ncpp::crypto;
Console cons;

#define SOFT_VERSION "Encrypt Tools v0.0.0 | powered by ncpp Project (" NCPP_VER ")"

AES::CBC aescbc; Buffer key; Array<String> algos; int algoIdx=0;

bool checkAESKey(){ if(key.empty()){ print("(!) key не установлен. Установите командой: key <ключ>"); return false; } 
	if(key.size()!=16&&key.size()!=24&&key.size()!=32){ print("(!) key некоректной длинны. (необходимо 128/192/256 бит)"); return false; } return true; }
	
double TIME_DIFF(const CString& descr, long long oldtime){ cons.setColor(6) << descr; double delta=(GetTimestamp('u')-oldtime)/1000.0;
	cons.setColor(3) << dtos(delta, 3); cons.setColor(5) << " msec\n"; cons.reset(); return delta; }
	
long long SHOW_BYTES(const CString& descr, long long bytes, char cnt=2, bool showbytes=true){ cons << descr; double value=0; String valStr; 
	if(bytes<1024){ value=bytes; valStr=" B"; }
	else if(bytes<1048576){ value=bytes/1024.0; valStr=" Kb"; }
	else if(bytes<1073741824){ value=bytes/1048576.0; valStr=" Mb"; }
	else if(bytes<1099511627776){ value=bytes/1073741824.0; valStr=" Gb"; }
	else{ value=bytes/1099511627776.0; valStr=" Tb"; }
	cons.setColor(3) << dtos(value, cnt); cons.reset() << valStr; 
	if(showbytes){ cons << " (" << dtos(bytes, '\'') << " bytes)"; } cons << "\n"; return bytes; }
	
String BytesToStr(long long bytes=-1, char cnt=2){
	if(bytes<1024) return dtos(bytes)+" B";
	if(bytes<1048576) return dtos(bytes/1024.0, cnt)+" Kb";
	if(bytes<1073741824) return dtos(bytes/1048576.0, cnt)+" Mb";
	if(bytes<1099511627776) return dtos(bytes/1073741824.0, cnt)+" Gb";
	return dtos(bytes/1099511627776.0, cnt)+" Tb"; }

void onInput(const String& inp){ if(inp.empty()) return; Array<String> cmd = inp.splitTokens(); String body; if(cmd.size()>1) body=inp.splitTokens(1)[1];
	if(cmd[0]=="help"){ print("Commands: \n  cls - очистить экран\n  key - установить ключ\n  showkey - показать ключ\n  passphrase - установить ключ через пассфразу" \
		"\n  algo - текущий алгоритм\n  encrypt - зашифровать строку\n  decrypt - расшифровать строку" \
		"\n  encryptfile - зашифровать файл\n  decryptfile - расшифровать файл" \
		"\n  hexgen - генерировать ключ\n  randkey - установить случайный ключ\n  checksum - проверить SHA256 хеш файла"); return; }
	if(cmd[0]=="cls"||cmd[0]=="clear"){ cons.clear(); return; }
	if(cmd[0]=="key"){ if(cmd.size()<2){ print("Синтаксис: key <ключ>"); cons << "\n[Текущий ключ]: " << key.size() << " bytes (" << key.size()*8 << " bits)";  return; }
		key=Buffer::fromHex(cmd[1]); aescbc.setKey(key); cons << "[Новый ключ]: " << key.size()*8 << " bits.\n"; return; }
	if(cmd[0]=="passphrase"){ if(cmd.size()<2){ print("Синтаксис: passphrase <строка>"); cons << "\n[Текущий ключ]: " << key.size() << " bytes (" << key.size()*8 << " bits)";  return; }
		key=crypto::SHA256::hash(body); cons << "[Ключ]: " << key.toHex() << " | " << key.size() << " bytes (" << key.size()*8 << " bits)"; return; }
	if(cmd[0]=="showkey"){ cons << "Текущий ключ: " << key.toHex() << " | " << key.size() << " bytes (" << key.size()*8 << " bits)"; return; }
	if(cmd[0]=="algo"){ cons << "Текущий алгоритм: " << algos[algoIdx] << " | Key Len: " << key.size()*8 << " bits.\n"; return; }
	if(cmd[0]=="encrypt"){ if(!checkAESKey()) return; if(cmd.size()<2){ print("Синтаксис: encrypt <строка>"); return; }
		cons << "[Encrypted]: " << AES::encryptCBC(key, body).toBase64() << "\n"; return; }
	if(cmd[0]=="decrypt"){ if(!checkAESKey()) return; if(cmd.size()<2){ print("Синтаксис: decrypt <строка>"); return; }
		cons << "[Decrypted]: " << AES::decryptCBC(key, Buffer::fromBase64(body)).toString() << "\n"; return; }
		
	// if(cmd[0]=="encryptCilpboard"){  } //Ввод из буфера обмена?
	// if(cmd[0]=="encryptFileBase64"){  } //Ввод из из файла в Base64?
	if(cmd[0]=="encryptfile"){ if(!checkAESKey()) return; if(cmd.size()<2){ print("Синтаксис: encryptfile <путь к файлу>"); return; } 
		const String& fname = body; cons << " -- Input file path: " << fname << "\n"; const CString& npath = "file.encrypted";
		long long bytes = SHOW_BYTES(" -- File Size: ", fs::stat(fname).size);
		long long time = GetTimestamp('u'); if(!crypto::encryptFile(aescbc, body, npath)){ print("(!) File encrypt failed"); return; }
		double delta = TIME_DIFF(" -- Encrypt Time: ", time); cons << " -- Скорость: " << BytesToStr(bytes/(delta/1000.0)) << "/сек\n";
		cons << "[Encrypted File]: " << npath << "\n"; SHOW_BYTES(" -- Encrypted File Size: ", fs::stat(npath).size); return; }
	if(cmd[0]=="decryptfile"){ if(!checkAESKey()) return; if(cmd.size()<2){ print("Синтаксис: decryptfile <путь к файлу>"); return; } 
		const String& fname = body; cons << " -- Input file path: " << fname << "\n"; const CString& npath = "file.decrypted";
		long long bytes = SHOW_BYTES(" -- File Size: ", fs::stat(fname).size);
		long long time = GetTimestamp('u');  if(!crypto::decryptFile(aescbc, body, npath)){ print("(!) File decrypt failed"); return; }
		double delta = TIME_DIFF(" -- Decrypt Time: ", time); cons << " -- Скорость: " << BytesToStr(bytes/(delta/1000.0)) << "/сек\n";
		cons << "[Decrypted File]: " << npath << "\n"; SHOW_BYTES(" -- Decrypted File Size: ", fs::stat(npath).size); return; }
	if(cmd[0]=="hexgen"){ int len=32; if(cmd.size()>1){ len=stoin(cmd[1]); }else{ print("Синтаксис: hexgen <длинна в байтах>\n"); }
		cons << "[hexgen]: " << crypto::randomBytes(len).toHex() << "\n";
		cons << " -- Длина hexgen: " << len << " bytes (" << len*8 << " bits)\n"; return; }
	if(cmd[0]=="randkey"){ int len=32; if(cmd.size()>1){ len=stoin(cmd[1]); }else{ print("Синтаксис: randkey <длинна в байтах>\n"); } 
		key=crypto::randomBytes(len); aescbc.setKey(key); 
		cons << "[Новый ключ]: " << key.toHex() << " | " << key.size() << " bytes (" << key.size()*8 << " bits)"; return; }
	if(cmd[0]=="checksum"){ if(cmd.size()<2){ print("Синтаксис: checksum <путь к файлу>"); return; } const String& fname = body;
		cons << " -- Input file path: " << fname << "\n";
		long long bytes = SHOW_BYTES(" -- File Size: ", fs::stat(fname).size);
		long long time = GetTimestamp('u'); crypto::SHA256 sha256; Buffer hash = crypto::checksum(sha256, fname);
		double delta = TIME_DIFF(" -- Hashing Time: ", time);
		cons << " -- Скорость: " << BytesToStr(bytes/(delta/1000.0)) << "/сек\n";
		cons << "[Hash]: " << hash.toHex() << "\n"; }
}

#if defined(_WIN32)// && _WIN32_WINNT >= 0x0600 // Win Vista
void __attribute__((constructor)) _init_chcp(){ SetConsoleOutputCP(CP_UTF8); SetConsoleCP(CP_UTF8); } //CP_UTF8=65001
#endif

int main(int argc, char* argv[]){ print(SOFT_VERSION); print("\n");
	algos.reserve(2).push("AES-CBC").push("AES-CGM"); String inp; 
	while(true){ cons << "\n> "; inp = readline(); onInput(inp); }
}
