#include <RED4ext/RED4ext.hpp>
#include <RED4ext/Scripting/Natives/ScriptGameInstance.hpp>
#include <tobii.h>
#include <tobii_streams.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <filesystem>
#include <string>
#include <vector>
#include <windows.h>

namespace
{
tobii_api_t* gApi{};
tobii_device_t* gDevice{};
bool gGazeSubscribed{};
bool gHeadSubscribed{};
bool gInitialized{};
bool gCameraReady{};
HMODULE gTobiiLibrary{};
RED4ext::v1::PluginHandle gPluginHandle{};
const RED4ext::v1::Sdk* gRed4extSdk{};

std::atomic<float> gGazeX{0.5F}, gGazeY{0.5F};
std::atomic<float> gHeadPitch{0.0F}, gHeadYaw{0.0F};
std::atomic<bool> gGazeValid{false}, gHeadValid{false};

RED4ext::CClassFunction* gSetLocalOrientation{};
float gFilteredYaw{};
float gFilteredPitch{};
float gHeadCenterYaw{};
float gHeadCenterPitch{};
bool gHeadCentered{};
bool gWasAiming{};

struct Settings
{
    bool enabled{true};
    bool toggleEnabled{true};
    int toggleKey{VK_F8};
    bool toggleBeep{true};
    bool trackingWhileAiming{false};
    bool snapOnADS{true};
    float snapYawCountsPerRadian{575.0F};
    float snapPitchCountsPerRadian{575.0F};
    bool gazeEnabled{true};
    bool headEnabled{true};
    float gazeYaw{0.45F};
    float gazePitch{-0.30F};
    float headYaw{-1.10F};
    float headPitch{1.25F};
    float deadzone{0.08F};
    float gazeSmoothing{0.90F};
    float cameraSmoothing{0.88F};
    float maxGazeStep{0.022F};
    float maxYaw{0.77F};
    float maxPitch{0.28F};
    bool wheelGazeCursor{true};
} gSettings;
bool gTrackingEnabled{true};

float gStableGazeX{0.5F};
float gStableGazeY{0.5F};
bool gStableGazeReady{};

void logInfo(const char* text)
{
    OutputDebugStringA(text);
    OutputDebugStringA("\n");
}

void logError(const char* text)
{
    OutputDebugStringA(text);
    OutputDebugStringA("\n");
}

std::filesystem::path pluginDirectory()
{
    HMODULE module{};
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
        GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCWSTR>(&pluginDirectory), &module);
    wchar_t path[MAX_PATH]{};
    GetModuleFileNameW(module, path, MAX_PATH);
    return std::filesystem::path(path).parent_path();
}

float readFloat(const std::filesystem::path& path, const wchar_t* key, float fallback)
{
    wchar_t value[64]{};
    const auto fallbackText = std::to_wstring(fallback);
    GetPrivateProfileStringW(L"Tracking", key, fallbackText.c_str(), value,
        static_cast<DWORD>(std::size(value)), path.c_str());
    wchar_t* end{};
    const float parsed = std::wcstof(value, &end);
    return end == value ? fallback : parsed;
}

void loadSettings()
{
    const auto path = pluginDirectory() / L"CyberpunkTobii.ini";
    gSettings.enabled = GetPrivateProfileIntW(L"Tracking", L"Enabled", 1, path.c_str()) != 0;
    gSettings.toggleEnabled =
        GetPrivateProfileIntW(L"Tracking", L"ToggleEnabled", 1, path.c_str()) != 0;
    gSettings.toggleKey =
        static_cast<int>(GetPrivateProfileIntW(L"Tracking", L"ToggleVirtualKey", VK_F8, path.c_str()));
    gSettings.toggleBeep =
        GetPrivateProfileIntW(L"Tracking", L"ToggleBeep", 1, path.c_str()) != 0;
    gSettings.trackingWhileAiming =
        GetPrivateProfileIntW(L"Tracking", L"TrackingWhileAiming", 0, path.c_str()) != 0;
    gSettings.snapOnADS =
        GetPrivateProfileIntW(L"Tracking", L"SnapOnADS", 1, path.c_str()) != 0;
    gSettings.snapYawCountsPerRadian =
        readFloat(path, L"SnapYawCountsPerRadian", gSettings.snapYawCountsPerRadian);
    gSettings.snapPitchCountsPerRadian =
        readFloat(path, L"SnapPitchCountsPerRadian", gSettings.snapPitchCountsPerRadian);
    gSettings.gazeEnabled = GetPrivateProfileIntW(L"Tracking", L"GazeEnabled", 1, path.c_str()) != 0;
    gSettings.headEnabled = GetPrivateProfileIntW(L"Tracking", L"HeadEnabled", 1, path.c_str()) != 0;
    gSettings.gazeYaw = readFloat(path, L"GazeYawRadians", gSettings.gazeYaw);
    gSettings.gazePitch = readFloat(path, L"GazePitchRadians", gSettings.gazePitch);
    gSettings.headYaw = readFloat(path, L"HeadYawScale", gSettings.headYaw);
    gSettings.headPitch = readFloat(path, L"HeadPitchScale", gSettings.headPitch);
    gSettings.deadzone = readFloat(path, L"Deadzone", gSettings.deadzone);
    gSettings.gazeSmoothing = readFloat(path, L"GazeSmoothing", gSettings.gazeSmoothing);
    gSettings.cameraSmoothing = readFloat(path, L"CameraSmoothing", gSettings.cameraSmoothing);
    gSettings.maxGazeStep = readFloat(path, L"MaxGazeStepPerFrame", gSettings.maxGazeStep);
    gSettings.maxYaw = readFloat(path, L"MaxYawRadians", gSettings.maxYaw);
    gSettings.maxPitch = readFloat(path, L"MaxPitchRadians", gSettings.maxPitch);
    gSettings.wheelGazeCursor =
        GetPrivateProfileIntW(L"Tracking", L"WheelGazeCursor", 1, path.c_str()) != 0;
    gTrackingEnabled = gSettings.enabled;
}

void urlReceiver(const char* url, void* data)
{
    auto* result = static_cast<std::string*>(data);
    if (result->empty() && url) *result = url;
}

void gazeCallback(const tobii_gaze_point_t* gaze, void*)
{
    if (gaze && gaze->validity == TOBII_VALIDITY_VALID)
    {
        gGazeX.store(gaze->position_xy[0], std::memory_order_relaxed);
        gGazeY.store(gaze->position_xy[1], std::memory_order_relaxed);
        gGazeValid.store(true, std::memory_order_release);
    }
}

void headCallback(const tobii_head_pose_t* head, void*)
{
    if (head && head->rotation_validity_xyz[0] == TOBII_VALIDITY_VALID &&
        head->rotation_validity_xyz[1] == TOBII_VALIDITY_VALID)
    {
        gHeadPitch.store(head->rotation_xyz[0], std::memory_order_relaxed);
        gHeadYaw.store(head->rotation_xyz[1], std::memory_order_relaxed);
        gHeadValid.store(true, std::memory_order_release);
    }
}

bool initializeTracker()
{
    if (tobii_api_create(&gApi, nullptr, nullptr) != TOBII_ERROR_NO_ERROR) return false;
    std::string url;
    if (tobii_enumerate_local_device_urls(gApi, urlReceiver, &url) != TOBII_ERROR_NO_ERROR ||
        url.empty()) return false;
    if (tobii_device_create(gApi, url.c_str(), TOBII_FIELD_OF_USE_INTERACTIVE, &gDevice) !=
        TOBII_ERROR_NO_ERROR) return false;
    gGazeSubscribed = tobii_gaze_point_subscribe(gDevice, gazeCallback, nullptr) ==
        TOBII_ERROR_NO_ERROR;
    gHeadSubscribed = tobii_head_pose_subscribe(gDevice, headCallback, nullptr) ==
        TOBII_ERROR_NO_ERROR;
    return gGazeSubscribed || gHeadSubscribed;
}

void shutdownTracker()
{
    if (gDevice)
    {
        if (gHeadSubscribed) tobii_head_pose_unsubscribe(gDevice);
        if (gGazeSubscribed) tobii_gaze_point_unsubscribe(gDevice);
        tobii_device_destroy(gDevice);
        gDevice = nullptr;
    }
    if (gApi)
    {
        tobii_api_destroy(gApi);
        gApi = nullptr;
    }
}

float applyDeadzone(float value)
{
    return std::abs(value) < gSettings.deadzone ? 0.0F : value;
}

bool updateCamera()
{
    if (!gDevice) return false;
    tobii_device_process_callbacks(gDevice);
    if (gSettings.toggleEnabled && (GetAsyncKeyState(gSettings.toggleKey) & 1))
    {
        gTrackingEnabled = !gTrackingEnabled;
        gHeadCentered = false;
        gStableGazeReady = false;
        if (gSettings.toggleBeep)
            MessageBeep(gTrackingEnabled ? MB_OK : MB_ICONHAND);
    }
    if (!gCameraReady)
    {
        auto* cameraClass = RED4ext::CRTTISystem::Get()->GetClass("gameFPPCameraComponent");
        if (!cameraClass) return false;
        gSetLocalOrientation = cameraClass->GetFunction("SetLocalOrientation");
        gCameraReady = gSetLocalOrientation != nullptr;
        if (!gCameraReady) logError("gameFPPCameraComponent.SetLocalOrientation was not found");
        return false;
    }

    float yaw{};
    float pitch{};
    const bool aiming = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
    const bool startedAiming = aiming && !gWasAiming;
    gWasAiming = aiming;
    const bool trackingThisFrame =
        gTrackingEnabled && (gSettings.trackingWhileAiming || !aiming);
    if (trackingThisFrame && gSettings.gazeEnabled &&
        gGazeValid.load(std::memory_order_acquire))
    {
        const float rawX = gGazeX.load(std::memory_order_relaxed);
        const float rawY = gGazeY.load(std::memory_order_relaxed);
        if (!gStableGazeReady)
        {
            gStableGazeX = rawX;
            gStableGazeY = rawY;
            gStableGazeReady = true;
        }
        const float step = std::max(0.001F, gSettings.maxGazeStep);
        const float limitedX = gStableGazeX + std::clamp(rawX - gStableGazeX, -step, step);
        const float limitedY = gStableGazeY + std::clamp(rawY - gStableGazeY, -step, step);
        const float gazeBlend = 1.0F - std::clamp(gSettings.gazeSmoothing, 0.0F, 0.99F);
        gStableGazeX += (limitedX - gStableGazeX) * gazeBlend;
        gStableGazeY += (limitedY - gStableGazeY) * gazeBlend;

        if (gSettings.wheelGazeCursor && (GetAsyncKeyState(VK_MENU) & 0x8000))
        {
            INPUT input{};
            input.type = INPUT_MOUSE;
            input.mi.dx = static_cast<LONG>(std::lround(std::clamp(gStableGazeX, 0.0F, 1.0F) * 65535.0F));
            input.mi.dy = static_cast<LONG>(std::lround(std::clamp(gStableGazeY, 0.0F, 1.0F) * 65535.0F));
            input.mi.dwFlags = MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE;
            SendInput(1, &input, sizeof(input));
        }

        yaw += applyDeadzone(gStableGazeX - 0.5F) * 2.0F * gSettings.gazeYaw;
        pitch += applyDeadzone(gStableGazeY - 0.5F) * 2.0F * gSettings.gazePitch;
    }
    if (trackingThisFrame && gSettings.headEnabled &&
        gHeadValid.load(std::memory_order_acquire))
    {
        const float currentPitch = gHeadPitch.load(std::memory_order_relaxed);
        const float currentYaw = gHeadYaw.load(std::memory_order_relaxed);
        if (!gHeadCentered || (GetAsyncKeyState(VK_F9) & 1))
        {
            gHeadCenterPitch = currentPitch;
            gHeadCenterYaw = currentYaw;
            gHeadCentered = true;
        }
        pitch += (currentPitch - gHeadCenterPitch) * gSettings.headPitch;
        yaw += (currentYaw - gHeadCenterYaw) * gSettings.headYaw;
    }
    yaw = std::clamp(yaw, -gSettings.maxYaw, gSettings.maxYaw);
    pitch = std::clamp(pitch, -gSettings.maxPitch, gSettings.maxPitch);
    const float blend = 1.0F - std::clamp(gSettings.cameraSmoothing, 0.0F, 0.98F);
    gFilteredYaw += (yaw - gFilteredYaw) * blend;
    gFilteredPitch += (pitch - gFilteredPitch) * blend;

    if (startedAiming && gTrackingEnabled && gSettings.snapOnADS)
    {
        INPUT input{};
        input.type = INPUT_MOUSE;
        input.mi.dx = static_cast<LONG>(std::lround(
            gFilteredYaw * std::max(0.0F, gSettings.snapYawCountsPerRadian)));
        input.mi.dy = static_cast<LONG>(std::lround(
            -gFilteredPitch * std::max(0.0F, gSettings.snapPitchCountsPerRadian)));
        input.mi.dwFlags = MOUSEEVENTF_MOVE;
        if (input.mi.dx != 0 || input.mi.dy != 0)
            SendInput(1, &input, sizeof(input));

        // The relative look movement transfers the tracked direction to the
        // gameplay aim. Clear the visual-only offset so the two remain aligned.
        gFilteredYaw = 0.0F;
        gFilteredPitch = 0.0F;
    }

    RED4ext::ScriptGameInstance gameInstance;
    RED4ext::Handle<RED4ext::IScriptable> player;
    RED4ext::ExecuteGlobalFunction("GetPlayer;GameInstance", &player, gameInstance);
    if (!player) return false;
    auto* playerClass = RED4ext::CRTTISystem::Get()->GetClass("PlayerPuppet");
    if (!playerClass) return false;
    auto* getCamera = playerClass->GetFunction("GetFPPCameraComponent");
    if (!getCamera) return false;
    RED4ext::Handle<RED4ext::IScriptable> camera;
    RED4ext::StackArgs_t noArgs;
    RED4ext::ExecuteFunction(player.instance, getCamera, &camera, noArgs);
    if (!camera) return false;

    const float sx = std::sin(gFilteredPitch * 0.5F);
    const float cx = std::cos(gFilteredPitch * 0.5F);
    const float sz = std::sin(-gFilteredYaw * 0.5F);
    const float cz = std::cos(-gFilteredYaw * 0.5F);
    auto* quaternionClass = RED4ext::CRTTISystem::Get()->GetClass("Quaternion");
    if (!quaternionClass) return false;
    auto orientation = quaternionClass->CreateInstance();
    quaternionClass->GetProperty("i")->SetValue<float>(orientation, cz * sx);
    quaternionClass->GetProperty("j")->SetValue<float>(orientation, sz * sx);
    quaternionClass->GetProperty("k")->SetValue<float>(orientation, sz * cx);
    quaternionClass->GetProperty("r")->SetValue<float>(orientation, cz * cx);
    std::vector<RED4ext::CStackType> args;
    args.emplace_back(nullptr, orientation);
    RED4ext::ExecuteFunction(camera.instance, gSetLocalOrientation, nullptr, args);
    return false;
}

bool onEnter(RED4ext::CGameApplication*)
{
    loadSettings();
    if (!gInitialized)
    {
        gInitialized = initializeTracker();
        if (gInitialized) logInfo("Tobii Eye Tracker connected; native camera tracking active");
        else logError("Could not connect to Tobii Eye Tracker");
    }
    return true;
}

bool onUpdate(RED4ext::CGameApplication*) { return updateCamera(); }

bool onExit(RED4ext::CGameApplication*)
{
    gHeadCentered = false;
    gCameraReady = false;
    gStableGazeReady = false;
    gWasAiming = false;
    return true;
}

}

RED4EXT_C_EXPORT bool RED4EXT_CALL Main(RED4ext::v1::PluginHandle handle,
    RED4ext::v1::EMainReason reason, const RED4ext::v1::Sdk* sdk)
{
    if (reason == RED4ext::v1::EMainReason::Load)
    {
        gPluginHandle = handle;
        gRed4extSdk = sdk;
        const auto runtimePath = pluginDirectory() / L"tobii_stream_engine.dll";
        gTobiiLibrary = LoadLibraryExW(runtimePath.c_str(), nullptr,
            LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!gTobiiLibrary)
        {
            logError("Could not load tobii_stream_engine.dll from the plugin directory");
            return false;
        }
        static RED4ext::v1::GameState state{
            .OnEnter = onEnter, .OnUpdate = onUpdate, .OnExit = onExit
        };
        sdk->gameStates->Add(handle, RED4ext::EGameStateType::Running, &state);
    }
    else if (reason == RED4ext::v1::EMainReason::Unload)
    {
        shutdownTracker();
        if (gTobiiLibrary)
        {
            FreeLibrary(gTobiiLibrary);
            gTobiiLibrary = nullptr;
        }
    }
    return true;
}

RED4EXT_C_EXPORT void RED4EXT_CALL Query(RED4ext::v1::PluginInfo* info)
{
    info->name = L"Cyberpunk Tobii Native";
    info->author = L"CyberpunkTobii contributors";
    info->version = RED4EXT_V1_SEMVER(0, 4, 1);
    info->runtime = RED4EXT_V1_RUNTIME_VERSION_LATEST;
    info->sdk = RED4EXT_V1_SDK_VERSION_CURRENT;
}

RED4EXT_C_EXPORT uint32_t RED4EXT_CALL Supports() { return RED4EXT_API_VERSION_1; }
