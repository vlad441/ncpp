namespace ncpp{ namespace crypto{
#ifdef _WIN32
#include <wincrypt.h>
#endif
	Buffer randomBytes(size_t length){ Buffer bytes(length); 
	#ifdef _WIN32
		static HCRYPTPROV hProvider = 0; 
		if(hProvider == 0){ if(!CryptAcquireContext(&hProvider, NULL, NULL, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT | CRYPT_SILENT)){ 
				Except("CryptAcquireContext failed"); return Buffer(); } }
		if(!CryptGenRandom(hProvider, length, &bytes[0])){ CryptReleaseContext(hProvider, 0); hProvider=0;
			Except("CryptGenRandom failed: "+dtos(GetLastError())); return Buffer(); }
	#else
		FStream urand("/dev/urandom", FStream::IO_READ); if(!urand.isOpen()){ Except("Failed to open /dev/urandom"); return Buffer(); }
		if(urand.read((char*)&bytes[0], length)<=0){ Except("Failed to read from /dev/urandom"); return Buffer(); }
	#endif
		return bytes; }

	struct Vigenere { int pos; Vigenere() : pos(0){}
		static Buffer encode(const Buffer& key, Buffer value){ for(size_t i=0;i<value.size();i++){ value[i] += key[i % key.size()]; } return value; }
		static Buffer decode(const Buffer& key, Buffer value){ for(size_t i=0;i<value.size();i++){ value[i] -= key[i % key.size()]; } return value; }
		Buffer encrypt(const Buffer& key, Buffer value){ 
			for(size_t i=0;i<value.size();i++){ value[i] += key[pos % key.size()]; pos = (pos + 1) % key.size(); } return value; }
		Buffer decrypt(const Buffer& key, Buffer value){
			for(size_t i=0;i<value.size();i++){ value[i] -= key[pos % key.size()]; pos = (pos + 1) % key.size(); } return value; }
	};
}
BigInt BigInt::safeRandom(size_t bits){ return BigInt::fromBuffLE(crypto::randomBytes(bits/8)); }
}

#include "aes.cpp"
#include "rsa.cpp"
#include "dh.cpp"

#include "md5.cpp"
#include "sha1.cpp"
#include "sha2.cpp"
#include "sha3.cpp"

//TLS Cipher Suites: TLS_AES_128_GCM_SHA256, TLS_AES_256_GCM_SHA384, TLS_CHACHA20_POLY1305_SHA256
//ECDHE Curves: secp256r1 (prime256v1), X25519
//DSA: ECDSA, RSA-PSS (for RSA certs)
//Twofish? Serpent? Kuznechik?

namespace ncpp{ namespace crypto{
#define _DEFBUFF 65536
	template <typename T>
	Buffer checksum(T& algo, const String& path){ algo.reset(); FStream f(path, FStream::IO_READ);
		if(!f.isOpen()){ Except("crypto::checksum: open file err: "); print(path); print("\n"); return Buffer(); }
		Buffer buff(_DEFBUFF); while(f.read(&buff)>0){ algo.update(buff); } f.close(); return algo.digest(); }
	//AES::CBC
	template <typename T>
	bool encryptFile(T& algo, const String& path, const String& npath){ algo.reset();
		FStream f(path, FStream::IO_READ); if(!f.isOpen()){ Except("crypto::encryptFile: open file err: "); print(path); print("\n"); return false; }
		FStream f2(npath, FStream::IO_WRITE); if(!f.isOpen()){ Except("crypto::encryptFile: open file (IO_WRITE) err: "); print(npath); print("\n"); return false; }
		Buffer buff(_DEFBUFF); while(f.read(&buff)>0){ f2.write(algo.encryptChunk(buff)); } f2.write(algo.encryptFinal()); f.close(); f2.close(); return true; }
		
	template <typename T>
	bool decryptFile(T& algo, const String& path, const String& npath){ algo.reset();
		FStream f(path, FStream::IO_READ); if(!f.isOpen()){ Except("crypto::encryptFile: open file err: "); print(path); print("\n"); return false; }
		FStream f2(npath, FStream::IO_WRITE); if(!f.isOpen()){ Except("crypto::encryptFile: open file (IO_WRITE) err: "); print(npath); print("\n"); return false; }
		Buffer buff(_DEFBUFF); while(f.read(&buff)>0){ f2.write(algo.decryptChunk(buff)); } f2.write(algo.decryptFinal()); f.close(); f2.close(); return true; }
#undef _DEFBUFF
			
	template <typename T>
	struct Hash { T algo; 
		Hash(){ algo.reset(); }
		Hash(const Buffer& input){ algo.reset(); algo.update(input); }
		static Buffer hash(const Buffer& input){ return T::hash(input); }

		void reset() { algo.reset(); }
		Hash& update(const Buffer& input){ algo.update(input); return *this; }
		Buffer digest(){ return algo.digest(); }
		Buffer checksum(const String& path){ return checksum(algo, path); }
	};
}}
