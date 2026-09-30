// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
#include "MarkerAudio.h"
#include "MarkerMath.h"
#include "LowPass.h"
#include "Paths.h"
#include "Log.h"
#include "Text.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <mmsystem.h>
#include <dsound.h>
#include <cstring>
#include <float.h>
#include <fstream>
#include <map>
#include <vector>

namespace
{
    struct Wave
    {
        WAVEFORMATEX format;
        std::vector<char> samples;
        Wave() { std::memset(&format, 0, sizeof(format)); }
    };
    struct Voice
    {
        IDirectSoundBuffer* buffer;
        unsigned tag;
        bool traced;
        LONG lastPan, lastVolume;
        DWORD lastFrequency;
        DWORD pulseFrequency;
        std::vector<char> filtered;
        Voice() : buffer(NULL), tag(0), traced(false), lastPan(0),
            lastVolume(0), lastFrequency(0), pulseFrequency(0) {}
    };
    IDirectSound8* g_device = NULL;
    Wave g_waves[MarkerAudio::SoundCount - 1];
    std::map<std::pair<MarkerAudio::Owner, unsigned>, Voice> g_voices;

    unsigned U16(const char* bytes)
    {
        return static_cast<unsigned char>(bytes[0]) |
            (static_cast<unsigned>(static_cast<unsigned char>(bytes[1])) << 8);
    }
    unsigned U32(const char* bytes)
    {
        return U16(bytes) | (U16(bytes + 2) << 16);
    }

    bool Load(unsigned tag)
    {
        Wave& wave = g_waves[tag - 1];
        if (!wave.samples.empty()) return true;
        const wchar_t* names[] = { L"focus1.wav", L"focus2.wav", L"focus3.wav", L"focus4.wav", L"focus5.wav", L"focus6.wav", L"focus7.wav", L"alert1.wav", L"alert2.wav", L"alert3.wav", L"combat1.wav", L"dead1.wav", L"unit1.wav", L"item1.wav", L"building1.wav", L"building2.wav", L"ally1.wav", L"animal1.wav", L"ping1.wav" };
        const std::wstring path = Paths::ModuleFolder() + L"\\sounds\\sonar\\" + names[tag - 1];
        std::ifstream file(path.c_str(), std::ios::binary | std::ios::ate);
        if (!file.is_open()) return false;
        const std::streamoff length = file.tellg();
        // Reject truncated/oversized replacements before allocating or handing
        // anything to the driver. The shipped mono PCM files are 28,844 bytes.
        if (length < 44 || length > 16 * 1024 * 1024) return false;
        std::vector<char> bytes(static_cast<size_t>(length));
        file.seekg(0);
        if (!file.read(&bytes[0], static_cast<std::streamsize>(length))) return false;
        if (std::memcmp(&bytes[0], "RIFF", 4) != 0 ||
            std::memcmp(&bytes[8], "WAVE", 4) != 0) return false;
        const size_t end = static_cast<size_t>(U32(&bytes[4])) + 8;
        if (end > bytes.size() || end < 12) return false;
        size_t dataAt = 0, dataSize = 0;
        WAVEFORMATEX format = {};
        for (size_t at = 12; at + 8 <= end; )
        {
            const size_t size = U32(&bytes[at + 4]);
            const size_t payload = at + 8;
            if (size > end - payload) return false;
            if (std::memcmp(&bytes[at], "fmt ", 4) == 0)
            {
                if (size < 16) return false;
                format.wFormatTag = static_cast<WORD>(U16(&bytes[payload]));
                format.nChannels = static_cast<WORD>(U16(&bytes[payload + 2]));
                format.nSamplesPerSec = U32(&bytes[payload + 4]);
                format.nAvgBytesPerSec = U32(&bytes[payload + 8]);
                format.nBlockAlign = static_cast<WORD>(U16(&bytes[payload + 12]));
                format.wBitsPerSample = static_cast<WORD>(U16(&bytes[payload + 14]));
            }
            else if (std::memcmp(&bytes[at], "data", 4) == 0)
            {
                dataAt = payload;
                dataSize = size;
            }
            at = payload + size + (size & 1);
        }
        if (format.wFormatTag != WAVE_FORMAT_PCM || format.nChannels != 1 ||
            format.wBitsPerSample != 16 || format.nBlockAlign != 2 ||
            format.nSamplesPerSec < 8000 || format.nSamplesPerSec > 96000 ||
            format.nAvgBytesPerSec != format.nSamplesPerSec * 2 ||
            dataSize == 0 || dataSize % 2 != 0) return false;
        wave.samples.assign(bytes.begin() + dataAt, bytes.begin() + dataAt + dataSize);
        wave.format = format;
        Log::Write("Marker audio: loaded sound " + Text::Number(tag) + ", " +
            Text::Number(format.nSamplesPerSec) + " Hz; " + Text::Number(dataSize) + " bytes.");
        return true;
    }

    bool Fill(Voice& voice)
    {
        const Wave& wave = g_waves[voice.tag - 1];
        const std::vector<char>& samples = voice.filtered.empty() ? wave.samples : voice.filtered;
        void* first = NULL;
        void* second = NULL;
        DWORD firstBytes = 0, secondBytes = 0;
        if (FAILED(voice.buffer->Lock(0, static_cast<DWORD>(wave.samples.size()),
            &first, &firstBytes, &second, &secondBytes, 0))) return false;
        std::memcpy(first, &samples[0], firstBytes);
        if (secondBytes != 0)
            std::memcpy(second, &samples[firstBytes], secondBytes);
        return SUCCEEDED(voice.buffer->Unlock(first, firstBytes, second, secondBytes));
    }

    void TraceControls(unsigned id, Voice& voice, LONG requestedPan,
                       DWORD requestedFrequency, LONG requestedVolume)
    {
        // A calculated mix in Markers::Tick does not prove what the native
        // buffer retained. Read after Play, including when reusing a buffer.
        LONG pan = 0, volume = 0;
        DWORD frequency = 0;
        const HRESULT panResult = voice.buffer->GetPan(&pan);
        const HRESULT volumeResult = voice.buffer->GetVolume(&volume);
        const HRESULT frequencyResult = voice.buffer->GetFrequency(&frequency);
        if (FAILED(panResult) || FAILED(volumeResult) || FAILED(frequencyResult))
        {
            Log::Write("Marker audio: native control read failed for voice " + Text::Number(id) +
                "; pan HRESULT " + Text::Signed(panResult) + ", volume HRESULT " +
                Text::Signed(volumeResult) + ", frequency HRESULT " + Text::Signed(frequencyResult));
            return;
        }
        const bool mismatch = pan != requestedPan || volume != requestedVolume || frequency != requestedFrequency;
        if (!voice.traced || mismatch || pan != voice.lastPan ||
            volume != voice.lastVolume || frequency != voice.lastFrequency)
        {
            Log::Write("Marker audio: voice " + Text::Number(id) + " sound " + Text::Number(voice.tag) +
                "; native/requested pan " + Text::Signed(pan) + "/" + Text::Signed(requestedPan) +
                " cB, volume " + Text::Signed(volume) + "/" + Text::Signed(requestedVolume) +
                " cB, frequency " + Text::Number(frequency) + "/" + Text::Number(requestedFrequency) +
                " Hz" + (mismatch ? "; MISMATCH." : "; matched."));
            voice.traced = true;
            voice.lastPan = pan;
            voice.lastVolume = volume;
            voice.lastFrequency = frequency;
        }
    }
}

namespace MarkerAudio
{
    void Remove(unsigned id, Owner owner)
    {
        const std::map<std::pair<MarkerAudio::Owner, unsigned>, Voice>::iterator it = g_voices.find(std::make_pair(owner, id));
        if (it == g_voices.end()) return;
        if (it->second.buffer != NULL)
        {
            it->second.buffer->Stop();
            it->second.buffer->Release();
        }
        g_voices.erase(it);
    }

    bool Prepare(unsigned id, unsigned tag, Owner owner)
    {
        try
        {
            if (tag < 1 || tag >= SoundCount) return false;
            const std::map<std::pair<MarkerAudio::Owner, unsigned>, Voice>::const_iterator it = g_voices.find(std::make_pair(owner, id));
            if (it != g_voices.end() && it->second.tag == tag) return true;
            if (!Load(tag)) return false;
            if (g_device == NULL)
            {
                const HWND window = GetForegroundWindow();
                DWORD process = 0;
                if (window != NULL) GetWindowThreadProcessId(window, &process);
                if (process != GetCurrentProcessId()) return false;
                if (FAILED(DirectSoundCreate8(NULL, &g_device, NULL))) return false;
                if (FAILED(g_device->SetCooperativeLevel(window, DSSCL_NORMAL)))
                {
                    g_device->Release();
                    g_device = NULL;
                    return false;
                }
            }
            Wave& wave = g_waves[tag - 1];
            DSBUFFERDESC desc = {};
            desc.dwSize = sizeof(desc);
            desc.dwFlags = DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLPAN |
                DSBCAPS_CTRLFREQUENCY | DSBCAPS_LOCSOFTWARE;
            desc.dwBufferBytes = static_cast<DWORD>(wave.samples.size());
            desc.lpwfxFormat = &wave.format;
            Voice voice;
            voice.tag = tag;
            if (FAILED(g_device->CreateSoundBuffer(&desc, &voice.buffer, NULL))) return false;
            if (!Fill(voice)) { voice.buffer->Release(); return false; }
            // Do not discard a functioning tag if its replacement cannot load.
            try { g_voices.insert(std::make_pair(std::make_pair(owner, id), Voice())); }
            catch (...) { voice.buffer->Release(); return false; }
            Voice& destination = g_voices.find(std::make_pair(owner, id))->second;
            if (destination.buffer != NULL)
            {
                destination.buffer->Stop();
                destination.buffer->Release();
            }
            destination = voice;
            return true;
        }
        catch (...) { return false; }
    }

    static bool UpdateVoice(unsigned id, float pan, float pitch, float volume, bool play,
                            Owner owner, bool radar, unsigned cutoffHz)
    {
        const std::map<std::pair<MarkerAudio::Owner, unsigned>, Voice>::iterator it = g_voices.find(std::make_pair(owner, id));
        if (it == g_voices.end()) return false;
        Voice& voice = it->second;
        const Wave& wave = g_waves[voice.tag - 1];
        const double requestedFrequency = radar ?
            static_cast<double>(wave.format.nSamplesPerSec) * pitch :
            static_cast<double>(wave.format.nSamplesPerSec * pitch);
        if (!_finite(pan) || !_finite(volume) || !_finite(requestedFrequency) ||
            requestedFrequency < 100.0 || requestedFrequency > 200000.0) return false;
        const DWORD frequency = radar && !play && voice.pulseFrequency != 0 ?
            voice.pulseFrequency : static_cast<DWORD>(requestedFrequency);
        std::vector<char> filtered;
        double sourceCutoff = 0.0;
        if (radar && play && cutoffHz != 0)
        {
            // Compensate the integer rate actually sent to DirectSound, not
            // just the requested float pitch. Refilter ORIGINAL samples once
            // per pulse; never accumulate filtering or share state across voices.
            sourceCutoff = static_cast<double>(cutoffHz) * wave.format.nSamplesPerSec / frequency;
            filtered = wave.samples;
            LowPass::State state;
            if (!LowPass::ProcessPcm16(&filtered[0], filtered.size(), wave.format.nSamplesPerSec,
                                      sourceCutoff, state)) return false;
        }
        DWORD status = 0;
        if (FAILED(voice.buffer->GetStatus(&status))) return false;
        const bool lost = (status & DSBSTATUS_BUFFERLOST) != 0;
        if (lost && FAILED(voice.buffer->Restore())) return false;
        if (radar && play)
        {
            if (FAILED(voice.buffer->Stop())) return false;
            voice.filtered.swap(filtered);
        }
        if ((lost || (radar && play)) && !Fill(voice)) return false;
        const LONG nativePan = MarkerMath::Balance(pan);
        const LONG nativeVolume = MarkerMath::Attenuation(volume * MarkerMath::PanGain(pan));
        if (FAILED(voice.buffer->SetPan(nativePan)) ||
            FAILED(voice.buffer->SetFrequency(frequency)) ||
            FAILED(voice.buffer->SetVolume(nativeVolume))) return false;
        if (volume <= 0.0f) { voice.buffer->Stop(); return true; }
        if (play)
        {
            if (FAILED(voice.buffer->SetCurrentPosition(0))) return false;
            if (FAILED(voice.buffer->Play(0, 0, 0))) return false;
            if (radar)
            {
                voice.pulseFrequency = frequency;
                Log::Write("Marker audio: radar owner " + Text::Number(owner) +
                    "; voice " + Text::Number(id) + "; cutoff_hz " + Text::Number(cutoffHz) +
                    "; source_cutoff_hz " + Text::Decimal(sourceCutoff, 3) +
                    "; latched_frequency_hz " + Text::Number(frequency));
            }
            TraceControls(id, voice, nativePan, frequency, nativeVolume);
        }
        return true;
    }

    bool Update(unsigned id, float pan, float pitch, float volume, bool play, Owner owner)
    {
        return UpdateVoice(id, pan, pitch, volume, play, owner, false, 0);
    }

    bool UpdateRadar(unsigned id, float pan, float pitch, float volume, bool play, Owner owner, unsigned cutoffHz)
    {
        if (owner != Hostiles && owner != Allies && owner != Combat && owner != Fighting &&
            owner != Neutrals && owner != Animals) return false;
        try { return UpdateVoice(id, pan, pitch, volume, play, owner, true, cutoffHz); }
        catch (...) { return false; }
    }

    bool UpdateMarker(unsigned id, float pan, float pitch, float volume, bool play, unsigned cutoffHz)
    {
        try { return UpdateVoice(id, pan, pitch, volume, play, Favourites, true, cutoffHz); }
        catch (...) { return false; }
    }

    bool PlaySelection(unsigned id, float pan, float pitch, float volume, unsigned cutoffHz, Owner owner)
    {
        try { return UpdateVoice(id, pan, pitch, volume, true, owner, true, cutoffHz); }
        catch (...) { return false; }
    }

    void Stop(unsigned id, Owner owner)
    {
        const std::map<std::pair<MarkerAudio::Owner, unsigned>, Voice>::iterator it = g_voices.find(std::make_pair(owner, id));
        if (it != g_voices.end()) it->second.buffer->Stop();
    }
    void StopAll(Owner owner)
    {
        for (std::map<std::pair<MarkerAudio::Owner, unsigned>, Voice>::iterator it = g_voices.begin(); it != g_voices.end(); ++it)
            if (it->first.first == owner) it->second.buffer->Stop();
    }
    void Reset(Owner owner)
    {
        for (std::map<std::pair<Owner, unsigned>, Voice>::iterator it = g_voices.begin(); it != g_voices.end(); )
        {
            const std::pair<Owner, unsigned> key = (it++)->first;
            if (key.first == owner) Remove(key.second, owner);
        }
        if (g_voices.empty() && g_device != NULL) { g_device->Release(); g_device = NULL; }
    }
}
