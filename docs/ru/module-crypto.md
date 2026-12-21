[![doc-link](https://img.shields.io/badge/Введение%20main-gray)](introduction.md)

- [ncpp::crypto::randomBytes()](#ncppcryptorandombytes)
- [ncpp::crypto::AES::encryptECB](#ncppcryptoaesencryptecb)
- [ncpp::crypto::AES::decryptECB](#ncppcryptoaesdecryptecb)
- [ncpp::crypto::AES::encryptCBC](#ncppcryptoaesencryptcbc)
- [ncpp::crypto::AES::decryptCBC](#ncppcryptoaesdecryptcbc)
- [ncpp::crypto::AES::encryptGCM](#ncppcryptoaesencryptgcm)
- [ncpp::crypto::AES::decryptGCM](#ncppcryptoaesdecryptgcm)
- [ncpp::crypto::AES::CBC](#ncppcryptoaescbc)
	- [CBC::encrypt()](#cbcencrypt)
	- [CBC::decrypt()](#cbcdecrypt)
	- [CBC.reset()](#cbcreset)
	- [CBC.setKey()](#cbcsetkey)
	- [CBC.setIV()](#cbcsetiv)
	- [CBC.encryptChunk()](#cbcencryptchunk)
	- [CBC.encryptFinal()](#cbcencryptfinal)
	- [CBC.decryptChunk()](#cbcdecryptchunk)
	- [CBC.decryptFinal()](#cbcdecryptfinal)
- [ncpp::crypto::MD5](#ncppcryptomd5)
	- [MD5::hash()](#md5hash)
	- [MD5.reset()](#md5reset)
	- [MD5.update()](#md5update)
	- [MD5.digest()](#md5digest)
- [ncpp::crypto::SHA1](#ncppcryptosha1)
- [ncpp::crypto::SHA256](#ncppcryptosha256)
- [ncpp::crypto::SHA512](#ncppcryptosha512)
- [ncpp::crypto::SHA3](#ncppcryptosha3)
- [ncpp::crypto::checksum()](#ncppcryptochecksum)

## ncpp::crypto::randomBytes()
```cpp
Buffer randomBytes(size_t length)
```
Использует `API` операционной системы для обеспечения энтропии которая может подходить для криптографических целей.
	
## ncpp::crypto::AES::encryptECB
```cpp
Buffer encryptECB(const Buffer& key, Buffer value)
```
Шифрует по алгоритму `AES-ECB`.

## ncpp::crypto::AES::decryptECB
```cpp
Buffer decryptECB(const Buffer& key, Buffer value)
```
Расшифровывает по алгоритму `AES-ECB`.

## ncpp::crypto::AES::encryptCBC
```cpp
Buffer encryptCBC(const Buffer& key, Buffer value, Buffer iv=Buffer(16))
```
Шифрует по алгоритму `AES-CBC`.

## ncpp::crypto::AES::decryptCBC
```cpp
Buffer decryptCBC(const Buffer& key, Buffer value, Buffer iv=Buffer(16))
```
Расшифровывает по алгоритму `AES-CBC`.

## ncpp::crypto::AES::encryptGCM
```cpp
Buffer encryptGCM(const Buffer& key, Buffer value, Buffer iv=Buffer(12), Buffer aad=Buffer())
```
Шифрует по алгоритму `AES-GCM`.

## ncpp::crypto::AES::decryptGCM
```cpp
Buffer decryptGCM(const Buffer& key, Buffer value, Buffer iv=Buffer(12), Buffer aad=Buffer())
```
Расшифровывает по алгоритму `AES-GCM`.

## ncpp::crypto::AES::CBC
```
CBC();
CBC(const Buffer& key, Buffer iv1=Buffer(16, 0));
```

### CBC::encrypt()
```cpp
static Buffer encrypt(const Buffer& key, Buffer value, Buffer iv=Buffer(16, 0));
```
-

### CBC::decrypt()
```cpp
static Buffer decrypt(const Buffer& key, Buffer value, Buffer iv=Buffer(16, 0));
```
-

### CBC.reset()
```cpp
CBC& reset();
```
-

### CBC.setKey()
```cpp
CBC& setKey(const Buffer& key);
```
-

### CBC.setIV()
```cpp
CBC& setIV(const Buffer& iv1);
```
-

### CBC.encryptChunk()
```cpp
Buffer encryptChunk(const Buffer& input);
```
-

### CBC.encryptFinal()
```cpp
Buffer encryptFinal();
```
Получает финальный остаток последнего блока и сбрасывает состояние.

### CBC.decryptChunk()
```cpp
Buffer decryptChunk(const Buffer& input);
```
-

### CBC.decryptFinal()
```cpp
Buffer decryptFinal();
```
Получает финальный остаток последнего блока и сбрасывает состояние.
	
## ncpp::crypto::MD5
```cpp
MD5();
MD5(const Buffer& buff);
```
Структура хеша MD5.

### MD5::hash()
```cpp
static Buffer hash(const Buffer& input){ return MD5().finalize(input); }
```
Выполняет хеширование без сохранения состояния.

### MD5.reset()
```cpp
void reset();
```
Сбрасывает состояние хеширования.

### MD5.update()
```cpp
MD5& update(const Buffer& input);
```
Обновляет состояние хеша.

### MD5.digest()
```cpp
Buffer digest();
```
Подсчитывает окончательный хеш и возвращает его.

## ncpp::crypto::SHA1
Эта структура имеет конструктор и методы аналогичные `MD5`.

## ncpp::crypto::SHA256
Эта структура представлеят семейство `SHA2` 256 битную версию. Имеет конструктор и методы аналогичные `MD5`.

## ncpp::crypto::SHA512
```cpp
SHA512(int sha_size=512);
SHA512(const Buffer& buff);
```
Эта структура представлеят семейство `SHA2` 512 битную версию. Может работать и в 384 битном режиме. Имеет методы аналогичные `MD5`.

## ncpp::crypto::SHA3
```cpp
SHA3(int bitlen = 256);
SHA3(const Buffer& input, int bitlen = 256);
```
Эта структура представлеят семейство `SHA3`, поддерживает произвольную битность. Имеет методы аналогичные `MD5`.

## ncpp::crypto::checksum()
```cpp
template <typename T>
Buffer checksum(T& algo, const String& path)
```
Использует созданный экземпляр хеширования `algo` для вычисления контрольной суммы файла.
