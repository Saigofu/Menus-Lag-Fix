typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int i32;
typedef unsigned long long u64;
typedef long long i64;

extern "C" {
__declspec(dllimport) void* __stdcall GetModuleHandleW(const wchar_t*);
__declspec(dllimport) u32 __stdcall GetModuleFileNameA(void*, char*, u32);
__declspec(dllimport) u32 __stdcall GetPrivateProfileIntA(const char*, const char*, i32, const char*);
__declspec(dllimport) void* __stdcall VirtualAlloc(void*, u64, u32, u32);
__declspec(dllimport) i32 __stdcall VirtualFree(void*, u64, u32);
__declspec(dllimport) i32 __stdcall VirtualProtect(void*, u64, u32, u32*);
__declspec(dllimport) i32 __stdcall FlushInstructionCache(void*, const void*, u64);
__declspec(dllimport) void* __stdcall GetCurrentProcess();
__declspec(dllimport) u32 __stdcall GetCurrentThreadId();
__declspec(dllimport) void* __stdcall CreateFileA(const char*, u32, u32, void*, u32, u32, void*);
__declspec(dllimport) i32 __stdcall WriteFile(void*, const void*, u32, u32*, void*);
__declspec(dllimport) i32 __stdcall ReadFile(void*, void*, u32, u32*, void*);
__declspec(dllimport) i32 __stdcall GetFileSizeEx(void*, i64*);
__declspec(dllimport) i32 __stdcall CloseHandle(void*);
__declspec(dllimport) i32 __stdcall QueryPerformanceCounter(i64*);
__declspec(dllimport) i32 __stdcall QueryPerformanceFrequency(i64*);
}

namespace
{
    constexpr u32 kRuntimeSe = 0x01050610;
    constexpr u32 kRuntimeVr = 0x010400F0;
    constexpr u64 kSeOffsets[5] = { 0x1E6690, 0x1E51D0, 0x692CD0, 0x854300, 0x861B90 };
    constexpr u64 kVrOffsets[5] = { 0x1F7250, 0x1F5D90, 0x69C2D0, 0x87E700, 0x88CF10 };
    constexpr u32 kNameSlots = 8192;
    constexpr u32 kWornCapacity = 128;
    constexpr u16 kAny = 0x100;

    const u16 kPrologue[] = {
        0x089, 0x054, 0x024, 0x010, 0x048, 0x089, 0x04C, 0x024, 0x008, 0x053, 0x055, 0x056, 0x057, 0x041, 0x054, 0x041,
        0x055, 0x041, 0x056, 0x041, 0x057, 0x048, 0x081, 0x0EC, 0x098, 0x000, 0x000, 0x000 };
    const u16 kEntry[] = {
        0x041, 0x08B, 0x0C5, 0x089, 0x044, 0x024, 0x020, 0x083, 0x07C, 0x024, 0x048, 0x000, 0x00F, 0x086, 0x100, 0x100,
        0x100, 0x100 };
    const u16 kHead[] = {
        0x04D, 0x085, 0x0E4, 0x00F, 0x085, 0x100, 0x100, 0x100, 0x100, 0x08B, 0x0C8, 0x048, 0x08B, 0x044, 0x024, 0x038 };
    const u16 kPhaseTwo[] = {
        0x08B, 0x0AC, 0x024, 0x0F0, 0x000, 0x000, 0x000, 0x0EB, 0x009, 0x0FF, 0x0C5, 0x089, 0x0AC, 0x024, 0x0F0, 0x000,
        0x000, 0x000, 0x08B, 0x044, 0x024, 0x020, 0x0FF, 0x0C0, 0x089, 0x044, 0x024, 0x020, 0x03B, 0x044, 0x024, 0x048,
        0x04C, 0x08B, 0x04C, 0x024, 0x028, 0x044, 0x08B, 0x0B4, 0x024, 0x0E8, 0x000, 0x000, 0x000, 0x00F, 0x082, 0x100,
        0x100, 0x100, 0x100, 0x04D, 0x085, 0x0E4, 0x00F, 0x085, 0x100, 0x100, 0x100, 0x100, 0x048, 0x08B, 0x0B4, 0x024,
        0x0E0, 0x000, 0x000, 0x000, 0x048, 0x08B, 0x006, 0x048, 0x089, 0x084, 0x024, 0x0F8, 0x000, 0x000, 0x000, 0x048,
        0x085, 0x0C0, 0x00F, 0x084, 0x100, 0x100, 0x100, 0x100, 0x066, 0x00F, 0x01F, 0x044, 0x000, 0x000, 0x04C, 0x08B,
        0x038, 0x04D, 0x085, 0x0FF, 0x00F, 0x084, 0x100, 0x100, 0x100, 0x100, 0x04D, 0x085, 0x0E4, 0x00F, 0x085, 0x100,
        0x100, 0x100, 0x100 };
    const u16 kVisitWorn[] = {
        0x048, 0x089, 0x05C, 0x024, 0x010, 0x048, 0x089, 0x06C, 0x024, 0x018, 0x056, 0x041, 0x056, 0x041, 0x057, 0x048,
        0x083, 0x0EC, 0x020, 0x048, 0x08B, 0x031, 0x04C, 0x08D, 0x03D, 0x100, 0x100, 0x100, 0x100, 0x04C, 0x08B, 0x0F2,
        0x048, 0x089, 0x07C, 0x024, 0x040, 0x0BD, 0x001, 0x000, 0x000, 0x000, 0x066, 0x00F, 0x01F, 0x044, 0x000, 0x000,
        0x048, 0x085, 0x0F6, 0x00F, 0x084, 0x0B4, 0x000, 0x000, 0x000, 0x048, 0x08B, 0x03E, 0x048, 0x085, 0x0FF, 0x00F,
        0x084, 0x0A8, 0x000, 0x000, 0x000, 0x048, 0x08B, 0x05F, 0x008, 0x032, 0x0C0, 0x048, 0x08B, 0x076, 0x008, 0x048,
        0x085, 0x0DB, 0x00F, 0x084, 0x08C, 0x000, 0x000, 0x000, 0x048, 0x08B, 0x00B, 0x048, 0x085, 0x0C9, 0x074, 0x017,
        0x084, 0x0C0, 0x075, 0x017, 0x045, 0x033, 0x0C0, 0x0B2, 0x001, 0x0E8, 0x100, 0x100, 0x100, 0x100, 0x048, 0x08B,
        0x05B, 0x008, 0x048, 0x085, 0x0DB, 0x075, 0x0E1, 0x084, 0x0C0, 0x074, 0x069, 0x048, 0x08B, 0x00F, 0x0E8, 0x100,
        0x100, 0x100, 0x100, 0x048, 0x085, 0x0C0, 0x074, 0x005, 0x08B, 0x040, 0x008, 0x0EB, 0x037, 0x048, 0x08B, 0x00F,
        0x048, 0x085, 0x0C9, 0x074, 0x04F, 0x00F, 0x0B6, 0x041, 0x01A, 0x083, 0x0E8, 0x01F, 0x074, 0x02A, 0x083, 0x0E8,
        0x00A, 0x074, 0x007, 0x083, 0x0F8, 0x001, 0x074, 0x02E, 0x0EB, 0x01E, 0x048, 0x00F, 0x0BE, 0x091, 0x09D, 0x001,
        0x000, 0x000, 0x0B8, 0x0FF, 0x0FF, 0x0FF, 0x0FF, 0x03B, 0x0D0, 0x074, 0x009, 0x083, 0x0FA, 0x00A, 0x07D, 0x004,
        0x041, 0x08B, 0x004, 0x097, 0x085, 0x0C0, 0x075, 0x00E, 0x048, 0x08B, 0x007, 0x048, 0x085, 0x0C0, 0x074, 0x014,
        0x080, 0x078, 0x01A, 0x01F, 0x075, 0x00E, 0x049, 0x08B, 0x006, 0x048, 0x08B, 0x0D7, 0x049, 0x08B, 0x0CE, 0x0FF,
        0x050, 0x008, 0x08B, 0x0E8, 0x083, 0x0FD, 0x001, 0x00F, 0x084, 0x043, 0x0FF, 0x0FF, 0x0FF, 0x048, 0x08B, 0x07C,
        0x024, 0x040, 0x048, 0x08B, 0x05C, 0x024, 0x048, 0x048, 0x08B, 0x06C, 0x024, 0x050, 0x048, 0x083, 0x0C4, 0x020,
        0x041, 0x05F, 0x041, 0x05E, 0x05E, 0x0C3 };
    const u16 kArmorValue[] = {
        0x040, 0x057, 0x048, 0x083, 0x0EC, 0x050, 0x048, 0x0C7, 0x044, 0x024, 0x020, 0x0FE, 0x0FF, 0x0FF, 0x0FF };

    const u16 kSort[] = {
        0x045, 0x03B, 0x0C1, 0x073, 0x07E, 0x048, 0x089, 0x06C, 0x024, 0x010, 0x048, 0x089, 0x074, 0x024, 0x018, 0x048,
        0x089, 0x07C, 0x024, 0x020, 0x041, 0x056, 0x048, 0x083, 0x0EC, 0x020, 0x041, 0x08B, 0x0E9, 0x048, 0x089, 0x05C,
        0x024, 0x030, 0x041, 0x08B, 0x0F8, 0x04C, 0x08B, 0x0F2, 0x048, 0x08B, 0x0F1, 0x00F, 0x01F, 0x044, 0x000, 0x000,
        0x044, 0x08B, 0x0CD, 0x044, 0x08B, 0x0C7, 0x049, 0x08B, 0x0D6, 0x048, 0x08B, 0x0CE, 0x0E8, 0x100, 0x100, 0x100,
        0x100, 0x08B, 0x0D8, 0x085, 0x0C0, 0x074, 0x012, 0x044, 0x08D, 0x048, 0x0FF, 0x044, 0x08B, 0x0C7, 0x049, 0x08B,
        0x0D6, 0x048, 0x08B, 0x0CE, 0x0E8, 0x100, 0x100, 0x100, 0x100, 0x08B, 0x046, 0x010, 0x0FF, 0x0C8, 0x03B, 0x0D8,
        0x073, 0x007, 0x08D, 0x07B, 0x001, 0x03B, 0x0FD, 0x072, 0x0C7, 0x048, 0x08B, 0x05C, 0x024, 0x030, 0x048, 0x08B,
        0x06C, 0x024, 0x038, 0x048, 0x08B, 0x074, 0x024, 0x040, 0x048, 0x08B, 0x07C, 0x024, 0x048, 0x048, 0x083, 0x0C4,
        0x020, 0x041, 0x05E };
    const u16 kName[] = {
        0x040, 0x053, 0x048, 0x083, 0x0EC, 0x050, 0x048, 0x0C7, 0x044, 0x024, 0x030, 0x0FE, 0x0FF, 0x0FF, 0x0FF, 0x033,
        0x0DB, 0x048, 0x089, 0x05C, 0x024, 0x038, 0x089, 0x05C, 0x024, 0x040, 0x08B, 0x041, 0x028, 0x024, 0x08F, 0x03C,
        0x008, 0x00F, 0x094, 0x0C0, 0x088, 0x044, 0x024, 0x020, 0x04C, 0x08D, 0x04C, 0x024, 0x038, 0x04C, 0x08D, 0x005,
        0x100, 0x100, 0x100, 0x100, 0x048, 0x08B, 0x051, 0x030, 0x048, 0x08B, 0x049, 0x020, 0x0E8, 0x100, 0x100, 0x100,
        0x100, 0x08B, 0x04C, 0x024, 0x040, 0x08B, 0x0C1, 0x024, 0x08F, 0x04C, 0x08B, 0x044, 0x024, 0x048, 0x03C, 0x004,
        0x075, 0x011, 0x08B, 0x0C1, 0x0C1, 0x0E8, 0x006, 0x0A8, 0x001, 0x074, 0x005, 0x049, 0x08B, 0x018, 0x0EB, 0x003,
        0x049, 0x08B, 0x0D8, 0x0C1, 0x0E9, 0x006, 0x0F6, 0x0C1, 0x001, 0x074, 0x010, 0x048, 0x08D, 0x054, 0x024, 0x038,
        0x048, 0x08B, 0x04C, 0x024, 0x038, 0x0E8, 0x100, 0x100, 0x100, 0x100, 0x090, 0x048, 0x08B, 0x0C3, 0x048, 0x083,
        0x0C4, 0x050, 0x05B, 0x0C3 };

    const u16 kSePrologue[] = {
        0x089, 0x054, 0x024, 0x010, 0x048, 0x089, 0x04C, 0x024, 0x008, 0x053, 0x055, 0x056, 0x057, 0x041, 0x054, 0x041,
        0x055, 0x041, 0x056, 0x041, 0x057, 0x048, 0x081, 0x0EC, 0x088, 0x000, 0x000, 0x000 };
    const u16 kSeEntry[] = {
        0x08B, 0x0C6, 0x089, 0x084, 0x024, 0x0E8, 0x000, 0x000, 0x000, 0x083, 0x07C, 0x024, 0x040, 0x000, 0x00F, 0x086,
        0x100, 0x100, 0x100, 0x100 };
    const u16 kSeHead[] = {
        0x04D, 0x085, 0x0E4, 0x00F, 0x085, 0x100, 0x100, 0x100, 0x100, 0x08B, 0x0C8, 0x048, 0x08B, 0x044, 0x024, 0x030 };
    const u16 kSeTail[] = {
        0x04D, 0x08B, 0x07D, 0x000, 0x04D, 0x085, 0x0FF, 0x00F, 0x084, 0x100, 0x100, 0x100, 0x100, 0x04D, 0x085, 0x0E4,
        0x00F, 0x085, 0x100, 0x100, 0x100, 0x100 };
    const u16 kSeVisitWorn[] = {
        0x048, 0x089, 0x05C, 0x024, 0x010, 0x048, 0x089, 0x06C, 0x024, 0x018, 0x056, 0x041, 0x056, 0x041, 0x057, 0x048,
        0x083, 0x0EC, 0x020, 0x048, 0x08B, 0x031, 0x04C, 0x08D, 0x03D, 0x100, 0x100, 0x100, 0x100, 0x04C, 0x08B, 0x0F2,
        0x048, 0x089, 0x07C, 0x024, 0x040, 0x0BD, 0x001, 0x000, 0x000, 0x000, 0x066, 0x00F, 0x01F, 0x044, 0x000, 0x000,
        0x048, 0x085, 0x0F6, 0x00F, 0x084, 0x0B2, 0x000, 0x000, 0x000, 0x048, 0x08B, 0x03E, 0x048, 0x085, 0x0FF, 0x00F,
        0x084, 0x0A6, 0x000, 0x000, 0x000, 0x048, 0x08B, 0x05F, 0x008, 0x032, 0x0C0, 0x048, 0x08B, 0x076, 0x008, 0x048,
        0x085, 0x0DB, 0x00F, 0x084, 0x08A, 0x000, 0x000, 0x000, 0x048, 0x08B, 0x00B, 0x048, 0x085, 0x0C9, 0x074, 0x017,
        0x084, 0x0C0, 0x075, 0x017, 0x045, 0x033, 0x0C0, 0x0B2, 0x001, 0x0E8, 0x100, 0x100, 0x100, 0x100, 0x048, 0x08B,
        0x05B, 0x008, 0x048, 0x085, 0x0DB, 0x075, 0x0E1, 0x084, 0x0C0, 0x074, 0x067, 0x048, 0x08B, 0x00F, 0x0E8, 0x100,
        0x100, 0x100, 0x100, 0x048, 0x085, 0x0C0, 0x074, 0x005, 0x08B, 0x040, 0x008, 0x0EB, 0x035, 0x048, 0x08B, 0x00F,
        0x048, 0x085, 0x0C9, 0x074, 0x04D, 0x00F, 0x0B6, 0x041, 0x01A, 0x083, 0x0E8, 0x01F, 0x074, 0x028, 0x083, 0x0E8,
        0x00A, 0x074, 0x007, 0x083, 0x0F8, 0x001, 0x074, 0x02C, 0x0EB, 0x01C, 0x048, 0x00F, 0x0BE, 0x091, 0x09D, 0x001,
        0x000, 0x000, 0x083, 0x0C8, 0x0FF, 0x03B, 0x0D0, 0x074, 0x009, 0x083, 0x0FA, 0x00A, 0x07D, 0x004, 0x041, 0x08B,
        0x004, 0x097, 0x085, 0x0C0, 0x075, 0x00E, 0x048, 0x08B, 0x007, 0x048, 0x085, 0x0C0, 0x074, 0x014, 0x080, 0x078,
        0x01A, 0x01F, 0x075, 0x00E, 0x049, 0x08B, 0x006, 0x048, 0x08B, 0x0D7, 0x049, 0x08B, 0x0CE, 0x0FF, 0x050, 0x008,
        0x08B, 0x0E8, 0x083, 0x0FD, 0x001, 0x00F, 0x084, 0x045, 0x0FF, 0x0FF, 0x0FF, 0x048, 0x08B, 0x07C, 0x024, 0x040,
        0x048, 0x08B, 0x05C, 0x024, 0x048, 0x048, 0x08B, 0x06C, 0x024, 0x050, 0x048, 0x083, 0x0C4, 0x020, 0x041, 0x05F,
        0x041, 0x05E, 0x05E, 0x0C3 };
    const u16 kSeSort[] = {
        0x045, 0x03B, 0x0C1, 0x073, 0x07F, 0x048, 0x089, 0x06C, 0x024, 0x018, 0x048, 0x089, 0x074, 0x024, 0x020, 0x048,
        0x089, 0x054, 0x024, 0x010, 0x057, 0x048, 0x083, 0x0EC, 0x020, 0x041, 0x08B, 0x0E9, 0x048, 0x089, 0x05C, 0x024,
        0x030, 0x041, 0x08B, 0x0F8, 0x048, 0x08B, 0x0C2, 0x048, 0x08B, 0x0F1, 0x066, 0x00F, 0x01F, 0x044, 0x000, 0x000,
        0x044, 0x08B, 0x0CD, 0x044, 0x08B, 0x0C7, 0x048, 0x08B, 0x0D0, 0x048, 0x08B, 0x0CE, 0x0E8, 0x100, 0x100, 0x100,
        0x100, 0x08B, 0x0D8, 0x085, 0x0C0, 0x074, 0x014, 0x048, 0x08B, 0x054, 0x024, 0x038, 0x044, 0x08D, 0x048, 0x0FF,
        0x044, 0x08B, 0x0C7, 0x048, 0x08B, 0x0CE, 0x0E8, 0x100, 0x100, 0x100, 0x100, 0x08B, 0x046, 0x010, 0x0FF, 0x0C8,
        0x03B, 0x0D8, 0x073, 0x00C, 0x048, 0x08B, 0x044, 0x024, 0x038, 0x08D, 0x07B, 0x001, 0x03B, 0x0FD, 0x072, 0x0C0,
        0x048, 0x08B, 0x05C, 0x024, 0x030, 0x048, 0x08B, 0x06C, 0x024, 0x040, 0x048, 0x08B, 0x074, 0x024, 0x048, 0x048,
        0x083, 0x0C4, 0x020, 0x05F };
    const u16 kSeName[] = {
        0x040, 0x053, 0x048, 0x083, 0x0EC, 0x050, 0x048, 0x0C7, 0x044, 0x024, 0x030, 0x0FE, 0x0FF, 0x0FF, 0x0FF, 0x033,
        0x0DB, 0x048, 0x089, 0x05C, 0x024, 0x038, 0x089, 0x05C, 0x024, 0x040, 0x08B, 0x041, 0x020, 0x024, 0x08F, 0x03C,
        0x008, 0x00F, 0x094, 0x0C0, 0x088, 0x044, 0x024, 0x020, 0x04C, 0x08D, 0x04C, 0x024, 0x038, 0x04C, 0x08D, 0x005,
        0x100, 0x100, 0x100, 0x100, 0x048, 0x08B, 0x051, 0x028, 0x048, 0x08B, 0x049, 0x018, 0x0E8, 0x100, 0x100, 0x100,
        0x100, 0x08B, 0x04C, 0x024, 0x040, 0x08B, 0x0C1, 0x024, 0x08F, 0x04C, 0x08B, 0x044, 0x024, 0x048, 0x03C, 0x004,
        0x075, 0x011, 0x08B, 0x0C1, 0x0C1, 0x0E8, 0x006, 0x0A8, 0x001, 0x074, 0x005, 0x049, 0x08B, 0x018, 0x0EB, 0x003,
        0x049, 0x08B, 0x0D8, 0x0C1, 0x0E9, 0x006, 0x0F6, 0x0C1, 0x001, 0x074, 0x010, 0x048, 0x08D, 0x054, 0x024, 0x038,
        0x048, 0x08B, 0x04C, 0x024, 0x038, 0x0E8, 0x100, 0x100, 0x100, 0x100, 0x090, 0x048, 0x08B, 0x0C3, 0x048, 0x083,
        0x0C4, 0x050, 0x05B, 0x0C3 };

    const u8 kFresh[] = { 0x41, 0x8B, 0xC5, 0x89, 0x44, 0x24, 0x20, 0x83, 0x7C, 0x24, 0x48, 0x00, 0x77, 0x0E };
    const u8 kFirst[] = { 0x8B, 0x44, 0x24, 0x20, 0x8B, 0xAC, 0x24, 0xF0, 0x00, 0x00, 0x00 };
    const u8 kSecond[] = { 0x48, 0x8B, 0x84, 0x24, 0xF8, 0x00, 0x00, 0x00, 0x48, 0x8B, 0xB4, 0x24, 0xE0, 0x00, 0x00, 0x00, 0x44, 0x8B, 0xB4, 0x24, 0xE8, 0x00, 0x00, 0x00 };
    const u8 kTailTest[] = { 0x4C, 0x8B, 0x38, 0x4D, 0x85, 0xFF, 0x74, 0x05, 0x4D, 0x85, 0xE4, 0x74, 0x0E };
    const u8 kTailNode[] = { 0x49, 0x89, 0x43, 0x18 };
    const u8 kSeFresh[] = { 0x8B, 0xC6, 0x89, 0x84, 0x24, 0xE8, 0x00, 0x00, 0x00, 0x83, 0x7C, 0x24, 0x40, 0x00, 0x77, 0x0E };
    const u8 kSeFirst[] = { 0x8B, 0x84, 0x24, 0xE8, 0x00, 0x00, 0x00, 0x8B, 0xAC, 0x24, 0xE0, 0x00, 0x00, 0x00 };
    const u8 kSeSecond[] = { 0x4D, 0x8B, 0x6B, 0x18, 0x4C, 0x8B, 0xB4, 0x24, 0xD0, 0x00, 0x00, 0x00 };
    const u8 kSeTailTest[] = { 0x4D, 0x8B, 0x7D, 0x00, 0x4D, 0x85, 0xFF, 0x74, 0x05, 0x4D, 0x85, 0xE4, 0x74, 0x0E };
    const u8 kSeTailNode[] = { 0x4D, 0x89, 0x6B, 0x18 };

    struct Frame
    {
        u32 changes;
        u32 request;
        u32 count;
        u32 items;
        u32 index;
        u32 rows;
        u32 node;
    };

    const Frame kAeFrame = { 0xE0, 0xE8, 0x48, 0x38, 0x20, 0xF0, 0xF8 };
    const Frame kSeFrame = { 0xD0, 0xD8, 0x40, 0x30, 0xE8, 0xE0, 0 };

    typedef bool (*HasWornFn)(u64, bool, bool);
    typedef u64 (*BipedFn)(u64);
    typedef u32 (*VisitFn)(u64, u64);
    typedef float (*ArmorValueFn)(u64, u64, u64, u64);
    typedef void (*SortFn)(u64, u64, u32, u32);
    typedef u64 (*NameFn)(u64);

    struct NameSlot
    {
        u64 key;
        u64 value;
        u32 generation;
    };

    struct WornCache
    {
        u64 changes;
        u64 stamp;
        u32 count;
        u32 valid;
        u32 checked;
        u32 calls;
        u32 scans;
        u64 entries[kWornCapacity];
    };

    struct Mark
    {
        u32 phase;
        u32 index;
        u32 rows;
        u32 pad;
        u64 object;
        u64 node;
    };

    struct Walk
    {
        u64 changes;
        u64 owner;
        u64 head;
        u32 request;
        u32 count;
        u32 valid;
        u32 resumed;
    };

    struct ListSites
    {
        u64 entry;
        u64 head;
        u64 exit;
        u64 empty;
        u64 tail;
    };

    u32 g_mainThread;
    bool g_seLayout;
    Frame g_frame;
    u32 g_entryLength;
    u32 g_tailLength;
    ListSites g_sites;
    u64 g_hasWorn;
    u64 g_biped;
    u64 g_slotTable;
    Mark g_mark;
    Walk g_walk;
    WornCache g_worn;
    u32 g_armorDepth;
    u64 g_window;
    u32 g_sortDepth;
    u32 g_generation;
    SortFn g_sortFn;
    NameFn g_nameFn;
    NameSlot g_names[kNameSlots];
    ArmorValueFn g_armorValue;
    void* g_module;
    void* g_log;
    char g_path[520];

    void logWrite(const char* s)
    {
        if (!g_log) return;
        u32 n = 0;
        while (s[n]) n++;
        u32 written;
        WriteFile(g_log, s, n, &written, nullptr);
    }

    void logNum(u64 v)
    {
        char buf[24];
        i32 i = 23;
        buf[i] = 0;
        do
        {
            buf[--i] = (char)('0' + v % 10);
            v /= 10;
        } while (v);
        logWrite(buf + i);
    }

    void logLine(const char* s)
    {
        logWrite(s);
        logWrite("\r\n");
    }

    void flushWalk()
    {
        if (g_log && g_walk.valid && g_walk.resumed)
        {
            logWrite("item list walk: ");
            logNum((u64)g_walk.request + 1);
            logWrite(" rows, ");
            logNum(g_walk.resumed);
            logLine(" resumed");
        }
    }

    extern "C" u32 resolveWalk(u8* frame)
    {
        if (GetCurrentThreadId() != g_mainThread) return 0;
        u64 changes = *(u64*)(frame + g_frame.changes);
        u32 request = *(u32*)(frame + g_frame.request);
        u32 count = *(u32*)(frame + g_frame.count);
        u64* items = *(u64**)(frame + g_frame.items);
        u64 owner = changes ? *(u64*)(changes + 0x8) : 0;
        u64 head = changes ? *(u64*)changes : 0;
        u32 mode = 0;
        bool same = g_walk.valid && changes == g_walk.changes && owner == g_walk.owner && head == g_walk.head && request == g_walk.request + 1;
        if (same && g_mark.rows <= request)
        {
            if (g_mark.phase == 1 && count == g_walk.count && g_mark.index < count && items && items[g_mark.index] == g_mark.object)
            {
                *(u32*)(frame + g_frame.index) = g_mark.index;
                *(u32*)(frame + g_frame.rows) = g_mark.rows;
                mode = 1;
            }
            else if (g_mark.phase == 2 && g_mark.node && *(u64*)g_mark.node == g_mark.object)
            {
                if (g_frame.node) *(u64*)(frame + g_frame.node) = g_mark.node;
                *(u32*)(frame + g_frame.rows) = g_mark.rows;
                mode = 2;
            }
        }
        if (!same)
        {
            flushWalk();
            g_walk.resumed = 0;
        }
        if (mode) g_walk.resumed++;
        g_walk.changes = changes;
        g_walk.owner = owner;
        g_walk.head = head;
        g_walk.request = request;
        g_walk.count = count;
        g_walk.valid = changes != 0;
        g_mark.phase = 0;
        return mode;
    }

    bool isWorn(u64 entry)
    {
        bool worn = false;
        for (u64 node = *(u64*)(entry + 0x8); node && !worn; node = *(u64*)(node + 0x8))
        {
            u64 extra = *(u64*)node;
            if (!extra) break;
            worn = ((HasWornFn)g_hasWorn)(extra, true, false);
        }
        if (!worn) return false;
        u64 object = *(u64*)entry;
        u64 biped = ((BipedFn)g_biped)(object);
        if (biped)
        {
            if (*(u32*)(biped + 0x8)) return true;
        }
        else
        {
            if (!object) return false;
            u8 type = *(u8*)(object + 0x1A);
            if (type == 0x2A) return true;
            if (type == 0x29)
            {
                i64 slot = *(signed char*)(object + 0x19D);
                if (slot == -1 || slot >= 10) return true;
                if (*(i32*)(g_slotTable + slot * 4)) return true;
            }
        }
        return object && *(u8*)(object + 0x1A) == 0x1F;
    }

    u32 visit(u64 visitor, u64 entry)
    {
        return ((VisitFn)(*(u64*)(*(u64*)visitor + 0x8)))(visitor, entry);
    }

    u64 now()
    {
        i64 t;
        QueryPerformanceCounter(&t);
        return (u64)t;
    }

    bool stillListed(u64 changes)
    {
        u32 found = 0;
        for (u64 node = *(u64*)changes; node && found < g_worn.count; node = *(u64*)(node + 0x8))
        {
            u64 entry = *(u64*)node;
            if (!entry) break;
            for (u32 i = 0; i < g_worn.count; i++)
                if (g_worn.entries[i] == entry)
                {
                    found++;
                    break;
                }
        }
        return found == g_worn.count;
    }

    void reportBurst()
    {
        if (g_worn.calls >= 50)
        {
            logWrite("armor rating: ");
            logNum(g_worn.calls);
            logWrite(" requests, ");
            logNum(g_worn.scans);
            logLine(" inventory scans");
        }
        g_worn.calls = 0;
        g_worn.scans = 0;
    }

    extern "C" void visitWornItems(u64 changes, u64 visitor)
    {
        if (g_armorDepth && GetCurrentThreadId() == g_mainThread)
        {
            if (g_worn.valid && g_worn.changes == changes && !g_worn.checked)
            {
                if (!stillListed(changes)) g_worn.valid = 0;
                g_worn.checked = 1;
            }
            if (!g_worn.valid || g_worn.changes != changes)
            {
                g_worn.count = 0;
                g_worn.valid = 1;
                g_worn.checked = 1;
                g_worn.scans++;
                for (u64 node = *(u64*)changes; node; node = *(u64*)(node + 0x8))
                {
                    u64 entry = *(u64*)node;
                    if (!entry) break;
                    if (!isWorn(entry)) continue;
                    if (g_worn.count == kWornCapacity)
                    {
                        g_worn.valid = 0;
                        break;
                    }
                    g_worn.entries[g_worn.count++] = entry;
                }
                g_worn.changes = changes;
            }
            if (g_worn.valid)
            {
                for (u32 i = 0; i < g_worn.count; i++)
                    if (visit(visitor, g_worn.entries[i]) != 1) return;
                return;
            }
        }
        u32 result = 1;
        for (u64 node = *(u64*)changes; node && result == 1; node = *(u64*)(node + 0x8))
        {
            u64 entry = *(u64*)node;
            if (!entry) break;
            if (isWorn(entry)) result = visit(visitor, entry);
        }
    }

    extern "C" float armorValue(u64 player, u64 entry, u64 a, u64 b)
    {
        bool main = GetCurrentThreadId() == g_mainThread;
        if (main && g_armorDepth++ == 0)
        {
            if (!g_worn.valid || now() - g_worn.stamp > g_window)
            {
                reportBurst();
                g_worn.valid = 0;
            }
            g_worn.checked = 0;
            g_worn.calls++;
        }
        float value = g_armorValue(player, entry, a, b);
        if (main && --g_armorDepth == 0) g_worn.stamp = now();
        return value;
    }

    extern "C" void sortHook(u64 list, u64 context, u32 low, u32 high)
    {
        bool main = GetCurrentThreadId() == g_mainThread;
        if (main && g_sortDepth++ == 0) g_generation++;
        g_sortFn(list, context, low, high);
        if (main) g_sortDepth--;
    }

    extern "C" u64 nameHook(u64 item)
    {
        if (!g_sortDepth || GetCurrentThreadId() != g_mainThread) return g_nameFn(item);
        u32 home = (u32)(item >> 4) * 2654435761u >> 19;
        for (u32 n = 0; n < 8; n++)
        {
            NameSlot& slot = g_names[(home + n) & (kNameSlots - 1)];
            if (slot.generation == g_generation)
            {
                if (slot.key == item) return slot.value;
                continue;
            }
            slot.key = item;
            slot.value = g_nameFn(item);
            slot.generation = g_generation;
            return slot.value;
        }
        return g_nameFn(item);
    }

    struct Emitter
    {
        u8* p;
        void bytes(const u8* b, u32 n)
        {
            for (u32 i = 0; i < n; i++) *p++ = b[i];
        }
        void b(u8 v) { *p++ = v; }
        void d32(u32 v)
        {
            for (u32 i = 0; i < 4; i++) *p++ = (u8)(v >> (i * 8));
        }
        void q64(u64 v)
        {
            for (u32 i = 0; i < 8; i++) *p++ = (u8)(v >> (i * 8));
        }
        void jumpAbs(u64 target)
        {
            b(0xFF); b(0x25); d32(0); q64(target);
        }
        void movR11(u64 v)
        {
            b(0x49); b(0xBB); q64(v);
        }
        void threadGuard(u8*& skip)
        {
            const u8 code[] = { 0x65, 0x44, 0x8B, 0x14, 0x25, 0x48, 0x00, 0x00, 0x00 };
            bytes(code, sizeof(code));
            movR11((u64)&g_mainThread);
            const u8 cmp[] = { 0x45, 0x3B, 0x13, 0x0F, 0x85 };
            bytes(cmp, sizeof(cmp));
            skip = p;
            d32(0);
        }
        void bindRel32(u8* at)
        {
            u32 rel = (u32)(p - (at + 4));
            for (u32 i = 0; i < 4; i++) at[i] = (u8)(rel >> (i * 8));
        }
    };

    u8* buildEntry(Emitter& e)
    {
        u8* start = e.p;
        const u8 call[] = { 0x41, 0x51, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x8D, 0x4C, 0x24, 0x30, 0x48, 0xB8 };
        e.bytes(call, sizeof(call));
        e.q64((u64)&resolveWalk);
        const u8 after[] = { 0xFF, 0xD0, 0x48, 0x83, 0xC4, 0x28, 0x41, 0x59, 0x83, 0xF8, 0x01, 0x0F, 0x84 };
        e.bytes(after, sizeof(after));
        u8* toFirst = e.p;
        e.d32(0);
        const u8 two[] = { 0x83, 0xF8, 0x02, 0x0F, 0x84 };
        e.bytes(two, sizeof(two));
        u8* toSecond = e.p;
        e.d32(0);
        if (g_seLayout) e.bytes(kSeFresh, sizeof(kSeFresh));
        else e.bytes(kFresh, sizeof(kFresh));
        e.jumpAbs(g_sites.empty);
        e.jumpAbs(g_sites.head);
        e.bindRel32(toFirst);
        if (g_seLayout) e.bytes(kSeFirst, sizeof(kSeFirst));
        else e.bytes(kFirst, sizeof(kFirst));
        e.jumpAbs(g_sites.head);
        e.bindRel32(toSecond);
        if (g_seLayout)
        {
            e.movR11((u64)&g_mark);
            e.bytes(kSeSecond, sizeof(kSeSecond));
        }
        else
        {
            e.bytes(kSecond, sizeof(kSecond));
        }
        e.jumpAbs(g_sites.tail);
        return start;
    }

    u8* buildHead(Emitter& e)
    {
        u8* start = e.p;
        const u8 test[] = { 0x4D, 0x85, 0xE4, 0x74, 0x0E };
        e.bytes(test, sizeof(test));
        e.jumpAbs(g_sites.exit);
        u8* skip;
        e.threadGuard(skip);
        e.movR11((u64)&g_mark);
        u8 mark[] = {
            0x41, 0xC7, 0x03, 0x01, 0x00, 0x00, 0x00,
            0x41, 0x89, 0x43, 0x04,
            0x41, 0x89, 0x6B, 0x08,
            0x4C, 0x8B, 0x54, 0x24, 0x00,
            0x8B, 0xC8,
            0x4D, 0x8B, 0x14, 0xCA,
            0x4D, 0x89, 0x53, 0x10 };
        mark[19] = (u8)g_frame.items;
        e.bytes(mark, sizeof(mark));
        e.bindRel32(skip);
        u8 replay[] = { 0x8B, 0xC8, 0x48, 0x8B, 0x44, 0x24, 0x00 };
        replay[6] = (u8)g_frame.items;
        e.bytes(replay, sizeof(replay));
        e.jumpAbs(g_sites.head + 16);
        return start;
    }

    u8* buildTail(Emitter& e)
    {
        u8* start = e.p;
        if (g_seLayout) e.bytes(kSeTailTest, sizeof(kSeTailTest));
        else e.bytes(kTailTest, sizeof(kTailTest));
        e.jumpAbs(g_sites.exit);
        u8* skip;
        e.threadGuard(skip);
        e.movR11((u64)&g_mark);
        u8 mark[] = {
            0x41, 0xC7, 0x03, 0x02, 0x00, 0x00, 0x00,
            0x44, 0x8B, 0x94, 0x24, 0x00, 0x00, 0x00, 0x00,
            0x45, 0x89, 0x53, 0x08,
            0x4D, 0x89, 0x7B, 0x10 };
        mark[11] = (u8)g_frame.rows;
        e.bytes(mark, sizeof(mark));
        if (g_seLayout) e.bytes(kSeTailNode, sizeof(kSeTailNode));
        else e.bytes(kTailNode, sizeof(kTailNode));
        e.bindRel32(skip);
        e.jumpAbs(g_sites.tail + g_tailLength);
        return start;
    }

    bool matchAt(u64 at, const u16* pattern, u32 n)
    {
        const u8* p = (const u8*)at;
        for (u32 i = 0; i < n; i++)
            if (pattern[i] != kAny && p[i] != pattern[i]) return false;
        return true;
    }

    u64 findIn(u64 start, u32 size, const u16* pattern, u32 n)
    {
        u64 found = 0;
        for (u64 at = start; at + n <= start + size; at++)
        {
            if (!matchAt(at, pattern, n)) continue;
            if (found) return 0;
            found = at;
        }
        return found;
    }

    u64 relTarget(u64 at, u32 displacement)
    {
        return at + displacement + 4 + *(i32*)(at + displacement);
    }

    bool redirect(u64 at, u32 length, u8* stub)
    {
        u32 old;
        if (!VirtualProtect((void*)at, length, 0x40, &old)) return false;
        Emitter e{ (u8*)at };
        e.jumpAbs((u64)stub);
        while (e.p < (u8*)at + length) e.b(0x90);
        VirtualProtect((void*)at, length, old, &old);
        FlushInstructionCache(GetCurrentProcess(), (void*)at, length);
        return true;
    }

    u8* allocCode()
    {
        return (u8*)VirtualAlloc(nullptr, 0x1000, 0x3000, 0x40);
    }

    bool locateListSites(u64 function)
    {
        if (!function || !matchAt(function, kPrologue, sizeof(kPrologue) / 2)) return false;
        u64 entry = findIn(function, 0xB80, kEntry, sizeof(kEntry) / 2);
        u64 head = findIn(function, 0xB80, kHead, sizeof(kHead) / 2);
        u64 phase = findIn(function, 0xB80, kPhaseTwo, sizeof(kPhaseTwo) / 2);
        if (!entry || !head || !phase) return false;
        u64 exit = relTarget(head, 5);
        if (relTarget(phase, 0x2F) != head || relTarget(entry, 14) != phase + 0x44) return false;
        if (relTarget(phase, 0x38) != exit || relTarget(phase, 0x54) != exit || relTarget(phase, 0x66) != exit || relTarget(phase, 0x6F) != exit) return false;
        g_sites = { entry, head, exit, phase + 0x44, phase + 0x5E };
        g_entryLength = sizeof(kEntry) / 2;
        g_tailLength = 0x15;
        return true;
    }

    bool locateListSitesSe(u64 function)
    {
        if (!function || !matchAt(function, kSePrologue, sizeof(kSePrologue) / 2)) return false;
        u64 entry = findIn(function, 0xB75, kSeEntry, sizeof(kSeEntry) / 2);
        u64 head = findIn(function, 0xB75, kSeHead, sizeof(kSeHead) / 2);
        u64 tail = findIn(function, 0xB75, kSeTail, sizeof(kSeTail) / 2);
        if (!entry || !head || !tail) return false;
        u64 exit = relTarget(head, 5);
        u64 empty = relTarget(entry, 16);
        if (empty + 0x10 != tail || relTarget(tail, 9) != exit || relTarget(tail, 18) != exit) return false;
        g_sites = { entry, head, exit, empty, tail };
        g_entryLength = sizeof(kSeEntry) / 2;
        g_tailLength = sizeof(kSeTail) / 2;
        return true;
    }

    void installItemListFix(u64 function)
    {
        if (!(g_seLayout ? locateListSitesSe(function) : locateListSites(function)))
        {
            logLine("item list fix: game code does not match (another plugin may already patch it), skipped");
            return;
        }
        u8* code = allocCode();
        if (!code)
        {
            logLine("item list fix: could not allocate code memory");
            return;
        }
        Emitter e{ code };
        u8* entry = buildEntry(e);
        u8* head = buildHead(e);
        u8* tail = buildTail(e);
        FlushInstructionCache(GetCurrentProcess(), code, 0x1000);
        if (!redirect(g_sites.head, 16, head) || !redirect(g_sites.tail, g_tailLength, tail) || !redirect(g_sites.entry, g_entryLength, entry))
        {
            logLine("item list fix: could not write game code");
            return;
        }
        logLine("item list fix: installed");
    }

    u32 g_extension;

    void setExtension(const char* ext)
    {
        for (u32 i = 0; i < 4; i++) g_path[g_extension + i] = ext[i];
    }

    void installWornCache(u64 visitWorn, u64 armor)
    {
        const u16* worn = g_seLayout ? kSeVisitWorn : kVisitWorn;
        u32 wornLength = g_seLayout ? sizeof(kSeVisitWorn) / 2 : sizeof(kVisitWorn) / 2;
        if (!visitWorn || !armor || !matchAt(visitWorn, worn, wornLength) || !matchAt(armor, kArmorValue, sizeof(kArmorValue) / 2))
        {
            logLine("armor perk fix: game code does not match (another plugin may already patch it), skipped");
            return;
        }
        g_slotTable = relTarget(visitWorn, 0x19);
        g_hasWorn = relTarget(visitWorn, 0x6A);
        g_biped = relTarget(visitWorn, 0x7F);
        u8* code = allocCode();
        if (!code)
        {
            logLine("armor perk fix: could not allocate code memory");
            return;
        }
        Emitter e{ code };
        for (u32 i = 0; i < sizeof(kArmorValue) / 2; i++) e.b((u8)kArmorValue[i]);
        e.jumpAbs(armor + sizeof(kArmorValue) / 2);
        g_armorValue = (ArmorValueFn)code;
        FlushInstructionCache(GetCurrentProcess(), code, 0x1000);
        if (!redirect(visitWorn, 15, (u8*)&visitWornItems) || !redirect(armor, sizeof(kArmorValue) / 2, (u8*)&armorValue))
        {
            logLine("armor perk fix: could not write game code");
            return;
        }
        logLine("armor perk fix: installed");
    }

    void installSortCache(u64 sort, u64 name)
    {
        const u16* sortPattern = g_seLayout ? kSeSort : kSort;
        u32 sortLength = g_seLayout ? sizeof(kSeSort) / 2 : sizeof(kSort) / 2;
        const u16* namePattern = g_seLayout ? kSeName : kName;
        u32 nameLength = g_seLayout ? sizeof(kSeName) / 2 : sizeof(kName) / 2;
        if (!sort || !name || !matchAt(sort, sortPattern, sortLength) || !matchAt(name, namePattern, nameLength))
        {
            logLine("list sort fix: game code does not match (another plugin may already patch it), skipped");
            return;
        }
        u8* code = allocCode();
        if (!code)
        {
            logLine("list sort fix: could not allocate code memory");
            return;
        }
        Emitter e{ code };
        g_nameFn = (NameFn)e.p;
        for (u32 i = 0; i < 15; i++) e.b((u8)namePattern[i]);
        e.jumpAbs(name + 15);
        g_sortFn = (SortFn)e.p;
        for (u32 i = 0; i < 3; i++) e.b((u8)sortPattern[i]);
        e.b(0x72);
        e.b(14);
        e.jumpAbs(sort + sortLength);
        for (u32 i = 5; i < 15; i++) e.b((u8)sortPattern[i]);
        e.jumpAbs(sort + 15);
        FlushInstructionCache(GetCurrentProcess(), code, 0x1000);
        if (!redirect(name, 15, (u8*)&nameHook) || !redirect(sort, 15, (u8*)&sortHook))
        {
            logLine("list sort fix: could not write game code");
            return;
        }
        logLine("list sort fix: installed");
    }

    bool readFile(const char* path, u8*& data, u32& size)
    {
        void* file = CreateFileA(path, 0x80000000, 1, nullptr, 3, 0x80, nullptr);
        if (file == (void*)-1) return false;
        i64 length = 0;
        bool ok = GetFileSizeEx(file, &length) && length > 0 && length < 0x10000000;
        data = ok ? (u8*)VirtualAlloc(nullptr, (u64)length, 0x3000, 0x04) : nullptr;
        u32 got = 0;
        ok = data && ReadFile(file, data, (u32)length, &got, nullptr) && got == (u32)length;
        CloseHandle(file);
        size = (u32)length;
        if (!ok && data) VirtualFree(data, 0, 0x8000);
        return ok;
    }

    void appendNum(char*& p, u32 v)
    {
        char buf[12];
        i32 i = 0;
        do
        {
            buf[i++] = (char)('0' + v % 10);
            v /= 10;
        } while (v);
        while (i) *p++ = buf[--i];
    }

    void appendText(char*& p, const char* s)
    {
        while (*s) *p++ = *s++;
    }

    struct Reader
    {
        const u8* p;
        const u8* end;
        bool ok;
        u64 read(u32 n)
        {
            if (p + n > end)
            {
                ok = false;
                p = end;
                return 0;
            }
            u64 v = 0;
            for (u32 i = 0; i < n; i++) v |= (u64)p[i] << (i * 8);
            p += n;
            return v;
        }
    };

    u64 step(Reader& r, u32 kind, u64 previous)
    {
        switch (kind)
        {
        case 0: return r.read(8);
        case 1: return previous + 1;
        case 2: return previous + r.read(1);
        case 3: return previous - r.read(1);
        case 4: return previous + r.read(2);
        case 5: return previous - r.read(2);
        case 6: return r.read(2);
        default: return r.read(4);
        }
    }

    void resolveIds(const u8* data, u32 size, const u32* ids, u64* offsets, u32 count)
    {
        Reader r{ data, data + size, true };
        u32 format = (u32)r.read(4);
        if (format == 5)
        {
            if (size < 0x60) return;
            u32 total = *(const u32*)(data + 0x5C);
            if ((u64)total * 4 + 0x60 > size) return;
            for (u32 i = 0; i < count; i++)
                if (ids[i] < total) offsets[i] = *(const u32*)(data + 0x60 + (u64)ids[i] * 4);
            return;
        }
        if (format != 2) return;
        r.read(16);
        r.p += (u32)r.read(4);
        u64 pointer = r.read(4);
        u32 entries = (u32)r.read(4);
        if (!pointer) return;
        u64 id = 0;
        u64 offset = 0;
        u32 left = count;
        for (u32 n = 0; n < entries && r.ok && left; n++)
        {
            u32 type = (u32)r.read(1);
            u32 high = type >> 4;
            id = step(r, type & 0xF, id);
            u64 base = (high & 8) ? offset / pointer : offset;
            offset = step(r, high & 7, base);
            if (high & 8) offset *= pointer;
            for (u32 i = 0; i < count; i++)
                if (ids[i] == id && !offsets[i])
                {
                    offsets[i] = offset;
                    left--;
                }
        }
    }

    bool loadOffsets(u32 runtime, const u32* ids, u64* offsets, u32 count)
    {
        char path[96];
        char* p = path;
        appendText(p, "Data\\SKSE\\Plugins\\versionlib-");
        appendNum(p, runtime >> 24);
        *p++ = '-';
        appendNum(p, (runtime >> 16) & 0xFF);
        *p++ = '-';
        appendNum(p, (runtime >> 4) & 0xFFF);
        appendText(p, "-0.bin");
        *p = 0;
        u8* data;
        u32 size;
        if (!readFile(path, data, size))
        {
            logWrite("address library not found: ");
            logLine(path);
            return false;
        }
        resolveIds(data, size, ids, offsets, count);
        VirtualFree(data, 0, 0x8000);
        return true;
    }

    void openLog()
    {
        setExtension("log");
        g_log = CreateFileA(g_path, 0x40000000, 1, nullptr, 2, 0x80, nullptr);
        if (g_log == (void*)-1) g_log = nullptr;
    }
}

extern "C" int _fltused = 0;

struct SKSEPluginVersionData
{
    u32 dataVersion;
    u32 pluginVersion;
    char name[256];
    char author[256];
    char supportEmail[252];
    u32 versionIndependenceEx;
    u32 versionIndependence;
    u32 compatibleVersions[16];
    u32 seVersionRequired;
};

extern "C" __declspec(dllexport) SKSEPluginVersionData SKSEPlugin_Version = {
    1,
    0x01040000,
    "Menus Lag Fix",
    "Saigofu",
    "",
    3,
    1,
    { 0 },
    0
};

struct SKSEPluginInfo
{
    u32 infoVersion;
    const char* name;
    u32 version;
};

extern "C" __declspec(dllexport) bool SKSEPlugin_Query(const u32* skse, SKSEPluginInfo* info)
{
    if (!skse || !info) return false;
    info->infoVersion = 1;
    info->name = "Menus Lag Fix";
    info->version = 0x01040000;
    return skse[3] == 0 && (skse[1] == kRuntimeSe || skse[1] == kRuntimeVr);
}

extern "C" __declspec(dllexport) bool SKSEPlugin_Load(const u32* skse)
{
    g_extension = GetModuleFileNameA(g_module, g_path, 512);
    while (g_extension && g_path[g_extension - 1] != '.') g_extension--;
    if (!g_extension) return false;
    setExtension("ini");
    bool enabled = GetPrivateProfileIntA("General", "Enabled", 1, g_path) != 0;
    bool logging = GetPrivateProfileIntA("General", "Logging", 1, g_path) != 0;
    if (logging) openLog();
    logLine("Menus Lag Fix 1.4.0");
    u32 runtime = skse ? skse[1] : 0;
    logWrite("game version ");
    logNum(runtime >> 24);
    logWrite(".");
    logNum((runtime >> 16) & 0xFF);
    logWrite(".");
    logNum((runtime >> 4) & 0xFFF);
    logLine("");
    if (!enabled)
    {
        logLine("disabled in ini");
        return true;
    }
    bool vr = runtime == kRuntimeVr;
    g_seLayout = runtime == kRuntimeSe || vr;
    g_frame = g_seLayout ? kSeFrame : kAeFrame;
    const u32 ids[] = { 16106, 16096, 40249, 52049, 52093 };
    u64 offsets[5] = {};
    if (g_seLayout)
    {
        const u64* fixed = vr ? kVrOffsets : kSeOffsets;
        for (u32 i = 0; i < 5; i++) offsets[i] = fixed[i];
    }
    else if (!loadOffsets(runtime, ids, offsets, 5))
    {
        return true;
    }
    i64 frequency;
    QueryPerformanceFrequency(&frequency);
    g_window = (u64)frequency / 200;
    u64 base = (u64)GetModuleHandleW(nullptr);
    g_mainThread = GetCurrentThreadId();
    installItemListFix(offsets[0] ? base + offsets[0] : 0);
    installWornCache(offsets[1] ? base + offsets[1] : 0, offsets[2] ? base + offsets[2] : 0);
    installSortCache(offsets[3] ? base + offsets[3] : 0, offsets[4] ? base + offsets[4] : 0);
    return true;
}

extern "C" i32 __stdcall DllMain(void* module, u32 reason, void*)
{
    if (reason == 1) g_module = module;
    return 1;
}
