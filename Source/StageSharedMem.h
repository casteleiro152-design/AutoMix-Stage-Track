#pragma once

#include <JuceHeader.h>
#include <cstring>
#include <cstdint>
#include <vector>

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
#endif

static constexpr int kMaxStageTracks = 64;

struct SharedTrackSlot
{
    uint32_t inUse = 0;
    uint64_t nodeId = 0;
    int64_t  lastHeartbeatMs = 0;
    char     trackName[64] = {};

    int32_t  styleIndex = 0;
    int32_t  instrumentIndex = 0;
    float    pan = 0.0f;
    float    fader = 0.0f;
    float    reverb = 20.0f;
    float    eqLow = 0.0f;
    float    eqMid = 0.0f;
    float    eqHigh = 0.0f;
    int32_t  mute = 0;

    // Pending remote command written by AutoMix Stage Master -> read by AutoMix Stage Track
    uint32_t pendingRemote = 0;
    int32_t  remoteStyleIndex = 0;
    int32_t  remoteInstrumentIndex = 0;
    float    remotePan = 0.0f;
    float    remoteFader = 0.0f;
    float    remoteReverb = 20.0f;
    float    remoteEqLow = 0.0f;
    float    remoteEqMid = 0.0f;
    float    remoteEqHigh = 0.0f;
    int32_t  remoteMute = 0;
};

struct SharedStageMemory
{
    uint32_t magic = 0;
    uint64_t nextNodeId = 1;
    SharedTrackSlot slots[kMaxStageTracks];
};

struct TrackSnapshot
{
    uint64_t nodeId = 0;
    juce::String trackName;
    int styleIndex = 0;
    int instrumentIndex = 0;
    float pan = 0.0f;
    float fader = 0.0f;
    float reverb = 20.0f;
    float eqLow = 0.0f;
    float eqMid = 0.0f;
    float eqHigh = 0.0f;
    bool mute = false;
};

class StageSharedBridge
{
public:
    static StageSharedBridge& getInstance()
    {
        static StageSharedBridge instance;
        return instance;
    }

    uint64_t registerTrack(const juce::String& name)
    {
        ScopedBridgeLock lock(*this);
        if (!lock.isLocked() || shared == nullptr) return 0;

        cleanupStaleSlots();
        uint64_t id = shared->nextNodeId++;
        if (id == 0) id = shared->nextNodeId++;

        for (int i = 0; i < kMaxStageTracks; ++i)
        {
            if (shared->slots[i].inUse == 0)
            {
                auto& s = shared->slots[i];
                std::memset(&s, 0, sizeof(SharedTrackSlot));
                s.inUse = 1;
                s.nodeId = id;
                s.lastHeartbeatMs = juce::Time::currentTimeMillis();
                copyStringToBuf(name.isNotEmpty() ? name : ("Track " + juce::String(id)), s.trackName, sizeof(s.trackName));
                return id;
            }
        }
        return 0;
    }

    void unregisterTrack(uint64_t nodeId)
    {
        if (nodeId == 0) return;
        ScopedBridgeLock lock(*this);
        if (!lock.isLocked() || shared == nullptr) return;

        for (int i = 0; i < kMaxStageTracks; ++i)
        {
            if (shared->slots[i].inUse && shared->slots[i].nodeId == nodeId)
            {
                shared->slots[i].inUse = 0;
                shared->slots[i].nodeId = 0;
                return;
            }
        }
    }

    void publishTrackState(uint64_t nodeId,
                           const juce::String& trackName,
                           int styleIdx, int instIdx,
                           float pan, float fader, float reverb,
                           float eqLow, float eqMid, float eqHigh,
                           bool mute)
    {
        if (nodeId == 0) return;
        ScopedBridgeLock lock(*this);
        if (!lock.isLocked() || shared == nullptr) return;

        for (int i = 0; i < kMaxStageTracks; ++i)
        {
            auto& s = shared->slots[i];
            if (s.inUse && s.nodeId == nodeId)
            {
                s.lastHeartbeatMs = juce::Time::currentTimeMillis();
                if (trackName.isNotEmpty())
                    copyStringToBuf(trackName, s.trackName, sizeof(s.trackName));

                if (s.pendingRemote == 0)
                {
                    s.styleIndex = styleIdx;
                    s.instrumentIndex = instIdx;
                    s.pan = pan;
                    s.fader = fader;
                    s.reverb = reverb;
                    s.eqLow = eqLow;
                    s.eqMid = eqMid;
                    s.eqHigh = eqHigh;
                    s.mute = mute ? 1 : 0;
                }
                return;
            }
        }
    }

    bool consumePendingRemote(uint64_t nodeId, TrackSnapshot& outCmd)
    {
        if (nodeId == 0) return false;
        ScopedBridgeLock lock(*this);
        if (!lock.isLocked() || shared == nullptr) return false;

        for (int i = 0; i < kMaxStageTracks; ++i)
        {
            auto& s = shared->slots[i];
            if (s.inUse && s.nodeId == nodeId && s.pendingRemote != 0)
            {
                s.styleIndex = s.remoteStyleIndex;
                s.instrumentIndex = s.remoteInstrumentIndex;
                s.pan = s.remotePan;
                s.fader = s.remoteFader;
                s.reverb = s.remoteReverb;
                s.eqLow = s.remoteEqLow;
                s.eqMid = s.remoteEqMid;
                s.eqHigh = s.remoteEqHigh;
                s.mute = s.remoteMute;
                s.pendingRemote = 0;

                outCmd = slotToSnapshot(s);
                return true;
            }
        }
        return false;
    }

    void sendRemoteCommand(uint64_t targetNodeId,
                           int styleIdx, int instIdx,
                           float pan, float fader, float reverb,
                           float eqLow, float eqMid, float eqHigh,
                           bool mute)
    {
        if (targetNodeId == 0) return;
        ScopedBridgeLock lock(*this);
        if (!lock.isLocked() || shared == nullptr) return;

        for (int i = 0; i < kMaxStageTracks; ++i)
        {
            auto& s = shared->slots[i];
            if (s.inUse && s.nodeId == targetNodeId)
            {
                s.remoteStyleIndex = styleIdx;
                s.remoteInstrumentIndex = instIdx;
                s.remotePan = pan;
                s.remoteFader = fader;
                s.remoteReverb = reverb;
                s.remoteEqLow = eqLow;
                s.remoteEqMid = eqMid;
                s.remoteEqHigh = eqHigh;
                s.remoteMute = mute ? 1 : 0;
                s.pendingRemote = 1;

                // Mirror immediately for smooth Master UI
                s.styleIndex = styleIdx;
                s.instrumentIndex = instIdx;
                s.pan = pan;
                s.fader = fader;
                s.reverb = reverb;
                s.eqLow = eqLow;
                s.eqMid = eqMid;
                s.eqHigh = eqHigh;
                s.mute = mute ? 1 : 0;
                return;
            }
        }
    }

    std::vector<TrackSnapshot> getActiveTracks()
    {
        std::vector<TrackSnapshot> result;
        ScopedBridgeLock lock(*this);
        if (!lock.isLocked() || shared == nullptr) return result;

        cleanupStaleSlots();
        for (int i = 0; i < kMaxStageTracks; ++i)
        {
            if (shared->slots[i].inUse)
                result.push_back(slotToSnapshot(shared->slots[i]));
        }
        return result;
    }

    bool getTrackById(uint64_t targetId, TrackSnapshot& outTrack)
    {
        if (targetId == 0) return false;
        ScopedBridgeLock lock(*this);
        if (!lock.isLocked() || shared == nullptr) return false;

        for (int i = 0; i < kMaxStageTracks; ++i)
        {
            if (shared->slots[i].inUse && shared->slots[i].nodeId == targetId)
            {
                outTrack = slotToSnapshot(shared->slots[i]);
                return true;
            }
        }
        return false;
    }

    static int detectInstrumentFromName(const juce::String& name)
    {
        auto lower = name.toLowerCase();
        if (lower.contains("coro") || lower.contains("bgv") || lower.contains("harmon")) return 1;
        if (lower.contains("voz") || lower.contains("vox") || lower.contains("vocal") || lower.contains("lead")) return 0;
        if (lower.contains("solo") && (lower.contains("gtr") || lower.contains("guit"))) return 2;
        if (lower.contains("gtr") || lower.contains("guit") || lower.contains("acust")) return 3;
        if (lower.contains("bajo") || lower.contains("bass")) return 4;
        if (lower.contains("kick") || lower.contains("bombo") || lower.contains("bateria") || lower.contains("drum")) return 5;
        if (lower.contains("snare") || lower.contains("tarola") || lower.contains("caja")) return 6;
        if (lower.contains("perc") || lower.contains("chime") || lower.contains("bell") || lower.contains("conga") || lower.contains("shaker")) return 7;
        if (lower.contains("tecla") || lower.contains("piano") || lower.contains("key") || lower.contains("synth") || lower.contains("organ")) return 8;
        if (lower.contains("cuerda") || lower.contains("violin") || lower.contains("string") || lower.contains("viento") || lower.contains("brass") || lower.contains("pad")) return 9;
        return 0;
    }

private:
    StageSharedBridge()
    {
       #if JUCE_WINDOWS
        hMutex = CreateMutexW(nullptr, FALSE, L"Local\\AutoMixStageSuite_Mutex_v3");
        hMapFile = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE,
                                      0, static_cast<DWORD>(sizeof(SharedStageMemory)),
                                      L"Local\\AutoMixStageSuite_SharedMem_v3");
        if (hMapFile != nullptr)
        {
            shared = static_cast<SharedStageMemory*>(
                MapViewOfFile(hMapFile, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(SharedStageMemory)));

            ScopedBridgeLock lock(*this);
            if (lock.isLocked() && shared != nullptr && shared->magic != 0x414D5333u)
            {
                std::memset(shared, 0, sizeof(SharedStageMemory));
                shared->magic = 0x414D5333u;
                shared->nextNodeId = 1;
            }
        }
       #else
        shared = &fallbackMem;
        shared->magic = 0x414D5333u;
        shared->nextNodeId = 1;
       #endif
    }

    ~StageSharedBridge()
    {
       #if JUCE_WINDOWS
        if (shared != nullptr) UnmapViewOfFile(shared);
        if (hMapFile != nullptr) CloseHandle(hMapFile);
        if (hMutex != nullptr) CloseHandle(hMutex);
       #endif
    }

    struct ScopedBridgeLock
    {
        explicit ScopedBridgeLock(StageSharedBridge& b) : bridge(b)
        {
           #if JUCE_WINDOWS
            if (bridge.hMutex != nullptr)
            {
                DWORD res = WaitForSingleObject(bridge.hMutex, 10);
                locked = (res == WAIT_OBJECT_0 || res == WAIT_ABANDONED);
            }
           #else
            locked = true;
           #endif
        }
        ~ScopedBridgeLock()
        {
           #if JUCE_WINDOWS
            if (locked && bridge.hMutex != nullptr)
                ReleaseMutex(bridge.hMutex);
           #endif
        }
        bool isLocked() const noexcept { return locked; }
        StageSharedBridge& bridge;
        bool locked = false;
    };

    void cleanupStaleSlots()
    {
        if (shared == nullptr) return;
        const int64_t now = juce::Time::currentTimeMillis();
        for (int i = 0; i < kMaxStageTracks; ++i)
        {
            if (shared->slots[i].inUse && (now - shared->slots[i].lastHeartbeatMs) > 3000)
            {
                shared->slots[i].inUse = 0;
                shared->slots[i].nodeId = 0;
            }
        }
    }

    static void copyStringToBuf(const juce::String& str, char* dst, size_t dstSize)
    {
        if (dstSize == 0) return;
        auto utf8 = str.toRawUTF8();
        std::strncpy(dst, utf8, dstSize - 1);
        dst[dstSize - 1] = '\0';
    }

    static TrackSnapshot slotToSnapshot(const SharedTrackSlot& s)
    {
        TrackSnapshot t;
        t.nodeId = s.nodeId;
        t.trackName = juce::String::fromUTF8(s.trackName);
        t.styleIndex = s.styleIndex;
        t.instrumentIndex = s.instrumentIndex;
        t.pan = s.pan;
        t.fader = s.fader;
        t.reverb = s.reverb;
        t.eqLow = s.eqLow;
        t.eqMid = s.eqMid;
        t.eqHigh = s.eqHigh;
        t.mute = (s.mute != 0);
        return t;
    }

    SharedStageMemory* shared = nullptr;
   #if JUCE_WINDOWS
    HANDLE hMapFile = nullptr;
    HANDLE hMutex = nullptr;
   #else
    SharedStageMemory fallbackMem;
   #endif
};
