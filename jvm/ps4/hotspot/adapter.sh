#!/usr/bin/env bash
# Produit build/hotspot_ps4/vm : les quelques fichiers de HotSpot BSD adaptés à la PS4.
# Chaque remplacement doit trouver sa cible, sinon on s'arrête.
set -eu
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
HS="$ROOT/tools/jdk8u-bsd/hotspot/src"; D="$ROOT/build/hotspot_ps4/vm"; T="$D.tmp"
rm -rf "$T"; mkdir -p "$T" "$D"
r() { # fichier, expression perl (sur le fichier entier) qui doit remplacer quelque chose
    perl -0777 -i -pe 'BEGIN{$e=shift @ARGV} $n=eval $e; die "erreur : $@" if $@; die "sans effet : $e\n" unless $n' "$2" "$T/$1"
}
cp "$HS"/os/bsd/vm/os_bsd.cpp "$HS"/os_cpu/bsd_x86/vm/os_bsd_x86.cpp "$HS"/os/bsd/vm/attachListener_bsd.cpp "$T"
F=os_bsd.cpp
r $F 's/(#define MAX_PATH )/#include "systeme.h"\n#undef RTLD_DI_LINKMAP\n#undef CLK_TCK\n#define CLK_TCK 128\n$1/'
r $F 's/(bool os::pd_commit_memory\(char\* addr, size_t size, bool exec\) \{\n)/$1  return ps4_commit(addr, size, exec) == 0;\n/'
r $F 's/(bool os::pd_uncommit_memory\(char\* addr, size_t size\) \{\n)/$1  return ps4_uncommit(addr, size) == 0;\n/'
r $F 's/addr = \(char\*\)::mmap\(requested_addr, bytes, PROT_NONE,\s*flags, -1, 0\);/addr = (char*)ps4_reserve(requested_addr, bytes, alignment_hint);\n  if (addr == NULL) addr = (char*)MAP_FAILED;/'
r $F 's/return ::munmap\(addr, size\) == 0;/return ps4_release(addr, size) == 0;/'
r $F 's/::madvise\(addr, bytes, MADV_DONTNEED\);//'
# piles : déjà engagées par le système, on ne change que leur protection
r $F 's/return os::commit_memory\(addr, size, !ExecMem\);/return true;/'
r $F 's/(bool os::remove_stack_guard_pages\(char\* addr, size_t size\) \{\n)  return os::uncommit_memory\(addr, size\);/$1  return os::unguard_memory(addr, size);/'
r $F 's/(void os::jvm_path\(char \*buf, jint buflen\) \{\n)/$1  strcpy(buf, PS4_LIBJVM); return;\n/'
r $F 's/get_temp_directory\(\) \{ return "\/tmp"; \}/get_temp_directory() { return PS4_TMP; }/'
r $F 's/Bsd::set_page_size\(getpagesize\(\)\)/Bsd::set_page_size(16384)/'
# attentes : échéances sur l'horloge murale, la seule que l'émulateur applique aux conditions
r $F 's/(static struct timespec\* compute_abstime.*?)if \(os::Bsd::supports_monotonic_clock\(\)\)/$1if (false)/s'
r $F 's/if \(Bsd::supports_monotonic_clock\(\)\) \{(\s*if \(\(status = pthread_condattr_setclock)/if (false) {$1/'
r $F 's/(static void unpackTime.*?)if \(!os::Bsd::supports_monotonic_clock\(\) \|\| isAbsolute\)/$1if (true)/s'
r $F 's/pid_t pid = fork\(\);/return -1; pid_t pid = -1;/'
r $F 's/getprogname\(\)/"java"/'
r $F 's/return ::getloadavg\(loadavg, nelem\);/return -1;/'
r $F 's/(julong os::Bsd::available_memory\(\) \{\n)/$1  return ps4_libre();\n/'
F=os_bsd_x86.cpp
r $F 's/if \(pthread_attr_getstackaddr\(&attr, \(void \*\*\)bottom\) != 0 \|\|\s*pthread_attr_getstacksize\(&attr, size\) != 0\)/if (pthread_attr_getstack(&attr, (void **)bottom, size) != 0)/'
r $F 's/info->si_addr/ADRESSE_FAUTE(uc, info)/g'
# division par zéro : le code du signal diffère entre console et émulateur
r $F 's/if \(sig == SIGFPE  &&\s*\(info->si_code == FPE_INTDIV.*?\n          \)\) \{/if (sig == SIGFPE) {/s'
F=attachListener_bsd.cpp
r $F 's/::getpeereid\([^)]*\)/-1/'
for f in "$T"/*; do cmp -s "$f" "$D/${f##*/}" || cp "$f" "$D/"; done
rm -rf "$T"
