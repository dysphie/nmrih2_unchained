// second part of the chunk that prelude.inl starts, in pieces the compiler can take
R"lua(
local zero, one = vector.zero, Vector(1, 1, 1)
function RandomInt(least, most)
    return math.random(least, most)
end
function RandomFloat(least, most)
    return least + (most - least) * math.random()
end
function Choose(list)
    return if #list > 0 then list[math.random(#list)] else nil
end
function Clamp(n, least, most)
    return if n < least then least elseif n > most then most else n
end

function FindActors(name)
    return engine("find", 0, name) or {}
end
function FindComponents(name)
    return engine("findcomponents", 0, name) or {}
end
function FindWidgets(name)
    return engine("findwidgets", 0, name) or {}
end
function FindActor(name)
    return FindActors(name)[1]
end
function GetActorsNear(name, at, radius)
    return engine("find", 0, name, at, radius) or {}
end
function FindClasses(text)
    local l = engine("classes", 0, text or "") or {}
    table.sort(l)
    return l
end
function SpawnActor(name, at, angles, scale)
    return engine("spawn", 0, name, at, angles or zero, scale or one)
end
function GetSubsystem(name)
    return engine("subsystem", 0, name)
end
local function helper(name, args)
    return engine("helper", 0, name, args or {})
end
function GetGameMode()
    return helper("GameplayStatics.GetGameMode")
end
function GetGameState()
    return helper("GameplayStatics.GetGameState")
end
function GetLocalPlayer()
    for _, p in GetPlayers() do
        if p.host or not N.kick then
            return p
        end
    end
    return nil
end
-- fn({ entity, args }) before the game runs it. true and the game leaves it (when hosting). nil if there is no such
-- class yet
function HookFunction(cls, name, fn)
    need(fn, "HookFunction")
    local id = engine("hook", 0, cls, name)
    if id then
        calls[id] = fn
    end
    return id
end
function UnhookFunction(id)
    if id ~= nil and calls[id] then
        calls[id] = nil
        engine("unhook", id, "")
    end
end

local function light(class, at, angles, color, intensity, radius)
    local a = SpawnActor(class, at, angles)
    if not a then
        return nil
    end
    local c = a:Get("RootComponent")
    c:Call("SetMobility", "Movable")
    c:Call("SetIntensity", intensity)
    c:Call("SetAttenuationRadius", radius)
    c:Call("SetLightColor", color or "ffffff", true)
    return a, c
end
function CreateLight(at, color, intensity, radius)
    return (light("PointLight", at, nil, color, intensity or 5000, radius or 1000))
end
function CreateSpotLight(at, angles, color, intensity, radius, cone)
    local a, c = light("SpotLight", at, angles, color, intensity or 20000, radius or 2000)
    if not a then
        return nil
    end
    cone = cone or 40
    c:Call("SetOuterConeAngle", cone)
    c:Call("SetInnerConeAngle", cone * 0.6)
    return a
end
function CreateText(text, at, angles, color, size)
    local a = SpawnActor("TextRenderActor", at, angles)
    if not a then
        return nil
    end
    local c = a:Get("RootComponent")
    c:Call("SetMobility", "Movable")
    c:Call("K2_SetText", tostring(text))
    c:Call("SetTextRenderColor", color or "ffffff")
    c:Call("SetWorldSize", size or 30)
    c:Call("SetHorizontalAlignment", "EHTA_Center")
    return a
end
function CreateDecal(material, at, size, angles, seconds)
    size = size or 100
    return helper(
        "GameplayStatics.SpawnDecalAtLocation",
        {
            DecalMaterial = material,
            DecalSize = Vector(size / 4, size, size),
            Location = at,
            Rotation = angles or Vector(-90, 0, 0),
            LifeSpan = seconds or 0,
        }
    )
end
function CreateEffectOn(entity, path, socket, offset, scale)
    return helper(
        "NiagaraFunctionLibrary.SpawnSystemAttached",
        {
            SystemTemplate = path,
            AttachToComponent = entity:_mount(),
            AttachPointName = socket or "",
            Location = offset or zero,
            LocationType = "SnapToTarget",
            bAutoDestroy = true,
            bAutoActivate = true,
        }
    )
end

local function hit(r, to)
    local h = r and r.OutHit
    if not h or not r.result then
        return { hit = false, at = to, normal = Vector(0, 0, 1), part = 1, bone = "" }
    end
    local c = h.Component or nil
    return {
        hit = true,
        at = h.ImpactPoint,
        normal = h.ImpactNormal,
        part = h.Time,
        component = c,
        entity = if c then c:GetOwner() else nil,
        bone = if h.BoneName == "None" then "" else h.BoneName,
    }
end
local function ignored(l)
    return if l == nil then {} elseif type(l) == "table" and not l._ref then l else { l }
end
-- { hit, at, normal, part, entity, component, bone }. ignore is an entity or a list
function TraceEntity(from, to, ignore, channel)
    return hit(
        helper(
            "KismetSystemLibrary.LineTraceSingle",
            { Start = from, End = to, TraceChannel = channel or 0, ActorsToIgnore = ignored(ignore), bIgnoreSelf = true }
        ),
        to
    )
end
function TraceSphere(from, to, radius, ignore, channel)
    return hit(
        helper(
            "KismetSystemLibrary.SphereTraceSingle",
            {
                Start = from,
                End = to,
                Radius = radius,
                TraceChannel = channel or 0,
                ActorsToIgnore = ignored(ignore),
                bIgnoreSelf = true,
            }
        ),
        to
    )
end
function CanSee(from, to, ignore)
    return not TraceEntity(from, to, ignore).hit
end
local function near(list, at, radius)
    local r = {}
    for _, c in list do
        local o = c:GetOrigin()
        if o and o:Distance(at) <= radius then
            table.insert(r, c)
        end
    end
    return r
end
function GetZombiesNear(at, radius)
    return near(GetZombies(), at, radius)
end
function GetCharactersNear(at, radius)
    local r = near(GetPlayers(), at, radius)
    for _, z in GetZombiesNear(at, radius) do
        table.insert(r, z)
    end
    return r
end
function GetNearestPlayer(at)
    local best, far = nil, math.huge
    for _, p in GetPlayers() do
        local o = if p:IsAlive() then p:GetOrigin() else nil
        if o and o:Distance(at) < far then
            best = p
            far = o:Distance(at)
        end
    end
    return best
end
function GetRandomPoint(at, radius)
    local r = helper("NavigationSystemV1.K2_GetRandomReachablePointInRadius", { Origin = at, Radius = radius })
    return if r and r.result then r.RandomLocation else nil
end
function GetGroundPoint(at, reach)
    reach = reach or 200
    local r = helper(
        "NavigationSystemV1.K2_ProjectPointToNavigation",
        { Point = at, QueryExtent = Vector(reach, reach, reach) }
    )
    return if r and r.result then r.ProjectedLocation else nil
end
function GetPath(from, to)
    from, to = GetGroundPoint(from) or from, GetGroundPoint(to) or to
    local p = helper("NavigationSystemV1.FindPathToLocationSynchronously", { PathStart = from, PathEnd = to })
    return if p and p:Call("IsValid") then p:Get("PathPoints") else nil
end

-- 0 to 1 across and down the screen, or nil behind them
local function pc()
    local p = GetLocalPlayer()
    return if p then p:GetController() else nil
end
function GetScreenSize()
    local c = pc()
    local r = c and c:Call("GetViewportSize")
    return if r then Vector(r.SizeX, r.SizeY) else zero
end
function WorldToScreen(at)
    local r, s = helper("GameplayStatics.ProjectWorldToScreen", { Player = pc(), WorldPosition = at }), GetScreenSize()
    return if r
            and r.result
            and s.x > 0
            and s.y > 0
        then Vector(r.ScreenPosition.x / s.x, r.ScreenPosition.y / s.y)
        else nil
end
function ScreenToWorld(x, y)
    local s = GetScreenSize()
    local r =
        helper("GameplayStatics.DeprojectScreenToWorld", { Player = pc(), ScreenPosition = Vector(x * s.x, y * s.y) })
    return if r and r.result then { at = r.WorldPosition, forward = r.WorldDirection } else nil
end
function GetCameraView()
    local c = helper("GameplayStatics.GetPlayerCameraManager", { PlayerIndex = 0 })
    return if c
        then { at = c:Call("GetCameraLocation"), angles = c:Call("GetCameraRotation"), fov = c:Call("GetFOVAngle") }
        else nil
end
-- x and y from 0 to 1 are its middle, the size is in pixels of a 1080 line screen
function SetHudBox(name, x, y, width, height, color, opacity)
    SetHudText(name, string.format("\1%f %f %f", width, height, opacity or 0.6), x, y, 1, color or "000000")
end
function SetHudImage(name, path, x, y, width, height, color, opacity)
    SetHudText(name, string.format("\1%f %f %f %s", width, height, opacity or 1, path), x, y, 1, color)
end
function RemoveHud(name)
    SetHudText(name, nil)
end
function PlaySoundOn(entity, path)
    return helper(
        "AkGameplayStatics.PostEvent",
        { AkEvent = path, Actor = entity, bStopWhenAttachedToDestroyed = true }
    ) ~= nil
end

function Character:GetController()
    return engine("controller", self.id, "")
end
local function part(e, name)
    return if e:Has(name) then e:Get(name) or nil else nil
end
local function askPart(e, name, fn, none)
    local c = part(e, name)
    return if c then c:Call(fn) else none
end
local function sets(e)
    local a = part(e, "AbilitySystem")
    return if a then a:Get("SpawnedAttributes") else {}
end
local function setWith(e, name)
    for _, s in sets(e) do
        if s and s:Has(name) then
            return s
        end
    end
    return nil
end
-- MovementSpeedMultiplier, SprintingSpeedMultiplier, MaxHealth, MaxStamina... GetAttributes() has them all
function Character:GetAttribute(name)
    local s = setWith(self, name)
    return if s then s:Get(name) else nil
end
function Character:SetAttribute(name, value)
    local s = setWith(self, name)
    return if s then s:Set(name, value) else false
end
function Character:GetAttributes()
    local r = {}
    for _, s in sets(self) do
        if s then
            for n, t in s:GetProperties() do
                if t == "GameplayAttributeData" then
                    r[n] = s:Get(n)
                end
            end
        end
    end
    return r
end
function Character:HasTag(tag)
    local a = part(self, "AbilitySystem")
    return a ~= nil and a:Call("GetGameplayTagCount", tag) > 0
end
function Character:GetEyes()
    local r = self:Call("GetActorEyesViewPoint")
    return if r then { at = r.OutLocation, angles = r.OutRotation } else nil
end
function Character:GetBone(name)
    local m = self:Get("Mesh")
    return if m and m:Call("DoesSocketExist", name) then m:Call("GetSocketLocation", name) else nil
end
function Character:GetBones()
    local m = self:Get("Mesh")
    return if m then m:Call("GetAllSocketNames") else {}
end
function Character:GetStability()
    return askPart(self, "StabilityComponent", "GetCurrentStability", 0)
end
function Character:GetShield()
    return askPart(self, "HealthComponent", "GetCurrentShield", 0)
end
function Character:IsMoving()
    return self:Call("IsMoving") == true
end
function Character:IsCrouched()
    return self:Call("IsCrouched") == true
end
function Character:IsSprinting()
    return self:Call("IsSprinting") == true
end
local function legs(e)
    return e:Get("CharacterMovement")
end
function Character:IsOnGround()
    return legs(self):Get("MovementMode") == "MOVE_Walking"
end
function Character:SetScale(k)
    self:Call("SetActorScale3D", if type(k) == "number" then Vector(k, k, k) else k)
    return true
end
function Character:SetGravityScale(k)
    return legs(self):Set("GravityScale", k)
end
function Character:GetWeapon()
    return askPart(self, "EquipmentComponent", "GetMainHandItem", nil)
end
function Character:SetAnimSpeed(k)
    local m = self:Get("Mesh")
    return if m then m:Set("GlobalAnimRateScale", k) else false
end

local function power(p, name, ...)
    return engine("power", p.id, name, ...) == true
end
local function bag(p)
    return p:Get("InventoryComponent")
end
local function gun(p)
    local w = p:GetWeapon()
    return if w and w:Call("UsesAmmo") then w else nil
end
function Player:GetState()
    return engine("state", self.id, "")
end
function Player:GetStamina()
    return askPart(self, "StaminaComponent", "GetCurrentStamina", 0)
end
function Player:GetMaxStamina()
    return askPart(self, "StaminaComponent", "GetMaxStamina", 0)
end
function Player:SetStamina(n)
    return self:SetAttribute("Stamina", n)
end
function Player:SetSpeedScale(k)
    return self:SetAttribute("MovementSpeedMultiplier", k)
end
function Player:IsAiming()
    return self:Call("IsAiming") == true
end
function Player:GetAim(range)
    local e = self:GetEyes()
    return if e then TraceEntity(e.at, e.at + e.angles:ToForward() * (range or 10000), self) else nil
end
function Player:GetArea()
    return askPart(self, "LocationComponent", "GetLocationName", "") or ""
end
function Player:GetAmmo(type)
    return bag(self):Call("GetAmmoCount", type)
end
function Player:GetAmmoType()
    local w = gun(self)
    return if w then w:Call("GetAmmoType") else nil
end
function Player:GiveAmmo(type, n)
    bag(self):Call("GiveAmmo", type, n)
    return true
end
function Player:TakeAmmo(type, n)
    return bag(self):Call("TakeAmmo", type, n)
end
function Player:GetClip()
    local w = gun(self)
    return if w then w:Call("GetCurrentAmmo", true) else nil
end
function Player:GetClipSize()
    local w = gun(self)
    return if w then w:Call("GetAmmoCapacity", true) else nil
end
function Player:GetWeight()
    return bag(self):Call("GetCarriedWeight")
end
function Player:GetMaxWeight()
    return bag(self):Call("GetMaxCarryWeight")
end
function Player:SetMaxWeight(n)
    return self:SetAttribute("MaxWeightAttribute", n)
end
function Player:GetKills()
    return self:GetState():Get("NumKills")
end
)lua"
    R"lua(
function Player:GetDeaths()
    return self:GetState():Get("NumDeaths")
end
function Player:GetPing()
    return self:GetState():Call("GetPingInMilliseconds")
end
function Player:GetSupplies()
    return self:GetState():Get("Supplies.NormalSupplies")
end
function Player:SetSupplies(n)
    return self:GetState():Set("Supplies.NormalSupplies", n)
end
function Player:GetScore()
    return askPart(self, "ScoreComponent", "GetTotalScore", 0)
end
function Player:AddScore(kind, n)
    local c = part(self, "ScoreComponent")
    if not c then
        return false
    end
    c:Call("IncrementCount", kind, n or 1)
    return true
end
function Player:IsExtracted()
    return self:GetState():Get("bIsExtracted")
end
function Player:Extract()
    helper("KGameplayStatics.ExtractPlayer", { Player = self })
    return true
end
function Player:SetGod(on)
    return self:Set("bCanBeDamaged", not on)
end
function Player:SetNoTarget(on)
    return power(self, if on then "Cheat_IgnorePlayer" else "Cheat_UnIgnorePlayer")
end
function Player:ToggleInfiniteAmmo()
    return power(self, "Cheat_InfiniteAmmo")
end
function Player:ToggleInfiniteStamina()
    return power(self, "Cheat_InfiniteStamina")
end
function Player:ToggleBottomlessClip()
    return power(self, "Cheat_BottomlessAmmo")
end
function Player:ToggleFly()
    return power(self, "DebugToggleFly")
end
function Player:ToggleGhost()
    return power(self, "DebugToggleGhost")
end
function Player:Craft(recipe, level)
    return power(self, "Cheat_CraftItem", recipe, level or 1)
end
function Player:GiveSkill(name)
    return power(self, "GivePlayerSkill", name)
end
function Player:Attach(name)
    return power(self, "DebugAddAttachment", name)
end
function Player:Unattach(name)
    return power(self, "DebugRemoveAttachment", name)
end
function Player:AddTag(tag)
    return power(self, "ApplyGameplayTag", tag)
end
function Player:RemoveTag(tag)
    return power(self, "RemoveGameplayTag", tag)
end
function Player:RechargeFlashlight(part)
    return power(self, "Cheat_RechargeEquippedFlashlight", part or 1)
end
function Player:SetBloody(amount)
    local c = part(self, "BloodComponent")
    if not c then
        return false
    end
    c:Call("ClearBlood")
    if amount > 0 then
        c:Call("AddBloodiness", amount)
    end
    return true
end
function Player:SetMoveLock(on)
    self:Call(if on then "LockMovement" else "UnlockMovement")
    return true
end
function Player:SetView(entity, seconds)
    self:GetController():Call("SetViewTargetWithBlend", entity or self, seconds or 0)
    return true
end
function Player:Shake(cls, scale)
    self:GetController():Call("ClientStartCameraShake", cls, scale or 1)
    return true
end

local function mind(z, name, ...)
    local c = z:GetController()
    if not c then
        return false
    end
    c:Call(name, ...)
    return true
end
function Zombie:MoveTo(at, near)
    return mind(self, "MoveToLocation", at, near or 50)
end
function Zombie:Follow(who, near)
    return mind(self, "MoveToActor", who, near or 50)
end
function Zombie:Stop()
    return mind(self, "StopMovement")
end
function Zombie:GetSpeed()
    return legs(self):Get("MaxWalkSpeed")
end
function Zombie:SetCrawler(on)
    local c = self:GetComponent("KZombieComponent")
    if not c then
        return false
    end
    c:Call("SetState", if on == false then "Normal" else "Crawler")
    return true
end

local Door, Panel, Generator, Objective =
    class(Entity, Entity.__tostring),
    class(Entity, Entity.__tostring),
    class(Entity, Entity.__tostring),
    class(Entity, Entity.__tostring)
local function hinge(d)
    return d:Get("Openable")
end
function Door:IsOpen()
    return hinge(self):Call("IsOpen")
end
function Door:IsLocked()
    return hinge(self):Call("IsLocked")
end
function Door:GetOpening()
    return hinge(self):Call("GetOpenPercentage")
end
function Door:SetOpening(part)
    hinge(self):Call("SetTargetPercentage", part)
end
function Door:Open(by)
    hinge(self):Call("Open", by)
end
function Door:Close(by)
    hinge(self):Call("Close", by)
end
function Door:Toggle(by)
    hinge(self):Call("Toggle", by)
end
function Door:Lock()
    hinge(self):Call("Lock")
end
function Door:Unlock(by)
    hinge(self):Call("Unlock", by)
end
function Door:HasPlanks()
    return self:Call("HasPlanks")
end
function Door:SetUnbreakable(on)
    return self:Set("bCanTakeDamage", not on)
end
function Panel:IsPowered()
    return self:Call("IsPowerEnabled")
end
function Panel:AddFuse(by, socket)
    self:Call("InsertPullout", by, socket or 0)
end
function Panel:RemoveFuse(by, socket)
    self:Call("RemovePullout", by, socket or 0)
end
function Generator:IsPowered()
    return self:Get("bIsPowered")
end
function Generator:SetPower(on)
    if self:IsPowered() ~= on then
        self:Call("TogglePower")
    end
end
function Objective:IsActive()
    return self:Call("IsActive")
end
function Objective:IsComplete()
    return self:Call("IsComplete")
end
function Objective:Start()
    self:Call("SetActive", true, false, false)
end
function Objective:Complete()
    self:Call("SetActive", false, true, true)
end
function Objective:Stop()
    self:Call("SetActive", false, true, false)
end
local function as(cls, l)
    for i, e in l do
        l[i] = new(cls, e:_ref())
    end
    return l
end
function GetDoors()
    return as(Door, FindActors("KDoorBase"))
end
function GetDoorsNear(at, radius)
    return as(Door, GetActorsNear("KDoorBase", at, radius))
end
function GetWindows()
    return FindActors("KWindow")
end
function GetPowerPanels()
    return as(Panel, FindActors("PowerPanelBase"))
end
function GetGenerators()
    return as(Generator, FindActors("KGeneratorBase"))
end
function GetObjectives()
    return as(Objective, FindActors("KWorldObjective"))
end
function Explode(entity)
    local c = entity:GetComponent("KExplosiveComponent")
    if not c then
        return false
    end
    c:Call("DetonateExplosiveImmediate")
    return true
end

local function host(name, ...)
    return engine("power", 1, name, ...) == true
end
function FinishObjective()
    return host("Cheat_FinishCurrentQuest")
end
function CallExtraction()
    return host("ActivateExtractionVehicle")
end
function CallAirDrop()
    return host("CheatSpawnAirDrop")
end
function ToggleDay()
    return host("ToggleDay")
end
function PlaySubtitle(name)
    return host("Subtitle_TriggerForName", name)
end
function AddDifficulty(name)
    return host("GiveDifficultyModifier", name)
end
function SetGlobalAttribute(name, value, mode)
    if not N.kick then
        error("SetGlobalAttribute: only for server scripts", 0)
    end
    if name == nil then
        return engine("global_set", 0, "") == true
    end
    return engine("global_set", 0, tostring(name), value, mode) == true
end
function GetGlobalAttributes()
    if not N.kick then
        error("GetGlobalAttributes: only for server scripts", 0)
    end
    return engine("global_get", 0, "") or {}
end
function SetMemory(name, on)
    return host(if on == false then "ForgetGlobalMemory" else "RegisterGlobalMemory", name)
end
function GetTimeLeft()
    return GetGameState():Get("RemainingTime")
end
function SetTimeLeft(seconds)
    return GetGameState():Set("RemainingTime", seconds)
end
function SetTimerPaused(on)
    return GetGameState():Set("bTimerPaused", on)
end
function SetRespawns(on)
    return GetGameState():Set("bNewRespawnsAllowed", on)
end
function GetMatchState()
    return GetGameMode():Call("GetMatchState")
end
function GetMatchTime()
    return GetGameMode():Call("GetMatchDuration")
end
function GetZombieManager()
    return FindActor("KZombieManager")
end
function SetZombieSpawnRate(rate)
    local z = GetZombieManager()
    return if z then z:Set("SpawnRate", rate) else false
end
local scales = {}
function SetDamageScale(who, k)
    if not next(scales) then
        On("player_hurt", function(e)
            e.damage *= scales.players or 1
        end)
        On("zombie_hurt", function(e)
            e.damage *= scales.zombies or 1
        end)
    end
    scales[who] = k
end

local function fogs()
    return FindComponents("ExponentialHeightFogComponent")
end
function GetFog()
    local c = fogs()[1]
    return if c then c:Get("FogDensity") else nil
end
function SetFog(density, color)
    local l = fogs()
    for _, c in l do
        c:Call("SetFogDensity", density)
        if color then
            c:Call("SetFogInscatteringColor", color)
        end
    end
    return #l > 0
end
function SetSun(intensity, color, angles)
    local l = FindActors("DirectionalLight")
    for _, a in l do
        local c = a:Get("LightComponent")
        if not c then
            continue
        end
        if intensity then
            c:Call("SetIntensity", intensity)
        end
        if color then
            c:Call("SetLightColor", color, true)
        end
        if angles then
            a:SetAngles(angles.x, angles.y)
        end
    end
    return #l > 0
end
)lua"
R"lua(
local Chain = class(nil, function()
    return "objective chain"
end)
local Step = class(nil, function(s)
    return s.title
end)
local listen
do
    -- leftovers of a map that never shipped: an objective line and nothing else.
    local folder, spare = "/Game/Maps/HospitalMap/TestmapQuest/", {}
    for _, n in { "Q_EntranceWing_Enter", "Q_EntranceWing_01", "Q_ClueWing_02", "Q_ClueWing_03", "Q_LockdownWing_02", "Q_LockdownWing_03", "Q_Ward01_ClueYellow", "Q_Ward02_ClueYellow", "Q_Ward03_ClueYellow", "Q_YellowWing_RoomScanner_01", "Q_YellowWing_Interact_RoomScanner_01", "Q_YellowWing_Interact_RoomScanner_02", "Q_YellowWing_Interact_RoomScanner_03", "Q_YellowWing_CollectInteract_RoomScanner_01", "Q_YellowWing_CollectInteract_RoomScanner_02", "Q_YellowWing_CollectInteract_RoomScanner_03" } do
        spare[n] = folder .. n .. "." .. n
    end
    local words = { NotStarted = "waiting", InProgress = "active", Success = "done", Failed = "failed" }
    local skips, after, taps = {}, {}, {}
    local function base(path)
        return string.match(path or "", "([^%./]+)$") or ""
    end
    local function quests()
        local m = FindActor("KQuestManager")
        return m and m:Get("GlobalQuestComponent"), m
    end
    local function lines(quest)
        local l = {}
        for _, s in quest:Get("SubScripts") or {} do
            if s:IsA("KQuestScript_Objective") then
                for _, f in s:Get("PostedObjectiveLogFiles") or {} do
                    table.insert(l, f)
                end
            end
        end
        return l
    end
    -- every step of the map with its asset, also those in groups that did not start yet
    local function walk(fn)
        local all, m = quests()
        local root = all and m:Call("GetMainQuest")
        local function into(group, deep)
            for _, n in group:Call("GetAllQuestNodes") or {} do
                local a = n:Get("QuestAsset")
                if a then
                    fn(a, group, all)
                    if deep < 8 and a:IsA("QuestGroup") then
                        into(a, deep + 1)
                    end
                end
            end
        end
        if root then
            into(root, 0)
        end
    end
    local function find(name)
        local hit, all
        name = string.lower(tostring(name))
        walk(function(a, _, c)
            if string.lower(a:GetName()) == name then
                hit, all = a, c
            end
        end)
        if not hit then
            error("no step called " .. name, 0)
        end
        return hit, all, words[all:Call("GetQuestState", hit)] or "waiting"
    end

    local function forget(path)
        local all = quests()
        local l = {}
        for _, q in all and all:Get("CompletedQuests") or {} do
            if base(q.Quest) ~= base(path) then
                table.insert(l, q)
            end
        end
        if all then
            all:Set("CompletedQuests", l)
        end
    end
    local function letgo(wait)
        if wait then
            engine("letgo", taps.finish, "", wait)
        end
    end
    -- the line can turn up a bit after its quest
    local function show(s)
        if s.state ~= "active" or s.max < 2 or not s._quest:IsValid() then
            return
        end
        local l = lines(s._quest)[1]
        if not l then
            After(0.1, function()
                show(s)
            end)
            return
        end
        l:Set("TrackingMaximum", s.max)
        l:Set("TrackingCount", s.count)
        l:Call("OnRep_TrackingCount")
    end
    local begin
    local function finish(s, how)
        if s.state == "done" or s.state == "failed" then
            return false
        end
        local quest = s._quest
        s.state = if how == "Success" then "done" else "failed"
        if quest and quest:IsValid() then
            engine("mine", quest.id, "", 0)
            quest:Call("FinishQuest", how)
        end
        s._quest = nil
        if s._over then
            s._over()
        end
        return true
    end
    function begin(s)
        if s.state ~= "waiting" then
            return
        end
        local all = quests()
        local fresh, used = {}, {}
        for _, path in if all then spare else {} do
            local state = all:Call("GetQuestState", path)
            if state ~= "InProgress" then
                table.insert(if state == "NotStarted" then fresh else used, path)
            end
        end
        for _, path in used do
            table.insert(fresh, path)
        end
        for _, path in fresh do
            forget(path)
            engine("dress", 0, path, {
                DisplayedObjective = s.title,
                bIsOptionalObjective = false,
                ProgressionType = if s.max > 1 then "AbsoluteValues" else "SingleCompletion",
                bUseExistingRegisteredMemoryAmount = false,
                bManualEdit_MaxCount = true,
                Tracking_MaxCount = s.max,
            })
            local r = all:Call("BP_StartQuest", path)
            local quest = r and r.bStarted and r.Quest
            if not quest then
                continue
            end
            s.state, s._quest = "active", quest
            engine("mine", quest.id, "", taps.finish)
            show(s)
            if s._start then
                run(s._start, s)
            end
            return
        end
        fault("no room for another objective")
        finish(s, "Failed")
    end
    local function make(o)
        if type(o) ~= "table" or type(o.title) ~= "string" then
            error("an objective needs a title", 0)
        end
        if o.start ~= nil then
            need(o.start, "start")
        end
        local s = new(Step, 0)
        s.title, s.max, s.count = o.title, math.max(1, tonumber(o.count) or 1), 0
        s.state, s._start = "waiting", o.start
        return s
    end

    -- the ones that wait for this step, one by one. the game goes on after the last
    local function queue(l, wait)
        local s = table.remove(l, 1)
        while s and s.state ~= "waiting" do
            s = table.remove(l, 1)
        end
        if not s then
            letgo(wait)
            return
        end
        s._over = function()
            s._over = nil
            After(0, function()
                queue(l, wait)
            end)
        end
        begin(s)
    end
    local function watchEnd()
        taps.finish = taps.finish
            or HookFunction("QGNode_QuestBase", "OnQuestFinished", function(c)
                local a = c.entity:Get("QuestAsset")
                local name = if a then a:GetName() else ""
                if hooks.step_end then
                    tell("step_end", { name = "step_end", step = name, value = words[c.args.Result] or "failed" })
                end
                local l = after[string.lower(name)]
                if not l then
                    return
                end
                after[string.lower(name)] = nil
                local wait = engine("hold", taps.finish, "")
                After(0, function()
                    queue(l, wait)
                end)
                return wait ~= nil
            end)
    end
    local function watchStart()
        taps.start = taps.start
            or HookFunction("QuestManager", "OnQuestStarted_Internal", function(c)
                local path = c.args.Quest.AssetPath.AssetPath.PackageName
                local name = base(path)
                if spare[name] then
                    return
                end
                if skips[string.lower(name)] then
                    skips[string.lower(name)] = nil
                    local all = quests()
                    all:Call("FinishQuest", path, "Success")
                end
                if hooks.step_start then
                    tell("step_start", { name = "step_start", step = name })
                end
            end)
    end
    function listen(name)
        if name == "step_start" then
            watchStart()
        elseif name == "step_end" then
            watchEnd()
        end
    end

    function Step:IsActive()
        return self.state == "active"
    end
    function Step:SetCount(n)
        self.count = Clamp(math.floor(n), 0, self.max)
        show(self)
    end
    function Step:Complete()
        return finish(self, "Success")
    end
    function Step:Fail()
        return finish(self, "Failed")
    end

    function Chain:GetSteps()
        local l = {}
        walk(function(a, group, all)
            if a:IsA("QuestGroup") then
                return
            end
            local title = ""
            for _, s in a:Get("SubScripts") or {} do
                if s:IsA("KQuestScript_Objective") then
                    title = s:Get("Objective.DisplayedObjective") or ""
                end
            end
            table.insert(l, {
                name = a:GetName(),
                group = group:GetName(),
                title = title,
                state = words[all:Call("GetQuestState", a)] or "waiting",
            })
        end)
        return l
    end
    function Chain:Skip(name)
        local a, all, state = find(name)
        if state == "active" then
            all:Call("FinishQuest", a, "Success")
        elseif state == "waiting" then
            skips[string.lower(a:GetName())] = true
            watchStart()
        else
            return false
        end
        return true
    end
    function Chain:Add(o)
        local s = make(o)
        watchEnd()
        After(0, function()
            begin(s)
        end)
        return s
    end
    function Chain:InsertAfter(name, o)
        local s = make(o)
        local a, _, state = find(name)
        if state == "done" or state == "failed" then
            return nil
        end
        watchEnd()
        local key = string.lower(a:GetName())
        after[key] = after[key] or {}
        table.insert(after[key], s)
        return s
    end
end
function GetObjectiveChain()
    if not N.kick then
        error("GetObjectiveChain: only for server scripts", 0)
    end
    return if FindActor("KQuestManager") then new(Chain, 0) else nil
end
)lua"
R"lua(
local watching = {}
local states = {
    player_down = {
        "players",
        function(p)
            return p:IsDowned()
        end,
    },
    player_extract = {
        "players",
        function(p)
            return p:IsExtracted()
        end,
    },
    player_infected = {
        "players",
        function(p)
            return p:IsInfected()
        end,
    },
    player_crouch = {
        "players",
        function(p)
            return p:IsCrouched()
        end,
    },
    player_sprint = {
        "players",
        function(p)
            return p:IsSprinting()
        end,
    },
    player_area = {
        "players",
        function(p)
            return p:GetArea()
        end,
    },
    player_weapon = {
        "players",
        function(p)
            local w = p:GetWeapon()
            return if w then w:GetClass() else nil
        end,
    },
    door_open = {
        GetDoors,
        function(d)
            return d:IsOpen()
        end,
    },
    door_lock = {
        GetDoors,
        function(d)
            return d:IsLocked()
        end,
    },
    power = {
        GetPowerPanels,
        function(p)
            return p:IsPowered()
        end,
    },
    objective_active = {
        GetObjectives,
        function(o)
            return o:IsActive()
        end,
    },
    objective_complete = {
        GetObjectives,
        function(o)
            return o:IsComplete()
        end,
    },
    match_state = {
        "match",
        function()
            return GetMatchState()
        end,
    },
}
local function watch(name)
    if not states[name] or watching[name] then
        return
    end
    local what, ask = states[name][1], states[name][2]
    local seen, known, things, found, wrong, timer = {}, {}, nil, 0, 0, nil
    watching[name] = true
    timer = Every(if type(what) == "string" then 0.2 else 0.5, function()
        local now = GetTime()
        if what == "players" then
            things = GetPlayers()
        elseif what == "match" then
            things = { false }
        elseif not things or now > found + 10 then
            things = what()
            found = now
        end
        for _, t in things do
            if t and not t:IsValid() then
                continue
            end
            local ok, v = pcall(ask, t)
            if not ok then
                wrong += 1
                if wrong > 5 then
                    Cancel(timer)
                    return
                end
                continue
            end
            local k = if t then t.id else 0
            local was, before = seen[k], known[k]
            seen[k] = v
            known[k] = true
            if before and was ~= v and hooks[name] then
                tell(
                    name,
                    {
                        name = name,
                        player = if what == "players" then t else nil,
                        entity = t or nil,
                        value = v,
                        old = was,
                        text = if v == nil then "" else tostring(v),
                    }
                )
            end
        end
    end)
end
function On(name, fn)
    need(fn, "On")
    name = tostring(name)
    hooks[name] = hooks[name] or {}
    table.insert(hooks[name], fn)
    N.want(name)
    watch(name)
    listen(name)
end
)lua"
