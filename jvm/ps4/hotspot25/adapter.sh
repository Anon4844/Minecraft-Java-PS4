#!/usr/bin/env bash
# Produit build/hotspot25_ps4/vm : les quelques fichiers de HotSpot 25 BSD adaptés à la PS4
# (mêmes choix que ps4/hotspot/adapter.sh pour Java 8, même couche systeme.c).
# Chaque remplacement doit trouver sa cible, sinon on s'arrête.
set -eu
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SRC="$ROOT/tools/jdk25u-bsd/src"; HS="$SRC/hotspot"; D="$ROOT/build/hotspot25_ps4/vm"; T="$D.tmp"
rm -rf "$T"; mkdir -p "$T" "$D"
r() { # fichier, expression perl (sur le fichier entier) qui doit remplacer quelque chose
    perl -0777 -i -pe 'BEGIN{$e=shift @ARGV} $n=eval $e; die "erreur : $@" if $@; die "sans effet : $e\n" unless $n' "$2" "$T/$1"
}
sed 's/@@VERSION_CLASSFILE_MAJOR@@/69/; s/@@VERSION_CLASSFILE_MINOR@@/0/' "$SRC/java.base/share/native/include/classfile_constants.h.template" > "$T/classfile_constants.h"
cp "$HS"/os/bsd/{os_bsd,osThread_bsd}.cpp "$HS"/os/posix/{attachListener_posix,os_posix,signals_posix,vmError_posix}.cpp "$HS"/os_cpu/bsd_x86/os_bsd_x86.cpp "$T"
cp "$HS/share/gc/shared/workerThread.cpp" "$T"
F=os_bsd.cpp
r $F 's/(#define MAX_PATH )/#include "systeme.h"\n#undef RTLD_DI_LINKMAP\n$1/'
r $F 's/(bool os::pd_commit_memory\(char\* addr, size_t size, bool exec\) \{\n)/$1  return ps4_commit(addr, size, exec) == 0;\n/'
r $F 's/(bool os::pd_uncommit_memory\(char\* addr, size_t size, bool exec\) \{\n)/$1  return ps4_uncommit(addr, size) == 0;\n/'
r $F 's/char\* addr = \(char\*\)::mmap\(requested_addr, bytes, PROT_NONE, flags, -1, 0\);/char* addr = (char*)ps4_reserve(requested_addr, bytes, 0);\n  if (addr == NULL) addr = (char*)MAP_FAILED;/'
r $F 's/is_page_aligned && ::munmap\(addr, size\) == 0/is_page_aligned && ps4_release(addr, size) == 0/'
r $F 's/::madvise\(addr, bytes, MADV_DONTNEED\);//'
# piles : déjà engagées par le système, on ne change que leur protection
r $F 's/return os::commit_memory\(addr, size, !ExecMem\);/return true;/'
r $F 's/(bool os::remove_stack_guard_pages\(char\* addr, size_t size\) \{\n)  return os::uncommit_memory\(addr, size\);/$1  return os::unguard_memory(addr, size);/'
r $F 's/(void os::jvm_path\(char \*buf, jint buflen\) \{\n)/$1  strcpy(buf, PS4_LIBJVM17); return;\n/'
r $F 's/get_temp_directory\(\) \{ return "\/tmp"; \}/get_temp_directory() { return PS4_TMP; }/'
r $F 's/size_t page_size = \(size_t\)getpagesize\(\);/size_t page_size = 16384;/'
r $F 's/getprogname\(\)/"java"/'
r $F 's/return ::getloadavg\(loadavg, nelem\);/return -1;/'
r $F 's/(bool os::Bsd::available_memory\(physical_memory_size_type& value\) \{\n)/$1  value = ps4_libre(); return true;\n/'
F=os_posix.cpp
r $F 's/(static char\* reserve_mmapped_memory\(size_t bytes, char\* requested_addr, MemTag mem_tag\) \{\n)/#include "systeme.h"\n$1  if (requested_addr == NULL) return (char*)ps4_reserve(NULL, bytes, 0);\n/'
# attentes : échéances sur l'horloge murale, la seule que l'émulateur applique aux conditions
r $F 's/\(int \(\*\)\(pthread_condattr_t\*, clockid_t\)\)dlsym\(RTLD_DEFAULT,\s*"pthread_condattr_setclock"\)/NULL/'
for F in os_bsd_x86.cpp signals_posix.cpp vmError_posix.cpp; do r $F 's/\b(info|si)->si_addr/ADRESSE_FAUTE((ucontext_t*)CONTEXTE, $1)/g'; done
r os_bsd_x86.cpp 's/CONTEXTE/uc/g'
r signals_posix.cpp 's/ADRESSE_FAUTE\(\(ucontext_t\*\)CONTEXTE, si\)/si->si_addr/g; s/CONTEXTE/ucVoid/g'
r vmError_posix.cpp 's/ADRESSE_FAUTE\(\(ucontext_t\*\)CONTEXTE, si\)/si->si_addr/g; s/CONTEXTE/context/g'
F=os_bsd_x86.cpp
r $F 's/#ifdef __FreeBSD__\n(\s*\/\*\s*\n\s*\* Determine whether the kernel stack guard)/#if 0\n$1/'
r $F 's/# include <sys\/procctl.h>//'
r $F 's/# include <machine\/fpu.h>//'
# registres SIMD : pas dans notre contexte
r $F 's/(R15=.*?context_trapno\);\n)#  ifdef __FreeBSD__/$1#  if 0/s'
# un seul programme : pas de liste de bibliothèques, noms C++ laissés tels quels
r os_bsd.cpp 's/  #include <sys\/link_elf.h>\n//'
r os_bsd.cpp 's/#else\ntypedef Elf32_Phdr\tElf_Phdr;\n#endif\n\nstatic int dl_iterate_callback.*?\n\}\n#endif/#endif\n#endif/s'
r os_bsd.cpp 's/  struct loaded_modules_info_param callback_param = \{callback, param\};\n  return dl_iterate_phdr\(&dl_iterate_callback, &callback_param\);/  return 1;/'
printf '#include "precompiled.hpp"\n#include "utilities/decoder_elf.hpp"\nbool ElfDecoder::demangle(const char* symbol, char* buf, int buflen) { return false; }\n' > "$T/ps4_noms.cpp"
r os_bsd.cpp 's/(#include "systeme.h"\n)/$1#define CLK_TCK 128\n#define OPEN_MAX 256\n#define KERN_OSTYPE 1\n#define KERN_OSRELEASE 2\n/'
r os_bsd.cpp 's/#ifdef __FreeBSD__\n(  int online_cpus = 0;)/#if 0\n$1/'
r os_bsd.cpp 's/strcpy\(buf, PS4_LIBJVM17\)/strcpy(buf, ps4_libjvm17())/'
# division par zéro : le code du signal diffère entre console et émulateur
r $F 's/if \(sig == SIGFPE\s*&&\s*\(info->si_code == FPE_INTDIV.*?FPE_FLTINV\)\)\)\) \{/if (sig == SIGFPE) {/s'
r attachListener_posix.cpp 's/::getpeereid\([^)]*\)/-1/'
r osThread_bsd.cpp 's/_pthread_id\(nullptr\)/_pthread_id(0)/'
r os_posix.cpp 's/(#include "systeme.h"\n)/$1#define CLK_TCK 128\n/'
r os_posix.cpp 's/int rc = ::posix_spawn\([^;]*;/int rc = ENOSYS;/'     # aucun autre programme sur PS4
# notre chargeur refuse les variables par thread préremplies ; seuls les ramasse-miettes parallèles, absents, la lisent
r workerThread.cpp 's/THREAD_LOCAL uint WorkerThread::_worker_id = UINT_MAX;/THREAD_LOCAL uint WorkerThread::_worker_id;/'
# Java 25 : pas de mincore, de sysctl des processus ni de pthread_attr_getstackaddr
r os_posix.cpp 's/#if defined\(_AIX\) \|\| defined\(__OpenBSD__\)\n  committed_start = start;/#if 1\n  committed_start = start;/'
r os_bsd.cpp 's/#else\n  pid_t pid = getpid\(\);\n  struct KINFO_PROC_T kp;/#elif 0\n  pid_t pid = getpid();\n  struct KINFO_PROC_T kp;/'
r os_bsd.cpp 's/pthread_attr_getstackaddr\(&attr, \(void \*\*\)&bottom\) != 0 \|\|\s*pthread_attr_getstacksize\(&attr, size\) != 0/pthread_attr_getstack(&attr, (void **)&bottom, size) != 0/'
for f in "$T"/*; do cmp -s "$f" "$D/${f##*/}" || cp "$f" "$D/"; done
rm -rf "$T"
