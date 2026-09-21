// Walking Through the Black - GPL-3.0-or-later
#pragma once

// Read-only Steam 1.0.65 layout. No native calls or container writes here.
// Evidence and lifetime rules: docs/construccion-accesibilidad.md.
namespace BuildWallState
{
    struct State
    {
        PreviewBuilding* current;
        unsigned plans;
        bool wall, chain;
        Ogre::Vector3 start, end;
        std::vector<PreviewBuilding*> pieces;
        State() : current(NULL), plans(0), wall(false), chain(false), start(0,0,0), end(0,0,0) {}
    };
    inline bool Copy(const void* object, size_t offset, void* out, size_t size)
    {
        SIZE_T copied = 0;
        return object != NULL && ReadProcessMemory(GetCurrentProcess(),
            static_cast<const unsigned char*>(object) + offset, out, size, &copied) && copied == size;
    }
    inline bool Supported()
    {
        const void* image = GetModuleHandleW(NULL);
        IMAGE_DOS_HEADER dos = {};
        IMAGE_NT_HEADERS64 nt = {};
        return Copy(image, 0, &dos, sizeof(dos)) && dos.e_magic == IMAGE_DOS_SIGNATURE &&
            dos.e_lfanew > 0 && dos.e_lfanew < 0x100000 &&
            Copy(image, dos.e_lfanew, &nt, sizeof(nt)) && nt.Signature == IMAGE_NT_SIGNATURE &&
            nt.FileHeader.Machine == IMAGE_FILE_MACHINE_AMD64 &&
            nt.OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC &&
            nt.FileHeader.TimeDateStamp == 0x65d604d7 && nt.OptionalHeader.SizeOfImage == 0x232c000;
    }
    inline bool Finite(const Ogre::Vector3& p)
    { return _finite(p.x) && _finite(p.y) && _finite(p.z); }
    inline bool Read(const void* owner, State& state)
    {
        state = State();
        if (!Copy(owner, 8, &state.plans, sizeof(state.plans)) || state.plans > 65536 ||
            !Copy(owner, 0x18, &state.current, sizeof(state.current))) return false;
        if (state.current == NULL) return true;
        const void* table = NULL;
        if (!Copy(state.current, 0, &table, sizeof(table))) return false;
        state.wall = table == reinterpret_cast<const unsigned char*>(GetModuleHandleW(NULL)) + 0x16d1e68;
        if (!state.wall) return true;
        const void* chain = NULL;
        if (!Copy(state.current, 0x158, &chain, sizeof(chain))) return false;
        state.chain = chain != NULL;
        if (!state.chain) return true;
        unsigned count = 0;
        const void* items = NULL;
        if (!Copy(chain, 0x10, &count, sizeof(count)) || count > 4096 ||
            !Copy(chain, 0x18, &items, sizeof(items)) ||
            !Copy(chain, 0x28, &state.start, sizeof(state.start)) ||
            !Copy(chain, 0x44, &state.end, sizeof(state.end)) ||
            !Finite(state.start) || !Finite(state.end)) return false;
        state.pieces.resize(count);
        if (count && !Copy(items, 0, &state.pieces[0], count * sizeof(PreviewBuilding*))) return false;
        for (size_t i = 0; i < state.pieces.size(); ++i)
        {
            const void* pieceTable = NULL;
            if (!Copy(state.pieces[i], 0, &pieceTable, sizeof(pieceTable)) || pieceTable != table) return false;
        }
        return true;
    }
}
