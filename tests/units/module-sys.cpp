
volatile size_t _Thread_val = 0;
void _Thread_ptr(void* arg){ _Thread_val=(size_t)arg; }
void _Thread_size_t(size_t arg){ _Thread_val=arg; }
void _Thread_none(){ _Thread_val=442; }

void Thread_test(){ //Thread thr;
	NextTest("Thread(void(*func)(void*))"); _Thread_val = 0; Thread(_Thread_ptr, (void*)441).join(); TEST_EQ(_Thread_val, (size_t)441);
	NextTest("Thread(void(*func)(size_t))"); _Thread_val = 0; Thread(_Thread_size_t, 441).join(); TEST_EQ(_Thread_val, (size_t)441);
	NextTest("Thread(void(*func)())"); _Thread_val = 0; Thread(_Thread_none).join(); TEST_EQ(_Thread_val, (size_t)442);
}

void Module_Sys_test(){
	//#ifdef ARM64_OR_RISC_V //TODO: RSA -> BigInt: ARM64 and RISC-V problemo.
	//NextTest("[ARM64 & RISC-V] BigInt && int128 tests skiped."); ARCH_SKIP();
	//#else
	Thread_test();
	//#endif
}