// DummyPlayerEngine.asi
// Машина игрока звучит как машины NPC: без отдельных сэмплов разгона/сброса газа
// и без "игроковской" логики двигателя.
//
// Поддерживаемые игры (один и тот же .asi):
//   - GTA San Andreas 1.0 US
//   - GTA Vice City 1.0
//   - GTA III 1.0
//
// DummyPlayerEngine.ini рядом с .asi: [III], [VC] или [SA].
//   Enabled=1  0 = мод в этой игре ничего не меняет, как без мода. ReloadKey при этом
//               работает: мод можно включить обратно прямо в игре.
//   Cars=1    машины (в SA также монстр-траки)
//   Bikes=1   мотоциклы (SA, VC)
//   Quads=1   квадроциклы (только SA)
// 1 = звук как у NPC, 0 = обычный звук игрока. Без файла всё включено.
//   ExceptionVehicles=  номера моделей, для которых Cars, Bikes и Quads работают наоборот:
//               при 1 у них обычный звук игрока, при 0 звук NPC. Пусто = исключений нет.
//   CruiseControlOnly=0  только SA: 1 = звук NPC только пока работает круиз-контроль
//               CLEO-скрипта CJ Pushes Pedal или Vehicle Cruise Control (Chasity),
//               в остальное время звук игрока. См. раздел "Круиз-контроль" ниже.
//   Volume=100  громкость NPC-звука двигателя игрока в процентах.
//               100 = как у NPC. В III и VC итог ограничен максимумом игры (127).
//   WorldVolume=100  громкость остальных звуков мира, пока игрок в транспорте, в процентах
//               100 = без изменений, 0 = тишина.
//   В San Andreas проценты переводятся в дБ.
//   Если строки нет, значение 100, то есть как в игре.
//   AltMuscleSound=1  альтернативный звук маслкаров: машинам из списка AltMuscleSoundCars
//               (номера моделей) под газом ставится звук разгона из двигателя игрока,
//               зацикленный, с высотой по скорости и передаче, как у NPC в III и VC.
//               Без строки AltMuscleSound включено. В San Andreas работает только вместе
//               с IIIVCStyleEngine=1. Если звуки игры заменены, петля в записи разгона
//               ищется автоматически (в SA - всегда).
//   SAStyleEngine=0  только III и VC: 1 = NPC-звук двигателя машины игрока устроен как у NPC
//               в San Andreas: петли холостых и оборотов плавно сменяют друг друга,
//               высота растёт со скоростью, без передач. 0 = как у NPC в этой игре.
//               Без строки выключено. См. раздел "Двигатель NPC как в San Andreas".
//   IIIVCStyleEngine=0  только SA, обратное SAStyleEngine: 1 = NPC-звук двигателя машины игрока
//               устроен как у NPC в GTA III и Vice City: холостые или обороты по газу (новый
//               звук сразу, старый быстро затихает), высота по передаче и оборотам внутри
//               неё. Звуки свои, из SA.
//               Без строки выключено. См. раздел "Двигатель NPC как в GTA III и Vice City".
//   ReloadKey=F7  клавиша, по которой ini перечитывается прямо в игре: F1..F12, буква,
//               цифра, Insert, Delete, Home, End, PageUp, PageDown, Pause, ScrollLock,
//               Backspace, Tab, Space, Num0..Num9 или код клавиши Windows (118 или 0x76 =
//               F7). 0 = выключено. Непонятное значение при запуске выключает клавишу (а не
//               подставляет F7), при перечитывании оставляет прежнюю. Новая клавиша
//               начинает работать после перечитывания старой. Клавиша читается из
//               состояния клавиатуры игры (CKeyboardState).
//
// Ini читается целиком за один раз (см. "Файл настроек"). Если при перечитывании файл или
// секцию прочитать нельзя, настройки остаются прежними. Сообщения о том, что не так в ini
// и почему какая-то функция не включилась, мод выводит через OutputDebugStringW (видно в
// DebugView), файлов он не пишет.
//
// Перечитывание на лету:
//   San Andreas: вызовы ProcessPlayerVehicleEngine всегда идут через обёртку. При смене
//   режима на ходу она повторяет то, что игра делает при посадке и выходе
//   (JustGotInVehicleAsDriver / JustGotOutOfVehicleAsDriver), см. раздел SA ниже.
// GTA III и VC:
//   Если ReloadKey задана, мод ставит "гибкие" патчи, которые читают настройки
//   во время игры: проверка "машина игрока" всегда идёт через заглушку, а вставки
//   громкости и приглушения мира ставятся сразу (при 100 они ничего не меняют).
//   После CPad::UpdatePads мод проверяет нажатие по NewKeyState и OldKeyState
//   и перечитывает ini в игровом потоке.
//   Родной звук двигателя игрока играет на отдельном канале (номер в
//   cAudioManager+3) и хранит своё состояние в статических переменных. Игра
//   останавливает этот канал, когда игрок выходит из машины
//   (cAudioManager::ProcessSpecial), и сбрасывает состояние, когда садится
//   (флаг bPlayerJustEnteredCar). Если Cars или Bikes поменялись на ходу, мод
//   зовёт cSampleManager::StopChannel и ставит bPlayerJustEnteredCar
//   до того, как опубликует новый режим двигателя.
//   Без этого старый канал продолжает играть поверх нового звука.
//   Если ReloadKey=0, мод ставит минимум патчей, как раньше.
//
// San Andreas:
//   Оба вызова ProcessPlayerVehicleEngine из CAEVehicleAudioEntity::ProcessVehicle
//   (0x501FD6, 0x5021C2) перенаправляются на ProcessDummyVehicleEngine (0x501480) или на
//   обёртку, которая выбирает функцию по типу и подтипу транспорта (tVehicleParams). Если
//   вызов уже перехватил другой мод, обёртка для звука игрока вызывает его перехватчик.
//   Адреса из gta-reversed, места вызовов сверены по gta_sa.exe 1.0 US.
//
// Vice City:
//   В cAudioManager::ProcessVehicleEngine есть ветка
//       if (playerVeh == veh && veh->m_modelIndex != MI_CADDY) {
//           ProcessPlayersVehicleEngine(params, veh); return;
//       }
//   Если включено всё и ExceptionVehicles пуст, условный переход "это гольф-кар?"
//   (je, 0x5F218A) заменяется на безусловный, и машина игрока всегда идёт по ветке NPC.
//   Иначе проверка гольф-кара (0x5F2181..0x5F218B) заменяется переходом на заглушку,
//   которая дополнительно смотрит тип транспорта (cVehicleParams::m_VehicleType) и
//   номер модели (ExceptionVehicles).
//   Состояние FPU-стека в обеих ветках одинаковое (проверено по дизассемблеру
//   gta-vc.exe 1.0). Перед патчем мод сверяет байты вокруг этого места.
//
// GTA III:
//   В cAudioManager::ProcessVehicleEngine есть ветка
//       if (FindPlayerVehicle() == veh) { ProcessPlayersVehicleEngine(params, automobile); return; }
//   Условный переход "не машина игрока" (jne, 0x56A6BF) заменяется на безусловный.
//   Если задан ExceptionVehicles (или ReloadKey), вместо этого ставится заглушка,
//   которая смотрит ещё и номер модели. Мотоциклов в GTA III нет, поэтому учитывается
//   только Cars.
//   Перед патчем мод сверяет байты вокруг этого места.
//
// Громкость (GTA III и VC):
//   В ветке NPC громкость сэмпла двигателя (emittingVol, 80..120 из 127) лежит
//   в локальной переменной и перед вызовом cAudioManager::ComputeVolume читается
//   инструкцией "mov al, [esp+N]; mov ecx, ebx". Эти 6 байт заменяются вызовом
//   заглушки, которая для машины игрока умножает emittingVol на Volume/100
//   (не больше 127), а затем делает то же, что оригинал. Дальше игра использует
//   эту же переменную и для m_nEmittingVolume сэмпла, поэтому громче становится
//   именно звук. Машины NPC не меняются.

#include <windows.h>
#include <stdint.h>

static size_t ReadableRegionSize(uintptr_t addr) {
    MEMORY_BASIC_INFORMATION mbi;
    if (!VirtualQuery((void*)addr, &mbi, sizeof(mbi)) || mbi.State != MEM_COMMIT ||
        (mbi.Protect & PAGE_GUARD)) {
        return 0;
    }
    switch (mbi.Protect & 0xFF) {
    case PAGE_READONLY:
    case PAGE_READWRITE:
    case PAGE_WRITECOPY:
    case PAGE_EXECUTE_READ:
    case PAGE_EXECUTE_READWRITE:
    case PAGE_EXECUTE_WRITECOPY:
        return mbi.RegionSize - (addr - (uintptr_t)mbi.BaseAddress);
    default:
        return 0;
    }
}

static bool IsReadable(uintptr_t addr, size_t size) {
    if (size && size - 1 > UINTPTR_MAX - addr) return false;
    while (size) {
        const size_t available = ReadableRegionSize(addr);
        if (available >= size) return true;
        if (!available) return false;
        addr += available;
        size -= available;
    }
    return true;
}

// Сколько байт подряд с addr можно прочитать, но не больше max.
static size_t ReadableSpan(uintptr_t addr, size_t max) {
    size_t total = 0;
    while (total < max) {
        const size_t available = ReadableRegionSize(addr + total);
        if (!available) break;
        total += available;
    }
    return total < max ? total : max;
}

static bool IsExecutable(uintptr_t addr) {
    MEMORY_BASIC_INFORMATION mbi;
    if (!VirtualQuery((void*)addr, &mbi, sizeof(mbi)) || mbi.State != MEM_COMMIT ||
        (mbi.Protect & PAGE_GUARD)) {
        return false;
    }
    switch (mbi.Protect & 0xFF) {
    case PAGE_EXECUTE:
    case PAGE_EXECUTE_READ:
    case PAGE_EXECUTE_READWRITE:
    case PAGE_EXECUTE_WRITECOPY:
        return true;
    default:
        return false;
    }
}

static bool BytesEqual(uintptr_t addr, const uint8_t* bytes, size_t size) {
    if (!IsReadable(addr, size)) {
        return false;
    }
    const uint8_t* p = (const uint8_t*)addr;
    for (size_t i = 0; i < size; ++i) {
        if (p[i] != bytes[i]) return false;
    }
    return true;
}

// ---------- Диагностика ----------
//
// Файлов мод не пишет (журнал убран в 1.7). Почему функция не включилась, что не так
// в ini и т.п. уходит в OutputDebugStringW: строки видно в DebugView (Sysinternals) или
// в отладчике, начинаются они с "DummyPlayerEngine: ". Без отладчика это ничего не стоит.
struct Msg {
    wchar_t  buf[400];
    uint32_t n;
    __attribute__((noinline)) Msg() : n(0) { Put(L"DummyPlayerEngine: "); }
    __attribute__((noinline)) Msg& Put(const wchar_t* s) {
        while (*s && n < 396) buf[n++] = *s++;
        return *this;
    }
    __attribute__((noinline)) Msg& Put(const wchar_t* s, uint32_t len) {
        for (uint32_t i = 0; i < len && n < 396; ++i) buf[n++] = s[i];
        return *this;
    }
    __attribute__((noinline)) Msg& Hex(uint32_t v) {
        Put(L"0x");
        bool any = false;
        for (int sh = 28; sh >= 0; sh -= 4) {
            const uint32_t d = (v >> sh) & 0xF;
            if (d || any || sh == 0) {
                any = true;
                if (n < 396) buf[n++] = (wchar_t)(d < 10 ? L'0' + d : L'A' + d - 10);
            }
        }
        return *this;
    }
    __attribute__((noinline)) Msg& Dec(int32_t v) {
        wchar_t t[12];
        int k = 0;
        uint32_t u = v < 0 ? 0u - (uint32_t)v : (uint32_t)v;
        do { t[k++] = (wchar_t)(L'0' + u % 10); u /= 10; } while (u);
        if (v < 0 && n < 396) buf[n++] = L'-';
        while (k && n < 396) buf[n++] = t[--k];
        return *this;
    }
    __attribute__((noinline)) void Send() {
        buf[n++] = L'\n';
        buf[n] = 0;
        OutputDebugStringW(buf);
    }
};

// Патч не длиннее страницы, поэтому лежит не больше чем на двух страницах.
struct PatchWrite {
    uintptr_t addr;
    const uint8_t* bytes;
    size_t size;
    DWORD oldProt[2]; // исходная защита каждой из страниц
};

static const uintptr_t PAGE_SIZE_X86 = 0x1000;

// Часть патча на странице part (0 или 1): начало в *at, длина - результат (0 = нет части).
static size_t PatchPart(const PatchWrite& patch, size_t part, uintptr_t* at) {
    const uintptr_t nextPage = (patch.addr | (PAGE_SIZE_X86 - 1)) + 1;
    const size_t first = nextPage - patch.addr < patch.size ? nextPage - patch.addr : patch.size;
    if (part == 0) {
        *at = patch.addr;
        return first;
    }
    *at = nextPage;
    return patch.size - first;
}

// Защита меняется отдельно для каждой страницы и потом восстанавливается тоже
// постранично. Так патч на стыке двух страниц с разной защитой (например, соседнюю
// страницу открыл на запись другой мод) не меняет чужую защиту.
// IsReadable перед VirtualProtect оставлен намеренно: VirtualProtect сняла бы с
// guard-страницы флаг PAGE_GUARD, а на неё может рассчитывать другой код.
// Результат - записаны ли байты. Если после записи не удалось вернуть защиту страницы
// или сбросить кэш инструкций, патч уже стоит (повторять его нельзя, это сломало бы
// цепочку вызовов), поэтому такая ошибка только сообщается отдельно, с адресом.
static bool WritePatches(PatchWrite* patches, size_t count) {
    size_t ready = 0; // открытые на запись части: патч i, страница j -> 2 * i + j
    for (; ready < 2 * count; ++ready) {
        PatchWrite& patch = patches[ready / 2];
        uintptr_t at;
        const size_t len = PatchPart(patch, ready % 2, &at);
        if (len && (!IsReadable(at, len) ||
                    !VirtualProtect((void*)at, len, PAGE_EXECUTE_READWRITE, &patch.oldProt[ready % 2]))) {
            Msg().Put(L"cannot make ").Hex((uint32_t)at).Put(L" writable (error ")
                 .Dec((int32_t)GetLastError()).Put(L"), nothing written").Send();
            break;
        }
    }

    const bool written = ready == 2 * count;
    if (written) {
        for (size_t i = 0; i < count; ++i) {
            const PatchWrite& patch = patches[i];
            volatile uint8_t* dest = (volatile uint8_t*)patch.addr; // без memcpy из CRT
            for (size_t j = 0; j < patch.size; ++j) dest[j] = patch.bytes[j];
        }
    }

    // Два патча могут быть на одной странице. Восстанавливаем в обратном порядке.
    while (ready > 0) {
        --ready;
        const PatchWrite& patch = patches[ready / 2];
        uintptr_t at;
        const size_t len = PatchPart(patch, ready % 2, &at);
        if (!len) continue;
        DWORD ignored;
        if (!VirtualProtect((void*)at, len, patch.oldProt[ready % 2], &ignored)) {
            Msg().Put(L"patch at ").Hex((uint32_t)at).Put(L": page protection not restored (error ")
                 .Dec((int32_t)GetLastError()).Put(L")").Send();
        }
        if (written && !FlushInstructionCache(GetCurrentProcess(), (void*)at, len)) {
            Msg().Put(L"patch at ").Hex((uint32_t)at).Put(L": instruction cache not flushed (error ")
                 .Dec((int32_t)GetLastError()).Put(L")").Send();
        }
    }
    return written;
}

static bool WriteBytes(uintptr_t addr, const uint8_t* bytes, size_t size) {
    PatchWrite patch{addr, bytes, size, {0, 0}};
    return WritePatches(&patch, 1);
}

static void EncodeBranch(uint8_t* code, uint8_t opcode, uintptr_t from, uintptr_t to) {
    const uintptr_t rel = to - (from + 5);
    code[0] = opcode;
    for (size_t i = 0; i < 4; ++i) code[i + 1] = (uint8_t)(rel >> (i * 8));
}

static bool WriteJmp(uintptr_t from, uintptr_t to, size_t size) {
    uint8_t code[12]; // максимальный диапазон: проверка машины игрока в GTA III
    if (size < 5 || size > sizeof(code)) return false;
    EncodeBranch(code, 0xE9, from, to);
    for (size_t i = 5; i < size; ++i) code[i] = 0x90;
    return WriteBytes(from, code, size);
}

// Куда ведёт "call rel32" по адресу at (0 - на месте не call).
static uintptr_t CallTarget(uintptr_t at) {
    if (!IsReadable(at, 5) || *(const uint8_t*)at != 0xE8) {
        return 0;
    }
    return at + 5 + *(const uint32_t*)(at + 1);
}

// Место "call original" в коде игры. next - кого перехватчик должен вызвать дальше: сам
// оригинал или перехватчик другого мода, если тот уже перехватил этот вызов. Тогда наш
// перехватчик вызывает его, а тот - оригинал (цепочка вызовов): работают оба мода.
// mirror - ещё одна переменная, куда пишется next (её читают asm-заглушки), или nullptr.
struct CallSite {
    uintptr_t  at;
    uintptr_t  next;
    uintptr_t* mirror;
};

// Перехватчик, который стоит на нескольких местах, узнаёт своё место по адресу возврата.
static uintptr_t NextOf(const CallSite* sites, size_t count, const void* ret) {
    for (size_t i = 0; i < count; ++i) {
        if (sites[i].at + 5 == (uintptr_t)ret) return sites[i].next;
    }
    return sites[0].next;
}

struct CallGroup {
    CallSite* sites;
    size_t    count;
    uintptr_t original;
    uintptr_t hook;
};

static const size_t MAX_HOOK_SITES = 16;

// Все вызовы всех групп заменяются вызовами перехватчиков одной записью: либо все, либо
// ни одного (одна функция мода держится на всех своих местах сразу). На каждом месте
// должен стоять call в оригинал или в исполняемый код другого мода, который уже
// перехватил этот вызов. Если нет, ничего не меняется, а причина сообщается.
static bool HookCalls(const CallGroup* groups, size_t groupCount, const wchar_t* what) {
    PatchWrite patches[MAX_HOOK_SITES];
    uint8_t    code[MAX_HOOK_SITES][5];
    uintptr_t  targets[MAX_HOOK_SITES];
    size_t n = 0;
    for (size_t g = 0; g < groupCount; ++g) {
        for (size_t i = 0; i < groups[g].count; ++i) {
            const uintptr_t at = groups[g].sites[i].at;
            const uintptr_t target = CallTarget(at);
            if (n == MAX_HOOK_SITES || !target) {
                Msg().Put(what).Put(L": no call at ").Hex((uint32_t)at)
                     .Put(L" (code changed by another mod?), not installed").Send();
                return false;
            }
            if (target == groups[g].hook) {
                Msg().Put(what).Put(L": call at ").Hex((uint32_t)at)
                     .Put(L" is already ours (two copies of the mod?), not installed").Send();
                return false;
            }
            if (target != groups[g].original && !IsExecutable(target)) {
                Msg().Put(what).Put(L": call at ").Hex((uint32_t)at).Put(L" leads to ").Hex((uint32_t)target)
                     .Put(L", which is not code, not installed").Send();
                return false;
            }
            targets[n] = target;
            EncodeBranch(code[n], 0xE8, at, groups[g].hook);
            patches[n] = {at, code[n], sizeof(code[n]), {0, 0}};
            ++n;
        }
    }
    // next - до записи: вызов может сработать сразу после неё.
    size_t k = 0;
    for (size_t g = 0; g < groupCount; ++g) {
        for (size_t i = 0; i < groups[g].count; ++i) {
            CallSite& s = groups[g].sites[i];
            s.next = targets[k++];
            if (s.mirror) *s.mirror = s.next;
        }
    }
    if (!WritePatches(patches, n)) {
        for (size_t g = 0; g < groupCount; ++g) {
            for (size_t i = 0; i < groups[g].count; ++i) {
                CallSite& s = groups[g].sites[i];
                s.next = groups[g].original;
                if (s.mirror) *s.mirror = s.next;
            }
        }
        Msg().Put(what).Put(L": patch not written, not installed").Send();
        return false;
    }
    k = 0;
    for (size_t g = 0; g < groupCount; ++g) {
        for (size_t i = 0; i < groups[g].count; ++i, ++k) {
            if (targets[k] != groups[g].original) {
                Msg().Put(what).Put(L": call at ").Hex((uint32_t)groups[g].sites[i].at)
                     .Put(L" was already hooked by another mod (").Hex((uint32_t)targets[k])
                     .Put(L"), both work in a chain").Send();
            }
        }
    }
    return true;
}

// Один вызов. *next - кого hook должен вызвать дальше (см. CallSite).
static bool HookCall(uintptr_t at, uintptr_t original, uintptr_t hook, uintptr_t* next, const wchar_t* what) {
    CallSite site = {at, original, next};
    const CallGroup group = {&site, 1, original, hook};
    return HookCalls(&group, 1, what);
}

// ---------- Настройки ----------

static bool g_cars  = true;
static bool g_bikes = true;
static bool g_quads = true;
static bool g_isSA  = false;

extern "C" {
    uint32_t dpe_volume __asm__("dpe_volume") = 100; // проценты
}

// San Andreas считает громкость в децибелах: те же проценты, переведённые в дБ.
static float g_saVolumeDb = 0.0f; // прибавка к NPC-звуку двигателя игрока
static float g_saWorldDb  = 0.0f; // приглушение мира (<= 0)

// 20 * log10(pct / 100); 0% -> -100 дБ (в SA это тишина)
// 20 * log10(r) для r > 0, без CRT.
static float AmpToDb(float r) {
    __asm__("fld1\n\tfxch\n\tfyl2x" : "=t"(r) : "0"(r)); // log2(r)
    return r * 6.0205999f;                               // 20 * log10(2)
}

static float PercentToDb(uint32_t pct) {
    if (pct == 0) {
        return -100.0f;
    }
    return AmpToDb((float)pct / 100.0f);
}

static uint32_t g_worldVolume = 100; // проценты, 0..100

static int  g_reloadKey   = VK_F7; // 0 = перечитывание выключено
static bool g_flexible    = false; // стоят патчи, которые читают настройки на лету
static bool g_worldHooked = false; // SA: стоит вставка приглушения звуков мира
static bool g_mainPatched = false; // III и VC: стоит основной патч (ветка NPC для машины игрока)

// Игровое время (CTimer::m_snTimeInMilliseconds) - для плавного приглушения мира.
// В паузе оно стоит, а за кадр III и VC прибавляют не больше 60 мс (проверено по exe).
static const int32_t* g_gameTimeMs = nullptr;

static void CheckReloadKey();

// Сброс родного звука двигателя игрока после смены Cars/Bikes на ходу (GTA III и VC)
static const uint8_t* g_audioManager = nullptr;
static bool g_hasBikes = false;
static uintptr_t g_sampleManager   = 0; // cSampleManager SampleManager
static uintptr_t g_stopChannel     = 0; // cSampleManager::StopChannel(int32)
static uintptr_t g_justEnteredCar  = 0; // static bool bPlayerJustEnteredCar

typedef void(__thiscall* StopChannelFn)(void* self, int32_t channel);
typedef uint8_t*(__cdecl* FindPlayerVehicleFn)();

// Флаги для asm-заглушек (имена без декорирования)
extern "C" {
    uint8_t dpe_vc_cars  __asm__("dpe_vc_cars")  = 1;
    uint8_t dpe_vc_bikes __asm__("dpe_vc_bikes") = 1;
    uint8_t dpe_iii_cars __asm__("dpe_iii_cars") = 1;
    uint8_t dpe_muscle   __asm__("dpe_muscle")   = 1; // AltMuscleSound=1 (в SA - вместе с IIIVCStyleEngine)
    uint8_t dpe_saengine __asm__("dpe_saengine") = 0; // SAStyleEngine=1 (III и VC)
}
static void ResetSaEngine();

// Маслкары: модели, которым под газом ставится звук разгона игрока. Список по умолчанию
// свой у каждой игры (задаётся в DllMain). См. разделы GTA III, Vice City и San Andreas
// (в SA работает только вместе с IIIVCStyleEngine).
static const wchar_t MUSCLE_CARS_III[] = L"119,129,137";
static const wchar_t MUSCLE_CARS_VC[]  = L"164,169,205,206,207,224,232,233,234,235";
static const wchar_t MUSCLE_CARS_SA[]  = L"402,434,439,475,494,502,503,504,518,542,545,549,603";
static const wchar_t* g_muscleDefaultCars = L"";

// Номер модели в игре 16-битный (CEntity::m_nModelIndex), поэтому битовые карты покрывают
// все 65536 номеров: добавленные машины (в SA с Fastman92 Limit Adjuster и т.п. у них
// номера в тысячах) тоже работают. 8 КБ на карту, в файле .asi места не занимают.
static const uint32_t MODEL_COUNT = 65536;
static uint8_t  g_muscleModels[MODEL_COUNT / 8]; // битовая карта по номеру модели

static bool IsMuscleModel(uint32_t model) {
    return model < MODEL_COUNT && (g_muscleModels[model >> 3] & (1u << (model & 7)));
}

// ExceptionVehicles: модели, для которых Cars, Bikes или Quads работают наоборот.
// Битовая карта по номеру модели, её читают и заглушки III и VC.
extern "C" {
    uint8_t dpe_exceptions[MODEL_COUNT / 8] __asm__("dpe_exceptions") = {};
}
static bool g_haveExceptions = false; // список не пустой
static bool g_cruiseOnly = false;     // CruiseControlOnly=1 (только SA)
static bool g_saVcStyle  = false;     // IIIVCStyleEngine=1 (только SA)

static bool IsExceptionModel(uint32_t model) {
    return model < MODEL_COUNT && (dpe_exceptions[model >> 3] & (1u << (model & 7)));
}

static uint32_t WLen(const wchar_t* s) {
    uint32_t n = 0;
    while (s[n]) ++n;
    return n;
}

static void ClearBits(uint8_t* bits) {
    volatile uint8_t* clear = bits; // без memset из CRT
    for (uint32_t i = 0; i < MODEL_COUNT / 8; ++i) clear[i] = 0;
}

static void CopyBits(uint8_t* to, const uint8_t* from) {
    volatile uint8_t* dest = to;   // без memcpy из CRT
    for (uint32_t i = 0; i < MODEL_COUNT / 8; ++i) dest[i] = from[i];
}

// "164, 205;206" -> битовая карта. Номера разделяются запятой, точкой с запятой, пробелом
// или табуляцией. Номер берётся только целиком: слово с буквами ("42abc84") или номер
// больше 65535 пропускается с сообщением, а не превращается в другие номера.
static void ParseModelList(const wchar_t* s, uint32_t len, uint8_t* bits, const wchar_t* key) {
    ClearBits(bits);
    uint32_t bad = 0;
    for (uint32_t i = 0; i < len;) {
        const wchar_t c = s[i];
        if (c == L',' || c == L';' || c == L' ' || c == L'\t') { ++i; continue; }
        uint32_t end = i;
        while (end < len && s[end] != L',' && s[end] != L';' && s[end] != L' ' && s[end] != L'\t') ++end;
        uint32_t v = 0;
        bool ok = true;
        for (uint32_t j = i; j < end; ++j) {
            if (s[j] < L'0' || s[j] > L'9') { ok = false; break; }
            v = v * 10 + (uint32_t)(s[j] - L'0');
            if (v >= MODEL_COUNT) { ok = false; break; }
        }
        if (ok) {
            bits[v >> 3] |= (uint8_t)(1u << (v & 7));
        } else if (++bad <= 3) {
            Msg().Put(key).Put(L": \"").Put(s + i, end - i < 40 ? end - i : 40)
                 .Put(L"\" is not a model ID (0..65535), skipped").Send();
        }
        i = end;
    }
    if (bad > 3) {
        Msg().Put(key).Put(L": ").Dec((int32_t)(bad - 3)).Put(L" more entries skipped").Send();
    }
}

// ---------- Приглушение мира: общие правила ----------
//
// Чей звук, решается по владельцу, а не по расстоянию:
//   - звуки машины игрока и самого игрока не трогаются;
//   - звуки чужих машин приглушаются всегда, даже если машина проезжает вплотную
//     (иначе на границе радиуса звук резко включался и выключался);
//   - остальное (столкновения, взрывы, пешеходы, пассажиры) приглушается плавно
//     по расстоянию до машины игрока: ближе DUCK_NEAR как в игре, дальше DUCK_FAR
//     полностью, между ними постепенно. Так удары по своей машине и голоса
//     пассажиров остаются слышны, а скачков громкости нет.

static const float DUCK_NEAR = 5.0f;
static const float DUCK_FAR  = 10.0f;

// 0 = не приглушать, 1 = приглушить полностью
static float DuckByDistance(const float* sound, const float* veh) {
    const float dx = sound[0] - veh[0], dy = sound[1] - veh[1], dz = sound[2] - veh[2];
    float d = dx * dx + dy * dy + dz * dz;
    if (d <= DUCK_NEAR * DUCK_NEAR) return 0.0f;
    if (d >= DUCK_FAR * DUCK_FAR)   return 1.0f;
    __asm__("fsqrt" : "+t"(d)); // без CRT
    return (d - DUCK_NEAR) / (DUCK_FAR - DUCK_NEAR);
}

// Плавное включение и выключение приглушения при посадке и выходе.
// g_duckLevel идёт от 0 (пешком) до 1 (в машине) за DUCK_FADE_MS игрового времени. Пока
// приглушение затухает после выхода, правила считаются от последней машины игрока: её
// указатель только сравнивается, а позиция берётся из копии.
static const float DUCK_FADE_MS = 1000.0f;

static float          g_duckLevel   = 0.0f;
static int32_t        g_duckTime    = 0;
static bool           g_duckTimeSet = false;
static const uint8_t* g_lastVeh     = nullptr;
static float          g_lastVehPos[3];

static int32_t GameTimeMs() {
    return g_gameTimeMs ? *g_gameTimeMs : (int32_t)GetTickCount();
}

// veh = машина игрока сейчас или nullptr; pos = её позиция. Возвращает уровень 0..1.
static float UpdateDuck(const uint8_t* veh, const float* pos) {
    const int32_t now = GameTimeMs();
    int32_t dt = g_duckTimeSet ? now - g_duckTime : 0;
    g_duckTime = now;
    g_duckTimeSet = true;
    // Игровое время идёт назад или прыгает только при загрузке сохранения: этот шаг не
    // считается (обычный кадр - не больше 60 мс, пауза времени не прибавляет).
    if (dt < 0 || dt > 1000) dt = 0;
    const float step = (float)dt / DUCK_FADE_MS;
    if (veh) {
        g_lastVeh = veh;
        g_lastVehPos[0] = pos[0]; g_lastVehPos[1] = pos[1]; g_lastVehPos[2] = pos[2];
        g_duckLevel = g_duckLevel + step < 1.0f ? g_duckLevel + step : 1.0f;
    } else {
        g_duckLevel = g_duckLevel - step > 0.0f ? g_duckLevel - step : 0.0f;
    }
    return g_duckLevel;
}

// Свои взрывы не приглушаются. Снаряд танка или ракета Hunter и Hydra взрывается там, куда
// попал, обычно дальше DUCK_FAR, и источник звука - не машина игрока, а объект взрыва. Раньше
// такой звук приглушался по расстоянию, как далёкий звук мира, и при малом WorldVolume свой
// выстрел танка было почти не слышно. Чужие взрывы приглушаются по расстоянию, как раньше.
// Свой взрыв - тот, у которого создатель (CExplosion::m_pCreator, +0x18) - игрок или его
// машина. Игра записывает его сама (сверено по exe 1.0 всех трёх игр): выстрел танка -
// FindPlayerPed(), ракеты - тот, кто их выпустил (Hunter и Hydra - сама машина), машина,
// взорванная игроком, - игрок. Массив взрывов CExplosion (позиция +4, создатель +0x18):
//   III: gaExplosion  0x64E208, 48 по 0x3C, активен +0x24;
//   VC:  gaExplosion  0x780C88, 48 по 0x38, активен +0x24;
//   SA:  aExplosions  0xC88950, 16 по 0x7C, активен +0x28.
// Звук взрыва узнаётся по источнику:
//   III и VC: звуковая сущность типа AUDIOTYPE_EXPLOSION (1). Её звук ставит
//             cAudioManager::ProcessExplosions один раз, в кадр появления взрыва: позиция -
//             позиция взрыва, m_sQueueSample.m_nCounter (+0x18) - номер взрыва в массиве;
//   SA:       владелец CAESound - CExplosion::m_ExplosionAudioEntity (0xC888D0). Все звуки
//             взрыва CExplosion::AddExplosion ставит в точку взрыва (AddAudioEvent(0x81,
//             &m_vecPosition)). Громкость звука SA считается каждый кадр, а звук звучит
//             дольше, чем взрыв остаётся в массиве, поэтому точки своих взрывов мод
//             помнит RECENT_EXPLOSION_MS после того, как взрыв пропал.
static const int32_t   AUDIOTYPE_EXPLOSION = 1;
static const uintptr_t SA_EXPLOSION_AUDIO  = 0xC888D0;

struct ExplosionArray {
    uintptr_t base;                               // 0 - не задано
    uint32_t  stride, count, activeOffset;
};
static ExplosionArray g_explosions = {};

static const float EXPLOSION_MATCH = 0.5f;        // м: звук стоит в точке взрыва

static bool NearPoint(const float* a, const float* b) {
    const float dx = a[0] - b[0], dy = a[1] - b[1], dz = a[2] - b[2];
    return dx * dx + dy * dy + dz * dz <= EXPLOSION_MATCH * EXPLOSION_MATCH;
}

static const uint8_t* ExplosionAt(uint32_t i) {
    return (const uint8_t*)g_explosions.base + i * g_explosions.stride;
}

// Взрыв устроил игрок или его машина. veh и ped - только для сравнения.
static bool IsOwnExplosion(const uint8_t* e, const uint8_t* veh, const uint8_t* ped) {
    const uint8_t* creator = *(uint8_t* const*)(e + 0x18);
    return creator && (creator == veh || creator == ped);
}

// III и VC: звук взрыва номер i (m_nCounter) в точке pos.
static bool IsOwnExplosionSample(uint32_t i, const float* pos, const uint8_t* veh,
                                 const uint8_t* ped) {
    if (i >= g_explosions.count) {
        return false;
    }
    const uint8_t* e = ExplosionAt(i);
    return IsOwnExplosion(e, veh, ped) && NearPoint((const float*)(e + 4), pos);
}

// SA: звуки своих взрывов, которые ещё звучат. Звук запоминается сам (CAESound*, только для
// сравнения) вместе со своей точкой, пока его взрыв активен: все звуки взрыва AddExplosion
// создаёт сразу, а громкость каждого звука считается каждый кадр. Дальше звук свой, только
// если это тот же объект звука в той же точке. Чужой взрыв на том же месте, но в другом
// звуке, приглушается как обычно.
struct RecentExplosion {
    const void* sound;                            // nullptr - пусто
    float       pos[3];
    int32_t     time;                             // игровое время, когда звук был свой
};
static const uint32_t  RECENT_EXPLOSIONS   = 64;
static const int32_t   RECENT_EXPLOSION_MS = 10000;
static RecentExplosion g_recentExplosions[RECENT_EXPLOSIONS] = {};
static uint32_t        g_recentNext = 0;

static bool RecentAlive(const RecentExplosion& r, int32_t now) {
    const int32_t age = now - r.time;             // после загрузки время может уйти назад
    return r.sound && age >= 0 && age < RECENT_EXPLOSION_MS;
}

static void RememberExplosion(const void* sound, const float* pos, int32_t now) {
    RecentExplosion* slot = nullptr;
    for (RecentExplosion& r : g_recentExplosions) {
        if (r.sound == sound) {
            slot = &r;                            // уже помним этот звук
            break;
        }
    }
    if (!slot) {
        for (RecentExplosion& r : g_recentExplosions) {
            if (!RecentAlive(r, now)) { slot = &r; break; }
        }
    }
    if (!slot) {                                  // все заняты: вытесняется самый старый
        slot = &g_recentExplosions[g_recentNext];
        g_recentNext = (g_recentNext + 1) % RECENT_EXPLOSIONS;
    }
    slot->sound = sound;
    slot->pos[0] = pos[0];
    slot->pos[1] = pos[1];
    slot->pos[2] = pos[2];
    slot->time = now;
}

// SA: звук sound (в точке pos) - от своего взрыва.
static bool IsOwnExplosionSound(const void* sound, const float* pos, const uint8_t* veh, const uint8_t* ped) {
    const int32_t now = GameTimeMs();
    for (uint32_t i = 0; i < g_explosions.count; ++i) {
        const uint8_t* e = ExplosionAt(i);
        if (e[g_explosions.activeOffset] && IsOwnExplosion(e, veh, ped) &&
            NearPoint((const float*)(e + 4), pos)) {
            RememberExplosion(sound, pos, now);
            return true;
        }
    }
    for (const RecentExplosion& r : g_recentExplosions) {
        if (r.sound == sound && RecentAlive(r, now) && NearPoint(r.pos, pos)) {
            return true;
        }
    }
    return false;
}

// ---------- Приглушение мира (GTA III и VC) ----------
//
// Почти все звуки мира ставятся в очередь через cAudioManager::AddSampleToRequestedQueue,
// которая берёт уже заполненный m_sQueueSample. В начало этой функции ставится переход
// на вставку, которая, пока игрок в транспорте, уменьшает громкость сэмпла
// (m_nEmittingVolume и m_nVolume) по правилам выше. 2D-звуки (меню) не трогаются.
// Владелец звука: cAudioManager::ProcessEntity пишет номер звукового объекта в
// m_sQueueSample.m_nEntityIndex, объекты лежат в m_asAudioEntities (шаг 0x28):
//   +0 m_nType (0 = AUDIOTYPE_PHYSICAL, тогда +4 - CEntity*), +8 m_bIsUsed.
// Тип сущности: CEntity+0x50 & 7 (2 = машина).
// Поля одинаковые в III и VC (проверено по дизассемблеру exe 1.0):
//   this+0x14  m_sQueueSample.m_nEntityIndex
//   this+0x21  m_sQueueSample.m_bIs2D
//   this+0x2C  m_sQueueSample.m_nVolume
//   this+0x40  m_sQueueSample.m_nEmittingVolume
//   this+0x50  m_sQueueSample.m_vecPos
//   veh+0x34   позиция машины (CPlaceable::m_matrix.pos)
// Разное: m_asAudioEntities в this+0x1DC8 (III, 200 шт.) и this+0x1F10 (VC, 250 шт.).

static uintptr_t g_findPlayerVehicle = 0;
static uintptr_t g_findPlayerPed     = 0;
static uint32_t  g_audioEntities     = 0; // смещение m_asAudioEntities в cAudioManager
static int32_t   g_audioEntityCount  = 0;

extern "C" __attribute__((fastcall)) void DuckWorld(uint8_t* am) __asm__("dpe_duck_world");
extern "C" __attribute__((fastcall)) void DuckWorld(uint8_t* am) {
    const uint32_t world = g_worldVolume;
    if (world >= 100) {
        return;
    }
    uint8_t* cur = ((FindPlayerVehicleFn)g_findPlayerVehicle)();
    const float level = UpdateDuck(cur, cur ? (const float*)(cur + 0x34) : nullptr);
    if (level <= 0.0f || am[0x21]) {
        return;
    }
    const uint8_t* veh = g_lastVeh;      // только для сравнения
    const float* vehPos = g_lastVehPos;
    const uint8_t* ped = ((uint8_t*(__cdecl*)())g_findPlayerPed)();
    float factor = -1.0f; // ещё не решено
    const int32_t idx = *(const int32_t*)(am + 0x14);
    if (idx >= 0 && idx < g_audioEntityCount) {
        const uint8_t* ae = am + g_audioEntities + (uint32_t)idx * 0x28;
        if (ae[8] && *(const int32_t*)ae == AUDIOTYPE_EXPLOSION &&
            IsOwnExplosionSample(*(const uint32_t*)(am + 0x18), (const float*)(am + 0x50),
                                 veh, ped)) {
            return;                               // свой взрыв
        }
        // занят, активен (как проверяет ProcessEntity) и AUDIOTYPE_PHYSICAL: тогда +4 -
        // живая сущность, которую игра в этом же кадре сама читает в ProcessPhysical
        if (ae[8] && ae[9] && *(const int32_t*)ae == 0) {
            const uint8_t* ent = *(uint8_t* const*)(ae + 4);
            if (ent == veh || ent == ped) {
                return;                           // своя машина или сам игрок
            }
            if (ent && (ent[0x50] & 7) == 2) {
                factor = 1.0f;                    // чужая машина: всегда
            }
        }
    }
    if (factor < 0.0f) {
        factor = DuckByDistance((const float*)(am + 0x50), vehPos);
    }
    factor *= level;
    // world..100 процентов: 100 рядом, world далеко и у чужих машин
    const uint32_t pct = 100 - (uint32_t)((float)(100 - world) * factor + 0.5f);
    am[0x40] = (uint8_t)(am[0x40] * pct / 100);
    am[0x2C] = (uint8_t)(am[0x2C] * pct / 100);
}

// Начало AddSampleToRequestedQueue переносится во вставку, после неё возврат назад.
extern "C" {
    uintptr_t dpe_iii_queue_back __asm__("dpe_iii_queue_back") = 0x57B077;
    uintptr_t dpe_vc_queue_back  __asm__("dpe_vc_queue_back")  = 0x5F7568;
}
extern "C" void IIIQueueStub() __asm__("dpe_iii_queue_stub");
extern "C" void VcQueueStub()  __asm__("dpe_vc_queue_stub");
__asm__(
    ".text\n"
    ".globl dpe_iii_queue_stub\n"
    "dpe_iii_queue_stub:\n"
    "    pushal\n"
    "    call   dpe_duck_world\n"        // ecx = this
    "    popal\n"
    "    pushl  %ebx\n"                  // оригинал 0x57B070:
    "    pushl  %ebp\n"
    "    movl   %ecx, %ebp\n"
    "    subl   $8, %esp\n"
    "    jmp    *dpe_iii_queue_back\n"
    ".globl dpe_vc_queue_stub\n"
    "dpe_vc_queue_stub:\n"
    "    pushal\n"
    "    call   dpe_duck_world\n"
    "    popal\n"
    "    pushl  %ebx\n"                  // оригинал 0x5F7560:
    "    pushl  %esi\n"
    "    movl   %ecx, %ebx\n"
    "    pushl  %ebp\n"
    "    subl   $0x18, %esp\n"
    "    jmp    *dpe_vc_queue_back\n"
);

// Если начало функции уже занял переходом на свою вставку другой мод, наша вставка встаёт
// перед ним: приглушает и переходит на его вставку (а та выполнит перенесённое начало
// функции и вернётся в игру). Стек и регистры при этом как на входе в функцию.
extern "C" {
    uintptr_t dpe_queue_chain_next __asm__("dpe_queue_chain_next") = 0;
}
extern "C" void QueueChainStub() __asm__("dpe_queue_chain_stub");
__asm__(
    ".text\n"
    ".globl dpe_queue_chain_stub\n"
    "dpe_queue_chain_stub:\n"
    "    pushal\n"
    "    call   dpe_duck_world\n"        // ecx = this
    "    popal\n"
    "    jmp    *dpe_queue_chain_next\n"
);

static bool HookQueue(uintptr_t at, const uint8_t* orig, size_t size, void* stub, const wchar_t* what) {
    if (BytesEqual(at, orig, size)) {
        return WriteJmp(at, (uintptr_t)stub, size);
    }
    if (IsReadable(at, 5) && *(const uint8_t*)at == 0xE9) {
        const uintptr_t target = at + 5 + *(const uint32_t*)(at + 1);
        if (target != (uintptr_t)stub && target != (uintptr_t)&QueueChainStub && IsExecutable(target)) {
            dpe_queue_chain_next = target;      // до записи
            if (WriteJmp(at, (uintptr_t)&QueueChainStub, 5)) {
                Msg().Put(what).Put(L": start of ").Hex((uint32_t)at).Put(L" was already hooked by another mod (")
                     .Hex((uint32_t)target).Put(L"), both work in a chain").Send();
                return true;
            }
            return false;
        }
    }
    Msg().Put(what).Put(L": code at ").Hex((uint32_t)at)
         .Put(L" differs from the 1.0 exe (another mod?), not installed").Send();
    return false;
}

static const uint8_t III_QUEUE_ORIGINAL[7] = { 0x53, 0x55, 0x89, 0xCD, 0x83, 0xEC, 0x08 };
static const uint8_t VC_QUEUE_ORIGINAL[8]  = { 0x53, 0x56, 0x89, 0xCB, 0x55, 0x83, 0xEC, 0x18 };

// ---------- Файл настроек ----------
//
// Мод читает ini сам, целиком и за один раз (снимок файла), а не отдельными вызовами
// GetPrivateProfile*:
//   - все значения берутся из одного состояния файла;
//   - если файл или секцию игры прочитать нельзя (удалены, файл занят редактором), при
//     перечитывании настройки остаются прежними, а не сбрасываются на значения по
//     умолчанию (раньше так мог включиться выключенный мод);
//   - строка списка моделей не обрезается (раньше - 16384 символа);
//   - понимает ini в UTF-16 (с BOM), UTF-8 (с BOM и без) и в кодировке Windows (ANSI);
//   - путь к .asi может быть любой длины (раньше - MAX_PATH, 260 символов).
// Правила как у GetPrivateProfile*: имена секций и ключей без учёта регистра, строки с ";"
// в начале - комментарии, при повторе берётся первая секция и первый ключ.
// Отсутствующая строка получает значение по умолчанию, а неверное значение оставляет
// прежнее (с сообщением, см. "Диагностика").

static const uint32_t PATH_CHARS = 32768;       // предел длины пути в Windows
static wchar_t g_iniPath[PATH_CHARS];            // ...\DummyPlayerEngine.ini
static wchar_t g_iniOpenPath[PATH_CHARS + 8];    // то же, для длинного пути с \\?\ в начале
static bool    g_iniPathOk = false;
static bool    g_haveIni = false;                // файл был при запуске: работает перечитывание
static const wchar_t* g_gameIniSection = nullptr;

// ...\DummyPlayerEngine.asi -> ...\DummyPlayerEngine.ini (имя без расширения -> +".ini")
static bool FindIni(HINSTANCE hinst) {
    const DWORD len = GetModuleFileNameW(hinst, g_iniPath, PATH_CHARS);
    if (len == 0 || len >= PATH_CHARS) {
        Msg().Put(L"cannot get the path of the .asi (error ").Dec((int32_t)GetLastError())
             .Put(L"), ini not read").Send();
        return false;
    }
    uint32_t sep = len;
    while (sep > 0 && g_iniPath[sep - 1] != L'\\' && g_iniPath[sep - 1] != L'/') --sep;
    uint32_t dot = len;
    while (dot > sep && g_iniPath[dot - 1] != L'.') --dot;
    const uint32_t stem = dot > sep ? dot - 1 : len;
    if (stem + 5 > PATH_CHARS) {
        Msg().Put(L"path of the .asi is too long, ini not read").Send();
        return false;
    }
    g_iniPath[stem] = L'.'; g_iniPath[stem + 1] = L'i'; g_iniPath[stem + 2] = L'n';
    g_iniPath[stem + 3] = L'i'; g_iniPath[stem + 4] = 0;
    const uint32_t n = stem + 4;

    // Длинный путь открывается только в форме \\?\C:\... или \\?\UNC\сервер\...
    const bool prefixed = n >= 4 && g_iniPath[0] == L'\\' && g_iniPath[1] == L'\\' &&
                          (g_iniPath[2] == L'?' || g_iniPath[2] == L'.') && g_iniPath[3] == L'\\';
    uint32_t k = 0;
    if (!prefixed && n >= MAX_PATH - 1) {
        const bool unc = g_iniPath[0] == L'\\' && g_iniPath[1] == L'\\';
        const wchar_t* pre = unc ? L"\\\\?\\UNC" : L"\\\\?\\";
        while (*pre) g_iniOpenPath[k++] = *pre++;
        for (uint32_t i = unc ? 1 : 0; i < n; ++i) {
            g_iniOpenPath[k++] = g_iniPath[i] == L'/' ? L'\\' : g_iniPath[i];
        }
    } else {
        for (uint32_t i = 0; i < n; ++i) g_iniOpenPath[k++] = g_iniPath[i];
    }
    g_iniOpenPath[k] = 0;
    return true;
}

enum IniRead { INI_OK, INI_MISSING, INI_BUSY, INI_FAILED };

static wchar_t* g_iniText = nullptr;  // текст файла (в куче процесса), пока идёт разбор
static uint32_t g_iniLen = 0;
static DWORD    g_iniError = 0;
static const uint32_t INI_MAX_BYTES = 8 * 1024 * 1024;

static void FreeIniText() {
    if (g_iniText) {
        HeapFree(GetProcessHeap(), 0, g_iniText);
        g_iniText = nullptr;
    }
    g_iniLen = 0;
}

static bool AllocText(uint32_t chars) {
    g_iniText = (wchar_t*)HeapAlloc(GetProcessHeap(), 0, ((SIZE_T)chars + 1) * sizeof(wchar_t));
    g_iniLen = 0;
    return g_iniText != nullptr;
}

// Байты файла -> текст. BOM UTF-16 LE/BE и UTF-8; без BOM - UTF-16 LE, если второй байт 0,
// иначе UTF-8, если байты им подходят, иначе кодировка Windows (ANSI).
static bool DecodeIni(const uint8_t* raw, uint32_t size) {
    if (size >= 2 && ((raw[0] == 0xFF && raw[1] == 0xFE) || (raw[0] == 0xFE && raw[1] == 0xFF) ||
                      (raw[0] != 0 && raw[1] == 0))) {
        const bool bom = raw[0] == 0xFF || raw[0] == 0xFE;
        const bool be = raw[0] == 0xFE;
        const uint32_t from = bom ? 2 : 0;
        const uint32_t count = (size - from) / 2;
        if (!AllocText(count)) return false;
        for (uint32_t i = 0; i < count; ++i) {
            const uint8_t a = raw[from + 2 * i], b = raw[from + 2 * i + 1];
            g_iniText[i] = (wchar_t)(be ? (a << 8 | b) : (b << 8 | a));
        }
        g_iniLen = count;
        g_iniText[count] = 0;
        return true;
    }
    uint32_t from = 0;
    if (size >= 3 && raw[0] == 0xEF && raw[1] == 0xBB && raw[2] == 0xBF) from = 3;
    const int bytes = (int)(size - from);
    if (bytes == 0) {
        if (!AllocText(0)) return false;
        g_iniText[0] = 0;
        return true;
    }
    UINT cp = CP_UTF8;
    int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (LPCCH)(raw + from), bytes, nullptr, 0);
    if (count <= 0) {
        cp = CP_ACP;
        count = MultiByteToWideChar(CP_ACP, 0, (LPCCH)(raw + from), bytes, nullptr, 0);
    }
    if (count <= 0 || !AllocText((uint32_t)count)) return false;
    count = MultiByteToWideChar(cp, 0, (LPCCH)(raw + from), bytes, g_iniText, count);
    if (count <= 0) {
        FreeIniText();
        return false;
    }
    g_iniLen = (uint32_t)count;
    g_iniText[count] = 0;
    return true;
}

// Весь файл за один раз. Если пока он читался, размер или время записи поменялись (его как
// раз сохраняет редактор), снимок не годится: INI_BUSY.
static IniRead ReadIniText() {
    FreeIniText();
    g_iniError = 0;
    HANDLE h = CreateFileW(g_iniOpenPath, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        g_iniError = GetLastError();
        if (g_iniError == ERROR_FILE_NOT_FOUND || g_iniError == ERROR_PATH_NOT_FOUND) return INI_MISSING;
        if (g_iniError == ERROR_SHARING_VIOLATION || g_iniError == ERROR_LOCK_VIOLATION) return INI_BUSY;
        return INI_FAILED;
    }
    IniRead result = INI_FAILED;
    uint8_t* raw = nullptr;
    LARGE_INTEGER size1, size2;
    FILETIME time1, time2;
    if (!GetFileSizeEx(h, &size1) || !GetFileTime(h, nullptr, nullptr, &time1)) {
        g_iniError = GetLastError();
    } else if (size1.QuadPart > INI_MAX_BYTES) {
        g_iniError = ERROR_FILE_TOO_LARGE;
    } else {
        const DWORD size = (DWORD)size1.QuadPart;
        raw = (uint8_t*)HeapAlloc(GetProcessHeap(), 0, (SIZE_T)size + 4);
        DWORD got = 0;
        bool ok = raw != nullptr;
        bool shrank = false;
        while (ok && got < size) {
            DWORD r = 0;
            if (!ReadFile(h, raw + got, size - got, &r, nullptr)) {
                ok = false;
            } else if (r == 0) {
                ok = false;
                shrank = true;                     // файл стал короче, пока читался
            } else {
                got += r;
            }
        }
        if (shrank) {
            result = INI_BUSY;
        } else if (!ok) {
            g_iniError = raw ? GetLastError() : ERROR_NOT_ENOUGH_MEMORY;
        } else if (!GetFileSizeEx(h, &size2) || !GetFileTime(h, nullptr, nullptr, &time2)) {
            g_iniError = GetLastError();
        } else if (size2.QuadPart != size1.QuadPart || time1.dwLowDateTime != time2.dwLowDateTime ||
                   time1.dwHighDateTime != time2.dwHighDateTime) {
            result = INI_BUSY;
        } else if (DecodeIni(raw, size)) {
            result = INI_OK;
        } else {
            g_iniError = ERROR_NO_UNICODE_TRANSLATION;
        }
    }
    CloseHandle(h);
    if (raw) HeapFree(GetProcessHeap(), 0, raw);
    return result;
}

static bool IsBlank(wchar_t c) { return c == L' ' || c == L'\t' || c == 0xFEFF; }

static wchar_t Upper(wchar_t c) {
    return (c >= L'a' && c <= L'z') ? (wchar_t)(c - L'a' + L'A') : c;
}

// s[0..n) совпадает с name без учёта регистра (латиница)
static bool SameName(const wchar_t* s, uint32_t n, const wchar_t* name) {
    uint32_t i = 0;
    for (; i < n && name[i]; ++i) {
        if (Upper(s[i]) != Upper(name[i])) return false;
    }
    return i == n && !name[i];
}

// Следующая строка текста: [*b, *e) без пробелов по краям; pos - начало следующей строки.
static bool NextLine(uint32_t* pos, uint32_t end, uint32_t* b, uint32_t* e) {
    if (*pos >= end) return false;
    uint32_t p = *pos;
    *b = p;
    while (p < end && g_iniText[p] != L'\n' && g_iniText[p] != L'\r') ++p;
    *e = p;
    if (p < end && g_iniText[p] == L'\r') ++p;
    if (p < end && g_iniText[p] == L'\n') ++p;
    *pos = p;
    while (*b < *e && IsBlank(g_iniText[*b])) ++*b;
    while (*e > *b && IsBlank(g_iniText[*e - 1])) --*e;
    return true;
}

struct IniSection {
    bool     found;
    uint32_t from, to; // строки секции (после заголовка до следующего заголовка)
};

static IniSection FindSection(const wchar_t* name) {
    IniSection s = {false, 0, 0};
    uint32_t pos = 0, b, e;
    while (NextLine(&pos, g_iniLen, &b, &e)) {
        if (b == e || g_iniText[b] != L'[') continue;
        if (s.found) {
            s.to = b;                              // следующая секция
            return s;
        }
        uint32_t close = b + 1;
        while (close < e && g_iniText[close] != L']') ++close;
        uint32_t nb = b + 1, ne = close;
        while (nb < ne && IsBlank(g_iniText[nb])) ++nb;
        while (ne > nb && IsBlank(g_iniText[ne - 1])) --ne;
        if (close < e && SameName(g_iniText + nb, ne - nb, name)) {
            s.found = true;
            s.from = pos;
        }
    }
    s.to = g_iniLen;
    return s;
}

// Значение ключа key в секции (без пробелов по краям и без кавычек вокруг) или false.
static bool GetValue(const IniSection& sec, const wchar_t* key, const wchar_t** v, uint32_t* n) {
    if (!sec.found) return false;
    uint32_t pos = sec.from, b, e;
    while (NextLine(&pos, sec.to, &b, &e)) {
        if (b == e || g_iniText[b] == L';') continue;
        uint32_t eq = b;
        while (eq < e && g_iniText[eq] != L'=') ++eq;
        if (eq == e) continue;
        uint32_t ke = eq;
        while (ke > b && IsBlank(g_iniText[ke - 1])) --ke;
        if (!SameName(g_iniText + b, ke - b, key)) continue;
        uint32_t vb = eq + 1;
        while (vb < e && IsBlank(g_iniText[vb])) ++vb;
        uint32_t ve = e;
        if (ve - vb >= 2 && g_iniText[vb] == L'"' && g_iniText[ve - 1] == L'"') { ++vb; --ve; }
        *v = g_iniText + vb;
        *n = ve - vb;
        return true;
    }
    return false;
}

// Целое в начале значения: "200", "-5", "60%", "200 ; громче" (как GetPrivateProfileInt).
// *junk - после числа есть что-то, кроме пробелов, "%" и комментария.
static bool ParseIntValue(const wchar_t* v, uint32_t n, int32_t* out, bool* junk) {
    uint32_t i = 0;
    bool neg = false;
    if (i < n && (v[i] == L'+' || v[i] == L'-')) neg = v[i++] == L'-';
    const uint32_t digits = i;
    int32_t x = 0;
    while (i < n && v[i] >= L'0' && v[i] <= L'9') {
        if (x < 100000000) x = x * 10 + (int32_t)(v[i] - L'0');
        ++i;
    }
    if (i == digits) return false;
    while (i < n && (IsBlank(v[i]) || v[i] == L'%')) ++i;
    *junk = i < n && v[i] != L';';
    *out = neg ? -x : x;
    return true;
}

// Текст значения для сообщения (не длиннее 40 символов).
static Msg& PutValue(Msg& m, const wchar_t* v, uint32_t n) {
    return m.Put(L"\"").Put(v, n < 40 ? n : 40).Put(n > 40 ? L"...\"" : L"\"");
}

// 1/0, а также true/false, yes/no, on/off. Нет строки - def, неверное значение - прежнее.
__attribute__((noinline)) static void ReadFlag(const IniSection& sec, const wchar_t* key, bool def, bool* value) {
    const wchar_t* v;
    uint32_t n;
    if (!GetValue(sec, key, &v, &n)) {
        *value = def;
        return;
    }
    uint32_t w = 0;
    while (w < n && !IsBlank(v[w]) && v[w] != L';') ++w;
    static const struct { const wchar_t* name; bool on; } words[] = {
        { L"true", true }, { L"yes", true }, { L"on", true },
        { L"false", false }, { L"no", false }, { L"off", false },
    };
    for (const auto& word : words) {
        if (SameName(v, w, word.name)) {
            *value = word.on;
            return;
        }
    }
    int32_t x;
    bool junk;
    if (ParseIntValue(v, n, &x, &junk)) {
        *value = x != 0;
        if (junk) {
            Msg m;
            m.Put(key).Put(L"=");
            PutValue(m, v, n).Put(L": read as ").Dec(x != 0).Send();
        }
        return;
    }
    Msg m;
    m.Put(key).Put(L"=");
    PutValue(m, v, n).Put(L" is not 0 or 1, keeping ").Dec(*value).Send();
}

// Проценты 0..max. Нет строки - def, неверное значение - прежнее, вне диапазона - к границе.
__attribute__((noinline)) static void ReadPercent(const IniSection& sec, const wchar_t* key, uint32_t def, uint32_t max, uint32_t* value) {
    const wchar_t* v;
    uint32_t n;
    if (!GetValue(sec, key, &v, &n)) {
        *value = def;
        return;
    }
    int32_t x;
    bool junk;
    if (!ParseIntValue(v, n, &x, &junk)) {
        Msg m;
        m.Put(key).Put(L"=");
        PutValue(m, v, n).Put(L" is not a number, keeping ").Dec((int32_t)*value).Send();
        return;
    }
    const int32_t clamped = x < 0 ? 0 : x > (int32_t)max ? (int32_t)max : x;
    if (clamped != x || junk) {
        Msg m;
        m.Put(key).Put(L"=");
        PutValue(m, v, n).Put(L": using ").Dec(clamped).Put(L" (allowed 0..").Dec((int32_t)max).Put(L")").Send();
    }
    *value = (uint32_t)clamped;
}

// Список моделей. Нет строки - def.
__attribute__((noinline)) static void ReadModelList(const IniSection& sec, const wchar_t* key, const wchar_t* def, uint8_t* bits) {
    const wchar_t* v;
    uint32_t n;
    if (!GetValue(sec, key, &v, &n)) {
        v = def;
        n = WLen(def);
    }
    ParseModelList(v, n, bits, key);
}

// ---------- Клавиши (ReloadKey) ----------
//
// Клавиша читается из состояния клавиатуры игры (CKeyboardState), одинакового в III, VC
// и SA (размер 0x270, поля int16, по plugin-sdk и gta-reversed):
//   +0x000 F[12]               F1..F12
//   +0x018 standardKeys[256]   по коду символа: 'A'..'Z', 'a'..'z', '0'..'9', ' ' (пробел)
//   +0x218 esc, insert, del, home, end, pgup, pgdn, up, down, left, right, scroll, pause,
//          numlock, div, mul, sub, add, enter (Enter на цифровом блоке), decimal,
//          num1..num9, num0, back, tab, capslock, extenter (основной Enter), lshift,
//          rshift, shift, lctrl, rctrl, lalt, ralt, lwin, rwin, apps
// Номера полей ниже - в int16 от начала структуры.
enum : int {
    KB_STANDARD = 12,
    KB_ESC = KB_STANDARD + 256, KB_INSERT, KB_DELETE, KB_HOME, KB_END, KB_PGUP, KB_PGDN,
    KB_UP, KB_DOWN, KB_LEFT, KB_RIGHT, KB_SCROLL, KB_PAUSE, KB_NUMLOCK,
    KB_DIV, KB_MUL, KB_SUB, KB_ADD, KB_PADENTER, KB_DECIMAL,
    KB_NUM1, KB_NUM2, KB_NUM3, KB_NUM4, KB_NUM5, KB_NUM6, KB_NUM7, KB_NUM8, KB_NUM9, KB_NUM0,
    KB_BACK, KB_TAB, KB_CAPSLOCK, KB_ENTER, KB_LSHIFT, KB_RSHIFT, KB_SHIFT,
    KB_LCTRL, KB_RCTRL, KB_LALT, KB_RALT, KB_LWIN, KB_RWIN, KB_APPS,
    KB_COUNT
};
static_assert(KB_ESC * 2 == 0x218 && KB_NUM0 * 2 == 0x252 && KB_COUNT * 2 == 0x270, "CKeyboardState layout");

// Код клавиши Windows -> номер поля CKeyboardState, -1 = такой клавиши в игре нет.
// У букв второе поле (строчная) - номер + 32, см. GameKeyDown.
static int KeyField(int vk) {
    if (vk >= VK_F1 && vk <= VK_F12) return vk - VK_F1;
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9') || vk == VK_SPACE) return KB_STANDARD + vk;
    if (vk >= VK_NUMPAD1 && vk <= VK_NUMPAD9) return KB_NUM1 + (vk - VK_NUMPAD1);
    switch (vk) {
    case VK_ESCAPE:   return KB_ESC;
    case VK_INSERT:   return KB_INSERT;
    case VK_DELETE:   return KB_DELETE;
    case VK_HOME:     return KB_HOME;
    case VK_END:      return KB_END;
    case VK_PRIOR:    return KB_PGUP;
    case VK_NEXT:     return KB_PGDN;
    case VK_UP:       return KB_UP;
    case VK_DOWN:     return KB_DOWN;
    case VK_LEFT:     return KB_LEFT;
    case VK_RIGHT:    return KB_RIGHT;
    case VK_SCROLL:   return KB_SCROLL;
    case VK_PAUSE:    return KB_PAUSE;
    case VK_NUMLOCK:  return KB_NUMLOCK;
    case VK_DIVIDE:   return KB_DIV;
    case VK_MULTIPLY: return KB_MUL;
    case VK_SUBTRACT: return KB_SUB;
    case VK_ADD:      return KB_ADD;
    case VK_DECIMAL:  return KB_DECIMAL;
    case VK_NUMPAD0:  return KB_NUM0;
    case VK_BACK:     return KB_BACK;
    case VK_TAB:      return KB_TAB;
    case VK_CAPITAL:  return KB_CAPSLOCK;
    case VK_RETURN:   return KB_ENTER;
    case VK_LSHIFT:   return KB_LSHIFT;
    case VK_RSHIFT:   return KB_RSHIFT;
    case VK_SHIFT:    return KB_SHIFT;
    case VK_LCONTROL: return KB_LCTRL;
    case VK_RCONTROL: return KB_RCTRL;
    case VK_LMENU:    return KB_LALT;
    case VK_RMENU:    return KB_RALT;
    case VK_LWIN:     return KB_LWIN;
    case VK_RWIN:     return KB_RWIN;
    case VK_APPS:     return KB_APPS;
    default:          return -1;
    }
}

enum KeyParse { KEY_OK, KEY_OFF, KEY_BAD };

// "F7", "f12", "R", "5", "Insert", "PgDn", "Num0", "Space", "0x2D", "45" -> код клавиши
// Windows; "0" - выключено (KEY_OFF). Пустое значение - F7, как без строки. Опечатка,
// лишние слова после клавиши ("F7 F8") или клавиша, которой нет в CKeyboardState, -
// KEY_BAD: что тогда делать, решает LoadSettings, молча F7 не подставляется (клавишу
// обычно меняют, как раз чтобы уйти с F7, например из-за скрипта Chasity).
static KeyParse ParseKey(const wchar_t* s, uint32_t len, int* vk) {
    uint32_t b = 0;
    while (b < len && IsBlank(s[b])) ++b;
    s += b;
    len -= b;
    uint32_t n = 0;
    while (n < len && !IsBlank(s[n]) && s[n] != L';') ++n;
    uint32_t rest = n;
    while (rest < len && IsBlank(s[rest])) ++rest;
    if (rest < len && s[rest] != L';') {
        return KEY_BAD;                            // после клавиши что-то ещё
    }
    if (n == 0) {
        *vk = VK_F7;
        return KEY_OK;
    }
    const wchar_t c0 = Upper(s[0]);
    if (c0 == L'F' && n >= 2 && n <= 3) {
        int num = 0;
        for (uint32_t i = 1; i < n; ++i) {
            if (s[i] < L'0' || s[i] > L'9') return KEY_BAD;
            num = num * 10 + (s[i] - L'0');
        }
        if (num < 1 || num > 12) return KEY_BAD;
        *vk = VK_F1 + num - 1;
        return KEY_OK;
    }
    if (n == 1 && ((c0 >= L'A' && c0 <= L'Z') || (c0 >= L'1' && c0 <= L'9'))) {
        *vk = c0;                                  // коды букв и цифр совпадают с ASCII
        return KEY_OK;
    }
    // Цифровой блок: Num0..Num9 или NumPad0..NumPad9
    for (uint32_t prefix = 3; prefix <= 6; prefix += 3) {
        if (n == prefix + 1 && SameName(s, prefix, prefix == 3 ? L"NUM" : L"NUMPAD") &&
            s[prefix] >= L'0' && s[prefix] <= L'9') {
            *vk = VK_NUMPAD0 + (s[prefix] - L'0');
            return KEY_OK;
        }
    }
    static const struct { const wchar_t* name; int vk; } names[] = {
        { L"INSERT", VK_INSERT }, { L"INS", VK_INSERT },
        { L"DELETE", VK_DELETE }, { L"DEL", VK_DELETE },
        { L"HOME", VK_HOME }, { L"END", VK_END },
        { L"PAGEUP", VK_PRIOR }, { L"PGUP", VK_PRIOR },
        { L"PAGEDOWN", VK_NEXT }, { L"PGDN", VK_NEXT },
        { L"PAUSE", VK_PAUSE }, { L"SCROLLLOCK", VK_SCROLL },
        { L"BACKSPACE", VK_BACK }, { L"TAB", VK_TAB }, { L"SPACE", VK_SPACE },
    };
    for (const auto& k : names) {
        if (SameName(s, n, k.name)) {
            *vk = k.vk;
            return KEY_OK;
        }
    }
    int value = 0;
    if (n > 2 && s[0] == L'0' && Upper(s[1]) == L'X') {
        for (uint32_t i = 2; i < n; ++i) {
            const wchar_t c = Upper(s[i]);
            int d;
            if (c >= L'0' && c <= L'9')      d = c - L'0';
            else if (c >= L'A' && c <= L'F') d = c - L'A' + 10;
            else return KEY_BAD;
            value = value * 16 + d;
            if (value > 0xFF) return KEY_BAD;
        }
    } else {
        for (uint32_t i = 0; i < n; ++i) {
            if (s[i] < L'0' || s[i] > L'9') return KEY_BAD;
            value = value * 10 + (s[i] - L'0');
            if (value > 0xFF) return KEY_BAD;
        }
    }
    if (value == 0) return KEY_OFF;
    if (KeyField(value) < 0) return KEY_BAD;
    *vk = value;
    return KEY_OK;
}

// ---------- Применение настроек ----------

struct Settings {
    bool     enabled, cars, bikes, quads, cruiseOnly, vcStyle, muscle, saEngine;
    uint32_t volume, world;   // проценты
};
// Без строки: мод включён, звук NPC везде, громкость 100, AltMuscleSound включён (в SA
// работает только с IIIVCStyleEngine), остальное выключено.
static const Settings DEFAULT_SETTINGS = { true, true, true, true, false, false, true, false, 100, 100 };
static Settings g_set = DEFAULT_SETTINGS;   // последние прочитанные значения (до Enabled)

static void ResetPlayerEngine() {
    // Пока звуковая система не запущена, канал останавливать не нужно.
    if (!g_audioManager || !g_audioManager[0]) {
        return;
    }
    ((StopChannelFn)g_stopChannel)((void*)g_sampleManager, g_audioManager[3]); // m_nActiveSamples
    *(uint8_t*)g_justEnteredCar = 1;
}

// GTA III и VC: звучит ли машина игрока veh в режиме NPC при этих настройках. Так же решают
// заглушки dpe_vc_stub и dpe_iii_stub: гольф-кар в VC всегда NPC, модель из ExceptionVehicles
// - наоборот, мотоцикл (VC: CVehicle::m_vehType, +0x29C, 5) - по Bikes, остальное - по Cars.
static const uint32_t VC_VEH_TYPE          = 0x29C;
static const int32_t  VC_VEHICLE_TYPE_BIKE = 5;
static const uint32_t VC_MODEL_CADDY       = 0xBB;

static bool PlayerCarIsNpc(const uint8_t* veh, bool cars, bool bikes, const uint8_t* exceptions) {
    const uint32_t model = *(const uint16_t*)(veh + 0x5C);
    if (g_hasBikes && model == VC_MODEL_CADDY) return true;
    const bool bike = g_hasBikes && *(const int32_t*)(veh + VC_VEH_TYPE) == VC_VEHICLE_TYPE_BIKE;
    bool npc = bike ? bikes : cars;
    if (exceptions[model >> 3] & (1u << (model & 7))) npc = !npc;
    return npc;
}

static void SaCruiseForget();
static void ReportUnavailable(bool reloading);

// Буферы для разбора. Статические, а не на стеке: стековый кадр больше 4 КБ требует
// функции проверки стека из C-рантайма, которого в моде нет. LoadSettings не вызывается
// одновременно из двух потоков (см. ниже).
static uint8_t g_newExceptions[MODEL_COUNT / 8];
static uint8_t g_newMuscle[MODEL_COUNT / 8];

__attribute__((noinline)) static void PutReadError(Msg& m, IniRead r) {
    switch (r) {
    case INI_MISSING: m.Put(L"file not found"); break;
    case INI_BUSY:    m.Put(L"file is being written, try again"); break;
    default:          m.Put(L"read error ").Dec((int32_t)g_iniError); break;
    }
}

// Читает секцию игры и применяет её целиком. При старте вызывается из DllMain, дальше
// только из игрового потока (по клавише). Возвращает, применены ли новые настройки.
static bool LoadSettings(bool reloading) {
    Settings s = reloading ? g_set : DEFAULT_SETTINGS;
    int key = reloading ? g_reloadKey : VK_F7;
    const IniRead r = g_iniPathOk ? ReadIniText() : INI_MISSING;
    IniSection sec = {false, 0, 0};
    if (r != INI_OK) {
        Msg m;
        if (reloading) {
            m.Put(L"reload: ").Put(g_iniPath).Put(L": ");
            PutReadError(m, r);
            m.Put(L"; settings unchanged").Send();
            return false;
        }
        if (g_iniPathOk) {
            m.Put(g_iniPath).Put(L": ");
            PutReadError(m, r);
            m.Put(r == INI_MISSING ? L"; defaults, ReloadKey off" : L"; defaults").Send();
        }
        g_haveIni = g_iniPathOk && r != INI_MISSING; // файл есть: F7 прочитает его позже
    } else {
        g_haveIni = true;
        sec = FindSection(g_gameIniSection);
        if (!sec.found) {
            Msg m;
            m.Put(reloading ? L"reload: " : L"").Put(L"section [").Put(g_gameIniSection).Put(L"] not found in ")
             .Put(g_iniPath).Put(reloading ? L"; settings unchanged" : L"; defaults").Send();
            if (reloading) {
                FreeIniText();
                return false;
            }
        }
    }

    ReadFlag(sec, L"Enabled", true, &s.enabled);
    ReadFlag(sec, L"Cars", true, &s.cars);
    ReadFlag(sec, L"Bikes", true, &s.bikes);
    ReadFlag(sec, L"Quads", true, &s.quads);
    ReadFlag(sec, L"CruiseControlOnly", false, &s.cruiseOnly);   // читает только SA
    ReadFlag(sec, L"IIIVCStyleEngine", false, &s.vcStyle);       // только SA
    ReadFlag(sec, L"AltMuscleSound", true, &s.muscle);
    ReadFlag(sec, L"SAStyleEngine", false, &s.saEngine);         // только III и VC
    ReadPercent(sec, L"Volume", 100, 1000, &s.volume);
    ReadPercent(sec, L"WorldVolume", 100, 100, &s.world);
    ReadModelList(sec, L"ExceptionVehicles", L"", g_newExceptions);
    ReadModelList(sec, L"AltMuscleSoundCars", g_muscleDefaultCars, g_newMuscle);

    // ReloadKey. При запуске опечатка выключает клавишу; при перечитывании остаётся
    // прежняя рабочая клавиша, а новая начинает работать со следующего нажатия.
    const wchar_t* kv = L"F7";
    uint32_t kn = 2;
    if (!GetValue(sec, L"ReloadKey", &kv, &kn)) {
        key = VK_F7;                               // нет строки: F7, как у остальных умолчаний
        kv = L"F7";
        kn = 2;
    } else {
        int vk = 0;
        const KeyParse kp = ParseKey(kv, kn, &vk);
        if (kp == KEY_OK) {
            key = vk;
        } else if (kp == KEY_OFF) {
            key = 0;
        } else {
            Msg m;
            m.Put(L"ReloadKey=");
            PutValue(m, kv, kn).Put(reloading ? L" is not a supported key, keeping the previous key"
                                              : L" is not a supported key, in-game reload is off").Send();
            if (!reloading) key = 0;
        }
    }
    FreeIniText();

    // Enabled=0: всё как без мода (звук игрока, громкость 100), но ReloadKey работает,
    // и мод можно включить обратно прямо в игре.
    const bool on = s.enabled;
    const bool cars = on && s.cars, bikes = on && s.bikes, quads = on && s.quads;
    if (!on) ClearBits(g_newExceptions);
    bool anyException = false;
    for (uint32_t i = 0; i < MODEL_COUNT / 8; ++i) anyException |= g_newExceptions[i] != 0;

    // GTA III и VC: родной звук двигателя игрока останавливается, только если машина игрока
    // действительно переходит между звуком игрока и NPC (а не при любой правке ini).
    if (reloading && !g_isSA && g_mainPatched) {
        const uint8_t* veh = ((FindPlayerVehicleFn)g_findPlayerVehicle)();
        if (veh && PlayerCarIsNpc(veh, g_cars, g_bikes, dpe_exceptions) !=
                   PlayerCarIsNpc(veh, cars, bikes, g_newExceptions)) {
            ResetPlayerEngine();
            ResetSaEngine();
        }
    }
    if (reloading && (on && s.saEngine) != (dpe_saengine != 0)) {
        ResetSaEngine();
    }

    CopyBits(dpe_exceptions, g_newExceptions);
    CopyBits(g_muscleModels, g_newMuscle);
    g_set = s;
    g_haveExceptions = anyException;
    g_cars       = cars;
    g_bikes      = bikes;
    g_quads      = quads;
    g_cruiseOnly = on && g_isSA && s.cruiseOnly;
    g_saVcStyle  = on && g_isSA && s.vcStyle;
    dpe_volume    = on ? s.volume : 100;
    g_worldVolume = on ? s.world : 100;
    dpe_vc_cars  = cars ? 1 : 0;
    dpe_vc_bikes = bikes ? 1 : 0;
    dpe_iii_cars = cars ? 1 : 0;
    dpe_muscle   = on && s.muscle ? 1 : 0;   // в SA - только вместе с IIIVCStyleEngine
    dpe_saengine = on && s.saEngine ? 1 : 0; // читают только III и VC
    g_saVolumeDb = PercentToDb(dpe_volume);
    g_saWorldDb  = PercentToDb(g_worldVolume);

    if (reloading) {
        if (g_isSA) SaCruiseForget();             // скрипты опознаются заново
        if (key != g_reloadKey) {
            Msg m;
            if (key) {
                m.Put(L"ReloadKey=");
                PutValue(m, kv, kn).Put(L" works from the next press").Send();
            } else {
                m.Put(L"ReloadKey=0: in-game reload is off until the game is restarted").Send();
            }
        }
        g_reloadKey = key;
        Msg().Put(L"settings reloaded from [").Put(g_gameIniSection).Put(L"] in ").Put(g_iniPath).Send();
        ReportUnavailable(true);
    } else {
        g_reloadKey = key;
    }
    return true;
}

static void LoadConfig(HINSTANCE hinst) {
    g_iniPathOk = FindIni(hinst);
    LoadSettings(false);
    g_flexible = g_haveIni && g_reloadKey != 0;
}

// Заменяет 6 байт "mov al, [esp+N]; mov ecx, ebx" на "call stub; nop".
static bool WriteVolumeCall(uintptr_t at, void* stub) {
    uint8_t code[6];
    EncodeBranch(code, 0xE8, at, (uintptr_t)stub);
    code[5] = 0x90;
    return WriteBytes(at, code, sizeof(code));
}

// Общая часть заглушек громкости: emittingVol = min(127, emittingVol * Volume / 100).
// Адрес байта громкости в ecx. Портит eax, edx.
__asm__(
    ".text\n"
    "dpe_scale_vol:\n"
    "    movzbl (%ecx), %eax\n"
    "    imull  dpe_volume, %eax\n"
    "    pushl  %ecx\n"
    "    xorl   %edx, %edx\n"
    "    movl   $100, %ecx\n"
    "    divl   %ecx\n"
    "    popl   %ecx\n"
    "    cmpl   $127, %eax\n"
    "    jbe    1f\n"
    "    movl   $127, %eax\n"
    "1:\n"
    "    movb   %al, (%ecx)\n"
    "    ret\n"
);

// ---------- Поиск петли в записи разгона ----------
//
// Нужен для заменённых звуков GTA III и Vice City и для всех записей разгона San Andreas.
// Ищет в записи участок 0,2-0,32 с, который можно зациклить без щелчка и скачка громкости.
//
// 1. Запись прореживается до ~5500 Гц (сумма D соседних отсчётов).
// 2. Начало петли ищется в окне LoopWindow, обычно 0,4-2,1 с (начало окна не дальше 20% записи, конец не
//    дальше 50% записи), конец петли не дальше 85% записи. Для каждой длины петли L
//    скользящим окном 2W (20 мс) считается
//    корреляция окна вокруг начала с окном вокруг конца; минус штраф за разницу громкости
//    50 мс после начала и 50 мс перед концом; минус 1, если участок тише половины
//    средней громкости записи (провалы при переключении передач).
// 3. Восемь лучших несовпадающих вариантов уточняются на полной частоте (±2D отсчётов
//    на каждом конце) той же мерой.
// Результат: начало и конец петли в отсчётах и оценка стыка (1 = идеально). Всё считается
// один раз на запись, дальше берётся из кэша. Если в первом окне хорошего стыка нет, поиск
// продолжается в следующих окнах дальше по записи (SearchLoopStep), по одному окну за кадр
// (~10-30 мс каждое), чтобы не было долгого фриза.

static double LfSqrt(double v) { __asm__("fsqrt" : "+t"(v)); return v; }
static double LfAbs(double v)  { return v < 0 ? -v : v; }

static const int32_t LF_MAX      = 32768; // прореженных отсчётов (~5,5 с)
static const int32_t LF_MAX_LAGS = 1024;
static const int32_t LF_CANDS    = 8;
static int32_t g_lfY[LF_MAX];
static int64_t g_lfC2[LF_MAX + 1];
static double  g_lfEn[LF_MAX], g_lfRa[LF_MAX], g_lfRb[LF_MAX];
static double  g_lfBestSc[LF_MAX_LAGS];
static int32_t g_lfBestS[LF_MAX_LAGS];
static uint8_t g_lfUsed[LF_MAX_LAGS];

struct LoopFound {
    uint32_t start, end; // отсчёты от начала записи
    double   score;      // корреляция стыка минус штраф за громкость
};

static int64_t LfDot(const int16_t* a, const int16_t* b, int32_t n) {
    int64_t s = 0;
    for (int32_t i = 0; i < n; ++i) s += (int32_t)a[i] * (int32_t)b[i];
    return s;
}

static int32_t LfMin(int32_t a, int32_t b) { return a < b ? a : b; }
static int32_t LfMax(int32_t a, int32_t b) { return a > b ? a : b; }

// Окно, где ищется начало петли (секунды). Обычно 0,4-2,1 с, начало окна не дальше 20%
// записи; в SA для маслкаров сначала 1,0-1,8 с ровно (exactFrom), где разгон уже громкий.
struct LoopWindow {
    double searchFrom, searchTo;
    bool   exactFrom;            // не сдвигать начало окна к 20% записи
};
static const LoopWindow LOOP_WINDOW_DEFAULT = { 0.4, 2.1, false };

static bool FindLoop(const int16_t* x, uint32_t count, uint32_t rate, LoopFound* out,
                     const LoopWindow& win = LOOP_WINDOW_DEFAULT) {
    if (rate < 4000 || rate > 96000 || count < rate / 2 || count > 0x4000000) {
        return false;
    }
    const int32_t n = (int32_t)count;
    const int32_t D = LfMax(1, (int32_t)((rate + 2750) / 5500));
    const double fd = (double)rate / D;
    const int32_t m = LfMin(n / D, LF_MAX);
    const int32_t W = LfMax(8, (int32_t)(0.01 * fd));
    const int32_t R = LfMax(1, (int32_t)(0.05 * fd));
    const int32_t s0 = LfMax(win.exactFrom ? (int32_t)(win.searchFrom * fd)
                                           : LfMin((int32_t)(win.searchFrom * fd), (int32_t)(0.2 * m)), W + R + 1);
    const int32_t s1 = LfMin((int32_t)(win.searchTo * fd), (int32_t)(0.5 * m));
    const int32_t l0 = (int32_t)(0.2 * fd), l1 = (int32_t)(0.32 * fd);
    const int32_t emax = LfMin((int32_t)(0.85 * m), m - W - R - 1);
    if (s1 <= s0 || emax - l0 <= s0 || l1 - l0 + 1 > LF_MAX_LAGS) {
        return false;
    }

    int32_t* y = g_lfY;
    int64_t* c2 = g_lfC2;
    c2[0] = 0;
    for (int32_t k = 0; k < m; ++k) {
        int32_t s = 0;
        for (int32_t j = 0; j < D; ++j) s += x[k * D + j];
        y[k] = s;
        c2[k + 1] = c2[k] + (int64_t)s * s;
    }
    const double glob2 = (double)c2[m] / m;
    for (int32_t k = 0; k < m; ++k) {
        g_lfEn[k] = (k >= W && k + W <= m) ? LfSqrt((double)(c2[k + W] - c2[k - W])) : 0.0;
        g_lfRa[k] = k + R <= m ? LfSqrt((double)(c2[k + R] - c2[k]) / R) : 0.0;
        g_lfRb[k] = k >= R ? LfSqrt((double)(c2[k] - c2[k - R]) / R) : 0.0;
    }

    // Лучшее начало для каждой длины петли.
    for (int32_t L = l0; L <= l1; ++L) {
        const int32_t idx = L - l0;
        g_lfBestSc[idx] = -1e30;
        g_lfBestS[idx]  = -1;
        g_lfUsed[idx]   = 0;
        const int32_t hi = LfMin(s1, emax - L);
        if (hi <= s0) continue;
        int64_t num = 0;
        for (int32_t k = s0 - W; k < s0 + W; ++k) num += (int64_t)y[k] * y[k + L];
        for (int32_t s = s0; s < hi; ++s) {
            if (s > s0) {
                num += (int64_t)y[s + W - 1] * y[s + W - 1 + L] - (int64_t)y[s - W - 1] * y[s - W - 1 + L];
            }
            const double d = g_lfEn[s] * g_lfEn[s + L];
            const double score = d > 0 ? (double)num / d : -1.0;
            const double a = g_lfRa[s], b = g_lfRb[s + L];
            const double pen = LfAbs(a - b) / ((a > b ? a : b) + 1.0);
            const bool quiet = (double)((c2[s + L] - c2[s]) * 4) < glob2 * L;
            const double sc = score - 0.5 * pen - (quiet ? 1.0 : 0.0);
            if (sc > g_lfBestSc[idx]) {
                g_lfBestSc[idx] = sc;
                g_lfBestS[idx]  = s;
            }
        }
    }

    // До восьми лучших вариантов, не похожих друг на друга.
    int32_t candS[LF_CANDS], candL[LF_CANDS], nc = 0;
    for (;;) {
        int32_t pick = -1;
        for (int32_t i = 0; i <= l1 - l0; ++i) {
            if (g_lfUsed[i] || g_lfBestS[i] < 0) continue;
            if (pick < 0 || g_lfBestSc[i] > g_lfBestSc[pick] ||
                (g_lfBestSc[i] == g_lfBestSc[pick] && g_lfBestS[i] < g_lfBestS[pick])) {
                pick = i;
            }
        }
        if (pick < 0) break;
        g_lfUsed[pick] = 1;
        const int32_t s = g_lfBestS[pick], L = pick + l0;
        bool distinct = true;
        for (int32_t j = 0; j < nc; ++j) {
            const int32_t ds = s - candS[j], dl = L - candL[j];
            if ((ds < 0 ? -ds : ds) <= W && (dl < 0 ? -dl : dl) <= W) distinct = false;
        }
        if (!distinct) continue;
        candS[nc] = s; candL[nc] = L;
        if (++nc == LF_CANDS) break;
    }
    if (nc == 0) return false;

    // Уточнение на полной частоте.
    const int32_t Wf = LfMax(8, (int32_t)(0.01 * rate));
    const int32_t Rf = LfMax(1, (int32_t)(0.05 * rate));
    bool found = false;
    double bestTot = 0;
    for (int32_t c = 0; c < nc; ++c) {
        const int32_t S = candS[c] * D, E = (candS[c] + candL[c]) * D;
        for (int32_t ds = -2 * D; ds <= 2 * D; ++ds) {
            const int32_t a = S + ds;
            if (a - Wf < 0 || a + Rf > n) continue;
            const double na = LfSqrt((double)LfDot(x + a - Wf, x + a - Wf, 2 * Wf));
            const double ea = LfSqrt((double)LfDot(x + a, x + a, Rf) / Rf);
            for (int32_t de = -2 * D; de <= 2 * D; ++de) {
                const int32_t b = E + de;
                if (b + Wf > n || b - Rf < 0) continue;
                const double nb = LfSqrt((double)LfDot(x + b - Wf, x + b - Wf, 2 * Wf));
                const double den = na * nb;
                const double v = den > 0 ? (double)LfDot(x + a - Wf, x + b - Wf, 2 * Wf) / den : -1.0;
                const double eb = LfSqrt((double)LfDot(x + b - Rf, x + b - Rf, Rf) / Rf);
                const double tot = v - 0.5 * LfAbs(ea - eb) / ((ea > eb ? ea : eb) + 1.0);
                if (!found || tot > bestTot) {
                    found = true;
                    bestTot = tot;
                    out->start = (uint32_t)a;
                    out->end = (uint32_t)b;
                    out->score = tot;
                }
            }
        }
    }
    return found;
}

// Минимальная оценка петли, найденной автоматически (1 = идеальный стык). У штатных записей
// всех трёх игр она 0,75-0,98, у шума около 0,2, у тишины -1.
static const double LOOP_MIN_SCORE = 0.5;

enum : uint8_t { LOOP_UNKNOWN = 0, LOOP_STOCK, LOOP_FOUND, LOOP_NONE, LOOP_SEARCHING };

// Оценка стыка a -> b (отсчёты) той же мерой, что уточнение в FindLoop: корреляция окон
// 2W вокруг концов минус штраф за разницу громкости. -1 - концы слишком близко к краю.
static double JunctionScore(const int16_t* x, uint32_t n, uint32_t rate, uint32_t a, uint32_t b) {
    const int32_t Wf = LfMax(8, (int32_t)(0.01 * rate));
    const int32_t Rf = LfMax(1, (int32_t)(0.05 * rate));
    if ((int64_t)a - Wf < 0 || (int64_t)a + Rf > n || (int64_t)b + Wf > n || (int64_t)b - Rf < 0) {
        return -1.0;
    }
    const double na = LfSqrt((double)LfDot(x + a - Wf, x + a - Wf, 2 * Wf));
    const double nb = LfSqrt((double)LfDot(x + b - Wf, x + b - Wf, 2 * Wf));
    const double den = na * nb;
    const double v = den > 0 ? (double)LfDot(x + a - Wf, x + b - Wf, 2 * Wf) / den : -1.0;
    const double ea = LfSqrt((double)LfDot(x + a, x + a, Rf) / Rf);
    const double eb = LfSqrt((double)LfDot(x + b - Rf, x + b - Rf, Rf) / Rf);
    return v - 0.5 * LfAbs(ea - eb) / ((ea > eb ? ea : eb) + 1.0);
}

// Окна поиска по порядку. SA (lateFirst): сначала начало петли на 1,0-1,8 с, где разгон
// уже громкий, потом обычное окно 0,4-2,1 с. Дальше - участки записи, начиная с 1,5, 3,0,
// 4,5 с и т.д., с окном 0,1-2,1 с от начала участка (окна перекрываются). Не больше
// LOOP_MAX_WINDOWS окон.
static const LoopWindow SA_LOOP_WINDOW_LATE = { 1.0, 1.8, true };
static const LoopWindow LOOP_WINDOW_NEXT    = { 0.1, 2.1, true };
static const uint32_t   LOOP_MAX_WINDOWS    = 16;

enum : uint8_t { WIN_FOUND, WIN_NEXT, WIN_END, WIN_FORMAT };

// Один шаг поиска: окно номер k. *best - лучшая оценка за все окна (для сообщения).
static uint8_t SearchLoopStep(const int16_t* x, uint32_t count, uint32_t rate, bool lateFirst, uint32_t k,
                              LoopFound* out, double* best) {
    if (rate < 4000 || rate > 96000 || count < rate / 2 || count > 0x4000000) {
        return WIN_FORMAT;
    }
    const uint32_t fixed = lateFirst ? 2 : 1;
    uint32_t off = 0;
    LoopWindow win = LOOP_WINDOW_DEFAULT;
    if (k == 0 && lateFirst) {
        win = SA_LOOP_WINDOW_LATE;
    } else if (k >= fixed) {
        off = (uint32_t)(1.5 * (double)(k - fixed + 1) * rate);
        if (k >= LOOP_MAX_WINDOWS || off + rate > count) {
            return WIN_END;
        }
        win = LOOP_WINDOW_NEXT;
    }
    LoopFound r = {0, 0, -2.0};
    if (FindLoop(x + off, count - off, rate, &r, win)) {
        if (r.score > *best) *best = r.score;
        if (r.score >= LOOP_MIN_SCORE) {
            out->start = r.start + off;
            out->end = r.end + off;
            out->score = r.score;
            return WIN_FOUND;
        }
    }
    return WIN_NEXT;
}

// Сообщение о результате поиска петли.
__attribute__((noinline)) static void ReportLoop(const wchar_t* what, uint32_t bank, uint8_t result, uint32_t rate,
                                                 uint32_t count, const LoopFound& r, double best) {
    Msg m;
    m.Put(what).Put(L": engine bank ").Dec((int32_t)bank).Put(L": ");
    if (result == WIN_FOUND) {
        m.Put(L"loop ").Dec((int32_t)((double)r.start * 1000.0 / rate)).Put(L"..").Dec((int32_t)((double)r.end * 1000.0 / rate))
         .Put(L" ms, score ").Dec((int32_t)(r.score * 100)).Put(L"%");
    } else if (result == WIN_FORMAT) {
        m.Put(L"recording not supported (").Dec((int32_t)rate).Put(L" Hz, ").Dec((int32_t)count)
         .Put(L" samples; need 4000..96000 Hz and at least 0.5 s), NPC sound kept");
    } else {
        m.Put(L"no seamless loop in the recording (best score ").Dec((int32_t)(best * 100))
         .Put(L"%, need 50%), NPC sound kept");
    }
    m.Send();
}

// ---------- GTA San Andreas 1.0 US ----------

static const uintptr_t SA_PLAYER_ENGINE     = 0x4FBB10; // CAEVehicleAudioEntity::ProcessPlayerVehicleEngine
static const uintptr_t SA_DUMMY_ENGINE      = 0x501480; // CAEVehicleAudioEntity::ProcessDummyVehicleEngine

enum : int32_t { SA_VEHICLE_TYPE_AUTOMOBILE = 0, SA_VEHICLE_TYPE_QUAD = 2, SA_VEHICLE_TYPE_BIKE = 9 };

// tVehicleParams (начало)
struct SaVehicleParams {
    int32_t        SpecificVehicleType;   // +0x00 eVehicleType (подтип)
    int32_t        BaseVehicleType;       // +0x04 eVehicleType
    uint8_t        IsDistCalculated;      // +0x08
    float          DistSq;                // +0x0C
    uint8_t*       Vehicle;               // +0x10 CVehicle*
    const uint8_t* Transmission;          // +0x14 cTransmission* (может быть nullptr)
    uint32_t       ModelIndexMinusOffset; // +0x18
    float          Speed;                 // +0x1C скорость вдоль машины
};
static_assert(__builtin_offsetof(SaVehicleParams, Speed) == 0x1C, "tVehicleParams layout");

typedef void(__thiscall* SaEngineFn)(void* self, SaVehicleParams* vp);
typedef void(__thiscall* SaEntityFn)(void* self);

// Смена режима на ходу. CAEVehicleAudioEntity::Service (0x502280) при посадке игрока
// водителем зовёт JustGotInVehicleAsDriver, при выходе JustGotOutOfVehicleAsDriver.
// Они переводят состояние двигателя (this+0xA9) между "игроковскими" (3..6) и
// "NPC" (0..2, 10) значениями и останавливают лишние звуки двигателя (0x4F55C0).
// Мод повторяет то же самое:
//   NPC -> игрок: JustGotIn, как при обычной посадке;
//   игрок -> NPC: JustGotOut + JustGotIn, как при выходе и посадке, чтобы звуки
//                 двигателя игрока остановились, а остальное (водитель, радио)
//                 осталось как у водителя.
static const uintptr_t SA_JUST_GOT_IN  = 0x4F5700; // CAEVehicleAudioEntity::JustGotInVehicleAsDriver
static const uintptr_t SA_JUST_GOT_OUT = 0x4FCF40; // CAEVehicleAudioEntity::JustGotOutOfVehicleAsDriver

// Места вызовов, которые перехватывает мод в San Andreas (gta_sa.exe 1.0 US, найдены по
// дизассемблеру exe). Каждое место проверяется перед патчем; если вызов уже перехватил
// другой мод, наш перехватчик вызывает его (CallSite::next), и работают оба.
static CallSite g_saEngineCalls[2] = {      // ProcessPlayerVehicleEngine из ProcessVehicle (AE_CAR, AE_BIKE)
    {0x501FD6, 0x4FBB10, nullptr}, {0x5021C2, 0x4FBB10, nullptr},
};
static CallSite g_saIdleVolCalls[5] = {     // GetVolumeForDummyIdle из ProcessDummyStateTransition
    {0x4FCA7A, 0x4F51F0, nullptr}, {0x4FCB62, 0x4F51F0, nullptr}, {0x4FCCAA, 0x4F51F0, nullptr},
    {0x4FCDBF, 0x4F51F0, nullptr}, {0x4FCE99, 0x4F51F0, nullptr},
};
static CallSite g_saRevVolCalls[5] = {      // GetVolumeForDummyRev
    {0x4FCAFE, 0x4F53D0, nullptr}, {0x4FCBAA, 0x4F53D0, nullptr}, {0x4FCC62, 0x4F53D0, nullptr},
    {0x4FCD26, 0x4F53D0, nullptr}, {0x4FCEFC, 0x4F53D0, nullptr},
};
static CallSite g_saRevFreqCalls[5] = {     // GetFrequencyForDummyRev
    {0x4FCB11, 0x4F54F0, nullptr}, {0x4FCBBD, 0x4F54F0, nullptr}, {0x4FCC75, 0x4F54F0, nullptr},
    {0x4FCD39, 0x4F54F0, nullptr}, {0x4FCF09, 0x4F54F0, nullptr},
};
static CallSite g_saIdleFreqCalls[5] = {    // GetFrequencyForDummyIdle
    {0x4FCA8D, 0x4F5310, nullptr}, {0x4FCB75, 0x4F5310, nullptr}, {0x4FCCBD, 0x4F5310, nullptr},
    {0x4FCDD2, 0x4F5310, nullptr}, {0x4FCEA6, 0x4F5310, nullptr},
};
static CallSite g_saStateCalls[2] = {       // ProcessDummyStateTransition(DUMMY_ID / DUMMY_CRZ) из ProcessDummyVehicleEngine
    {0x5015EA, 0x4FCA10, nullptr}, {0x501601, 0x4FCA10, nullptr},
};
static CallSite g_saStartSoundCalls[4] = {  // StartVehicleEngineSound из ProcessDummyStateTransition
    {0x4FCBD4, 0x4F7F20, nullptr}, {0x4FCCD4, 0x4F7F20, nullptr}, {0x4FCEBD, 0x4F7F20, nullptr},
    {0x4FCF20, 0x4F7F20, nullptr},
};
static CallSite g_saGotOutCall[1]    = {{0x502341, 0x4FCF40, nullptr}}; // JustGotOut из Service
static CallSite g_saCalcVolumeCall[1] = {{0x4F041A, 0x4EFA10, nullptr}}; // CalculateVolume из CAESoundManager::Service

// ---------- Круиз-контроль (CruiseControlOnly, San Andreas) ----------
//
// При CruiseControlOnly=1 звук NPC включается, только пока работает круиз-контроль
// одного из CLEO-скриптов ниже, иначе звук игрока. Скрипты CLEO 4 стоят в общем списке
// скриптов игры (CTheScripts::pActiveScripts, 0xA8B42C; CRunningScript: +0 следующий,
// +8 имя, +0x10 начало кода, +0x14 текущая команда, +0x3C локальные переменные 0@..31@).
// Скрипты main.scm (код в CTheScripts::ScriptSpace) пропускаются. Каждый скрипт CLEO один
// раз опознаётся по своему коду, дальше берётся из кэша.
//   CJ Pushes Pedal (vladvo, на основе Cruise Control: Reloaded от Silent): имя CJPP.
//     Флага "включено" нет: после клавиши скрипт уходит в цикл, где сам жмёт газ (пишет
//     в CPad кнопку газа). Цикл начинается с вызова CPad::GetPad (0AA7 0x53FB70) и
//     кончается выгрузкой текстур (0391; 03F0 0). Круиз включён, пока текущая команда
//     скрипта между ними.
//   Vehicle Cruise Control (Chasity): без имени, в тексте "Made By Chasity" и команда
//     0@ = 1. Круиз включён, пока 0@ = 1. Скорость он держит толчком вперёд
//     (SET_CAR_FORWARD_SPEED), газ при этом не нажат.

static const uintptr_t SA_ACTIVE_SCRIPTS = 0xA8B42C; // CTheScripts::pActiveScripts
static const uintptr_t SA_SCRIPT_SPACE   = 0xA49960; // CTheScripts::ScriptSpace
static const uint32_t  SA_SCRIPT_SPACE_SIZE = 200000 + 69000; // main.scm + миссия
static const uint32_t  SA_CRUISE_SCAN    = 0x10000;  // сколько байт кода просматривать (не дальше
                                                      // начала кода другого скрипта, см. ниже)

enum : uint8_t { CRUISE_NONE = 0, CRUISE_CJPP, CRUISE_CHASITY };

struct SaCruiseScript {
    const uint8_t* script;  // CRunningScript (только для сравнения)
    const uint8_t* code;    // начало кода
    uint32_t       check;   // хеш имени и первых байт кода: тот же ли это скрипт
    uint8_t        kind;
    uint32_t       from, to; // CJPP: участок кода круиза
};
// Кэш на 256 скриптов (6 КБ, в файле .asi места не занимает). Запущенных CLEO-скриптов
// бывает несколько десятков; если бы их было больше, чем мест, кэш вытеснял бы сам
// себя, и каждый кадр все скрипты опознавались бы заново.
static const uint32_t SA_CRUISE_CACHE = 256;
static SaCruiseScript g_saCruise[SA_CRUISE_CACHE];
static uint32_t g_saCruiseNext = 0;

static int32_t FindBytes(const uint8_t* p, uint32_t n, const uint8_t* what, uint32_t len, uint32_t from = 0) {
    for (uint32_t i = from; i + len <= n; ++i) {
        uint32_t k = 0;
        while (k < len && p[i + k] == what[k]) ++k;
        if (k == len) return (int32_t)i;
    }
    return -1;
}

static uint32_t CodeCheck(const uint8_t* script, const uint8_t* code) {
    uint32_t h = 2166136261u;
    for (int i = 0; i < 8; ++i)  h = (h ^ script[8 + i]) * 16777619u;   // имя
    for (int i = 0; i < 32; ++i) h = (h ^ code[i]) * 16777619u;
    return h;
}

// Перечитывание ini: все скрипты опознаются заново.
static void SaCruiseForget() {
    for (SaCruiseScript& e : g_saCruise) e.script = nullptr;
}

// Сколько байт кода скрипта с началом code можно просматривать: до начала кода
// ближайшего следующего в памяти запущенного скрипта (код скриптов CLEO лежит в куче
// подряд, и иначе поиск мог дойти до кода соседа и принять его за этот скрипт) и до
// конца читаемой памяти, но не больше SA_CRUISE_SCAN.
static uint32_t SaScriptCodeSpan(const uint8_t* code) {
    uintptr_t limit = (uintptr_t)code + SA_CRUISE_SCAN;
    if ((uintptr_t)code < SA_SCRIPT_SPACE && SA_SCRIPT_SPACE < limit) limit = SA_SCRIPT_SPACE;
    const uint8_t* s = *(const uint8_t* const*)SA_ACTIVE_SCRIPTS;
    for (int guard = 0; s && guard < 1024; ++guard, s = *(const uint8_t* const*)s) {
        const uintptr_t other = *(const uintptr_t*)(s + 0x10);
        if (other > (uintptr_t)code && other < limit) limit = other;
    }
    return (uint32_t)ReadableSpan((uintptr_t)code, limit - (uintptr_t)code);
}

static void SaClassifyScript(const uint8_t* script, const uint8_t* code, SaCruiseScript* e) {
    e->script = script;
    e->code = code;
    e->check = CodeCheck(script, code);
    e->kind = CRUISE_NONE;
    // Первые 32 байта читаемы (проверено перед вызовом), короткий скрипт у конца
    // выделенной памяти тоже просматривается целиком.
    const uint32_t n = SaScriptCodeSpan(code);
    char name[9];
    for (int i = 0; i < 8; ++i) {
        const char c = (char)script[8 + i];
        name[i] = (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
    }
    name[8] = 0;
    static const uint8_t getPad[]   = { 0xA7, 0x0A, 0x01, 0x70, 0xFB, 0x53, 0x00 }; // 0AA7 0x53FB70
    static const uint8_t cleanup[]  = { 0x91, 0x03, 0xF0, 0x03, 0x04, 0x00 };       // 0391; 03F0 0
    static const uint8_t chasity[]  = { 'M', 'a', 'd', 'e', ' ', 'B', 'y', ' ', 'C', 'h', 'a', 's', 'i', 't', 'y' };
    static const uint8_t setOn[]    = { 0x06, 0x00, 0x03, 0x00, 0x00, 0x04, 0x01 }; // 0006 0@ = 1
    if (name[0] == 'c' && name[1] == 'j' && name[2] == 'p' && name[3] == 'p' && name[4] == 0) {
        const int32_t a = FindBytes(code, n, getPad, sizeof(getPad));
        const int32_t b = a < 0 ? -1 : FindBytes(code, n, cleanup, sizeof(cleanup), (uint32_t)a);
        if (b > a) {
            e->kind = CRUISE_CJPP;
            e->from = (uint32_t)a;
            e->to = (uint32_t)b;
        }
    } else if (FindBytes(code, n, chasity, sizeof(chasity)) >= 0 && FindBytes(code, n, setOn, sizeof(setOn)) >= 0) {
        e->kind = CRUISE_CHASITY;
    }
}

// Работает ли сейчас круиз-контроль одного из известных скриптов.
static bool SaCruiseActive() {
    const uint8_t* s = *(const uint8_t* const*)SA_ACTIVE_SCRIPTS;
    for (int guard = 0; s && guard < 1024; ++guard, s = *(const uint8_t* const*)s) {
        const uint8_t* code = *(const uint8_t* const*)(s + 0x10);
        if (!code || ((uintptr_t)code >= SA_SCRIPT_SPACE && (uintptr_t)code < SA_SCRIPT_SPACE + SA_SCRIPT_SPACE_SIZE)) {
            continue;                                // скрипт main.scm
        }
        SaCruiseScript* e = nullptr;
        for (uint32_t i = 0; i < SA_CRUISE_CACHE; ++i) {
            if (g_saCruise[i].script == s && g_saCruise[i].code == code) {
                e = &g_saCruise[i];
                break;
            }
        }
        if (e && e->check != CodeCheck(s, code)) {
            e = nullptr;                             // на этом месте уже другой скрипт
        }
        if (!e) {
            if (!IsReadable((uintptr_t)code, 32)) continue;
            e = &g_saCruise[g_saCruiseNext];
            g_saCruiseNext = (g_saCruiseNext + 1) % SA_CRUISE_CACHE;
            SaClassifyScript(s, code, e);
        }
        if (e->kind == CRUISE_CJPP) {
            const uintptr_t ip = *(const uintptr_t*)(s + 0x14) - (uintptr_t)code;
            if (ip >= e->from && ip < e->to) return true;
        } else if (e->kind == CRUISE_CHASITY) {
            if (*(const int32_t*)(s + 0x3C) == 1) return true;   // 0@
        }
    }
    return false;
}

static void* g_saLastSelf = nullptr; // только для сравнения, не разыменовывается
static bool  g_saLastNpc  = false;
static void* g_saPlayerDummySelf = nullptr; // машина игрока, пока для неё работает NPC-двигатель

static const uintptr_t SA_DUMMY_TRANSITION = 0x4FCA10; // CAEVehicleAudioEntity::ProcessDummyStateTransition
typedef void(__thiscall* SaDummyTransitionFn)(void* self, int32_t state, float ratio, SaVehicleParams* vp);
enum : uint8_t { SA_STATE_CAR_OFF = 0, SA_STATE_DUMMY_ID = 1, SA_STATE_DUMMY_CRZ = 2, SA_STATE_RESTART = 10 };

// Смена режима на ходу без звука запуска двигателя. JustGotIn ставит CAR_OFF, и из него
// оба двигателя играют AE_START_ENGINE, поэтому:
//   игрок -> NPC: JustGotOut (из PLAYER_ID оставляет холостые и ставит DUMMY_ID, иначе
//     глушит звуки и ставит NUM_STATES), затем JustGotIn, затем состояние возвращается к
//     тому, что поставил JustGotOut: из DUMMY_ID и NUM_STATES двигатель NPC продолжает
//     без стартера;
//   NPC -> игрок: из DUMMY_CRZ или NUM_STATES двигатель NPC сначала переводится в
//     DUMMY_ID (запускаются холостые), затем JustGotIn, как при посадке в машину на
//     холостых: холостые остаются, состояние PLAYER_ID, стартера нет.
static void SaSwitchEngine(uint8_t* self, bool toNpc, SaVehicleParams* vp) {
    uint8_t& state = self[0xA9];
    if (toNpc) {
        ((SaEntityFn)SA_JUST_GOT_OUT)(self);
        const uint8_t after = state;
        ((SaEntityFn)SA_JUST_GOT_IN)(self);
        if (after == SA_STATE_DUMMY_ID || after == SA_STATE_RESTART) {
            state = after;
        }
        return;
    }
    const uint8_t* veh = *(uint8_t* const*)(self + 4);
    if ((state == SA_STATE_DUMMY_CRZ || state == SA_STATE_RESTART) && veh && (veh[0x428] & 0x10)) {
        float ratio = 0.0f;
        if (vp->Transmission) {
            const float maxVel = *(const float*)(vp->Transmission + 0x58);
            ratio = maxVel != 0.0f ? vp->Speed / maxVel : 0.0f;
            ratio = ratio < 0.0f ? -ratio : ratio;
            ratio = ratio > 1.0f ? 1.0f : ratio;
        }
        ((SaDummyTransitionFn)SA_DUMMY_TRANSITION)(self, SA_STATE_DUMMY_ID, ratio, vp);
    }
    ((SaEntityFn)SA_JUST_GOT_IN)(self);
}

// ---------- Двигатель NPC как в GTA III и Vice City (IIIVCStyleEngine, San Andreas) ----------
//
// Обратная сторона SAStyleEngine: NPC-звук машины игрока в SA устроен как у NPC в III и
// VC (cAudioManager::ProcessVehicleEngine, ветка NPC; формула сверена по дизассемблеру
// gta-vc.exe 1.0, 0x5F2260..0x5F26A7, в GTA III так же). Звуки остаются свои, из SA: петли
// холостых и оборотов из банка NPC-двигателя этой машины. Меняется то, как они играют:
//   1. Холостые или обороты - по педали газа, а не по скорости: при m_GasPedal < 0,02
//      (в том числе на заднем ходу) холостые, иначе обороты. Для этого обёрнуты два вызова
//      ProcessDummyStateTransition (DUMMY_ID и DUMMY_CRZ) из ProcessDummyVehicleEngine
//      (0x5015E0..0x501608). Смена как в VC: новый звук сразу звучит целиком (у SA он
//      плавно входит с тишины), а старый затихает за ~10 кадров, как отпущенный звук в VC,
//      а не обрывается. См. обёртки громкости ниже (SaDummyIdleVolHook, SaDummyRevVolHook).
//   2. Обороты mod (0..1) как в VC: на земле - скорость внутри текущей передачи
//      (CVehicle::m_nCurrentGear, cTransmission::m_aGears), а пока колёса буксуют (или
//      стоишь на ручнике) - больше по газу; правила трогания из VC нет, поэтому с места тон
//      низкий (см. SaComputeVcEngine); на заднем ходу - от скорости заднего хода;
//      в воздухе - по газу (CAutomobile::m_GasPedalAudioRevs, в кадр отрыва он падает
//      до 0,4, как в VC; на заднем ходу это уже делает ProcessReverseGear).
//   3. Высота оборотов как в VC: 14000 + 1200 * передача + 18000 * mod Гц (задний ход на
//      земле 14000 + 13000 * mod): внутри передачи звук растёт, при переключении вверх
//      проседает. Частота VC переводится в скорость звука SA той же подстановкой, что
//      запись разгона в III и VC: (19845 + (f - 15200) * 0,677) / 22050, то есть 0,9 на
//      первой передаче без оборотов (как Rev.FreqBase у NPC в SA) и до ~1,6 на высшей.
//      Холостые: ID.FreqBase (0,85) * (22050 + 10000 * mod) / 22050, как в VC.
//      Обёртки вызовов GetFrequencyForDummyRev и GetFrequencyForDummyIdle из
//      ProcessDummyStateTransition (по 5) возвращают эти значения (под водой * 0,7, как
//      в игре); подъём высоты при трогании у NPC SA пропадает.
//   4. Громкость оборотов как в VC: 75 + 20 * mod, с mod 0,75 - 90 (из 127), в дБ от 90.
//      Часть громкости по скорости у NPC SA (Rev: -4,5..0 дБ) убирается в обёртке
//      GetVolumeForDummyRev, остальное (поправки игры при смене звуков, под водой, с
//      прицепом, Volume) остаётся.
// Только автомобили (с квадроциклами и монстр-траками: у них те же поля CAutomobile),
// кроме гольф-кара (у него в SA свой звук). Мотоциклы звучат как NPC в SA.
// Поля (gta-reversed, plugin-sdk): CVehicle +0x36 статус (>> 3, STATUS_SIMPLE = 2),
// +0x428 флаги (бит 5 ручник), +0x42B бит 6 тонет, +0x49C m_GasPedal, +0x4B4 m_nCurrentGear.
// CAutomobile: +0x961/+0x962 ведущих колёс на земле (сейчас/в прошлом кадре), +0x964
// m_GasPedalAudioRevs (игра обновляет её каждый кадр, UpdateGasPedalAudio), +0x968
// m_WheelStates[4] (1 = буксует; 0 и 2 передние, 1 и 3 задние). cTransmission: +0
// m_aGears[6] по 12 байт (макс. скорость, переключение вверх, вниз), +0x48 привод,
// +0x58 m_MaxVelocity, +0x60 m_MaxReverseVelocity. Числа SA (0,85, 0,15, 4,5, 0,7) - из
// CAEVehicleAudioEntity::s_Config игры.

static const uintptr_t SA_DUMMY_REV_FREQ      = 0x4F54F0; // CAEVehicleAudioEntity::GetFrequencyForDummyRev
static const uintptr_t SA_DUMMY_IDLE_FREQ     = 0x4F5310; // CAEVehicleAudioEntity::GetFrequencyForDummyIdle
static const uint16_t  SA_MODEL_CADDY         = 457;

typedef float(__thiscall* SaDummyFreqFn)(void* self, float ratio, float fade);

// Обороты машины игрока в этом кадре
struct SaVcEngine {
    bool  rev;       // газ нажат: обороты (DUMMY_CRZ), иначе холостые (DUMMY_ID)
    float revSpeed;  // высота оборотов (множитель скорости звука)
    float idleRatio; // множитель к ID.FreqBase для холостых
    float revDb;     // громкость оборотов, дБ
};
static SaVcEngine g_saVc = {};
static void* g_saVcSelf   = nullptr; // машина игрока, пока для неё считается NPC-двигатель
static bool  g_saVcHooked = false;   // обёртки IIIVCStyleEngine стоят
static void* g_saAltSelf  = nullptr; // маслкар (AltMuscleSound): обороты - запись разгона

static float SaGearChangeDown(const uint8_t* tr, int gear) { return *(const float*)(tr + 12 * gear + 8); }

// То же, что ветка NPC в VC (gta-vc.exe 0x5F2260..0x5F26A7, константы 0x6B2588..0x6B282C).
static void SaComputeVcEngine(uint8_t* veh, const SaVehicleParams* vp) {
    const uint8_t* tr = vp->Transmission;
    int gear = veh[0x4B4];                              // CVehicle::m_nCurrentGear
    if (gear > 5) gear = 5;
    const bool  onGround = veh[0x961] != 0;             // ведущие колёса на земле
    const bool  simple   = (veh[0x36] & 0xF8) == 0x10;  // STATUS_SIMPLE
    const float speed    = vp->Speed;
    const float gas      = *(const float*)(veh + 0x49C); // CVehicle::m_GasPedal
    float* const gasAudio = (float*)(veh + 0x964);      // CAutomobile::m_GasPedalAudioRevs
    float mod = 0.0f;
    if (!tr) {
        mod = 0.0f;
    } else if (onGround) {
        // Пробуксовка: чем её больше, тем больше обороты идут за газом, а не за скоростью.
        float traction = 0.0f;
        const int32_t* wheel = (const int32_t*)(veh + 0x968);
        if (veh[0x428] & 0x20) {                        // ручник
            if (speed == 0.0f) {
                traction = 0.9f;
            }
        } else if (!simple) {
            switch (tr[0x48]) {                         // привод
            case '4':
                for (int i = 0; i < 4; ++i) {
                    if (wheel[i] == 1) traction += 0.05f;
                }
                break;
            case 'F':
                if (wheel[0] == 1) traction += 0.1f;
                if (wheel[2] == 1) traction += 0.1f;
                break;
            case 'R':
                if (wheel[1] == 1) traction += 0.1f;
                if (wheel[3] == 1) traction += 0.1f;
                break;
            }
        }
        const float maxVel = *(const float*)(tr + 0x58);
        if (!(maxVel > 0.0f)) {
            mod = 0.0f;
        } else if (gear != 0) {
            // Скорость внутри передачи: от скорости переключения вниз, полная за 0,4 от
            // максимальной скорости машины.
            float rel = (speed - SaGearChangeDown(tr, gear)) / maxVel * 2.5f;
            if (rel > 1.0f) rel = 1.0f;
            if (rel < 0.0f) rel = 0.0f;
            // В VC ещё есть правило трогания: пока скорость меньше переключения с 1-й на 2-ю
            // и колёса не буксуют, обороты на 70% идут за газом (traction = 0,7). Тогда
            // с места с газом звук сразу высокий, будто машина уже едет быстро. Здесь его
            // нет: на малой скорости тон низкий и растёт со скоростью.
            mod = traction * *gasAudio * 0.95f + (1.0f - traction) * rel;
        } else {
            const float maxRev = *(const float*)(tr + 0x60);
            float x = maxRev != 0.0f ? (speed - SaGearChangeDown(tr, 0)) / maxRev : 0.0f;
            x = 1.0f - (x < 0.0f ? -x : x);
            mod = x > 1.0f ? 1.0f : x;
        }
    } else {
        // В воздухе обороты за газом; в кадр отрыва газ падает до 0,4 (на заднем ходу
        // это уже сделала ProcessReverseGear).
        if (veh[0x962] && !((veh[0x428] & 0x10) && (gas < 0.0f || gear == 0))) {
            *gasAudio *= 0.4f;
        }
        mod = *gasAudio;
    }
    const float freq = gear == 0 && onGround ? 13000.0f * mod + 14000.0f
                                             : 18000.0f * mod + 14000.0f + 1200.0f * (float)gear;
    float f = 19845.0f + (freq - 15200.0f) * 0.677f;    // как для записи разгона в III и VC
    f = f < 8000.0f ? 8000.0f : f > 44000.0f ? 44000.0f : f;
    float vol = mod < 0.75f ? 75.0f + 1.3333334f * 15.0f * mod : 90.0f;
    if (vol < 1.0f) vol = 1.0f;
    g_saVc.rev       = !(gas < 0.02f);
    g_saVc.revSpeed  = f / 22050.0f;
    g_saVc.idleRatio = (22050.0f + 10000.0f * mod) / 22050.0f;
    g_saVc.revDb     = AmpToDb(vol / 90.0f);
}

// Поправка высоты под водой, как в GetFrequencyForDummyRev и GetFrequencyForDummyIdle
// (s_Config.FreqUnderwaterFactor).
static float SaUnderwaterFreq(const void* self) {
    const uint8_t* veh = *(uint8_t* const*)((const uint8_t*)self + 4);
    return veh && (veh[0x42B] & 0x40) ? 0.7f : 1.0f;
}

// Высота оборотов (у маслкара - петли из записи разгона) одна для всех машин: 0,9 с места
// и до ~1,6 на высшей передаче. Петля маслкара взята из середины разгона, где мотор уже
// раскрутился, поэтому с поднятым диапазоном (1,2-1,55) на месте она звучала как на большой
// скорости (проверено в игре 2 декабря 2026 года).
static float __fastcall SaDummyRevFreqHook(void* self, void* /*edx*/, float ratio, float fade) {
    if (self == g_saVcSelf) {
        return g_saVc.revSpeed * SaUnderwaterFreq(self);
    }
    return ((SaDummyFreqFn)NextOf(g_saRevFreqCalls, 5, __builtin_return_address(0)))(self, ratio, fade);
}

static float __fastcall SaDummyIdleFreqHook(void* self, void* /*edx*/, float ratio, float fade) {
    if (self == g_saVcSelf) {
        return 0.85f * g_saVc.idleRatio * SaUnderwaterFreq(self); // ID.FreqBase * VC
    }
    return ((SaDummyFreqFn)NextOf(g_saIdleFreqCalls, 5, __builtin_return_address(0)))(self, ratio, fade);
}

// Прибавка к GetVolumeForDummyRev: она даёт Rev.VolumeBase + 4,5 * p (p = (ratio - 0,15) /
// 0,85) плюс поправки. Часть по скорости заменяется на Rev.VolumeMax (0) + громкость VC.
static float SaVcRevVolume(void* self, float ratio) {
    if (self != g_saVcSelf) {
        return 0.0f;
    }
    float p = (ratio - 0.15f) / 0.85f;
    p = p < 0.0f ? 0.0f : p > 1.0f ? 1.0f : p;
    return 4.5f * (1.0f - p) + g_saVc.revDb;
}

// Вызовы ProcessDummyStateTransition(DUMMY_ID или DUMMY_CRZ) из ProcessDummyVehicleEngine.
static void __fastcall SaDummyTransitionHook(uint8_t* self, void* /*edx*/, int32_t state, float ratio,
                                             SaVehicleParams* vp) {
    const uint8_t s = (uint8_t)state;
    if (self == g_saVcSelf && (s == SA_STATE_DUMMY_ID || s == SA_STATE_DUMMY_CRZ)) {
        state = g_saVc.rev ? SA_STATE_DUMMY_CRZ : SA_STATE_DUMMY_ID;
        // Уходящий звук затихает за ~10 кадров в обе стороны. Из DUMMY_ID в DUMMY_ID игра
        // прибавляет к m_FadeOut (+0x240) по 0,1 за кадр, из DUMMY_CRZ в DUMMY_CRZ - по 0,05:
        // здесь прибавляется ещё 0,05.
        if (self[0xA9] == SA_STATE_DUMMY_CRZ && state == SA_STATE_DUMMY_CRZ) {
            float& fadeOut = *(float*)(self + 0x240);
            fadeOut = fadeOut + 0.05f < 1.0f ? fadeOut + 0.05f : 1.0f;
        }
    }
    ((SaDummyTransitionFn)NextOf(g_saStateCalls, 2, __builtin_return_address(0)))(self, state, ratio, vp);
}

// ---------- Маслкары в San Andreas (AltMuscleSound, только вместе с IIIVCStyleEngine) ----------
//
// Двигатель NPC держит два звука из своего банка (CAEVehicleAudioEntity::m_DummySlot):
// обороты (AE_SOUND_CAR_REV = 1, звук 0 банка) и холостые (AE_SOUND_CAR_ID = 2, звук 1).
// Двигатель игрока (ProcessPlayerVehicleEngine) играет из банка игрока в слоте 40
// (SND_BANK_SLOT_PLAYER_ENGINE_P) запись разгона (звук 0), петлю после разгона (1) и сброс
// газа (2). Громкий звук маслкаров - эта запись. Её банк игра загружает при посадке
// (JustGotInVehicleAsDriver -> EnsureSoundBankIsLoaded), в том числе в режиме NPC.
//
// С IIIVCStyleEngine машина игрока из списка AltMuscleSoundCars получает вместо петли
// оборотов NPC короткий зацикленный участок из середины записи разгона; высота и
// громкость - по передачам, как в VC (см. раздел выше), холостые - свои, NPC:
//   1. Все 4 вызова StartVehicleEngineSound (0x4F7F20) из ProcessDummyStateTransition идут
//      через обёртку. Если это машина игрока и звук - обороты, обёртка на время вызова
//      ставит m_DummySlot (+0xE0) = 40, и звук создаётся из записи разгона (тоже звук 0).
//   2. Петля. Пока звук нужен, мод правит в загруженном банке слота 40 описание записи
//      разгона (CAEBankSlot::Sounds): начало звука 0 сдвигается на начало участка, начало
//      звука 1 (в режиме NPC он не играет) - на конец участка, точка петли = 0. Дальше
//      игра всё делает сама (GetSoundBuffer, учёт времени звуков, канал DirectSound
//      повторяет весь буфер). Когда звук больше не нужен, описание возвращается как было;
//      если банк перезагрузился, правка ставится заново. Участок ищет FindLoop в самом
//      банке, один раз на банк, сначала с началом на 1,0-1,8 с записи (там разгон уже
//      громкий), поэтому подходят и заменённые звуки, в том числе wav-файлы через Mod
//      Loader (std.bank: у него общего буфера нет, и смещение слота - это сам адрес).
//      Вступления перед петлёй, как в VC, нет: канал меняет вступление на петлю по
//      реальному времени, а не по позиции, и на высоте выше 1 запись уходила бы в пустую
//      часть буфера.
//   3. Если машина, банк или настройка поменялись на ходу, звук оборотов останавливается,
//      а состояние двигателя (+0xA9) из DUMMY_CRZ переводится в NUM_STATES: в следующем
//      кадре игра сама заново запустит обороты нужным звуком.
// CAEMP3BankLoader (AEAudioHardware + 0xD98): +0 m_BankSlots (шаг 0x12D4: +0 смещение слота
// в буфере, +0x10 банк, +0x12 число звуков, +0x14 Sounds[400] по 12 байт: смещение, точка
// петли в отсчётах, частота), +0x14 m_IsInitialised, +0x1C m_Buffer (у Mod Loader 0).
// Адрес звука = m_Buffer + смещение слота + смещение звука, как в
// CAEMP3BankLoader::GetSoundBuffer (0x4E0280). Сверено по gta-reversed и gta_sa.exe 1.0 US.

static const uintptr_t SA_AUDIO_HARDWARE      = 0xB5F8B8; // CAEAudioHardware AEAudioHardware
static const uint32_t  SA_HW_BANK_LOADER      = 0xD98;    // CAEAudioHardware::m_pMP3BankLoader
static const uintptr_t SA_START_ENGINE_SOUND  = 0x4F7F20; // CAEVehicleAudioEntity::StartVehicleEngineSound
static const uintptr_t SA_CANCEL_ENGINE_SOUND = 0x4F55C0; // CAEVehicleAudioEntity::CancelVehicleEngineSound
static const int16_t   SA_SLOT_PLAYER_ENGINE  = 40;       // SND_BANK_SLOT_PLAYER_ENGINE_P
static const uint32_t  SA_BANK_SLOT_SIZE      = 0x12D4;   // CAEBankSlot
enum : int32_t { SA_SOUND_CAR_REV = 1 };                  // eVehicleEngineSoundType

// Где искать петлю: сначала 1,0-1,8 с от начала записи, если там нет хорошего стыка -
// обычное окно, потом дальше по записи (см. SearchLoopStep).

typedef void(__thiscall* SaStartEngineSoundFn)(void* self, int32_t type, float speed, float volume);
typedef void(__thiscall* SaCancelEngineSoundFn)(void* self, int32_t type);

struct SaAccelLoop {
    int16_t        bank;
    uint8_t        state;              // LOOP_SEARCHING, LOOP_FOUND или LOOP_NONE
    uint8_t        window;             // следующее окно поиска
    const uint8_t* buffer;             // запись разгона в слоте 40
    uint32_t       size, rate;         // штатный размер (байты) и частота
    uint32_t       print;              // отпечаток данных записи (PcmPrint)
    uint32_t       loopStart, loopEnd; // байты от начала записи
    double         best;               // лучшая оценка, пока идёт поиск
};
// Кэш по записи разгона. Когда он полон, записи вытесняются по кругу (раньше все банки
// после 32-го делили одну ячейку и при чередовании искали петлю заново каждый кадр).
static const uint32_t SA_LOOP_CACHE = 256;
static SaAccelLoop g_saLoops[SA_LOOP_CACHE];
static uint32_t    g_saLoopCount = 0;
static uint32_t    g_saLoopNext  = 0;

// Отпечаток записи: 16 отсчётов по всей длине. Если тот же банк с теми же размером и
// частотой загрузили заново с другими данными (заменили файл), петля ищется заново.
static uint32_t PcmPrint(const uint8_t* p, uint32_t size) {
    const uint32_t step = (size / 16) & ~1u;
    uint32_t h = 2166136261u;
    for (uint32_t i = 0; i < 16; ++i) h = (h ^ *(const uint16_t*)(p + step * i)) * 16777619u;
    return h;
}

static void* g_saAltPrevSelf = nullptr;  // только для сравнения
static bool  g_saAltPrev     = false;
static bool  g_saMuscleHooked = false;   // обёртки StartVehicleEngineSound стоят

// Правка описания записи разгона в слоте 40 (Sounds[0].смещение, Sounds[0].петля,
// Sounds[1].смещение).
struct SaSlotPatch {
    bool     active;
    int16_t  bank;
    uint32_t origStart, origNext;
    int32_t  origLoop;
    uint32_t newStart, newNext;
};
static SaSlotPatch g_saPatch = {};

static uint32_t* SaSoundOffset(uint8_t* slot, int i) { return (uint32_t*)(slot + 0x14 + 12 * i); }
static int32_t*  SaSoundLoop(uint8_t* slot, int i)   { return (int32_t*)(slot + 0x14 + 12 * i + 4); }

// Описание слота 40 и начало его данных (m_Buffer + смещение слота) или nullptr.
static uint8_t* SaPlayerEngineSlot(uintptr_t* slotData) {
    const uint8_t* loader = *(const uint8_t* const*)(SA_AUDIO_HARDWARE + SA_HW_BANK_LOADER);
    if (!loader || !loader[0x14]) {
        return nullptr;
    }
    uint8_t* slots = *(uint8_t* const*)loader;
    if (!slots) {
        return nullptr;
    }
    uint8_t* slot = slots + SA_SLOT_PLAYER_ENGINE * SA_BANK_SLOT_SIZE;
    *slotData = *(const uintptr_t*)(loader + 0x1C) + *(const uint32_t*)slot;
    return slot;
}

static bool SaPatchOnSlot(uint8_t* slot) {
    return *SaSoundOffset(slot, 0) == g_saPatch.newStart && *SaSoundOffset(slot, 1) == g_saPatch.newNext &&
           *SaSoundLoop(slot, 0) == 0;
}

// Вернуть описание записи разгона, если правка ещё на месте. Если загрузчик банков сейчас
// недоступен (slot == nullptr), правка остаётся ожидающей и снимется при следующем вызове.
static void SaRestorePatch(uint8_t* slot) {
    if (!g_saPatch.active || !slot) {
        return;
    }
    g_saPatch.active = false;
    if (slot && *(const int16_t*)(slot + 0x10) == g_saPatch.bank && SaPatchOnSlot(slot)) {
        *SaSoundOffset(slot, 0) = g_saPatch.origStart;
        *SaSoundOffset(slot, 1) = g_saPatch.origNext;
        *SaSoundLoop(slot, 0)   = g_saPatch.origLoop;
    }
}

// Петля записи разгона для машины игрока или nullptr (машины нет в списке, банк не загружен,
// петли нет). slot - описание слота 40, slotData - начало его данных.
static const SaAccelLoop* SaAltLoopFor(uint8_t* self, uint8_t* slot, uintptr_t slotData) {
    const uint8_t* veh = *(uint8_t* const*)(self + 4);
    if (!veh || !IsMuscleModel(*(const uint16_t*)(veh + 0x22))) {
        return nullptr;
    }
    const int16_t bank = *(const int16_t*)(self + 0xDE);   // m_PlayerEngineBank
    if (bank < 0 || *(const int16_t*)(slot + 0x10) != bank || *(const int16_t*)(slot + 0x12) < 2 || !slotData) {
        return nullptr;                            // банк не загружен (или в нём один звук)
    }
    // Запись - от начала звука 0 до начала звука 1; если правка стоит, берутся штатные значения.
    uint32_t start = *SaSoundOffset(slot, 0), next = *SaSoundOffset(slot, 1);
    if (g_saPatch.active && g_saPatch.bank == bank && SaPatchOnSlot(slot)) {
        start = g_saPatch.origStart;
        next = g_saPatch.origNext;
    }
    const uint8_t* buffer = (const uint8_t*)(slotData + start);
    const uint32_t size = next > start ? next - start : 0;
    const uint32_t rate = *(const uint16_t*)(slot + 0x14 + 8);
    if (size < 4) {
        return nullptr;
    }
    SaAccelLoop* c = nullptr;
    for (uint32_t i = 0; i < g_saLoopCount; ++i) {
        SaAccelLoop& e = g_saLoops[i];
        if (e.bank == bank && e.buffer == buffer && e.size == size && e.rate == rate) {
            c = &e;
            break;
        }
    }
    if (c && size >= 32 && PcmPrint(buffer, size) != c->print) {
        c->state = LOOP_SEARCHING;                 // те же банк и место, другие данные
        c->window = 0;
        c->best = -2.0;
        c->print = PcmPrint(buffer, size);
    }
    if (c && c->state != LOOP_SEARCHING) {
        return c->state == LOOP_FOUND ? c : nullptr;
    }
    if (!IsReadable((uintptr_t)buffer, size)) {
        return nullptr;                            // не запоминаем: попробуем в следующий раз
    }
    if (!c) {
        if (g_saLoopCount < SA_LOOP_CACHE) {
            c = &g_saLoops[g_saLoopCount++];
        } else {
            c = &g_saLoops[g_saLoopNext];
            g_saLoopNext = (g_saLoopNext + 1) % SA_LOOP_CACHE;
        }
        c->bank = bank;
        c->buffer = buffer;
        c->size = size;
        c->rate = rate;
        c->print = size >= 32 ? PcmPrint(buffer, size) : 0;
        c->state = LOOP_SEARCHING;
        c->window = 0;
        c->best = -2.0;
    }
    // Одно окно поиска за кадр; пока ищется, обороты звучат как у NPC.
    LoopFound r = {0, 0, 0.0};
    const uint8_t result = SearchLoopStep((const int16_t*)buffer, size / 2, rate, true, c->window++, &r, &c->best);
    if (result == WIN_NEXT) {
        return nullptr;
    }
    c->state = result == WIN_FOUND ? LOOP_FOUND : LOOP_NONE;
    if (result == WIN_FOUND) {
        c->loopStart = r.start * 2;
        c->loopEnd = r.end * 2;
    }
    ReportLoop(L"SA AltMuscleSound", (uint32_t)bank, result, rate, size / 2, r, c->best);
    return c->state == LOOP_FOUND ? c : nullptr;
}

// Вызывается каждый кадр перед двигателем машины игрока (wanted = режим NPC с
// IIIVCStyleEngine, автомобиль, AltMuscleSound=1). Ставит или снимает правку банка.
static void SaUpdateAlt(void* self, bool wanted) {
    uintptr_t slotData = 0;
    uint8_t* slot = SaPlayerEngineSlot(&slotData);
    const SaAccelLoop* alt = wanted && slot ? SaAltLoopFor((uint8_t*)self, slot, slotData) : nullptr;
    if (alt) {
        const int16_t bank = *(const int16_t*)(slot + 0x10);
        if (g_saPatch.active && (g_saPatch.bank != bank || !SaPatchOnSlot(slot))) {
            g_saPatch.active = false;              // банк перезагружен: в слоте штатное описание
        }
        if (!g_saPatch.active) {
            g_saPatch.bank = bank;
            g_saPatch.origStart = *SaSoundOffset(slot, 0);
            g_saPatch.origNext = *SaSoundOffset(slot, 1);
            g_saPatch.origLoop = *SaSoundLoop(slot, 0);
            g_saPatch.newStart = g_saPatch.origStart + alt->loopStart;
            g_saPatch.newNext = g_saPatch.origStart + alt->loopEnd;
            *SaSoundOffset(slot, 0) = g_saPatch.newStart;
            *SaSoundOffset(slot, 1) = g_saPatch.newNext;
            *SaSoundLoop(slot, 0) = 0;             // весь звук - петля
            g_saPatch.active = true;
        }
    } else {
        SaRestorePatch(slot);
    }
    const bool on = alt != nullptr;
    if (self == g_saAltPrevSelf && on != g_saAltPrev) {
        uint8_t* s = (uint8_t*)self;
        if (*(void* const*)(s + 0xE8 + 8 * SA_SOUND_CAR_REV)) {
            ((SaCancelEngineSoundFn)SA_CANCEL_ENGINE_SOUND)(self, SA_SOUND_CAR_REV);
        }
        if (s[0xA9] == SA_STATE_DUMMY_CRZ) {
            s[0xA9] = SA_STATE_RESTART;            // обороты запустятся заново
        }
    }
    g_saAltPrevSelf = self;
    g_saAltPrev = on;
    g_saAltSelf = on ? self : nullptr;             // до конца двигателя NPC в этом кадре
}

static void __fastcall SaStartEngineSoundHook(uint8_t* self, void* /*edx*/, int32_t type, float speed, float volume) {
    const SaStartEngineSoundFn next =
        (SaStartEngineSoundFn)NextOf(g_saStartSoundCalls, 4, __builtin_return_address(0));
    if (self == g_saAltSelf && (int16_t)type == SA_SOUND_CAR_REV) {
        int16_t* slot = (int16_t*)(self + 0xE0);  // m_DummySlot
        const int16_t saved = *slot;
        *slot = SA_SLOT_PLAYER_ENGINE;
        next(self, type, speed, volume);
        *slot = saved;
        return;
    }
    next(self, type, speed, volume);
}

// Выход игрока из машины (CAEVehicleAudioEntity::Service -> JustGotOutOfVehicleAsDriver).
// Дальше обработчик двигателя игрока для этой машины не вызывается, поэтому правка
// описания банка в слоте 40 снимается здесь, а не ждёт следующей машины игрока. Звук
// оборотов из записи разгона JustGotOut к этому времени уже остановил (из состояний NPC
// он глушит звуки двигателя и ставит NUM_STATES).
static void __fastcall SaGotOutHook(uint8_t* self) {
    ((SaEntityFn)g_saGotOutCall[0].next)(self);
    if (self == g_saAltPrevSelf) {
        uintptr_t slotData = 0;
        SaRestorePatch(SaPlayerEngineSlot(&slotData));
        g_saAltPrevSelf = nullptr;
        g_saAltPrev = false;
    }
}

static void __fastcall SaEngineHook(void* self, void* /*edx*/, SaVehicleParams* vp) {
    // CQuadBike наследует базовый тип автомобиля и задаёт подтип QUAD.
    const bool isQuad = vp->SpecificVehicleType == SA_VEHICLE_TYPE_QUAD ||
                        vp->BaseVehicleType == SA_VEHICLE_TYPE_QUAD;
    bool npc = isQuad ? g_quads : vp->BaseVehicleType == SA_VEHICLE_TYPE_BIKE ? g_bikes : g_cars;
    if (g_haveExceptions) {
        const uint8_t* veh = *(uint8_t* const*)((uint8_t*)self + 4); // CAEAudioEntity::m_Entity
        if (veh && IsExceptionModel(*(const uint16_t*)(veh + 0x22))) {
            npc = !npc;                     // ExceptionVehicles: наоборот
        }
    }
    if (npc && g_cruiseOnly) {
        npc = SaCruiseActive();             // CruiseControlOnly: звук NPC только на круизе
    }
    if (g_flexible || g_cruiseOnly) {
        if (self == g_saLastSelf && npc != g_saLastNpc) {
            SaSwitchEngine((uint8_t*)self, npc, vp);
        }
        g_saLastSelf = self;
        g_saLastNpc  = npc;
    }
    // IIIVCStyleEngine: только автомобили (CAutomobile, с квадроциклами), не гольф-кар.
    const bool vcStyle = npc && g_saVcStyle && g_saVcHooked &&
                         vp->BaseVehicleType == SA_VEHICLE_TYPE_AUTOMOBILE && vp->Vehicle &&
                         *(const uint16_t*)(vp->Vehicle + 0x22) != SA_MODEL_CADDY;
    if (g_saMuscleHooked) {
        // Маслкары: только с IIIVCStyleEngine и только автомобили (не квадроциклы). Вызов
        // нужен и без них: он возвращает описание банка, если правка стоит.
        SaUpdateAlt(self, vcStyle && dpe_muscle && !isQuad);
    }
    if (npc) {
        g_saPlayerDummySelf = self; // для Volume: сейчас считается NPC-звук машины игрока
        if (vcStyle) {
            SaComputeVcEngine(vp->Vehicle, vp);
            g_saVcSelf = self;
        }
        ((SaEngineFn)SA_DUMMY_ENGINE)(self, vp);
        g_saPlayerDummySelf = nullptr;
        g_saVcSelf = nullptr;
        g_saAltSelf = nullptr;
    } else {
        ((SaEngineFn)NextOf(g_saEngineCalls, 2, __builtin_return_address(0)))(self, vp);
    }
}

// ---------- Громкость в San Andreas ----------
//
// Volume: громкость NPC-звука двигателя считают CAEVehicleAudioEntity::GetVolumeForDummyIdle
// (0x4F51F0) и GetVolumeForDummyRev (0x4F53D0), обе в дБ. Их вызывают только из перехода
// состояний NPC-двигателя (0x4FCA10..0x4FCF3C, по 5 вызовов). Вызовы перенаправляются на
// обёртки, которые прибавляют g_saVolumeDb, если сейчас считается машина игрока.
//
// WorldVolume: итоговую громкость каждого звука считает CAESound::CalculateVolume (0x4EFA10),
// её вызывает только цикл CAESoundManager::Service (0x4F041A). После неё мод, пока игрок
// в транспорте, вычитает приглушение из m_fFinalVolume (+0x60) по общим правилам.
// Фронтенд-звуки (m_nEnvironmentFlags & 1, +0x56: меню, интерфейс) не трогаются.
// Владелец звука: CAEAudioEntity (+4), его CEntity (+4 у владельца); объект звука (+8).
// Указатели только сравниваются, чужая ли это машина - проверяется по пулу машин
// (SaIsVehicle). Позиция звука: +0x24.

static const uintptr_t SA_DUMMY_IDLE_VOL      = 0x4F51F0;
static const uintptr_t SA_DUMMY_REV_VOL       = 0x4F53D0;
static const uintptr_t SA_CALC_VOLUME         = 0x4EFA10; // CAESound::CalculateVolume
static const uintptr_t SA_FIND_PLAYER_VEHICLE = 0x4D9E10; // CAEAudioUtility::FindVehicleOfPlayer
static const uintptr_t SA_FIND_PLAYER_PED     = 0x56E210; // FindPlayerPed(int32 playerId = -1)
static const uintptr_t SA_FRAME_COUNTER       = 0xB7CB4C; // CTimer::m_FrameCounter
static const uint32_t* g_saReloadFrame = nullptr;

typedef float(__thiscall* SaDummyVolFn)(void* self, float a, float b);

// IIIVCStyleEngine, смена холостые/обороты как в VC: звук, который сейчас должен играть
// (обороты в DUMMY_CRZ, холостые в DUMMY_ID), сразу звучит целиком, без плавного входа SA
// (у SA он начинается с тишины). Уходящий звук затихает за ~10 кадров по 10 * lg(1 - fade),
// как обороты у SA в DUMMY_ID (fade = m_FadeOut), - как отпущенный звук в VC, который
// затихает за несколько кадров, а не обрывается.

// 10 * lg(1 - fade) дБ
static float SaReleaseDb(float fade) {
    const float x = 1.0f - fade;
    return x > 0.0f ? AmpToDb(x) * 0.5f : -100.0f;
}

static float __fastcall SaDummyIdleVolHook(void* self, void* /*edx*/, float a, float b) {
    float extra = 0.0f;
    if (self == g_saVcSelf) {
        if (((const uint8_t*)self)[0xA9] == SA_STATE_DUMMY_CRZ) {
            extra = SaReleaseDb(b);     // холостые уходят
            b = 0.0f;                   // в DUMMY_CRZ при 0 кривая SA не убавляет громкость
        } else {
            b = 1.0f;                   // холостые играют: сразу целиком
        }
    }
    float v = ((SaDummyVolFn)NextOf(g_saIdleVolCalls, 5, __builtin_return_address(0)))(self, a, b);
    if (self == g_saPlayerDummySelf) v += g_saVolumeDb;
    return v + extra;
}

static float __fastcall SaDummyRevVolHook(void* self, void* /*edx*/, float a, float b) {
    if (self == g_saVcSelf && ((const uint8_t*)self)[0xA9] == SA_STATE_DUMMY_CRZ) {
        b = 1.0f;                       // обороты играют: сразу целиком (в DUMMY_ID они уходят
    }                                   // по затуханию самой игры, 10 * lg(1 - fade))
    float v = ((SaDummyVolFn)NextOf(g_saRevVolCalls, 5, __builtin_return_address(0)))(self, a, b);
    if (self == g_saPlayerDummySelf) v += g_saVolumeDb;
    return v + SaVcRevVolume(self, a);               // IIIVCStyleEngine: громкость как в VC
}

// Это машина? Проверка только по адресу: указатель лежит внутри пула машин
// (CPools::ms_pVehiclePool, 0xB74494; элемент 0xA18 байт, как в коде игры по 0x4320C2)
// и ячейка занята. По самому указателю ничего не читается: у некоторых звуковых
// объектов SA поле "сущность" - не указатель на сущность, и чтение по нему роняло игру.
struct SaPool {
    uint8_t* objects;
    int8_t*  flags;   // старший бит = ячейка свободна
    int32_t  size;
};
static const uintptr_t SA_VEHICLE_POOL      = 0xB74494;
static const uint32_t  SA_VEHICLE_POOL_ITEM = 0xA18;

static bool SaIsVehicle(const uint8_t* p) {
    const SaPool* pool = *(SaPool* const*)SA_VEHICLE_POOL;
    if (!p || !pool || !pool->objects || !pool->flags || pool->size <= 0) {
        return false;
    }
    const uintptr_t off = (uintptr_t)p - (uintptr_t)pool->objects;
    if (off >= (uintptr_t)pool->size * SA_VEHICLE_POOL_ITEM || off % SA_VEHICLE_POOL_ITEM) {
        return false;
    }
    return pool->flags[off / SA_VEHICLE_POOL_ITEM] >= 0;
}

static void __fastcall SaCalcVolumeHook(uint8_t* sound) {
    // Запасной путь, если вызов CPad::UpdatePads уже изменён.
    // За кадр может обрабатываться много звуков, клавишу проверяем один раз.
    if (g_saReloadFrame) {
        static uint32_t lastFrame = UINT32_MAX;
        const uint32_t frame = *g_saReloadFrame;
        if (frame != lastFrame) {
            lastFrame = frame;
            CheckReloadKey();
        }
    }
    ((SaEntityFn)g_saCalcVolumeCall[0].next)(sound);
    const float duck = g_saWorldDb;
    if (duck >= 0.0f || (*(const uint16_t*)(sound + 0x56) & 1)) {
        return;
    }
    uint8_t* cur = ((uint8_t*(__cdecl*)())SA_FIND_PLAYER_VEHICLE)();
    const float* curPos = nullptr;
    if (cur) {
        const float* m = *(const float* const*)(cur + 0x14);     // CMatrix*
        curPos = m ? m + 12 : (const float*)(cur + 4);           // позиция машины
    }
    const float level = UpdateDuck(cur, curPos);
    if (level <= 0.0f) {
        return;
    }
    const uint8_t* veh = g_lastVeh;                              // только для сравнения
    uint8_t* ped = ((uint8_t*(__cdecl*)(int32_t))SA_FIND_PLAYER_PED)(-1);
    const uint8_t* owner    = *(uint8_t* const*)(sound + 4);
    if (owner == (const uint8_t*)SA_EXPLOSION_AUDIO &&
        IsOwnExplosionSound(sound, (const float*)(sound + 0x24), veh, ped)) {
        return;                                                  // свой взрыв
    }
    const uint8_t* ownerEnt = owner ? *(uint8_t* const*)(owner + 4) : nullptr;
    const uint8_t* phys     = *(uint8_t* const*)(sound + 8);
    if (ownerEnt == veh || phys == veh || (ped && (ownerEnt == ped || phys == ped))) {
        return;                                                  // своя машина или сам игрок
    }
    float factor;
    if (SaIsVehicle(ownerEnt) || SaIsVehicle(phys)) {
        factor = 1.0f;                                           // чужая машина: всегда
    } else {
        factor = DuckByDistance((const float*)(sound + 0x24), g_lastVehPos);
    }
    *(float*)(sound + 0x60) += duck * factor * level;
}

static bool IsSA10US() {
    return IsReadable(0x82457C, 4) && *(uint32_t*)0x82457C == 0x94BF;
}

static bool g_saEngineHooked = false;    // вызовы ProcessPlayerVehicleEngine идут через мод
static bool g_saVolHooked    = false;    // обёртки громкости NPC-двигателя (Volume, IIIVCStyleEngine)
static bool g_saGotOutHooked = false;    // снятие правки банка при выходе (AltMuscleSound)

// Каждая функция ставится сама по себе: если её место в коде занято чем-то непонятным,
// не включается только она (с сообщением), остальные работают. Зависимые части ставятся
// только поверх тех, от которых они зависят: громкость и IIIVCStyleEngine - поверх
// обёртки двигателя, IIIVCStyleEngine - вместе со всеми обёртками громкости, маслкары -
// поверх IIIVCStyleEngine.
static void PatchSA() {
    g_explosions = { 0xC88950, 0x7C, 16, 0x28 };            // aExplosions
    g_gameTimeMs = (const int32_t*)0xB7CB84;                 // CTimer::m_snTimeInMilliseconds
    // Volume, ExceptionVehicles, CruiseControlOnly и IIIVCStyleEngine работают через обёртку
    const bool needWrapper = g_flexible || dpe_volume != 100 || g_haveExceptions || g_cruiseOnly ||
                             g_saVcStyle;
    if (needWrapper || g_cars || g_bikes || g_quads) {
        // Напрямую на ProcessDummyVehicleEngine - только если всё включено и оба вызова
        // штатные; если один уже перехватил другой мод, через обёртку, которая для
        // звука игрока вызывает его перехватчик.
        const bool stock = CallTarget(g_saEngineCalls[0].at) == SA_PLAYER_ENGINE &&
                           CallTarget(g_saEngineCalls[1].at) == SA_PLAYER_ENGINE;
        const bool direct = !needWrapper && g_cars && g_bikes && g_quads && stock;
        const CallGroup g = { g_saEngineCalls, 2, SA_PLAYER_ENGINE,
                              direct ? SA_DUMMY_ENGINE : (uintptr_t)&SaEngineHook };
        g_saEngineHooked = HookCalls(&g, 1, L"SA engine (Cars/Bikes/Quads)");
    }

    // Обёртки громкости нужны для Volume и для смены звуков IIIVCStyleEngine. Списку
    // исключений и круизу они не нужны.
    const bool needVolume = g_flexible || dpe_volume != 100 || g_saVcStyle;
    if (g_saEngineHooked && needVolume) {
        const CallGroup g[2] = {
            { g_saIdleVolCalls, 5, SA_DUMMY_IDLE_VOL, (uintptr_t)&SaDummyIdleVolHook },
            { g_saRevVolCalls, 5, SA_DUMMY_REV_VOL, (uintptr_t)&SaDummyRevVolHook },
        };
        g_saVolHooked = HookCalls(g, 2, L"SA Volume");
    }

    // IIIVCStyleEngine: высота холостых и оборотов (по 5 вызовов в ProcessDummyStateTransition)
    // и выбор холостые/обороты (2 вызова в ProcessDummyVehicleEngine). Работает только вместе
    // с обёртками громкости: без них переход между звуками был бы как у SA, а не как в VC.
    if (g_saEngineHooked && (g_flexible || g_saVcStyle)) {
        if (!g_saVolHooked) {
            Msg().Put(L"SA IIIVCStyleEngine: not installed, it needs the Volume hooks (see above)").Send();
        } else {
            const CallGroup g[3] = {
                { g_saRevFreqCalls, 5, SA_DUMMY_REV_FREQ, (uintptr_t)&SaDummyRevFreqHook },
                { g_saIdleFreqCalls, 5, SA_DUMMY_IDLE_FREQ, (uintptr_t)&SaDummyIdleFreqHook },
                { g_saStateCalls, 2, SA_DUMMY_TRANSITION, (uintptr_t)&SaDummyTransitionHook },
            };
            g_saVcHooked = HookCalls(g, 3, L"SA IIIVCStyleEngine");
        }
    }

    // Маслкары (только вместе с IIIVCStyleEngine): 4 вызова StartVehicleEngineSound в
    // ProcessDummyStateTransition, плюс снятие правки банка при выходе из машины.
    if (g_saVcHooked && (g_flexible || dpe_muscle)) {
        const CallGroup g = { g_saStartSoundCalls, 4, SA_START_ENGINE_SOUND, (uintptr_t)&SaStartEngineSoundHook };
        g_saMuscleHooked = HookCalls(&g, 1, L"SA AltMuscleSound");
        if (g_saMuscleHooked) {
            const CallGroup out = { g_saGotOutCall, 1, SA_JUST_GOT_OUT, (uintptr_t)&SaGotOutHook };
            g_saGotOutHooked = HookCalls(&out, 1, L"SA AltMuscleSound (restore on exit)");
        }
    }

    if (g_flexible || g_worldVolume != 100) {
        const CallGroup g = { g_saCalcVolumeCall, 1, SA_CALC_VOLUME, (uintptr_t)&SaCalcVolumeHook };
        g_worldHooked = HookCalls(&g, 1, L"SA WorldVolume");
    }
}

// ---------- GTA Vice City 1.0 ----------

// Код 0x5F217F..0x5F2199 в gta-vc.exe 1.0 (esi = машина, edi = cVehicleParams*):
//   jne  0x5F21A0                 ; машина не игрока -> ветка NPC
//   movsx eax, word [esi+0x5C]    ; m_modelIndex
//   cmp  eax, 0xBB                ; MI_CADDY
//   je   0x5F21A0                 ; гольф-кар -> ветка NPC
//   fcompp                        ; <- 0x5F218C, ветка игрока
//   fcompp
//   mov  ecx, ebx
//   push esi
//   push edi
//   call 0x5F0EA0                 ; cAudioManager::ProcessPlayersVehicleEngine
static const uintptr_t VC_SITE = 0x5F217F;
static const uint8_t VC_ORIGINAL[] = {
    0x75, 0x1F,                         // jne +0x1F
    0x0F, 0xBF, 0x46, 0x5C,             // movsx eax, word ptr [esi+0x5C]
    0x3D, 0xBB, 0x00, 0x00, 0x00,       // cmp eax, 0xBB
    0x74, 0x14,                         // je +0x14
    0xDE, 0xD9, 0xDE, 0xD9,             // fcompp; fcompp
    0x89, 0xD9,                         // mov ecx, ebx
    0x56, 0x57,                         // push esi; push edi
    0xE8,                               // call ...
};
static const uintptr_t VC_CADDY_CHECK = 0x5F2181; // movsx..je, 11 байт
static const uintptr_t VC_JE          = 0x5F218A;

// Данные для заглушки (имена без декорирования, чтобы сослаться из asm)
extern "C" {
    uintptr_t dpe_vc_npc     __asm__("dpe_vc_npc")     = 0x5F21A0; // ветка NPC
    uintptr_t dpe_vc_player  __asm__("dpe_vc_player")  = 0x5F218C; // ветка игрока
}

// Заменяет "movsx eax,[esi+5C]; cmp eax,0xBB; je npc". Портит только eax и флаги,
// как и оригинал. FPU не трогает.
extern "C" void VcTypeStub() __asm__("dpe_vc_stub");
__asm__(
    ".text\n"
    ".globl dpe_vc_stub\n"
    "dpe_vc_stub:\n"
    "    movzwl 0x5c(%esi), %eax\n"      // номер модели 0..65535, вся карта dpe_exceptions
    "    cmpl   $0xbb, %eax\n"
    "    je     1f\n"                    // гольф-кар -> NPC, как в оригинале
    "    btl    %eax, dpe_exceptions\n"  // модель в ExceptionVehicles?
    "    jc     4f\n"
    "    cmpl   $5, (%edi)\n"            // params.m_VehicleType == VEHICLE_TYPE_BIKE
    "    je     2f\n"
    "    cmpb   $0, dpe_vc_cars\n"
    "    jne    1f\n"
    "    jmp    *dpe_vc_player\n"
    "2:\n"
    "    cmpb   $0, dpe_vc_bikes\n"
    "    jne    1f\n"
    "    jmp    *dpe_vc_player\n"
    "4:\n"                              // исключение: наоборот
    "    cmpl   $5, (%edi)\n"
    "    je     5f\n"
    "    cmpb   $0, dpe_vc_cars\n"
    "    je     1f\n"
    "    jmp    *dpe_vc_player\n"
    "5:\n"
    "    cmpb   $0, dpe_vc_bikes\n"
    "    je     1f\n"
    "    jmp    *dpe_vc_player\n"
    "1:\n"
    "    jmp    *dpe_vc_npc\n"
);

// Громкость. Код 0x5F273F..0x5F2752 (ветка NPC, esp+0xC = emittingVol, edi = cVehicleParams*):
//   fcompp; fcompp
//   mov  al, [esp+0xC]            ; <- 0x5F2743, заменяется на call dpe_vc_vol_stub; nop
//   mov  ecx, ebx
//   push dword [ebx+0x30]         ; дистанция
//   push dword [0x6B2668]         ; 50.0
//   push eax
//   call 0x5F7A20                 ; cAudioManager::ComputeVolume
static const uintptr_t VC_VOL_SITE = 0x5F273F;
static const uint8_t VC_VOL_ORIGINAL[] = {
    0xDE, 0xD9, 0xDE, 0xD9,             // fcompp; fcompp
    0x8A, 0x44, 0x24, 0x0C,             // mov al, [esp+0xC]
    0x89, 0xD9,                         // mov ecx, ebx
    0xFF, 0x73, 0x30,                   // push dword ptr [ebx+0x30]
};
static const uintptr_t VC_VOL_CALL = 0x5F2743;

// FindPlayerVehicle (0x4BC1E0) портит только eax и ecx, FPU-стек здесь пуст.
extern "C" void VcVolStub() __asm__("dpe_vc_vol_stub");
__asm__(
    ".text\n"
    ".globl dpe_vc_vol_stub\n"
    "dpe_vc_vol_stub:\n"
    "    pushl  %edx\n"
    "    movl   $0x4bc1e0, %eax\n"
    "    call   *%eax\n"                 // FindPlayerVehicle()
    "    testl  %eax, %eax\n"
    "    je     1f\n"
    "    cmpl   0xc(%edi), %eax\n"       // params.m_pVehicle == машина игрока?
    "    jne    1f\n"
    "    cmpw   $0xbb, 0x5c(%eax)\n"     // гольф-кар звучит как NPC и без мода, не трогаем
    "    je     1f\n"
    "    leal   0x14(%esp), %ecx\n"      // emittingVol (esp+0xC у вызывающего)
    "    call   dpe_scale_vol\n"
    "1:\n"
    "    popl   %edx\n"
    "    movzbl 0x10(%esp), %eax\n"      // mov al, [esp+0xC]
    "    movl   %ebx, %ecx\n"            // mov ecx, ebx
    "    ret\n"
);

// Маслкары (GTA III и Vice City). В ветке NPC под газом играет короткая петля оборотов
// (SFX_CAR_REV, номер в aVehicleSettings[i].m_nAccelerationSampleIndex), у которой игра
// меняет частоту. У ветки игрока (ProcessPlayersVehicleEngine) свои сэмплы, на каждый
// банк двигателя (aVehicleSettings[i] + 4) по три подряд, все в банке сэмплов 0, который
// загружен всегда:
//   VC:  банки 4..14, первый сэмпл 0x17F + 3 * (банк - 4)
//   III: банки 1..8,  первый сэмпл 0x159 + 3 * (банк - 1)
//   первый  запись разгона, играет один раз на отдельном канале
//   второй  петля после разгона
//   третий  сброс газа
// Громкий "сочный" звук маслкаров - это запись разгона. Мод ставит её машине игрока
// из списка AltMuscleSoundCars в ветке NPC вместо петли оборотов и зацикливает в ней короткий
// участок. Сэмпл не меняется при смене передачи, а частоту задаёт ветка NPC.
// Записи разгона в III и VC одни и те же: восемь банков III совпадают по размеру, частоте
// и содержимому с банками VC 14, 13, 5, 6, 7, 8, 9 и 10.
//
// Петля. У сэмпла в очереди есть точки петли (m_nLoopStart, m_nLoopEnd, в байтах от
// начала сэмпла); игра передаёт их в SetChannelLoopPoints как есть. Звук играет от
// начала до конца петли и дальше повторяет участок между точками. Для штатных записей
// точки подобраны заранее (таблица ниже): участок около 0,2-0,3 с, на концах которого
// форма волны совпадает. Размер и частота записи сверяются с таблицей игры
// (cSampleManager::m_aSamples: смещение, размер, частота, точки петли; шаг 20). Если они
// другие (звуки заменены), петлю ищет FindLoop прямо в загруженной записи: банк 0 лежит
// в памяти целиком, адрес = nSampleBankMemoryStartAddress[0] + смещение сэмпла (как
// в cSampleManager::InitialiseChannel). Если хорошей петли нет, машина звучит как NPC.
//
// Частота. Ветка NPC считает для своей петли 14000 + 1200 * передача + 18000 * обороты
// (одинаково в III и VC). Ветка игрока проигрывает запись разгона на частоте около
// 22050-28050 Гц, и вместе с ростом оборотов внутри записи высота мотора меняется
// примерно в полтора раза. Мод переводит диапазон NPC в близкий: 19845 Гц на первой
// передаче без оборотов, 32031 Гц на первой передаче на полных оборотах:
//   частота = 19845 + (частота NPC - 15200) * 0,677
// и умножает её на (частота записи / 22050): например, у банка 8 в VC запись на 11025 Гц.
//
// Вставка 1 стоит там, где ветка NPC записывает номер сэмпла под газом:
//   mov  [ebx+0x1C], eax          ; m_sQueueSample.m_nSampleIndex
//   mov  dword [ebx+0x18], 2      ; m_sQueueSample.m_nCounter
// Эти две инструкции (10 байт) заменяются на "call заглушка" и 5 nop. Внутрь заменённых
// байт никто не прыгает. FPU-стек здесь пуст, флаги не нужны. ebx = cAudioManager,
// edi = cVehicleParams*. Частота лежит в ebp (VC, 0x5F2886) или в [esp+4] (III, 0x56ABB5).
//
// Вставка 2 перед постановкой сэмпла в очередь:
//   call GetSampleLoopEndOffset
//   mov  ecx, ebx                 ; <- заменяется (5 байт) на "call dpe_muscle_loop_stub"
//   mov  [ebx+0x3C], eax          ;    m_sQueueSample.m_nLoopEnd
// Заглушка делает то же самое и, если вставка 1 в этом вызове подменила сэмпл,
// записывает свои точки петли. VC: 0x5F297C, III: 0x56AC3D.

struct MuscleGame {
    uintptr_t findPlayerVehicle;
    uint32_t  paramsVehicle;   // cVehicleParams::m_pVehicle
    uint32_t  paramsIndex;     // cVehicleParams::m_nIndex
    uint32_t  freqReg;         // где частота: номер слова от esp после pushal
    uintptr_t settings;        // aVehicleSettings, шаг 28, +4 = банк двигателя
    uint32_t  settingsCount;
    uint32_t  bankFirst, bankLast;
    uint32_t  sampleFirst;     // запись разгона первого банка
    uintptr_t sampleTable;     // cSampleManager::m_aSamples
    uintptr_t bankMemory;      // nSampleBankMemoryStartAddress[0]
    uintptr_t bankFirstSample; // номер первого сэмпла банка 0
    uintptr_t bankLoaded;      // банк 0 загружен (байт)
};

static const MuscleGame VC_MUSCLE = {
    0x4BC1E0, 0xC, 0x14, 2, 0x6AD1A0, 107, 4, 14, 0x17F,
    0x983B90 + 0x15C, 0x94B788, 0x7E45D8, 0xA10978,
};
static const MuscleGame III_MUSCLE = {
    0x4A10C0, 0x8, 0x10, 10, 0x606204, 61, 1, 8, 0x159,
    0x7341E0 + 0x158, 0x87C7D8, 0x6FAB70, 0x95CC4C,
};

// Штатные записи разгона (VC и III) и точки петли в них (байты).
struct StockAccelLoop {
    uint32_t size;       // размер записи, для сверки
    uint32_t freq;       // частота записи, для сверки
    uint32_t loopStart;
    uint32_t loopEnd;
};
static const StockAccelLoop STOCK_ACCEL_LOOPS[11] = {
    { 111428, 22050,  27764,  37674 }, // VC банк 4, сэмпл 0x17F
    { 158210, 22050,  24298,  34746 }, // VC банк 5, сэмпл 0x182; III банк 3
    { 216018, 22050,  81880,  90980 }, // VC банк 6, сэмпл 0x185; III банк 4
    { 176534, 22050,  84332,  98612 }, // VC банк 7, сэмпл 0x188; III банк 5
    { 138684, 11025,  45086,  49630 }, // VC банк 8, сэмпл 0x18B; III банк 6
    { 122024, 22050,  40270,  49132 }, // VC банк 9, сэмпл 0x18E; III банк 7
    { 155374, 22050,  20302,  29380 }, // VC банк 10, сэмпл 0x191; III банк 8
    { 122318, 22048,  20628,  30728 }, // VC банк 11, сэмпл 0x194
    { 112896, 22050,  30768,  43468 }, // VC банк 12, сэмпл 0x197
    { 186480, 22050,  28062,  38246 }, // VC банк 13, сэмпл 0x19A; III банк 2
    { 204986, 22050,  91338, 105130 }, // VC банк 14, сэмпл 0x19D; III банк 1
};

struct AccelLoop {
    uint8_t  state;              // LOOP_UNKNOWN, LOOP_STOCK, LOOP_FOUND, LOOP_NONE, LOOP_SEARCHING
    uint8_t  window;             // следующее окно поиска
    uint32_t offset, size, freq; // строка таблицы, для которой найден ответ
    uint32_t loopStart, loopEnd; // байты
    double   best;               // лучшая оценка, пока идёт поиск
};
static AccelLoop g_accelLoops[16]; // по банку двигателя - bankFirst

// Штатные точки берутся, только если на самих данных записи стык действительно хороший.
// Совпадения размера и частоты мало: заменённая запись той же длины с этими точками
// щёлкала бы. Порог ниже, чем у найденных петель (LOOP_MIN_SCORE), чтобы проверенные в
// игре штатные точки не отбрасывались из-за небольшой разницы в мере; у записи с другими
// данными на этих точках получается примерно случайная корреляция.
static const double LOOP_STOCK_MIN_SCORE = 0.3;

static const AccelLoop* GetAccelLoop(const MuscleGame& g, uint32_t bank, const uint32_t* entry) {
    AccelLoop& c = g_accelLoops[bank - g.bankFirst];
    if (c.state != LOOP_UNKNOWN && (c.offset != entry[0] || c.size != entry[1] || c.freq != entry[2])) {
        c.state = LOOP_UNKNOWN;                   // строка таблицы сэмплов поменялась
    }
    if (c.state == LOOP_STOCK || c.state == LOOP_FOUND) {
        return &c;
    }
    if (c.state == LOOP_NONE) {
        return nullptr;
    }
    // Данные записи: банк 0 лежит в памяти целиком. Пока он не загружен, ждём.
    if (!*(const uint8_t*)g.bankLoaded) {
        return nullptr;
    }
    const uintptr_t mem = *(const uintptr_t*)g.bankMemory;
    const uint32_t first = *(const uint32_t*)g.bankFirstSample;
    const uint32_t base = ((const uint32_t*)(g.sampleTable + first * 20))[0];
    const uintptr_t data = mem + entry[0] - base;
    if (!mem || entry[0] < base || entry[1] < 4 || !IsReadable(data, entry[1])) {
        return nullptr;                           // запись не прочитать: не запоминаем, попробуем позже
    }
    const int16_t* x = (const int16_t*)data;
    const uint32_t count = entry[1] / 2, rate = entry[2];
    if (c.state == LOOP_UNKNOWN) {
        c.offset = entry[0];
        c.size = entry[1];
        c.freq = entry[2];
        c.window = 0;
        c.best = -2.0;
        c.state = LOOP_SEARCHING;
        for (const StockAccelLoop& st : STOCK_ACCEL_LOOPS) {
            if (entry[1] == st.size && entry[2] == st.freq) {
                const double score = JunctionScore(x, count, rate, st.loopStart / 2, st.loopEnd / 2);
                if (score >= LOOP_STOCK_MIN_SCORE) {
                    c.state = LOOP_STOCK;
                    c.loopStart = st.loopStart;
                    c.loopEnd = st.loopEnd;
                    return &c;
                }
                Msg().Put(L"AltMuscleSound: engine bank ").Dec((int32_t)bank)
                     .Put(L": recording has the stock size but other sound (stock loop score ")
                     .Dec((int32_t)(score * 100)).Put(L"%), searching for a loop").Send();
                break;
            }
        }
    }
    // Заменённая запись: одно окно поиска за кадр, пока ищется - звук NPC.
    LoopFound r = {0, 0, 0.0};
    const uint8_t result = SearchLoopStep(x, count, rate, false, c.window++, &r, &c.best);
    if (result == WIN_NEXT) {
        return nullptr;
    }
    c.state = result == WIN_FOUND ? LOOP_FOUND : LOOP_NONE;
    if (result == WIN_FOUND) {
        c.loopStart = r.start * 2;
        c.loopEnd = r.end * 2;
    }
    ReportLoop(L"AltMuscleSound", bank, result, rate, count, r, c.best);
    return c.state == LOOP_FOUND ? &c : nullptr;
}

// О модели из AltMuscleSoundCars, которой звук маслкара дать нельзя, сообщается один раз.
static uint8_t g_muscleReported[MODEL_COUNT / 8];

__attribute__((noinline)) static void ReportMuscleModel(uint32_t model, const wchar_t* why) {
    if (g_muscleReported[model >> 3] & (1u << (model & 7))) return;
    g_muscleReported[model >> 3] |= (uint8_t)(1u << (model & 7));
    Msg().Put(L"AltMuscleSoundCars: model ").Dec((int32_t)model).Put(L": ").Put(why).Put(L", NPC sound kept").Send();
}

extern "C" {
    uint8_t  dpe_muscle_loop   __asm__("dpe_muscle_loop")   = 0; // вставка 1 подменила сэмпл
    uint32_t dpe_muscle_sample __asm__("dpe_muscle_sample") = 0; // на какой
    uint32_t dpe_muscle_start  __asm__("dpe_muscle_start")  = 0;
    uint32_t dpe_muscle_end    __asm__("dpe_muscle_end")    = 0;
}

// Запись разгона и петля в ней для машины игрока veh, если у неё альтернативный звук
// маслкара (AltMuscleSound и модель из AltMuscleSoundCars). Иначе nullptr.
// sample - номер записи, entry - её строка в cSampleManager::m_aSamples
// (смещение, размер, частота, ...). Нужна и ветке NPC, и звуку как в SA.
static const AccelLoop* MuscleLoopFor(const MuscleGame& g, const uint8_t* veh, const uint8_t* params,
                                      uint32_t* sampleOut, const uint32_t** entryOut) {
    const uint32_t model = *(const uint16_t*)(veh + 0x5C);
    if (!dpe_muscle || !IsMuscleModel(model)) {
        return nullptr;
    }
    // Номер в таблице звуков машин (aVehicleSettings) и банк двигателя. Таблица штатная:
    // её адрес и длина (61 в III, 107 в VC) - из exe 1.0. Модель с другим номером в
    // таблице (перемещённая или расширенная таблица) не поддерживается.
    const uint32_t index = *(const uint32_t*)(params + g.paramsIndex);
    if (index >= g.settingsCount) {
        ReportMuscleModel(model, L"its audio index is outside the stock vehicle audio table");
        return nullptr;
    }
    const uint32_t bank = *(const uint8_t*)(g.settings + index * 28 + 4);
    if (bank < g.bankFirst || bank > g.bankLast) {
        ReportMuscleModel(model, L"its engine bank has no player acceleration recording");
        return nullptr;                           // только банки автомобильных двигателей
    }
    const uint32_t sample = g.sampleFirst + 3 * (bank - g.bankFirst);
    const uint32_t* entry = (const uint32_t*)(g.sampleTable + sample * 20);
    const AccelLoop* loop = GetAccelLoop(g, bank, entry);
    if (!loop || entry[2] < 4000 || entry[2] > 96000) {
        return nullptr;
    }
    *sampleOut = sample;
    *entryOut = entry;
    return loop;
}

// regs: регистры после pushal (edi, esi, ebp, esp, ebx, edx, ecx, eax), дальше адрес
// возврата заглушки и стек вызывающей функции.
static void MuscleSample(const MuscleGame& g, uint32_t* regs) {
    const uint8_t* params = (const uint8_t*)regs[0];
    uint8_t* am = (uint8_t*)regs[4];
    const uint8_t* veh = *(uint8_t* const*)(params + g.paramsVehicle);
    if (!veh || veh != ((FindPlayerVehicleFn)g.findPlayerVehicle)()) {
        return;                                   // только машина игрока
    }
    uint32_t sample;
    const uint32_t* entry;
    const AccelLoop* loop = MuscleLoopFor(g, veh, params, &sample, &entry);
    if (!loop) {
        return;
    }
    int32_t freq = 19845 + ((int32_t)regs[g.freqReg] - 15200) * 677 / 1000;
    if (freq < 8000)  freq = 8000;
    if (freq > 44000) freq = 44000;
    regs[g.freqReg] = (uint32_t)freq * entry[2] / 22050;
    *(uint32_t*)(am + 0x1C) = sample;
    *(uint32_t*)(am + 0x18) = 0x40;               // свой счётчик, у ветки NPC таких нет
    dpe_muscle_sample = sample;
    dpe_muscle_start = loop->loopStart;
    dpe_muscle_end   = loop->loopEnd;
    dpe_muscle_loop  = 1;
}

extern "C" __attribute__((fastcall)) void VcMuscleSample(uint32_t* regs) __asm__("dpe_vc_muscle_sample");
extern "C" __attribute__((fastcall)) void VcMuscleSample(uint32_t* regs) { MuscleSample(VC_MUSCLE, regs); }
extern "C" __attribute__((fastcall)) void IIIMuscleSample(uint32_t* regs) __asm__("dpe_iii_muscle_sample");
extern "C" __attribute__((fastcall)) void IIIMuscleSample(uint32_t* regs) { MuscleSample(III_MUSCLE, regs); }

extern "C" void VcMuscleStub()   __asm__("dpe_vc_muscle_stub");
extern "C" void IIIMuscleStub()  __asm__("dpe_iii_muscle_stub");
extern "C" void MuscleLoopStub() __asm__("dpe_muscle_loop_stub");
__asm__(
    ".text\n"
    ".globl dpe_vc_muscle_stub\n"
    "dpe_vc_muscle_stub:\n"
    "    movl   %eax, 0x1c(%ebx)\n"     // оригинал
    "    movl   $2, 0x18(%ebx)\n"
    "    movb   $0, dpe_muscle_loop\n"
    "    cmpb   $0, dpe_muscle\n"
    "    je     1f\n"
    "    pushal\n"
    "    movl   %esp, %ecx\n"
    "    call   dpe_vc_muscle_sample\n"
    "    popal\n"
    "1:\n"
    "    ret\n"
    ".globl dpe_iii_muscle_stub\n"
    "dpe_iii_muscle_stub:\n"
    "    movl   %eax, 0x1c(%ebx)\n"     // оригинал
    "    movl   $2, 0x18(%ebx)\n"
    "    movb   $0, dpe_muscle_loop\n"
    "    cmpb   $0, dpe_muscle\n"
    "    je     1f\n"
    "    pushal\n"
    "    movl   %esp, %ecx\n"
    "    call   dpe_iii_muscle_sample\n"
    "    popal\n"
    "1:\n"
    "    ret\n"
    ".globl dpe_muscle_loop_stub\n"
    "dpe_muscle_loop_stub:\n"
    "    movl   %eax, 0x3c(%ebx)\n"     // оригинал
    "    cmpb   $0, dpe_muscle_loop\n"
    "    je     1f\n"
    "    movb   $0, dpe_muscle_loop\n"
    "    movl   dpe_muscle_sample, %ecx\n"
    "    cmpl   %ecx, 0x1c(%ebx)\n"     // сэмпл не заменён после вставки 1?
    "    jne    1f\n"
    "    movl   dpe_muscle_start, %ecx\n"
    "    movl   %ecx, 0x38(%ebx)\n"
    "    movl   dpe_muscle_end, %ecx\n"
    "    movl   %ecx, 0x3c(%ebx)\n"
    "1:\n"
    "    movl   %ebx, %ecx\n"           // оригинал
    "    ret\n"
);

// Обе вставки ставятся вместе: либо обе, либо ни одной. site/loopSite - начало
// сверяемых байт, call/loopCall - куда ставится вызов.
// Байты на месте патча такие же, как в exe 1.0; иначе - сообщение.
static bool SiteMatches(uintptr_t site, const uint8_t* orig, size_t size, const wchar_t* what) {
    if (BytesEqual(site, orig, size)) {
        return true;
    }
    Msg().Put(what).Put(L": code at ").Hex((uint32_t)site)
         .Put(L" differs from the 1.0 exe (another mod?), not installed").Send();
    return false;
}

static bool HookMuscle(uintptr_t site, const uint8_t* orig, size_t origSize, uintptr_t call, void* stub,
                       uintptr_t loopSite, const uint8_t* loopOrig, size_t loopOrigSize, uintptr_t loopCall,
                       const wchar_t* what) {
    if (!SiteMatches(site, orig, origSize, what) || !SiteMatches(loopSite, loopOrig, loopOrigSize, what)) {
        return false;
    }
    uint8_t sampleCode[10], loopCode[5];
    EncodeBranch(sampleCode, 0xE8, call, (uintptr_t)stub);
    for (size_t i = 5; i < sizeof(sampleCode); ++i) sampleCode[i] = 0x90;
    EncodeBranch(loopCode, 0xE8, loopCall, (uintptr_t)&MuscleLoopStub);
    PatchWrite patches[2] = {
        {call, sampleCode, sizeof(sampleCode), {0, 0}},
        {loopCall, loopCode, sizeof(loopCode), {0, 0}},
    };
    return WritePatches(patches, 2);
}

// Vice City: код 0x5F2873..0x5F288F (ebx = cAudioManager, edi = cVehicleParams*, ebp = частота):
//   mov  ecx, [edi+0x14]          ; params.m_nIndex
//   lea  edx, [ecx*8]
//   sub  edx, ecx
//   mov  eax, [edx*4+0x6AD1A0]    ; aVehicleSettings[i].m_nAccelerationSampleIndex
//   mov  [ebx+0x1C], eax          ; <- 0x5F2886, вставка 1
//   mov  dword [ebx+0x18], 2
// На 0x5F2886 есть переход с 0x5F2805. Вставка 2: 0x5F2977..0x5F2980.
static const uintptr_t VC_MUSCLE_SITE = 0x5F287F;
static const uint8_t VC_MUSCLE_ORIGINAL[] = {
    0x8B, 0x04, 0x95, 0xA0, 0xD1, 0x6A, 0x00,   // mov eax, [edx*4+0x6AD1A0]
    0x89, 0x43, 0x1C,                           // mov [ebx+0x1C], eax
    0xC7, 0x43, 0x18, 0x02, 0x00, 0x00, 0x00,   // mov dword ptr [ebx+0x18], 2
    0x80, 0x7C, 0x24, 0x24, 0x00,               // cmp byte ptr [esp+0x24], 0
};
static const uintptr_t VC_MUSCLE_CALL = 0x5F2886;

// Сверяется только то, что после "call 0x5D6EA0": если этот вызов перехватил другой мод,
// вставке это не мешает (ей нужен лишь результат вызова в eax, как и оригиналу).
static const uintptr_t VC_MUSCLE_LOOP_SITE = 0x5F297C;
static const uint8_t VC_MUSCLE_LOOP_ORIGINAL[] = {
    0x89, 0xD9,                                 // mov ecx, ebx
    0x89, 0x43, 0x3C,                           // mov [ebx+0x3C], eax
    0xC7, 0x43, 0x44, 0x00, 0x00, 0xC0, 0x40,   // mov dword ptr [ebx+0x44], 6.0f
};
static const uintptr_t VC_MUSCLE_LOOP_CALL = 0x5F297C;

static bool HookVcMuscle() {
    return HookMuscle(VC_MUSCLE_SITE, VC_MUSCLE_ORIGINAL, sizeof(VC_MUSCLE_ORIGINAL), VC_MUSCLE_CALL,
                      (void*)&VcMuscleStub, VC_MUSCLE_LOOP_SITE, VC_MUSCLE_LOOP_ORIGINAL,
                      sizeof(VC_MUSCLE_LOOP_ORIGINAL), VC_MUSCLE_LOOP_CALL, L"VC AltMuscleSound");
}

// GTA III: код 0x56ABA2..0x56ABC3 (ветка машины игрока или обычной машины под газом;
// ebx = cAudioManager, edi = cVehicleParams*, [esp+4] = частота):
//   mov  ebp, [edi+0x10]          ; params.m_nIndex
//   lea  edx, [ebp*8]
//   sub  edx, ebp
//   mov  eax, [edx*4+0x606204]    ; aVehicleSettings[i].m_nAccelerationSampleIndex
//   mov  [ebx+0x1C], eax          ; <- 0x56ABB5, вставка 1
//   mov  dword [ebx+0x18], 2
//   mov  byte [ebx+0x20], 0       ; <- 0x56ABBF
// На 0x56ABB5 есть переход с 0x56AB24, на 0x56ABBF - с 0x56AB0C и 0x56ABA0 (проверено
// по дизассемблеру gta3.exe 1.0). Вставка 2:
//   call 0x5672E0                 ; GetSampleLoopEndOffset
//   mov  ecx, ebx                 ; <- 0x56AC3D
//   mov  [ebx+0x3C], eax
//   mov  dword [ebx+0x44], 6.0f
static const uintptr_t III_MUSCLE_SITE = 0x56ABAE;
static const uint8_t III_MUSCLE_ORIGINAL[] = {
    0x8B, 0x04, 0x95, 0x04, 0x62, 0x60, 0x00,   // mov eax, [edx*4+0x606204]
    0x89, 0x43, 0x1C,                           // mov [ebx+0x1C], eax
    0xC7, 0x43, 0x18, 0x02, 0x00, 0x00, 0x00,   // mov dword ptr [ebx+0x18], 2
    0xC6, 0x43, 0x20, 0x00,                     // mov byte ptr [ebx+0x20], 0
};
static const uintptr_t III_MUSCLE_CALL = 0x56ABB5;

// Как в VC: сверяется только то, что после "call 0x5672E0".
static const uintptr_t III_MUSCLE_LOOP_SITE = 0x56AC3D;
static const uint8_t III_MUSCLE_LOOP_ORIGINAL[] = {
    0x89, 0xD9,                                 // mov ecx, ebx
    0x89, 0x43, 0x3C,                           // mov [ebx+0x3C], eax
    0xC7, 0x43, 0x44, 0x00, 0x00, 0xC0, 0x40,   // mov dword ptr [ebx+0x44], 6.0f
};
static const uintptr_t III_MUSCLE_LOOP_CALL = 0x56AC3D;

static bool HookIIIMuscle() {
    return HookMuscle(III_MUSCLE_SITE, III_MUSCLE_ORIGINAL, sizeof(III_MUSCLE_ORIGINAL), III_MUSCLE_CALL,
                      (void*)&IIIMuscleStub, III_MUSCLE_LOOP_SITE, III_MUSCLE_LOOP_ORIGINAL,
                      sizeof(III_MUSCLE_LOOP_ORIGINAL), III_MUSCLE_LOOP_CALL, L"III AltMuscleSound");
}

// ---------- Двигатель NPC как в San Andreas (SAStyleEngine, GTA III и VC) ----------
//
// В III и VC у машины NPC две петли: холостые (своя у банка двигателя, сэмпл
// idleFirst + банк, счётчик 0x34) и обороты (aVehicleSettings[i].m_nAccelerationSampleIndex,
// счётчик 2). Играет всегда одна: почти без газа холостые, под газом обороты, и игра
// переключает их резко. Высота оборотов зависит от передачи.
//
// В SA NPC-двигатель устроен иначе (CAEVehicleAudioEntity, gta_sa.exe 1.0 US):
//   ProcessDummyVehicleEngine (0x501480):
//     обороты r = |скорость| / максимальная скорость (tTransmission +0x58), 0..1, без передач;
//     состояние: холостые (DUMMY_ID), пока r < 0.2; крейсер (DUMMY_CRZ) с r >= 0.2;
//     из крейсера обратно в холостые, когда r < 0.15.
//   ProcessDummyStateTransition (0x4FCA10), каждый кадр:
//     ID -> ID:   fadeA, fadeB += 0.1; холостые с fadeA, обороты с fadeB, при fadeB >= 0.99
//                 обороты останавливаются;
//     ID -> CRZ:  fadeA = fadeB = 0, запускаются обороты;
//     CRZ -> CRZ: fadeA, fadeB += 0.05; обороты с fadeA, холостые с fadeB, при fadeB >= 0.99
//                 холостые останавливаются;
//     CRZ -> ID:  fadeA = fadeB = 0, запускаются холостые;
//     из выключенного: fadeA = fadeB = 1, сразу нужная петля.
//   Громкость (дБ) и высота (множитель частоты записи), функции берут новое состояние:
//     GetVolumeForDummyIdle (0x4F51F0) = -3 + 3 * clamp(r / 0.2) + затухание
//     GetFreqForDummyIdle   (0x4F5310) = (0.85 + 0.35 * clamp(r / 0.2)) * сдвиг
//     GetVolumeForDummyRev  (0x4F53D0) = -4.5 + 4.5 * clamp((r - 0.15) / 0.85) + затухание
//     GetFreqForDummyRev    (0x4F54F0) = (0.9 + 0.6 * clamp((r - 0.15) / 0.85)) * сдвиг
//     В ID: холостые +10 * lg(fade) дБ (при fade > 0.99 ровно 0), обороты +10 * lg(1 - fade).
//     В CRZ: кусочно-линейные кривые по fade (CAEAudioUtility::GetPiecewiseLinear, таблицы
//     0x8CC0C4, 0x8CC0EC, 0x8CC114, 0x8CC13C): холостые держатся до 0.5 и затихают к 1.0,
//     их высота опускается до 0.85; обороты молчат до 0.3 и набирают громкость к 0.7, их
//     высота поднимается до 1.2 к 0.7 и возвращается к 1.0 к 0.85 (рык при трогании).
//     Диапазоны 3 и 4.5 дБ, 0.35 и 0.6 - статические переменные игры, их считают
//     инициализаторы 0x84CE30..0x84CE90.
//
// Мод повторяет это для машины игрока в ветке NPC. Вызов AddSampleToRequestedQueue в конце
// ветки (0x5F29A2 в VC, 0x56AC63 в III) заменяется вызовом заглушки. Для машины игрока она
// ставит в очередь обе петли сама: остальные поля m_sQueueSample (банк 0, не 2D, дистанция,
// приоритет, реверберация) игра к этому месту уже заполнила, мод меняет только сэмпл,
// счётчик, частоту, громкость и точки петли. Для остальных машин вызывается оригинал.
//   Частота: 22050 Гц * множитель SA (ветка NPC тоже считает частоту в герцах, от 22050 у
//   холостых), плюс тот же разброс по номеру объекта (100 * номер % 1000), и пополам для
//   двух сэмплов, которые игра тоже делит пополам. У маслкара (AltMuscleSound) петля
//   оборотов - зацикленная запись разгона, на частоте записи * множитель SA.
//   Громкость: 0 дБ = максимум ветки NPC (VC 90, III 120), дальше Volume, не больше 127.
//   Шаг затухания SA рассчитан на кадр при 30 к/с; мод умножает его на
//   CTimer::ms_fTimeStep * 30 / 50, чтобы переходы занимали то же время при любом FPS.

struct SaEngineGame {
    uintptr_t findPlayerVehicle;
    uint32_t  paramsVehicle, paramsTransmission, paramsIndex, paramsVelocity; // cVehicleParams
    uintptr_t settings;        // aVehicleSettings, шаг 28: +0 петля оборотов, +4 банк
    uint32_t  settingsCount;
    uint32_t  idleFirst;       // петля холостых = idleFirst + банк
    uint32_t  halfRate[2];     // у этих сэмплов игра делит частоту пополам
    uint32_t  caddyModel;      // гольф-кар звучит по-своему, не трогаем
    uint32_t  drownFlag;       // байт машины, бит 0: громкость / 4 (только VC), 0 = нет
    float     refVolume;       // громкость 0 дБ
    uintptr_t computeVolume;   // cAudioManager::ComputeVolume
    uintptr_t loopStart;       // cSampleManager::GetSampleLoopStartOffset
    uintptr_t loopEnd;         // cSampleManager::GetSampleLoopEndOffset
    uintptr_t sampleManager;
    const uintptr_t* queue;    // куда вёл вызов в конце ветки NPC: AddSampleToRequestedQueue
                               // или перехватчик другого мода (см. HookSaEngine)
    uintptr_t timeStep;        // CTimer::ms_fTimeStep (1.0 = 1/50 с)
    uintptr_t timeMs;          // CTimer::m_snTimeInMilliseconds
    const MuscleGame* muscle;
};

// cAudioManager::AddSampleToRequestedQueue или перехватчик другого мода на этом вызове
extern "C" {
    uintptr_t dpe_vc_queue_fn  __asm__("dpe_vc_queue_fn")  = 0x5F7560;
    uintptr_t dpe_iii_queue_fn __asm__("dpe_iii_queue_fn") = 0x57B070;
}

static const SaEngineGame VC_SA_ENGINE = {
    0x4BC1E0, 0xC, 0x10, 0x14, 0x18, 0x6AD1A0, 107, 0x11C, { 0x124, 0x110 }, 0xBB, 0x1FD, 90.0f,
    0x5F7A20, 0x5D6EC0, 0x5D6EA0, 0x983B90, &dpe_vc_queue_fn, 0x975424, 0x974B2C, &VC_MUSCLE,
};
static const SaEngineGame III_SA_ENGINE = {
    0x4A10C0, 0x8, 0xC, 0x10, 0x14, 0x606204, 61, 0x125, { 0x12B, 0x121 }, 0xFFFFFFFF, 0, 120.0f,
    0x57ABB0, 0x5672C0, 0x5672E0, 0x7341E0, &dpe_iii_queue_fn, 0x8E2CB4, 0x885B48, &III_MUSCLE,
};

static float SaClamp01(float v) {
    return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}

// 10^(db / 20) для -20..0 дБ: 2^x, x = db * log2(10) / 20 в [-1, 0], где работает f2xm1.
static float SaDbToAmp(float db) {
    float x = db * 0.16609640f;
    if (x < -1.0f) x = -1.0f;
    if (x > 0.0f)  x = 0.0f;
    __asm__("f2xm1" : "+t"(x));
    return x + 1.0f;
}

static float SaSqrt(float v) {
    if (!(v > 0.0f)) return 0.0f;
    __asm__("fsqrt" : "+t"(v));
    return v;
}

// CAEAudioUtility::GetPiecewiseLinear (0x4D9D90), 5 точек
struct SaPoint { float x, y; };
static float SaPiecewise(float x, const SaPoint* p) {
    if (x <= p[0].x) return p[0].y;
    for (int i = 1; i < 5; ++i) {
        if (x < p[i].x) {
            return p[i - 1].y + (x - p[i - 1].x) * (p[i].y - p[i - 1].y) / (p[i].x - p[i - 1].x);
        }
    }
    return p[4].y;
}
static const SaPoint SA_IDLE_VOL_CRZ[5]  = { {0.0f, 1.0f}, {0.3f, 1.0f}, {0.5f, 1.0f},   {0.7f, 0.707f}, {1.0001f, 0.0f} };
static const SaPoint SA_IDLE_FREQ_CRZ[5] = { {0.0f, 1.0f}, {0.3f, 1.0f}, {0.5f, 0.85f},  {0.7f, 0.85f},  {1.0001f, 0.85f} };
static const SaPoint SA_REV_VOL_CRZ[5]   = { {0.0f, 0.0f}, {0.3f, 0.0f}, {0.5f, 0.707f}, {0.7f, 1.0f},   {1.0001f, 1.0f} };
static const SaPoint SA_REV_FREQ_CRZ[5]  = { {0.0f, 1.0f}, {0.5f, 1.0f}, {0.7f, 1.2f},   {0.85f, 1.0f},  {1.0001f, 1.0f} };

enum { SAE_OFF = 0, SAE_IDLE = 1, SAE_CRUISE = 2 };

struct SaEngineState {
    const uint8_t* veh;  // только для сравнения
    int32_t lastMs;
    uint8_t state;
    float   fadeA, fadeB;
};
static SaEngineState g_saEngine;

static void ResetSaEngine() {
    g_saEngine.veh = nullptr;
    g_saEngine.state = SAE_OFF;
}

struct SaLayer {
    bool  on;
    float amp;   // 1 = 0 дБ
    float freq;  // множитель частоты записи
};

// GetVolumeForDummyIdle + GetFreqForDummyIdle
static void SaIdle(SaLayer& l, float r, float fade, uint8_t state) {
    const float k = SaClamp01(r / 0.2f);
    float amp = SaDbToAmp(-3.0f + 3.0f * k);
    float freq = 0.85f + 0.35f * k;
    if (state == SAE_CRUISE) {
        amp *= SaPiecewise(fade, SA_IDLE_VOL_CRZ);
        freq *= SaPiecewise(fade, SA_IDLE_FREQ_CRZ);
    } else if (fade <= 0.99f) {
        amp *= SaSqrt(fade);                      // +10 * lg(fade) дБ
    }
    l.on = true;
    l.amp = amp;
    l.freq = freq;
}

// GetVolumeForDummyRev + GetFreqForDummyRev
static void SaRev(SaLayer& l, float r, float fade, uint8_t state) {
    const float k = SaClamp01((r - 0.15f) / 0.85f);
    float amp = SaDbToAmp(-4.5f + 4.5f * k);
    float freq = 0.9f + 0.6f * k;
    if (state == SAE_CRUISE) {
        if (fade <= 0.99f) {
            amp *= SaPiecewise(fade, SA_REV_VOL_CRZ);
            freq *= SaPiecewise(fade, SA_REV_FREQ_CRZ);
        }
    } else {
        amp *= SaSqrt(1.0f - fade);               // +10 * lg(1 - fade) дБ
    }
    l.on = true;
    l.amp = amp;
    l.freq = freq;
}

// Один кадр ProcessDummyVehicleEngine + ProcessDummyStateTransition.
// step - сколько кадров SA (30 к/с) прошло.
static void SaEngineStep(float r, float step, SaLayer& idle, SaLayer& rev) {
    SaEngineState& s = g_saEngine;
    const bool cruise = s.state == SAE_CRUISE ? r >= 0.15f : r >= 0.2f;
    const uint8_t next = cruise ? SAE_CRUISE : SAE_IDLE;
    idle.on = rev.on = false;
    if (s.state == SAE_OFF) {
        s.state = next;
        s.fadeA = s.fadeB = 1.0f;
        if (next == SAE_IDLE) SaIdle(idle, r, 1.0f, next);
        else                  SaRev(rev, r, 1.0f, next);
    } else if (s.state == next) {
        const float inc = (next == SAE_IDLE ? 0.1f : 0.05f) * step;
        s.fadeA += inc; if (s.fadeA > 1.0f) s.fadeA = 1.0f;
        s.fadeB += inc; if (s.fadeB > 1.0f) s.fadeB = 1.0f;
        if (next == SAE_IDLE) {
            SaIdle(idle, r, s.fadeA, next);
            if (s.fadeB < 0.99f) SaRev(rev, r, s.fadeB, next);   // иначе обороты остановлены
        } else {
            SaRev(rev, r, s.fadeA, next);
            if (s.fadeB < 0.99f) SaIdle(idle, r, s.fadeB, next); // иначе холостые остановлены
        }
    } else {
        s.state = next;
        s.fadeA = s.fadeB = 0.0f;
        SaIdle(idle, r, 0.0f, next);
        SaRev(rev, r, 0.0f, next);
    }
}

typedef uint8_t(__thiscall* ComputeVolumeFn)(void* am, uint8_t emittingVolume, float intensity, float distance);
typedef int32_t(__thiscall* SampleOffsetFn)(void* sm, uint32_t sample);
typedef void(__thiscall* QueueSampleFn)(void* am);

// Ставит в очередь одну петлю. baseFreq - частота при множителе 1.
static void SaQueueLayer(const SaEngineGame& g, uint8_t* am, const SaLayer& l, uint32_t sample,
                         uint32_t counter, uint32_t baseFreq, const AccelLoop* loop, bool drown) {
    if (!l.on) {
        return;                                   // петля остановлена: игра сама её отпустит
    }
    int32_t emitting = (int32_t)(g.refVolume * l.amp + 0.5f);
    if (drown) emitting >>= 2;                    // как ветка NPC в VC
    emitting = emitting * (int32_t)dpe_volume / 100;
    if (emitting > 127) emitting = 127;
    if (emitting <= 0) {
        return;
    }
    const uint8_t volume = ((ComputeVolumeFn)g.computeVolume)(am, (uint8_t)emitting, 50.0f,
                                                             *(const float*)(am + 0x30));
    if (!volume) {
        return;
    }
    const int32_t entity = *(const int32_t*)(am + 0x14);   // m_nEntityIndex
    uint32_t freq = (uint32_t)(int32_t)((float)baseFreq * l.freq) + (uint32_t)((entity * 100) % 1000);
    if (!loop && (sample == g.halfRate[0] || sample == g.halfRate[1])) {
        freq >>= 1;
    }
    *(uint32_t*)(am + 0x18) = counter;            // m_nCounter
    *(uint32_t*)(am + 0x1C) = sample;             // m_nSampleIndex
    *(uint32_t*)(am + 0x28) = freq;               // m_nFrequency
    am[0x2C] = volume;                            // m_nVolume
    am[0x40] = (uint8_t)emitting;                 // m_nEmittingVolume
    if (loop) {
        *(uint32_t*)(am + 0x38) = loop->loopStart;
        *(uint32_t*)(am + 0x3C) = loop->loopEnd;
    } else {
        *(int32_t*)(am + 0x38) = ((SampleOffsetFn)g.loopStart)((void*)g.sampleManager, sample);
        *(int32_t*)(am + 0x3C) = ((SampleOffsetFn)g.loopEnd)((void*)g.sampleManager, sample);
    }
    ((QueueSampleFn)*g.queue)(am);
}

extern "C" {
    uint8_t   dpe_saeng_done   __asm__("dpe_saeng_done")   = 0; // петли уже в очереди
}

static void SaEngineQueue(const SaEngineGame& g, uint8_t* am, const uint8_t* params) {
    dpe_saeng_done = 0;
    const uint8_t* veh = *(uint8_t* const*)(params + g.paramsVehicle);
    if (!veh || veh != ((FindPlayerVehicleFn)g.findPlayerVehicle)()) {
        return;                                   // машины NPC звучат как в игре
    }
    if (*(const uint16_t*)(veh + 0x5C) == g.caddyModel) {
        return;
    }
    const uint32_t index = *(const uint32_t*)(params + g.paramsIndex);
    if (index >= g.settingsCount) {
        return;
    }
    const uint8_t* settings = (const uint8_t*)(g.settings + index * 28);
    const uint32_t revSample = *(const uint32_t*)settings;
    const uint32_t idleSample = g.idleFirst + settings[4];

    // Обороты как у NPC в SA: доля максимальной скорости, без передач. Если максимальной
    // скорости нет (нет трансмиссии или она нулевая), обороты не посчитать: тогда машина
    // звучит штатной веткой NPC этой игры, а не застывшими холостыми.
    const uint8_t* tr = *(uint8_t* const*)(params + g.paramsTransmission);
    const float maxVel = tr ? *(const float*)(tr + 0x50) : 0.0f;   // cTransmission::fMaxVelocity
    if (!(maxVel > 0.0f)) {
        ResetSaEngine();
        static const uint8_t* reported = nullptr;
        if (reported != veh) {
            reported = veh;
            Msg().Put(L"SAStyleEngine: model ").Dec(*(const uint16_t*)(veh + 0x5C))
                 .Put(L" has no max speed in its transmission, using this game's NPC sound").Send();
        }
        return;
    }
    float v = *(const float*)(params + g.paramsVelocity);
    if (v < 0.0f) v = -v;
    const float r = SaClamp01(v / maxVel);

    // Новая машина, перерыв (вышел, двигатель глох, загрузка) - начинаем как при запуске.
    // Игра сама ограничивает шаг времени кадра 3,0 (60 мс игрового времени, проверено по
    // CTimer::Update в exe 1.0), поэтому 500 мс без этого вызова - это перерыв, а не один
    // долгий кадр, а ограничение ts тем же 3,0 ничего не замедляет относительно игры.
    const int32_t now = *(const int32_t*)g.timeMs;
    if (g_saEngine.veh != veh || now - g_saEngine.lastMs > 500 || now < g_saEngine.lastMs) {
        g_saEngine.veh = veh;
        g_saEngine.state = SAE_OFF;
    }
    g_saEngine.lastMs = now;
    float ts = *(const float*)g.timeStep;
    if (!(ts > 0.0f)) ts = 0.0f;
    if (ts > 3.0f)    ts = 3.0f;

    SaLayer idle, rev;
    SaEngineStep(r, ts * (30.0f / 50.0f), idle, rev);

    const bool drown = g.drownFlag && (veh[g.drownFlag] & 1);
    uint32_t muscleSample = 0;
    const uint32_t* entry = nullptr;
    const AccelLoop* loop = MuscleLoopFor(*g.muscle, veh, params, &muscleSample, &entry);
    if (loop) {
        SaQueueLayer(g, am, rev, muscleSample, 0x40, entry[2], loop, drown);
    } else {
        SaQueueLayer(g, am, rev, revSample, 2, 22050, nullptr, drown);
    }
    SaQueueLayer(g, am, idle, idleSample, 0x34, 22050, nullptr, drown);
    dpe_saeng_done = 1;
}

extern "C" __attribute__((fastcall)) void VcSaEngine(uint32_t* regs) __asm__("dpe_vc_saeng");
extern "C" __attribute__((fastcall)) void VcSaEngine(uint32_t* regs) {
    SaEngineQueue(VC_SA_ENGINE, (uint8_t*)regs[4], (const uint8_t*)regs[0]);   // ebx, edi
}
extern "C" __attribute__((fastcall)) void IIISaEngine(uint32_t* regs) __asm__("dpe_iii_saeng");
extern "C" __attribute__((fastcall)) void IIISaEngine(uint32_t* regs) {
    SaEngineQueue(III_SA_ENGINE, (uint8_t*)regs[4], (const uint8_t*)regs[0]);  // ebx, edi
}

// Вместо "call AddSampleToRequestedQueue" (ecx = ebx = cAudioManager, edi = cVehicleParams*,
// FPU-стек пуст). Если петли уже в очереди - назад, иначе переход на оригинал с тем же
// адресом возврата.
extern "C" void VcSaEngineStub()  __asm__("dpe_vc_saeng_stub");
extern "C" void IIISaEngineStub() __asm__("dpe_iii_saeng_stub");
__asm__(
    ".text\n"
    ".globl dpe_vc_saeng_stub\n"
    "dpe_vc_saeng_stub:\n"
    "    cmpb   $0, dpe_saengine\n"
    "    je     1f\n"
    "    pushal\n"
    "    movl   %esp, %ecx\n"
    "    call   dpe_vc_saeng\n"
    "    popal\n"
    "    cmpb   $0, dpe_saeng_done\n"
    "    je     1f\n"
    "    ret\n"
    "1:\n"
    "    jmp    *dpe_vc_queue_fn\n"
    ".globl dpe_iii_saeng_stub\n"
    "dpe_iii_saeng_stub:\n"
    "    cmpb   $0, dpe_saengine\n"
    "    je     1f\n"
    "    pushal\n"
    "    movl   %esp, %ecx\n"
    "    call   dpe_iii_saeng\n"
    "    popal\n"
    "    cmpb   $0, dpe_saeng_done\n"
    "    je     1f\n"
    "    ret\n"
    "1:\n"
    "    jmp    *dpe_iii_queue_fn\n"
);

// Вызов на месте "call queue" (5 байт) заменяется вызовом заглушки. Если этот вызов уже
// перехватил другой мод, заглушка и SaQueueLayer зовут его перехватчик (*next).
static bool HookSaEngine(uintptr_t at, uintptr_t queue, void* stub, uintptr_t* next, const wchar_t* what) {
    return HookCall(at, queue, (uintptr_t)stub, next, what);
}

static bool g_volPatched    = false;   // III и VC: вставка громкости (Volume)
static bool g_musclePatched = false;   // III и VC: вставки маслкаров (AltMuscleSound)
static bool g_saEngPatched  = false;   // III и VC: вставка SAStyleEngine

static bool IsVC10() {
    static const uint8_t entry[4] = { 0x55, 0x89, 0xE5, 0x53 };
    return BytesEqual(0x667BF0, entry, sizeof(entry));
}

// Каждая функция ставится сама по себе (см. PatchSA). Вставки громкости, маслкаров и
// SAStyleEngine стоят в ветке NPC и трогают только машину игрока, поэтому без основного
// патча (если его место изменил другой мод) они просто не срабатывают.
static void PatchVC() {
    g_findPlayerVehicle = 0x4BC1E0;
    g_audioManager     = (const uint8_t*)0x78D718;
    g_hasBikes         = true;
    g_sampleManager    = 0x983B90;
    g_stopChannel      = 0x5D6530;
    g_justEnteredCar   = 0x7838CD;
    g_gameTimeMs       = (const int32_t*)0x974B2C;     // CTimer::m_snTimeInMilliseconds
    g_findPlayerPed    = 0x4BC120;
    g_audioEntities    = 0x1F10;
    g_audioEntityCount = 250;
    g_explosions       = { 0x780C88, 0x38, 48, 0x24 }; // gaExplosion

    const bool simple = !g_flexible && g_cars && g_bikes && !g_haveExceptions;
    if ((simple || g_flexible || g_cars || g_bikes || g_haveExceptions) &&
        SiteMatches(VC_SITE, VC_ORIGINAL, sizeof(VC_ORIGINAL), L"VC engine (Cars/Bikes)")) {
        if (simple) {
            static const uint8_t jmpShort[1] = { 0xEB }; // je -> jmp
            g_mainPatched = WriteBytes(VC_JE, jmpShort, sizeof(jmpShort));
        } else {
            g_mainPatched = WriteJmp(VC_CADDY_CHECK, (uintptr_t)&VcTypeStub, 11);
        }
    }
    if (g_flexible || (dpe_volume != 100 && (g_cars || g_bikes || g_haveExceptions))) {
        if (SiteMatches(VC_VOL_SITE, VC_VOL_ORIGINAL, sizeof(VC_VOL_ORIGINAL), L"VC Volume")) {
            g_volPatched = WriteVolumeCall(VC_VOL_CALL, (void*)&VcVolStub);
        }
    }
    if (g_flexible || (dpe_muscle && (g_cars || g_haveExceptions))) {
        g_musclePatched = HookVcMuscle();
    }
    if (g_flexible || (dpe_saengine && (g_cars || g_bikes || g_haveExceptions))) {
        g_saEngPatched = HookSaEngine(0x5F29A2, 0x5F7560, (void*)&VcSaEngineStub, &dpe_vc_queue_fn,
                                      L"VC SAStyleEngine");
    }
    if (g_flexible || g_worldVolume != 100) {
        g_worldHooked = HookQueue(0x5F7560, VC_QUEUE_ORIGINAL, sizeof(VC_QUEUE_ORIGINAL), (void*)&VcQueueStub,
                                  L"VC WorldVolume");
    }
}

// ---------- GTA III 1.0 ----------

// Код 0x56A6B5..0x56A6CE в gta3.exe 1.0:
//   cmp  eax, ebp                 ; FindPlayerVehicle() == veh ?
//   fldz x4
//   jne  0x56A6D3                 ; не машина игрока -> ветка NPC   <-- патчим в jmp
//   fcompp
//   fcompp
//   mov  ecx, ebx
//   push ebp
//   push edi
//   call 0x56B0D0                 ; cAudioManager::ProcessPlayersVehicleEngine
static const uintptr_t III_SITE = 0x56A6B5;
static const uint8_t III_ORIGINAL[] = {
    0x39, 0xE8,                         // cmp eax, ebp
    0xD9, 0xEE, 0xD9, 0xEE,             // fldz; fldz
    0xD9, 0xEE, 0xD9, 0xEE,             // fldz; fldz
    0x75, 0x12,                         // jne +0x12
    0xDE, 0xD9, 0xDE, 0xD9,             // fcompp; fcompp
    0x89, 0xD9,                         // mov ecx, ebx
    0x55, 0x57,                         // push ebp; push edi
    0xE8,                               // call ... (адрес не сверяется: этот вызов мод не
                                        // меняет, и его может перехватить другой мод)
};
static const uintptr_t III_JNE = 0x56A6BF;

// Гибкий вариант: "cmp eax, ebp; fldz x4; jne npc" (0x56A6B5..0x56A6C0, 12 байт)
// заменяется на "jmp dpe_iii_stub" + 7 nop. Заглушка делает то же самое, но машину
// игрока отправляет в ветку NPC, только если включено Cars (для моделей из
// ExceptionVehicles наоборот). Регистры она сохраняет, fldz флаги не меняет,
// ветка NPC (0x56A6D3) флаги не читает, внутрь заменённых байт никто не прыгает
// (проверено по дизассемблеру gta3.exe 1.0).
extern "C" {
    uintptr_t dpe_iii_npc    __asm__("dpe_iii_npc")    = 0x56A6D3; // ветка NPC
    uintptr_t dpe_iii_player __asm__("dpe_iii_player") = 0x56A6C1; // ветка игрока
}
extern "C" void IIIBranchStub() __asm__("dpe_iii_stub");
__asm__(
    ".text\n"
    ".globl dpe_iii_stub\n"
    "dpe_iii_stub:\n"
    "    fldz\n"
    "    fldz\n"
    "    fldz\n"
    "    fldz\n"
    "    cmpl   %ebp, %eax\n"            // FindPlayerVehicle() == veh ?
    "    jne    1f\n"                    // не машина игрока -> NPC
    "    pushl  %eax\n"
    "    movzbl dpe_iii_cars, %eax\n"   // 1 = NPC
    "    pushl  %ecx\n"
    "    movzwl 0x5c(%ebp), %ecx\n"     // m_modelIndex, 0..65535: вся карта dpe_exceptions
    "    btl    %ecx, dpe_exceptions\n" // модель в ExceptionVehicles?
    "    jnc    2f\n"
    "    xorl   $1, %eax\n"              // наоборот
    "2:\n"
    "    popl   %ecx\n"
    "    testl  %eax, %eax\n"
    "    popl   %eax\n"                  // pop флаги не меняет
    "    jne    1f\n"                    // Cars=1 (или исключение при Cars=0) -> NPC
    "    jmp    *dpe_iii_player\n"
    "1:\n"
    "    jmp    *dpe_iii_npc\n"
);

// Громкость. Код 0x56AA66..0x56AA79 (ветка NPC, esp+8 = emittingVol, ebp = машина):
//   fcompp; fcompp
//   mov  al, [esp+8]              ; <- 0x56AA6A, заменяется на call dpe_iii_vol_stub; nop
//   mov  ecx, ebx
//   push dword [ebx+0x30]         ; дистанция
//   push dword [0x606A34]         ; 50.0
//   push eax
//   call 0x57ABB0                 ; cAudioManager::ComputeVolume
static const uintptr_t III_VOL_SITE = 0x56AA66;
static const uint8_t III_VOL_ORIGINAL[] = {
    0xDE, 0xD9, 0xDE, 0xD9,             // fcompp; fcompp
    0x8A, 0x44, 0x24, 0x08,             // mov al, [esp+8]
    0x89, 0xD9,                         // mov ecx, ebx
    0xFF, 0x73, 0x30,                   // push dword ptr [ebx+0x30]
};
static const uintptr_t III_VOL_CALL = 0x56AA6A;

// FindPlayerVehicle (0x4A10C0) портит только eax и ecx, FPU-стек здесь пуст.
extern "C" void IIIVolStub() __asm__("dpe_iii_vol_stub");
__asm__(
    ".text\n"
    ".globl dpe_iii_vol_stub\n"
    "dpe_iii_vol_stub:\n"
    "    pushl  %edx\n"
    "    movl   $0x4a10c0, %eax\n"
    "    call   *%eax\n"                 // FindPlayerVehicle()
    "    testl  %eax, %eax\n"
    "    je     1f\n"
    "    cmpl   %ebp, %eax\n"            // машина игрока?
    "    jne    1f\n"
    "    leal   0x10(%esp), %ecx\n"      // emittingVol (esp+8 у вызывающего)
    "    call   dpe_scale_vol\n"
    "1:\n"
    "    popl   %edx\n"
    "    movzbl 0xc(%esp), %eax\n"       // mov al, [esp+8]
    "    movl   %ebx, %ecx\n"            // mov ecx, ebx
    "    ret\n"
);

static bool IsIII10() {
    static const uint8_t entry[8] = { 0x55, 0x89, 0xE5, 0x53, 0x83, 0xEC, 0x48, 0x55 };
    return BytesEqual(0x5C1E70, entry, sizeof(entry));
}

static void PatchIII() {
    g_findPlayerVehicle = 0x4A10C0;
    g_audioManager      = (const uint8_t*)0x880FC0;
    g_sampleManager     = 0x7341E0;
    g_stopChannel       = 0x567BE0;
    g_justEnteredCar    = 0x6508C4;
    g_gameTimeMs        = (const int32_t*)0x885B48;     // CTimer::m_snTimeInMilliseconds
    g_findPlayerPed     = 0x4A1150;
    g_audioEntities     = 0x1DC8;
    g_audioEntityCount  = 200;
    g_explosions        = { 0x64E208, 0x3C, 48, 0x24 }; // gaExplosion

    if ((g_flexible || g_haveExceptions || g_cars) &&
        SiteMatches(III_SITE, III_ORIGINAL, sizeof(III_ORIGINAL), L"III engine (Cars)")) {
        if (g_flexible || g_haveExceptions) {
            g_mainPatched = WriteJmp(III_SITE, (uintptr_t)&IIIBranchStub, 12);
        } else {
            static const uint8_t jmpShort[1] = { 0xEB }; // jne -> jmp
            g_mainPatched = WriteBytes(III_JNE, jmpShort, sizeof(jmpShort));
        }
    }
    if (g_flexible || ((g_cars || g_haveExceptions) && dpe_volume != 100)) {
        if (SiteMatches(III_VOL_SITE, III_VOL_ORIGINAL, sizeof(III_VOL_ORIGINAL), L"III Volume")) {
            g_volPatched = WriteVolumeCall(III_VOL_CALL, (void*)&IIIVolStub);
        }
    }
    if (g_flexible || (dpe_muscle && (g_cars || g_haveExceptions))) {
        g_musclePatched = HookIIIMuscle();
    }
    if (g_flexible || (dpe_saengine && (g_cars || g_haveExceptions))) {
        g_saEngPatched = HookSaEngine(0x56AC63, 0x57B070, (void*)&IIISaEngineStub, &dpe_iii_queue_fn,
                                      L"III SAStyleEngine");
    }
    if (g_flexible || g_worldVolume != 100) {
        g_worldHooked = HookQueue(0x57B070, III_QUEUE_ORIGINAL, sizeof(III_QUEUE_ORIGINAL), (void*)&IIIQueueStub,
                                  L"III WorldVolume");
    }
}

// ---------------------------------------------

// ---------- Перечитывание ini по клавише ----------
//
// После обновления клавиатуры сравниваем NewKeyState и OldKeyState,
// чтобы обработать только кадр нажатия. Раскладка CKeyboardState - см. KeyField.

static uintptr_t g_newKeyState = 0;
static uintptr_t g_oldKeyState = 0;
static uintptr_t g_inputUpdate = 0; // CPad::UpdatePads или перехватчик другого мода

static bool GameKeyDown(const int16_t* ks, int vk) {
    const int field = KeyField(vk);
    if (field < 0) {
        return false;
    }
    if (vk >= 'A' && vk <= 'Z') {
        return ks[field] != 0 || ks[field + ('a' - 'A')] != 0;
    }
    return ks[field] != 0;
}

static void CheckReloadKey() {
    if (g_reloadKey && GameKeyDown((const int16_t*)g_newKeyState, g_reloadKey) &&
        !GameKeyDown((const int16_t*)g_oldKeyState, g_reloadKey)) {
        LoadSettings(true);
    }
}

static void __cdecl InputUpdateHook() {
    ((void(__cdecl*)())g_inputUpdate)();
    CheckReloadKey();
}

static bool SetReloadKeyStates(uintptr_t newKeys, uintptr_t oldKeys) {
    constexpr size_t keyBytes = KB_COUNT * sizeof(int16_t);
    if (!IsReadable(newKeys, keyBytes) || !IsReadable(oldKeys, keyBytes)) {
        return false;
    }
    g_newKeyState = newKeys;
    g_oldKeyState = oldKeys;
    return true;
}

// Точный адрес вызова CPad::UpdatePads в CGame::Process известен во всех трёх играх
// (SA: 0x53BEE6, сверено по exe). Если его уже перехватил другой мод (GInput и т.п.),
// мод встаёт в цепочку перед ним.
static const wchar_t* g_reloadKeyVia = L"off";

static void HookReloadKey(uintptr_t newKeys, uintptr_t oldKeys, uintptr_t at, uintptr_t updatePads,
                          const wchar_t* what) {
    if (!SetReloadKeyStates(newKeys, oldKeys)) {
        Msg().Put(what).Put(L": keyboard state not readable, in-game reload is off").Send();
        return;
    }
    if (HookCall(at, updatePads, (uintptr_t)&InputUpdateHook, &g_inputUpdate, what)) {
        g_reloadKeyVia = L"CPad::UpdatePads";
        return;
    }
    // San Andreas: если вызов нельзя перехватить, клавиша проверяется при обработке звука,
    // не чаще раза за кадр (SaCalcVolumeHook). Короткое нажатие в кадре без звуков может
    // потеряться.
    if (g_isSA && g_worldHooked && IsReadable(SA_FRAME_COUNTER, sizeof(uint32_t))) {
        g_saReloadFrame = (const uint32_t*)SA_FRAME_COUNTER;
        g_reloadKeyVia = L"sound processing (fallback)";
        Msg().Put(what).Put(L": checked from sound processing instead").Send();
        return;
    }
    Msg().Put(what).Put(L": in-game reload is off").Send();
}

// После перечитывания: функция включена в ini, но её патч не стоит (место в коде занял
// другой мод, см. сообщения при запуске) или не ставился (ReloadKey не было при запуске).
static void ReportUnavailable(bool reloading) {
    if (!reloading) return;
    const bool npcWanted = g_cars || (g_hasBikes || g_isSA ? g_bikes : false) || (g_isSA && g_quads) ||
                           g_haveExceptions;
    struct { bool wanted, ok; const wchar_t* name; } list[] = {
        { npcWanted, g_isSA ? g_saEngineHooked : g_mainPatched, L"Cars/Bikes/Quads/ExceptionVehicles" },
        { dpe_volume != 100, g_isSA ? g_saVolHooked : g_volPatched, L"Volume" },
        { g_worldVolume != 100, g_worldHooked, L"WorldVolume" },
        { g_isSA && g_saVcStyle, g_saVcHooked, L"IIIVCStyleEngine" },
        { dpe_muscle && npcWanted && (!g_isSA || g_saVcStyle), g_isSA ? g_saMuscleHooked : g_musclePatched,
          L"AltMuscleSound" },
        { !g_isSA && dpe_saengine && npcWanted, g_saEngPatched, L"SAStyleEngine" },
    };
    for (const auto& f : list) {
        if (f.wanted && !f.ok) {
            Msg().Put(f.name).Put(L": enabled in ini, but its patch is not installed (see the startup messages)").Send();
        }
    }
}

static const wchar_t* OnOff(bool on) { return on ? L"ready" : L"not installed"; }

// Одна строка при запуске: какие патчи стоят (стоит - не значит включено в ini: при
// ReloadKey патчи ставятся заранее, чтобы функции можно было включить в игре).
static void ReportStartup() {
    Msg m;
    m.Put(L"2.0.1 [").Put(g_gameIniSection).Put(L"] patches: engine ")
     .Put(OnOff(g_isSA ? g_saEngineHooked : g_mainPatched))
     .Put(L", Volume ").Put(OnOff(g_isSA ? g_saVolHooked : g_volPatched))
     .Put(L", WorldVolume ").Put(OnOff(g_worldHooked));
    if (g_isSA) {
        m.Put(L", IIIVCStyleEngine ").Put(OnOff(g_saVcHooked))
         .Put(L", AltMuscleSound ").Put(OnOff(g_saMuscleHooked));
    } else {
        m.Put(L", SAStyleEngine ").Put(OnOff(g_saEngPatched))
         .Put(L", AltMuscleSound ").Put(OnOff(g_musclePatched));
    }
    m.Put(L"; ReloadKey ");
    if (g_flexible && g_reloadKey) {
        m.Put(L"vk ").Hex((uint32_t)g_reloadKey).Put(L" via ").Put(g_reloadKeyVia);
    } else {
        m.Put(L"off");
    }
    m.Send();
}

// ---------------------------------------------

BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID) {
    if (reason != DLL_PROCESS_ATTACH) {
        return TRUE;
    }
    DisableThreadLibraryCalls(hinst);
    g_isSA = IsSA10US();
    const bool isVC = !g_isSA && IsVC10();
    const bool isIII = !g_isSA && !isVC && IsIII10();
    if (!g_isSA && !isVC && !isIII) {
        Msg().Put(L"unsupported game or version (supported: gta_sa.exe 1.0 US, gta-vc.exe 1.0, "
                  L"gta3.exe 1.0), nothing changed").Send();
        return TRUE;
    }
    if (g_isSA)     { g_gameIniSection = L"SA";  g_muscleDefaultCars = MUSCLE_CARS_SA; }
    else if (isVC)  { g_gameIniSection = L"VC";  g_muscleDefaultCars = MUSCLE_CARS_VC; }
    else            { g_gameIniSection = L"III"; g_muscleDefaultCars = MUSCLE_CARS_III; }
    LoadConfig(hinst);

    // Каждая часть ставится сама по себе: отказ одной не выключает остальные (WorldVolume
    // и ReloadKey работают, даже если место основного патча занял другой мод).
    if (g_isSA) {
        PatchSA();
        if (g_flexible) HookReloadKey(0xB73190, 0xB72F20, 0x53BEE6, 0x541DD0, L"SA ReloadKey");
    } else if (isVC) {
        PatchVC();
        if (g_flexible) HookReloadKey(0x7D15A8, 0x7DDB88, 0x4A4412, 0x4AB6C0, L"VC ReloadKey");
    } else {
        PatchIII();
        if (g_flexible) HookReloadKey(0x6E60D0, 0x6F1E70, 0x48C850, 0x492720, L"III ReloadKey");
    }
    ReportStartup();
    return TRUE;
}
