#include <atomic>
#include <map>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string>
static std::atomic<int> detruits;
struct T { int n = 0; ~T() { detruits++; } };
static thread_local T t;
static std::recursive_mutex m;
extern "C" int essai_fil() { std::lock_guard<std::recursive_mutex> a(m), b(m); return ++t.n; }
extern "C" int essai_detruits() { return detruits; }
extern "C" int essai_exception(int v) { try { if(v >= 0) throw std::runtime_error(std::to_string(v * 2)); } catch(const std::exception &e) { return std::stoi(e.what()); } return -1; }
extern "C" int essai_mots() { std::map<std::string, int> x; x["a"] = 40; x["b"] = 2; std::stringstream s; s << x["a"] + x["b"] << " " << 1.5; int r; double d; s >> r >> d; return d == 1.5 ? r : -1; }
