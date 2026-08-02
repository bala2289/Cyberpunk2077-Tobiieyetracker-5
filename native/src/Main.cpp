#include <RED4ext/RED4ext.hpp>
#include <RED4ext/Scripting/Natives/ScriptGameInstance.hpp>
#include <tobii.h>
#include <tobii_streams.h>

#include <algorithm>
#include <atomic>
#include <chrono>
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
std::atomic<bool> gScannerActive{false};
std::atomic<bool> gGameplayActive{false};
std::atomic<bool> gVehicleActive{false};
std::atomic<bool> gScannerTargetDetected{false};
std::atomic<float> gScannerZoom{1.0F};

RED4ext::CClassFunction* gSetLocalOrientation{};
float gFilteredYaw{};
float gFilteredPitch{};
float gFilteredVisualHeadYaw{};
float gFilteredVisualHeadPitch{};
float gHeadCenterYaw{};
float gHeadCenterPitch{};
bool gHeadCentered{};
bool gWasAiming{};
std::atomic_bool gAdsTrackingInputHeld{};
std::atomic_bool gVehicleTrackingInputHeld{};
bool gVehicleTrackingWasHeld{};
bool gSettingsLoaded{};
bool gHeadMouseReady{};
bool gGameplayCameraAvailable{};
HWND gAdsDotWindow{};
bool gQuickhackTrackingHeld{};
std::chrono::steady_clock::time_point gQuickhackHoldUntil{};
bool gGameWasForeground{};
std::chrono::steady_clock::time_point gResumeNeutralUntil{};
float gPreviousHeadYaw{};
float gPreviousHeadPitch{};
float gHeadMouseRemainderX{};
float gHeadMouseRemainderY{};

struct Settings
{
    bool enabled{true};
    bool toggleEnabled{true};
    int toggleKey{VK_F8};
    bool toggleBeep{true};
    bool trackingWhileAiming{false};
    bool adsHoldToggleEnabled{true};
    bool vehicleHoldInputEnabled{true};
    bool snapOnADS{true};
    float snapYawCountsPerRadian{2000.0F};
    float snapPitchCountsPerRadian{2000.0F};
    bool gazeEnabled{true};
    bool headEnabled{true};
    bool quickhackListGazeGuard{true};
    bool holdScannerCameraOnRightClick{true};
    bool extendedHeadRotation{false};
    bool precisionScanGaze{true};
    bool extendedVisualHeadView{true};
    bool adsTargetDot{false};
    float gazeYaw{0.12F};
    float gazePitch{-0.17F};
    float headYaw{-0.55F};
    float headPitch{0.50F};
    float zoomSensitivityScale{0.60F};
    float scanSensitivityScale{0.60F};
    float quickhackListBoundary{0.32F};
    float extendedHeadYawScale{3.0F};
    float extendedHeadPitchScale{2.0F};
    float headMouseCountsPerRadian{575.0F};
    float extendedHeadSmoothing{0.92F};
    float scanGazeSmoothing{0.82F};
    float scanDeadzone{0.03F};
    float scanMaxGazeStep{0.04F};
    float scanGazeSensitivity1x{1.0F};
    float scanGazeSensitivity6x{0.28F};
    float scanHeadSensitivity1x{1.0F};
    float scanHeadSensitivity6x{0.38F};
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
float gHeldGazeYaw{};
float gHeldGazePitch{};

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

LRESULT CALLBACK adsDotWindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    return DefWindowProcW(window, message, wParam, lParam);
}

void hideAdsTargetDot()
{
    if (gAdsDotWindow) ShowWindow(gAdsDotWindow, SW_HIDE);
}

void updateAdsTargetDot(float yaw, float pitch, bool visible)
{
    if (!visible)
    {
        hideAdsTargetDot();
        return;
    }

    HWND gameWindow = GetForegroundWindow();
    DWORD processId{};
    GetWindowThreadProcessId(gameWindow, &processId);
    if (!gameWindow || processId != GetCurrentProcessId())
    {
        hideAdsTargetDot();
        return;
    }

    if (!gAdsDotWindow)
    {
        HMODULE module{};
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(&updateAdsTargetDot), &module);
        WNDCLASSW windowClass{};
        windowClass.lpfnWndProc = adsDotWindowProc;
        windowClass.hInstance = module;
        windowClass.lpszClassName = L"CyberEye2077ADSTargetDot";
        windowClass.hbrBackground = CreateSolidBrush(RGB(0, 229, 255));
        RegisterClassW(&windowClass);
        gAdsDotWindow = CreateWindowExW(
            WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE,
            windowClass.lpszClassName, L"", WS_POPUP, 0, 0, 7, 7,
            nullptr, nullptr, module, nullptr);
        if (!gAdsDotWindow) return;
        SetWindowRgn(gAdsDotWindow, CreateEllipticRgn(0, 0, 7, 7), TRUE);
    }

    RECT client{};
    if (!GetClientRect(gameWindow, &client))
    {
        hideAdsTargetDot();
        return;
    }
    POINT origin{client.left, client.top};
    ClientToScreen(gameWindow, &origin);
    const float halfWidth = static_cast<float>(client.right - client.left) * 0.5F;
    const float halfHeight = static_cast<float>(client.bottom - client.top) * 0.5F;
    // Use the same mouse-count values as ADS snap rather than camera FOV. This
    // keeps the marker's motion tied to the configured snap strength.
    constexpr float countsPerScreen = 1200.0F;
    const float snapScale = std::clamp(gSettings.zoomSensitivityScale, 0.0F, 1.0F);
    const float snapX =
        yaw * std::max(0.0F, gSettings.snapYawCountsPerRadian) * snapScale;
    const float snapY =
        -pitch * std::max(0.0F, gSettings.snapPitchCountsPerRadian) * snapScale;
    const int clientWidth = static_cast<int>(client.right - client.left);
    const int clientHeight = static_cast<int>(client.bottom - client.top);
    const int localX = std::clamp(
        static_cast<int>(std::lround(halfWidth + snapX / countsPerScreen *
            halfWidth * 2.0F)), 3, std::max(3, clientWidth - 4));
    const int localY = std::clamp(
        static_cast<int>(std::lround(halfHeight + snapY / countsPerScreen *
            halfHeight * 2.0F)), 3, std::max(3, clientHeight - 4));
    const int x = origin.x + localX - 3;
    const int y = origin.y + localY - 3;
    SetWindowPos(gAdsDotWindow, HWND_TOPMOST, x, y, 7, 7,
        SWP_NOACTIVATE | SWP_SHOWWINDOW);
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
    const auto path = pluginDirectory() / L"CyberEye2077.ini";
    gSettings.enabled = GetPrivateProfileIntW(L"Tracking", L"Enabled", 1, path.c_str()) != 0;
    gSettings.toggleEnabled =
        GetPrivateProfileIntW(L"Tracking", L"ToggleEnabled", 1, path.c_str()) != 0;
    gSettings.toggleKey =
        static_cast<int>(GetPrivateProfileIntW(L"Tracking", L"ToggleVirtualKey", VK_F8, path.c_str()));
    gSettings.toggleBeep =
        GetPrivateProfileIntW(L"Tracking", L"ToggleBeep", 1, path.c_str()) != 0;
    gSettings.trackingWhileAiming =
        GetPrivateProfileIntW(L"Tracking", L"TrackingWhileAiming", 0, path.c_str()) != 0;
    gSettings.adsHoldToggleEnabled =
        GetPrivateProfileIntW(L"Tracking", L"ADSHoldToggleEnabled", 1, path.c_str()) != 0;
    gSettings.vehicleHoldInputEnabled =
        GetPrivateProfileIntW(L"Tracking", L"VehicleHoldInputEnabled", 1, path.c_str()) != 0;
    gSettings.snapOnADS =
        GetPrivateProfileIntW(L"Tracking", L"SnapOnADS", 1, path.c_str()) != 0;
    gSettings.snapYawCountsPerRadian =
        readFloat(path, L"SnapYawCountsPerRadian", gSettings.snapYawCountsPerRadian);
    gSettings.snapPitchCountsPerRadian =
        readFloat(path, L"SnapPitchCountsPerRadian", gSettings.snapPitchCountsPerRadian);
    gSettings.gazeEnabled = GetPrivateProfileIntW(L"Tracking", L"GazeEnabled", 1, path.c_str()) != 0;
    gSettings.headEnabled = GetPrivateProfileIntW(L"Tracking", L"HeadEnabled", 1, path.c_str()) != 0;
    gSettings.quickhackListGazeGuard =
        GetPrivateProfileIntW(L"Tracking", L"QuickhackListGazeGuard", 1, path.c_str()) != 0;
    gSettings.holdScannerCameraOnRightClick =
        GetPrivateProfileIntW(L"Tracking", L"HoldScannerCameraOnRightClick", 1, path.c_str()) != 0;
    gSettings.extendedHeadRotation =
        GetPrivateProfileIntW(L"Tracking", L"ExtendedHeadRotation", 0, path.c_str()) != 0;
    gSettings.precisionScanGaze =
        GetPrivateProfileIntW(L"Tracking", L"PrecisionScanGaze", 1, path.c_str()) != 0;
    gSettings.extendedVisualHeadView =
        GetPrivateProfileIntW(L"Tracking", L"ExtendedVisualHeadView", 1, path.c_str()) != 0;
    gSettings.adsTargetDot =
        GetPrivateProfileIntW(L"Tracking", L"ADSTargetDot", 0, path.c_str()) != 0;
    gSettings.gazeYaw = readFloat(path, L"GazeYawRadians", gSettings.gazeYaw);
    gSettings.gazePitch = readFloat(path, L"GazePitchRadians", gSettings.gazePitch);
    gSettings.headYaw = readFloat(path, L"HeadYawScale", gSettings.headYaw);
    gSettings.headPitch = readFloat(path, L"HeadPitchScale", gSettings.headPitch);
    gSettings.zoomSensitivityScale =
        readFloat(path, L"ZoomSensitivityScale", gSettings.zoomSensitivityScale);
    gSettings.scanSensitivityScale =
        readFloat(path, L"ScanSensitivityScale", gSettings.scanSensitivityScale);
    gSettings.quickhackListBoundary =
        readFloat(path, L"QuickhackListBoundary", gSettings.quickhackListBoundary);
    gSettings.extendedHeadYawScale =
        readFloat(path, L"ExtendedHeadYawScale", gSettings.extendedHeadYawScale);
    gSettings.extendedHeadPitchScale =
        readFloat(path, L"ExtendedHeadPitchScale", gSettings.extendedHeadPitchScale);
    gSettings.headMouseCountsPerRadian =
        readFloat(path, L"HeadMouseCountsPerRadian", gSettings.headMouseCountsPerRadian);
    gSettings.extendedHeadSmoothing =
        readFloat(path, L"ExtendedHeadSmoothing", gSettings.extendedHeadSmoothing);
    gSettings.scanGazeSmoothing =
        readFloat(path, L"ScanGazeSmoothing", gSettings.scanGazeSmoothing);
    gSettings.scanDeadzone =
        readFloat(path, L"ScanDeadzone", gSettings.scanDeadzone);
    gSettings.scanMaxGazeStep =
        readFloat(path, L"ScanMaxGazeStepPerFrame", gSettings.scanMaxGazeStep);
    gSettings.scanGazeSensitivity1x =
        readFloat(path, L"ScanGazeSensitivity1x", gSettings.scanGazeSensitivity1x);
    gSettings.scanGazeSensitivity6x =
        readFloat(path, L"ScanGazeSensitivity6x", gSettings.scanGazeSensitivity6x);
    gSettings.scanHeadSensitivity1x =
        readFloat(path, L"ScanHeadSensitivity1x", gSettings.scanHeadSensitivity1x);
    gSettings.scanHeadSensitivity6x =
        readFloat(path, L"ScanHeadSensitivity6x", gSettings.scanHeadSensitivity6x);
    gSettings.deadzone = readFloat(path, L"Deadzone", gSettings.deadzone);
    gSettings.gazeSmoothing = readFloat(path, L"GazeSmoothing", gSettings.gazeSmoothing);
    gSettings.cameraSmoothing = readFloat(path, L"CameraSmoothing", gSettings.cameraSmoothing);
    gSettings.maxGazeStep = readFloat(path, L"MaxGazeStepPerFrame", gSettings.maxGazeStep);
    gSettings.maxYaw = readFloat(path, L"MaxYawRadians", gSettings.maxYaw);
    gSettings.maxPitch = readFloat(path, L"MaxPitchRadians", gSettings.maxPitch);
    gSettings.wheelGazeCursor =
        GetPrivateProfileIntW(L"Tracking", L"WheelGazeCursor", 1, path.c_str()) != 0;
    gTrackingEnabled = gSettings.enabled;
    gSettingsLoaded = true;
}

void writeBool(const wchar_t* key, bool value)
{
    const auto path = pluginDirectory() / L"CyberEye2077.ini";
    WritePrivateProfileStringW(L"Tracking", key, value ? L"1" : L"0", path.c_str());
}

void writeFloat(const wchar_t* key, float value)
{
    const auto path = pluginDirectory() / L"CyberEye2077.ini";
    const auto text = std::to_wstring(value);
    WritePrivateProfileStringW(L"Tracking", key, text.c_str(), path.c_str());
}

void ensureSettingsLoaded()
{
    if (!gSettingsLoaded) loadSettings();
}

void getBoolSetting(RED4ext::IScriptable*, RED4ext::CStackFrame* frame, bool* out, int64_t)
{
    int32_t id{};
    RED4ext::GetParameter(frame, &id);
    frame->code++;
    ensureSettingsLoaded();
    if (!out) return;
    switch (id)
    {
    case 0: *out = gTrackingEnabled; break;
    case 1: *out = gSettings.gazeEnabled; break;
    case 2: *out = gSettings.headEnabled; break;
    case 3: *out = gSettings.trackingWhileAiming; break;
    case 4: *out = gSettings.snapOnADS; break;
    case 5: *out = gSettings.wheelGazeCursor; break;
    case 6: *out = gSettings.quickhackListGazeGuard; break;
    case 8: *out = gSettings.holdScannerCameraOnRightClick; break;
    case 9: *out = gSettings.extendedHeadRotation; break;
    case 11: *out = gSettings.precisionScanGaze; break;
    case 12: *out = gSettings.extendedVisualHeadView; break;
    case 13: *out = gSettings.adsTargetDot; break;
    case 15: *out = gSettings.adsHoldToggleEnabled; break;
    case 17: *out = gSettings.vehicleHoldInputEnabled; break;
    default: *out = false; break;
    }
}

void setBoolSetting(RED4ext::IScriptable*, RED4ext::CStackFrame* frame, void*, int64_t)
{
    int32_t id{};
    bool value{};
    RED4ext::GetParameter(frame, &id);
    RED4ext::GetParameter(frame, &value);
    frame->code++;
    ensureSettingsLoaded();
    switch (id)
    {
    case 0:
        gSettings.enabled = value;
        gTrackingEnabled = value;
        gHeadCentered = false;
        gStableGazeReady = false;
        writeBool(L"Enabled", value);
        break;
    case 1: gSettings.gazeEnabled = value; writeBool(L"GazeEnabled", value); break;
    case 2:
        gSettings.headEnabled = value;
        gHeadCentered = false;
        writeBool(L"HeadEnabled", value);
        break;
    case 3:
        gSettings.trackingWhileAiming = value;
        writeBool(L"TrackingWhileAiming", value);
        break;
    case 4: gSettings.snapOnADS = value; writeBool(L"SnapOnADS", value); break;
    case 5: gSettings.wheelGazeCursor = value; writeBool(L"WheelGazeCursor", value); break;
    case 6:
        gSettings.quickhackListGazeGuard = value;
        writeBool(L"QuickhackListGazeGuard", value);
        break;
    case 7:
        // Runtime state reported by the CET bridge from the player's actual
        // vision-mode blackboard. This is not a persisted user setting.
        gScannerActive.store(value, std::memory_order_release);
        break;
    case 8:
        gSettings.holdScannerCameraOnRightClick = value;
        writeBool(L"HoldScannerCameraOnRightClick", value);
        break;
    case 9:
        gSettings.extendedHeadRotation = value;
        gHeadMouseReady = false;
        gFilteredVisualHeadYaw = 0.0F;
        gFilteredVisualHeadPitch = 0.0F;
        writeBool(L"ExtendedHeadRotation", value);
        break;
    case 10:
        // Runtime state reported by CET. Fail closed so mouse injection cannot
        // run in pre-game, loading, paused, or menu states.
        gGameplayActive.store(value, std::memory_order_release);
        if (!value)
        {
            gHeadMouseReady = false;
            gHeadMouseRemainderX = 0.0F;
            gHeadMouseRemainderY = 0.0F;
        }
        break;
    case 11:
        gSettings.precisionScanGaze = value;
        writeBool(L"PrecisionScanGaze", value);
        break;
    case 12:
        gSettings.extendedVisualHeadView = value;
        writeBool(L"ExtendedVisualHeadView", value);
        break;
    case 13:
        gSettings.adsTargetDot = value;
        writeBool(L"ADSTargetDot", value);
        break;
    case 14:
        gScannerTargetDetected.store(value, std::memory_order_release);
        break;
    case 15:
        gSettings.adsHoldToggleEnabled = value;
        if (!value) gAdsTrackingInputHeld.store(false, std::memory_order_release);
        writeBool(L"ADSHoldToggleEnabled", value);
        break;
    case 16:
        gAdsTrackingInputHeld.store(value, std::memory_order_release);
        break;
    case 17:
        gSettings.vehicleHoldInputEnabled = value;
        if (!value) gVehicleTrackingInputHeld.store(false, std::memory_order_release);
        writeBool(L"VehicleHoldInputEnabled", value);
        break;
    case 18:
        gVehicleActive.store(value, std::memory_order_release);
        if (!value)
        {
            gVehicleTrackingInputHeld.store(false, std::memory_order_release);
        }
        break;
    case 19:
        gVehicleTrackingInputHeld.store(value, std::memory_order_release);
        break;
    default: break;
    }
}

void getFloatSetting(RED4ext::IScriptable*, RED4ext::CStackFrame* frame, float* out, int64_t)
{
    int32_t id{};
    RED4ext::GetParameter(frame, &id);
    frame->code++;
    ensureSettingsLoaded();
    if (!out) return;
    switch (id)
    {
    case 0: *out = std::abs(gSettings.gazeYaw); break;
    case 1: *out = std::abs(gSettings.gazePitch); break;
    case 2: *out = std::abs(gSettings.headYaw); break;
    case 3: *out = std::abs(gSettings.headPitch); break;
    case 4: *out = gSettings.zoomSensitivityScale; break;
    case 5: *out = gSettings.scanSensitivityScale; break;
    case 6: *out = gSettings.deadzone; break;
    case 7: *out = gSettings.gazeSmoothing; break;
    case 8: *out = gSettings.cameraSmoothing; break;
    case 9: *out = gSettings.snapYawCountsPerRadian; break;
    case 10: *out = gSettings.snapPitchCountsPerRadian; break;
    case 11: *out = gSettings.quickhackListBoundary; break;
    case 12: *out = gSettings.extendedHeadYawScale; break;
    case 13: *out = gSettings.extendedHeadPitchScale; break;
    case 14: *out = gSettings.headMouseCountsPerRadian; break;
    case 15: *out = gSettings.extendedHeadSmoothing; break;
    case 16: *out = gSettings.scanGazeSmoothing; break;
    case 17: *out = gSettings.scanDeadzone; break;
    case 18: *out = gSettings.scanMaxGazeStep; break;
    case 19: *out = gScannerZoom.load(std::memory_order_acquire); break;
    case 20: *out = gSettings.scanGazeSensitivity1x; break;
    case 21: *out = gSettings.scanGazeSensitivity6x; break;
    case 22: *out = gSettings.scanHeadSensitivity1x; break;
    case 23: *out = gSettings.scanHeadSensitivity6x; break;
    default: *out = 0.0F; break;
    }
}

void setFloatSetting(RED4ext::IScriptable*, RED4ext::CStackFrame* frame, void*, int64_t)
{
    int32_t id{};
    float value{};
    RED4ext::GetParameter(frame, &id);
    RED4ext::GetParameter(frame, &value);
    frame->code++;
    ensureSettingsLoaded();
    switch (id)
    {
    case 0: gSettings.gazeYaw = value; writeFloat(L"GazeYawRadians", value); break;
    case 1: gSettings.gazePitch = -value; writeFloat(L"GazePitchRadians", -value); break;
    case 2: gSettings.headYaw = -value; writeFloat(L"HeadYawScale", -value); break;
    case 3: gSettings.headPitch = value; writeFloat(L"HeadPitchScale", value); break;
    case 4: gSettings.zoomSensitivityScale = value; writeFloat(L"ZoomSensitivityScale", value); break;
    case 5: gSettings.scanSensitivityScale = value; writeFloat(L"ScanSensitivityScale", value); break;
    case 6: gSettings.deadzone = value; writeFloat(L"Deadzone", value); break;
    case 7: gSettings.gazeSmoothing = value; writeFloat(L"GazeSmoothing", value); break;
    case 8: gSettings.cameraSmoothing = value; writeFloat(L"CameraSmoothing", value); break;
    case 9:
        gSettings.snapYawCountsPerRadian = value;
        writeFloat(L"SnapYawCountsPerRadian", value);
        break;
    case 10:
        gSettings.snapPitchCountsPerRadian = value;
        writeFloat(L"SnapPitchCountsPerRadian", value);
        break;
    case 11:
        gSettings.quickhackListBoundary = value;
        writeFloat(L"QuickhackListBoundary", value);
        break;
    case 12:
        gSettings.extendedHeadYawScale = value;
        writeFloat(L"ExtendedHeadYawScale", value);
        break;
    case 13:
        gSettings.extendedHeadPitchScale = value;
        writeFloat(L"ExtendedHeadPitchScale", value);
        break;
    case 14:
        gSettings.headMouseCountsPerRadian = value;
        writeFloat(L"HeadMouseCountsPerRadian", value);
        break;
    case 15:
        gSettings.extendedHeadSmoothing = value;
        writeFloat(L"ExtendedHeadSmoothing", value);
        break;
    case 16:
        gSettings.scanGazeSmoothing = value;
        writeFloat(L"ScanGazeSmoothing", value);
        break;
    case 17:
        gSettings.scanDeadzone = value;
        writeFloat(L"ScanDeadzone", value);
        break;
    case 18:
        gSettings.scanMaxGazeStep = value;
        writeFloat(L"ScanMaxGazeStepPerFrame", value);
        break;
    case 19:
        gScannerZoom.store(std::max(1.0F, value), std::memory_order_release);
        break;
    case 20:
        gSettings.scanGazeSensitivity1x = value;
        writeFloat(L"ScanGazeSensitivity1x", value);
        break;
    case 21:
        gSettings.scanGazeSensitivity6x = value;
        writeFloat(L"ScanGazeSensitivity6x", value);
        break;
    case 22:
        gSettings.scanHeadSensitivity1x = value;
        writeFloat(L"ScanHeadSensitivity1x", value);
        break;
    case 23:
        gSettings.scanHeadSensitivity6x = value;
        writeFloat(L"ScanHeadSensitivity6x", value);
        break;
    default: break;
    }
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
    HWND foregroundWindow = GetForegroundWindow();
    DWORD foregroundProcessId{};
    if (foregroundWindow)
        GetWindowThreadProcessId(foregroundWindow, &foregroundProcessId);
    const bool gameForeground =
        foregroundWindow && foregroundProcessId == GetCurrentProcessId();
    if (!gameForeground)
    {
        hideAdsTargetDot();
        if (gGameWasForeground)
        {
            // Discard offsets sampled while focus moves to another application.
            // They are invalid when the game later resumes.
            gFilteredYaw = 0.0F;
            gFilteredPitch = 0.0F;
            gFilteredVisualHeadYaw = 0.0F;
            gFilteredVisualHeadPitch = 0.0F;
            gHeldGazeYaw = 0.0F;
            gHeldGazePitch = 0.0F;
            gStableGazeReady = false;
            gHeadCentered = false;
            gHeadMouseReady = false;
            gHeadMouseRemainderX = 0.0F;
            gHeadMouseRemainderY = 0.0F;
            gWasAiming = false;
            gAdsTrackingInputHeld.store(false, std::memory_order_release);
            gVehicleTrackingInputHeld.store(false, std::memory_order_release);
            gVehicleTrackingWasHeld = false;
        }
        gGameWasForeground = false;
        return false;
    }
    if (!gGameWasForeground)
    {
        // Apply a centered camera first and allow fresh Tobii samples to settle
        // before gaze/head tracking resumes.
        gFilteredYaw = 0.0F;
        gFilteredPitch = 0.0F;
        gFilteredVisualHeadYaw = 0.0F;
        gFilteredVisualHeadPitch = 0.0F;
        gStableGazeReady = false;
        gHeadCentered = false;
        gResumeNeutralUntil =
            std::chrono::steady_clock::now() + std::chrono::milliseconds(500);
    }
    gGameWasForeground = true;
    if (!gGameplayActive.load(std::memory_order_acquire))
        hideAdsTargetDot();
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
    const bool rightMouseDown = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
    const bool scanning =
        gScannerActive.load(std::memory_order_acquire) ||
        (GetAsyncKeyState(VK_TAB) & 0x8000) != 0;
    const bool aiming = rightMouseDown && !scanning;
    const bool startedAiming = aiming && !gWasAiming;
    // Capture the complete tracked view before the first ADS frame disables
    // tracking and begins smoothing the visual offset back toward zero.
    const float preAdsYaw = gFilteredYaw;
    const float preAdsPitch = gFilteredPitch;
    const float preAdsHeadYaw = gFilteredVisualHeadYaw;
    const float preAdsHeadPitch = gFilteredVisualHeadPitch;
    gWasAiming = aiming;
    const bool quickhackListFocused =
        scanning && gSettings.quickhackListGazeGuard &&
        gGazeValid.load(std::memory_order_acquire) &&
        gGazeX.load(std::memory_order_relaxed) <
            std::clamp(gSettings.quickhackListBoundary, 0.05F, 0.50F);
    const bool scannerCameraHeld =
        scanning && rightMouseDown && gSettings.holdScannerCameraOnRightClick;
    const bool weaponAdsCameraHeld =
        aiming && gSettings.trackingWhileAiming &&
        gSettings.adsHoldToggleEnabled &&
        !gAdsTrackingInputHeld.load(std::memory_order_acquire);
    const bool vehicleActive = gVehicleActive.load(std::memory_order_acquire);
    const bool vehicleTrackingInputHeld =
        gVehicleTrackingInputHeld.load(std::memory_order_acquire);
    if (vehicleActive && gSettings.vehicleHoldInputEnabled &&
        gVehicleTrackingWasHeld && !vehicleTrackingInputHeld)
    {
        gFilteredYaw = 0.0F;
        gFilteredPitch = 0.0F;
        gFilteredVisualHeadYaw = 0.0F;
        gFilteredVisualHeadPitch = 0.0F;
        gHeadCentered = false;
        gHeadMouseReady = false;
        gHeadMouseRemainderX = 0.0F;
        gHeadMouseRemainderY = 0.0F;
    }
    gVehicleTrackingWasHeld = vehicleActive && vehicleTrackingInputHeld;
    const bool vehicleCameraHeld =
        vehicleActive && gSettings.vehicleHoldInputEnabled &&
        !vehicleTrackingInputHeld;
    const bool scannerTargetDetected =
        scanning && gScannerTargetDetected.load(std::memory_order_acquire);
    const auto now = std::chrono::steady_clock::now();
    if (!scanning || !gSettings.quickhackListGazeGuard)
    {
        gQuickhackTrackingHeld = false;
    }
    else if (scannerTargetDetected || quickhackListFocused)
    {
        // TargetingSystem can briefly lose the center-ray target while the
        // quickhack list animates or the eye crosses list rows. Latch the hold
        // so those short gaps cannot restart camera movement.
        gQuickhackTrackingHeld = true;
        gQuickhackHoldUntil = now + std::chrono::milliseconds(750);
    }
    else if (gQuickhackTrackingHeld && now >= gQuickhackHoldUntil)
    {
        gQuickhackTrackingHeld = false;
    }
    const bool gazeFrozen = gQuickhackTrackingHeld;
    // Right mouse remains an explicit full-camera hold. Automatic target/list
    // guarding freezes gaze only so head tracking remains available.
    const bool trackingFrozen =
        scannerCameraHeld || weaponAdsCameraHeld || vehicleCameraHeld;
    const float scannerZoom = std::max(
        1.0F, gScannerZoom.load(std::memory_order_acquire));
    const float scannerZoomBlend = std::clamp((scannerZoom - 1.0F) / 5.0F, 0.0F, 1.0F);
    const float scannerGazeScale =
        gSettings.scanGazeSensitivity1x +
        (gSettings.scanGazeSensitivity6x - gSettings.scanGazeSensitivity1x) *
        scannerZoomBlend;
    const float scannerHeadScale =
        gSettings.scanHeadSensitivity1x +
        (gSettings.scanHeadSensitivity6x - gSettings.scanHeadSensitivity1x) *
        scannerZoomBlend;
    const float modeSensitivityScale = std::clamp(
        aiming ? gSettings.zoomSensitivityScale :
        (scanning ? gSettings.scanSensitivityScale : 1.0F),
        0.0F, 1.0F);
    const bool trackingThisFrame =
        gTrackingEnabled && now >= gResumeNeutralUntil &&
        (gSettings.trackingWhileAiming || !aiming);
    float visualHeadYaw{};
    float visualHeadPitch{};
    if (!trackingFrozen && !gazeFrozen && trackingThisFrame && gSettings.gazeEnabled &&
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
        const bool precisionScan = scanning && gSettings.precisionScanGaze;
        const float step = std::max(0.001F,
            precisionScan ? gSettings.scanMaxGazeStep : gSettings.maxGazeStep);
        const float gazeBlend = 1.0F - std::clamp(
            precisionScan ? gSettings.scanGazeSmoothing : gSettings.gazeSmoothing,
            0.0F, 0.99F);
        // Smooth the raw displacement, then apply the response limit. Applying
        // smoothing after limiting multiplied the maximum step by gazeBlend
        // (0.1 at the default), so normal fixations ended before gaze could
        // leave the middle portion of the view.
        gStableGazeX += std::clamp(
            (rawX - gStableGazeX) * gazeBlend, -step, step);
        gStableGazeY += std::clamp(
            (rawY - gStableGazeY) * gazeBlend, -step, step);

        if (gSettings.wheelGazeCursor && (GetAsyncKeyState(VK_MENU) & 0x8000))
        {
            INPUT input{};
            input.type = INPUT_MOUSE;
            input.mi.dx = static_cast<LONG>(std::lround(std::clamp(gStableGazeX, 0.0F, 1.0F) * 65535.0F));
            input.mi.dy = static_cast<LONG>(std::lround(std::clamp(gStableGazeY, 0.0F, 1.0F) * 65535.0F));
            input.mi.dwFlags = MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE;
            SendInput(1, &input, sizeof(input));
        }

        const float deadzone = precisionScan ? gSettings.scanDeadzone : gSettings.deadzone;
        const auto applyModeDeadzone = [deadzone](float value)
        {
            return std::abs(value) < deadzone ? 0.0F : value;
        };
        const float gazeModeScale = scanning
            ? (precisionScan ? scannerGazeScale :
                modeSensitivityScale * scannerGazeScale)
            : modeSensitivityScale;
        gHeldGazeYaw = applyModeDeadzone(gStableGazeX - 0.5F) * 2.0F *
            gSettings.gazeYaw * gazeModeScale;
        gHeldGazePitch = applyModeDeadzone(gStableGazeY - 0.5F) * 2.0F *
            gSettings.gazePitch * gazeModeScale;
        yaw += gHeldGazeYaw;
        pitch += gHeldGazePitch;
    }
    else if (!trackingFrozen && gazeFrozen && trackingThisFrame && gSettings.gazeEnabled)
    {
        yaw += gHeldGazeYaw;
        pitch += gHeldGazePitch;
    }
    if (!trackingFrozen && trackingThisFrame && gSettings.headEnabled &&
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
        if (gSettings.extendedHeadRotation &&
            gGameplayActive.load(std::memory_order_acquire) &&
            gGameplayCameraAvailable && !aiming)
        {
            // Head motion has already been transferred to the real game camera,
            // so it must not be included in a later visual-offset ADS snap.
            gFilteredVisualHeadYaw = 0.0F;
            gFilteredVisualHeadPitch = 0.0F;
            if (gHeadMouseReady)
            {
                const float blend =
                    1.0F - std::clamp(gSettings.extendedHeadSmoothing, 0.0F, 0.98F);
                const float filteredYaw =
                    gPreviousHeadYaw + (currentYaw - gPreviousHeadYaw) * blend;
                const float filteredPitch =
                    gPreviousHeadPitch + (currentPitch - gPreviousHeadPitch) * blend;
                const float counts = std::max(0.0F, gSettings.headMouseCountsPerRadian);
                gHeadMouseRemainderX +=
                    (filteredYaw - gPreviousHeadYaw) * gSettings.headYaw *
                    std::max(0.0F, gSettings.extendedHeadYawScale) * counts *
                    (scanning ? scannerHeadScale : modeSensitivityScale);
                gHeadMouseRemainderY +=
                    -(filteredPitch - gPreviousHeadPitch) * gSettings.headPitch *
                    std::max(0.0F, gSettings.extendedHeadPitchScale) * counts *
                    (scanning ? scannerHeadScale : modeSensitivityScale);
                INPUT input{};
                input.type = INPUT_MOUSE;
                input.mi.dx = static_cast<LONG>(std::clamp(
                    std::trunc(gHeadMouseRemainderX), -25.0F, 25.0F));
                input.mi.dy = static_cast<LONG>(std::clamp(
                    std::trunc(gHeadMouseRemainderY), -25.0F, 25.0F));
                input.mi.dwFlags = MOUSEEVENTF_MOVE;
                if (input.mi.dx != 0 || input.mi.dy != 0)
                {
                    SendInput(1, &input, sizeof(input));
                    gHeadMouseRemainderX -= static_cast<float>(input.mi.dx);
                    gHeadMouseRemainderY -= static_cast<float>(input.mi.dy);
                }
                gPreviousHeadYaw = filteredYaw;
                gPreviousHeadPitch = filteredPitch;
            }
            else
            {
                gPreviousHeadYaw = currentYaw;
                gPreviousHeadPitch = currentPitch;
                gHeadMouseRemainderX = 0.0F;
                gHeadMouseRemainderY = 0.0F;
            }
            gHeadMouseReady = true;
        }
        else
        {
            gHeadMouseReady = false;
            const float visualYawScale =
                gSettings.extendedVisualHeadView ? gSettings.extendedHeadYawScale : 1.0F;
            const float visualPitchScale =
                gSettings.extendedVisualHeadView ? gSettings.extendedHeadPitchScale : 1.0F;
            visualHeadPitch = (currentPitch - gHeadCenterPitch) * gSettings.headPitch *
                visualPitchScale * (scanning ? scannerHeadScale : modeSensitivityScale);
            visualHeadYaw = (currentYaw - gHeadCenterYaw) * gSettings.headYaw *
                visualYawScale * (scanning ? scannerHeadScale : modeSensitivityScale);
            pitch += visualHeadPitch;
            yaw += visualHeadYaw;
        }
    }
    else
    {
        gHeadMouseReady = false;
        gHeadMouseRemainderX = 0.0F;
        gHeadMouseRemainderY = 0.0F;
    }
    if (trackingFrozen)
    {
        yaw = gFilteredYaw;
        pitch = gFilteredPitch;
    }
    const float maxYaw = gSettings.extendedVisualHeadView &&
        !gSettings.extendedHeadRotation ? std::max(gSettings.maxYaw, 1.35F) : gSettings.maxYaw;
    const float maxPitch = gSettings.extendedVisualHeadView &&
        !gSettings.extendedHeadRotation ? std::max(gSettings.maxPitch, 0.65F) : gSettings.maxPitch;
    yaw = std::clamp(yaw, -maxYaw, maxYaw);
    pitch = std::clamp(pitch, -maxPitch, maxPitch);
    const float blend = 1.0F - std::clamp(gSettings.cameraSmoothing, 0.0F, 0.98F);
    if (!trackingFrozen && !gSettings.extendedHeadRotation)
    {
        gFilteredVisualHeadYaw +=
            (visualHeadYaw - gFilteredVisualHeadYaw) * blend;
        gFilteredVisualHeadPitch +=
            (visualHeadPitch - gFilteredVisualHeadPitch) * blend;
    }
    gFilteredYaw += (yaw - gFilteredYaw) * blend;
    gFilteredPitch += (pitch - gFilteredPitch) * blend;

    updateAdsTargetDot(gFilteredYaw, gFilteredPitch,
        gSettings.adsTargetDot && gSettings.snapOnADS && gTrackingEnabled &&
        gGameplayActive.load(std::memory_order_acquire) && !aiming && !scanning);

    if (startedAiming && gTrackingEnabled && gSettings.snapOnADS)
    {
        const float gazeYaw = preAdsYaw - preAdsHeadYaw;
        const float gazePitch = preAdsPitch - preAdsHeadPitch;
        // Preserve the calibration used before the lower v0.5 gaze defaults.
        // Snap strength represents normalized gaze displacement, not the
        // chosen visual-camera sensitivity. The one-time transfer also occurs
        // before ADS, so the continuous Zoom/ADS multiplier must not reduce it.
        const float gazeYawCompensation =
            0.36F / std::max(std::abs(gSettings.gazeYaw), 0.01F);
        const float gazePitchCompensation =
            0.24F / std::max(std::abs(gSettings.gazePitch), 0.01F);
        INPUT input{};
        input.type = INPUT_MOUSE;
        input.mi.dx = static_cast<LONG>(std::lround(
            gazeYaw * gazeYawCompensation *
                std::max(0.0F, gSettings.snapYawCountsPerRadian) +
            preAdsHeadYaw * std::max(0.0F, gSettings.snapYawCountsPerRadian)));
        input.mi.dy = static_cast<LONG>(std::lround(
            -gazePitch * gazePitchCompensation *
                std::max(0.0F, gSettings.snapPitchCountsPerRadian) -
            preAdsHeadPitch * std::max(0.0F, gSettings.snapPitchCountsPerRadian)));
        input.mi.dwFlags = MOUSEEVENTF_MOVE;
        if (input.mi.dx != 0 || input.mi.dy != 0)
            SendInput(1, &input, sizeof(input));

        // The relative look movement transfers the tracked direction to the
        // gameplay aim. Clear the visual-only offset so the two remain aligned.
        gFilteredYaw = 0.0F;
        gFilteredPitch = 0.0F;
        gFilteredVisualHeadYaw = 0.0F;
        gFilteredVisualHeadPitch = 0.0F;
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
    gGameplayCameraAvailable = true;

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
    if (gAdsDotWindow)
    {
        DestroyWindow(gAdsDotWindow);
        gAdsDotWindow = nullptr;
    }
    gHeadCentered = false;
    gCameraReady = false;
    gStableGazeReady = false;
    gWasAiming = false;
    gAdsTrackingInputHeld.store(false, std::memory_order_release);
    gVehicleTrackingInputHeld.store(false, std::memory_order_release);
    gVehicleTrackingWasHeld = false;
    gHeadMouseReady = false;
    gHeadMouseRemainderX = 0.0F;
    gHeadMouseRemainderY = 0.0F;
    gFilteredVisualHeadYaw = 0.0F;
    gFilteredVisualHeadPitch = 0.0F;
    gGameplayCameraAvailable = false;
    gQuickhackTrackingHeld = false;
    gGameWasForeground = false;
    gScannerActive.store(false, std::memory_order_release);
    gGameplayActive.store(false, std::memory_order_release);
    gScannerTargetDetected.store(false, std::memory_order_release);
    gScannerZoom.store(1.0F, std::memory_order_release);
    return true;
}

}

RED4EXT_C_EXPORT void RED4EXT_CALL RegisterTypes() {}

RED4EXT_C_EXPORT void RED4EXT_CALL PostRegisterTypes()
{
    auto* rtti = RED4ext::CRTTISystem::Get();
    RED4ext::CBaseFunction::Flags flags{.isNative = true, .isStatic = true};

    auto* getBool = RED4ext::CGlobalFunction::Create(
        "CyberEye2077GetBool", "CyberEye2077GetBool", &getBoolSetting);
    getBool->flags = flags;
    getBool->SetReturnType("Bool");
    getBool->AddParam("Int32", "id");
    rtti->RegisterFunction(getBool);

    auto* setBool = RED4ext::CGlobalFunction::Create(
        "CyberEye2077SetBool", "CyberEye2077SetBool", &setBoolSetting);
    setBool->flags = flags;
    setBool->AddParam("Int32", "id");
    setBool->AddParam("Bool", "value");
    rtti->RegisterFunction(setBool);

    auto* getFloat = RED4ext::CGlobalFunction::Create(
        "CyberEye2077GetFloat", "CyberEye2077GetFloat", &getFloatSetting);
    getFloat->flags = flags;
    getFloat->SetReturnType("Float");
    getFloat->AddParam("Int32", "id");
    rtti->RegisterFunction(getFloat);

    auto* setFloat = RED4ext::CGlobalFunction::Create(
        "CyberEye2077SetFloat", "CyberEye2077SetFloat", &setFloatSetting);
    setFloat->flags = flags;
    setFloat->AddParam("Int32", "id");
    setFloat->AddParam("Float", "value");
    rtti->RegisterFunction(setFloat);
}

RED4EXT_C_EXPORT bool RED4EXT_CALL Main(RED4ext::v1::PluginHandle handle,
    RED4ext::v1::EMainReason reason, const RED4ext::v1::Sdk* sdk)
{
    if (reason == RED4ext::v1::EMainReason::Load)
    {
        gPluginHandle = handle;
        gRed4extSdk = sdk;
        auto* rtti = RED4ext::CRTTISystem::Get();
        rtti->AddRegisterCallback(RegisterTypes);
        rtti->AddPostRegisterCallback(PostRegisterTypes);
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
    info->name = L"CyberEye2077";
    info->author = L"CyberEye2077 contributors";
    info->version = RED4EXT_V1_SEMVER(0, 5, 1);
    info->runtime = RED4EXT_V1_RUNTIME_VERSION_LATEST;
    info->sdk = RED4EXT_V1_SDK_VERSION_CURRENT;
}

RED4EXT_C_EXPORT uint32_t RED4EXT_CALL Supports() { return RED4EXT_API_VERSION_1; }
