local function getBool(id, fallback)
    local ok, value = pcall(function()
        return Game.CyberEye2077GetBool(id)
    end)
    return ok and value or fallback
end

local function getFloat(id, fallback)
    local ok, value = pcall(function()
        return Game.CyberEye2077GetFloat(id)
    end)
    return ok and value or fallback
end

local function setBool(id, value)
    local ok, err = pcall(function()
        Game.CyberEye2077SetBool(id, value)
    end)
    if not ok then
        print("[CyberEye2077] Could not update setting: " .. tostring(err))
    end
end

local function setFloat(id, value)
    local ok, err = pcall(function()
        Game.CyberEye2077SetFloat(id, value)
    end)
    if not ok then
        print("[CyberEye2077] Could not update setting: " .. tostring(err))
    end
end

local lastScannerActive = false
local lastGameplayActive = false
local lastVehicleActive = false
local lastScannerTargetDetected = false
local lastScannerZoom = 1.0

registerInput("CyberEye2077_ADSTemporaryTracking", "CyberEye2077: Hold for ADS tracking", function(pressed)
    if not pressed or lastGameplayActive then setBool(16, pressed) end
end)

registerInput("CyberEye2077_VehicleTemporaryTracking", "CyberEye2077: Hold for vehicle tracking", function(pressed)
    if not pressed or lastGameplayActive then setBool(19, pressed) end
end)

registerForEvent("onUpdate", function()
    local active = false
    local gameplayActive = false
    local vehicleActive = false
    local scannerTargetDetected = false
    local scannerZoom = 1.0
    local ok = pcall(function()
        local player = Game.GetPlayer()
        if not player then return end
        local requests = Game.GetSystemRequestsHandler()
        if player:IsAttached() and requests and
            not requests:IsPreGame() and not requests:IsGamePaused() then
            gameplayActive = true
        end
        vehicleActive = Game.GetMountedVehicle(player) ~= nil
        local defs = GetAllBlackboardDefs()
        local blackboard = Game.GetBlackboardSystem():GetLocalInstanced(
            player:GetEntityID(), defs.PlayerStateMachine)
        if blackboard then
            active = blackboard:GetInt(defs.PlayerStateMachine.Vision) == 1
            scannerZoom = blackboard:GetFloat(defs.PlayerStateMachine.ZoomLevel)
            if scannerZoom < 1.0 then scannerZoom = 1.0 end
        end
        if active then
            local targeting = Game.GetTargetingSystem()
            scannerTargetDetected =
                targeting ~= nil and targeting:GetLookAtObject(player) ~= nil
        end
    end)

    if ok and active ~= lastScannerActive then
        lastScannerActive = active
        setBool(7, active)
    end
    if not ok then gameplayActive = false end
    if gameplayActive ~= lastGameplayActive then
        lastGameplayActive = gameplayActive
        setBool(10, gameplayActive)
    end
    if vehicleActive ~= lastVehicleActive then
        lastVehicleActive = vehicleActive
        setBool(18, vehicleActive)
    end
    if scannerTargetDetected ~= lastScannerTargetDetected then
        lastScannerTargetDetected = scannerTargetDetected
        setBool(14, scannerTargetDetected)
    end
    if math.abs(scannerZoom - lastScannerZoom) > 0.01 then
        lastScannerZoom = scannerZoom
        setFloat(19, scannerZoom)
    end
end)

registerForEvent("onShutdown", function()
    setBool(7, false)
    setBool(10, false)
    setBool(18, false)
    setBool(14, false)
    setFloat(19, 1.0)
end)

registerForEvent("onInit", function()
    local settings = GetMod("nativeSettings")
    if not settings then
        print("[CyberEye2077] Native Settings UI is not installed")
        return
    end

    local root = "/CyberEye2077"
    settings.addTab(root, "CyberEye2077")
    settings.addSubcategory(root .. "/features", "Features")
    settings.addSubcategory(root .. "/sensitivity", "Sensitivity")
    settings.addSubcategory(root .. "/response", "Response")
    settings.addSubcategory(root .. "/ads", "ADS Snap")

    settings.addSwitch(root .. "/features", "Enable tracking",
        "Master switch for gaze and head-assisted camera tracking.",
        getBool(0, true), true, function(value) setBool(0, value) end)
    settings.addSwitch(root .. "/features", "Gaze tracking", "",
        getBool(1, true), true, function(value) setBool(1, value) end)
    settings.addSwitch(root .. "/features", "Head tracking", "",
        getBool(2, true), true, function(value) setBool(2, value) end)
    settings.addSwitch(root .. "/features", "Continuous tracking during weapon ADS",
        "Keep visual tracking active during weapon ADS. Scanner mode is unaffected.",
        getBool(3, false), false, function(value) setBool(3, value) end)
    settings.addSwitch(root .. "/features", "Hold input for ADS tracking",
        "Keep the ADS camera fixed by default. Hold the customizable CET binding to temporarily enable continuous tracking.",
        getBool(15, true), true, function(value) setBool(15, value) end)
    settings.addSwitch(root .. "/features", "Require hold input for vehicle tracking",
        "ON: camera stays fixed and tracks only while the CET vehicle input is held. OFF: tracking remains continuously active while driving.",
        getBool(17, true), true, function(value) setBool(17, value) end)
    settings.addSwitch(root .. "/features", "Snap tracked view on ADS", "",
        getBool(4, true), true, function(value) setBool(4, value) end)
    settings.addSwitch(root .. "/features", "Alt gaze cursor",
        "Hold Left Alt to move the cursor to the gaze point in compatible menus.",
        getBool(5, true), true, function(value) setBool(5, value) end)
    settings.addSwitch(root .. "/features", "Quickhack list gaze guard",
        "Latch and freeze gaze while targeting or reading the quickhack list; head movement stays active.",
        getBool(6, true), true, function(value) setBool(6, value) end)
    settings.addSwitch(root .. "/features", "Hold scanner camera with right-click",
        "Freeze the scanner camera at its current position while right mouse is held.",
        getBool(8, true), true, function(value) setBool(8, value) end)
    settings.addSwitch(root .. "/features", "Head movement turns character",
        "Turn the actual character/game camera with head movement. Independent of the extended visual view.",
        getBool(9, false), false, function(value) setBool(9, value) end)
    settings.addSwitch(root .. "/features", "Precision gaze in scanner",
        "Use a smaller deadzone, faster response, and full gaze sensitivity while scanning.",
        getBool(11, true), true, function(value) setBool(11, value) end)
    settings.addSwitch(root .. "/features", "Extended visual head view",
        "Increase visual-only head-camera range without turning the character.",
        getBool(12, true), true, function(value) setBool(12, value) end)
    settings.addSwitch(root .. "/features", "ADS target dot (experimental)",
        "Show a small cyan dot at the filtered direction prepared for the ADS snap.",
        getBool(13, false), false, function(value) setBool(13, value) end)

    settings.addRangeFloat(root .. "/sensitivity", "Gaze horizontal", "",
        0.0, 1.5, 0.01, "%.2f", getFloat(0, 0.12), 0.12,
        function(value) setFloat(0, value) end)
    settings.addRangeFloat(root .. "/sensitivity", "Gaze vertical", "",
        0.0, 1.5, 0.01, "%.2f", getFloat(1, 0.17), 0.17,
        function(value) setFloat(1, value) end)
    settings.addRangeFloat(root .. "/sensitivity", "Head horizontal", "",
        0.0, 3.0, 0.05, "%.2f", getFloat(2, 0.55), 0.55,
        function(value) setFloat(2, value) end)
    settings.addRangeFloat(root .. "/sensitivity", "Head vertical", "",
        0.0, 3.0, 0.05, "%.2f", getFloat(3, 0.50), 0.50,
        function(value) setFloat(3, value) end)
    settings.addRangeFloat(root .. "/sensitivity", "Zoom / ADS multiplier", "",
        0.0, 1.0, 0.05, "%.2f", getFloat(4, 0.60), 0.60,
        function(value) setFloat(4, value) end)
    settings.addRangeFloat(root .. "/sensitivity", "Scanner multiplier", "",
        0.0, 1.0, 0.05, "%.2f", getFloat(5, 0.60), 0.60,
        function(value) setFloat(5, value) end)
    settings.addRangeFloat(root .. "/sensitivity", "Scanner gaze at 1x", "",
        0.0, 2.0, 0.05, "%.2f", getFloat(20, 1.0), 1.0,
        function(value) setFloat(20, value) end)
    settings.addRangeFloat(root .. "/sensitivity", "Scanner gaze at 6x", "",
        0.0, 2.0, 0.05, "%.2f", getFloat(21, 0.28), 0.28,
        function(value) setFloat(21, value) end)
    settings.addRangeFloat(root .. "/sensitivity", "Scanner head at 1x", "",
        0.0, 2.0, 0.05, "%.2f", getFloat(22, 1.0), 1.0,
        function(value) setFloat(22, value) end)
    settings.addRangeFloat(root .. "/sensitivity", "Scanner head at 6x", "",
        0.0, 2.0, 0.05, "%.2f", getFloat(23, 0.38), 0.38,
        function(value) setFloat(23, value) end)
    settings.addRangeFloat(root .. "/sensitivity", "Quickhack list boundary",
        "Width of the protected area on the left side of the screen.",
        0.10, 0.50, 0.01, "%.2f", getFloat(11, 0.32), 0.32,
        function(value) setFloat(11, value) end)
    settings.addRangeFloat(root .. "/sensitivity", "Extended head horizontal",
        "Horizontal amplification for actual game-camera head rotation.",
        0.5, 6.0, 0.10, "%.1f", getFloat(12, 3.0), 3.0,
        function(value) setFloat(12, value) end)
    settings.addRangeFloat(root .. "/sensitivity", "Extended head vertical",
        "Vertical amplification for actual game-camera head rotation.",
        0.5, 6.0, 0.10, "%.1f", getFloat(13, 2.0), 2.0,
        function(value) setFloat(13, value) end)
    settings.addRangeFloat(root .. "/sensitivity", "Head mouse transfer strength",
        "Mouse calibration for extended head rotation; depends on game sensitivity.",
        100.0, 1500.0, 25.0, "%.0f", getFloat(14, 575.0), 575.0,
        function(value) setFloat(14, value) end)
    settings.addRangeFloat(root .. "/response", "Extended head smoothing",
        "Higher values reduce head-driven mouse jitter but add response delay.",
        0.50, 0.98, 0.01, "%.2f", getFloat(15, 0.92), 0.92,
        function(value) setFloat(15, value) end)
    settings.addRangeFloat(root .. "/response", "Scanner gaze smoothing",
        "Lower values react faster; higher values are steadier.",
        0.50, 0.98, 0.01, "%.2f", getFloat(16, 0.82), 0.82,
        function(value) setFloat(16, value) end)
    settings.addRangeFloat(root .. "/response", "Scanner gaze deadzone",
        "Lower values improve small-target accuracy but may expose eye jitter.",
        0.0, 0.15, 0.01, "%.2f", getFloat(17, 0.03), 0.03,
        function(value) setFloat(17, value) end)
    settings.addRangeFloat(root .. "/response", "Scanner gaze response limit",
        "Maximum normalized gaze movement processed per frame in precision scan mode.",
        0.005, 0.10, 0.005, "%.3f", getFloat(18, 0.04), 0.04,
        function(value) setFloat(18, value) end)

    settings.addRangeFloat(root .. "/response", "Gaze deadzone", "",
        0.0, 0.30, 0.01, "%.2f", getFloat(6, 0.08), 0.08,
        function(value) setFloat(6, value) end)
    settings.addRangeFloat(root .. "/response", "Gaze smoothing", "",
        0.0, 0.99, 0.01, "%.2f", getFloat(7, 0.90), 0.90,
        function(value) setFloat(7, value) end)
    settings.addRangeFloat(root .. "/response", "Camera smoothing", "",
        0.0, 0.98, 0.01, "%.2f", getFloat(8, 0.88), 0.88,
        function(value) setFloat(8, value) end)

    settings.addRangeFloat(root .. "/ads", "Horizontal snap strength", "",
        0.0, 6000.0, 100.0, "%.0f", getFloat(9, 2000.0), 2000.0,
        function(value) setFloat(9, value) end)
    settings.addRangeFloat(root .. "/ads", "Vertical snap strength", "",
        0.0, 6000.0, 100.0, "%.0f", getFloat(10, 2000.0), 2000.0,
        function(value) setFloat(10, value) end)

    settings.refresh()
end)
