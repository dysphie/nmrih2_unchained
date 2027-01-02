// offsets for NMRiH2-Win64-Shipping.exe, Steam build 27282489 (file version Plague+546650). RVAs change with every
// game patch. the dll checks all of these before touching anything
#pragma once
#include <cstdint>

namespace off {
constexpr uint32_t PeTimestamp = 0xbd057602, SizeOfImage = 0xb636000;

struct Slot {
    uint32_t vtable, offset, expected;
};

constexpr uint32_t MoveVt = 0x9110440;  // UKPlayerMovementComponent (zombies use a different vtable)
constexpr uint32_t CharVt = 0x91ccd80;  // AKPlayerCharacter

constexpr Slot GetGravityZ{MoveVt, 0x4e0, 0x3a2f440};
constexpr Slot DoJump{MoveVt, 0x6e0, 0x5b7da60};
constexpr Slot CalcVelocity{MoveVt, 0x758, 0x3a1b6d0};
constexpr Slot GetAirControl{MoveVt, 0x7f0, 0x5b80a20};
constexpr Slot ControlledCharacterMove{MoveVt, 0x820, 0x3a24440};
constexpr Slot PerformMovement{MoveVt, 0xa30,
                               0x5b8f100};  // every step of a player, on their PC and again on the server
constexpr Slot EngineTick{0x9044dd0, 0x2f0, 0x3c29920};  // UGameEngine::Tick(float, bool), of GEngine: once a frame
constexpr Slot Jump{CharVt, 0x8f0, 0x39b48c0};
constexpr Slot StopJumping{CharVt, 0x8f8, 0x39c37c0};
// UKGameplayChatComponent::SendMessage(const FString&)
constexpr Slot SendChat{0x9069978, 0x4e0, 0x5cf64a0};
// Hint widget that assumes the HUD has a KHintPromptHUDComponent; local games may not have one.
constexpr Slot HintConstruct{0x9350868, 0x610, 0x5f7ae60};
constexpr uint32_t HintSuperConstruct = 0x55eb670, HintComponentClass = 0x5f5bd70, FindHudComponent = 0x55ea9f0;
constexpr int HintCached = 0x448, HintComponentData = 0x140;
constexpr uint32_t GetMaxSpeedSlot = 0x4e8;  // we call it and leave it unhooked

// Local hosting. GEngine and UEngine::GameViewport, FName(const char*, EFindName),
// UGameplayStatics::OpenLevel(context, FName, bAbsolute, FString options)
constexpr uint32_t GEngine = 0xa8a7078, GameViewport = 0xc38, FNameCtor = 0x1356e50, OpenLevel = 0x3c66fe0;

// FCoreDelegates::MountPak and what the game binds to it: FPakPlatformFile::HandleMountPakDelegate(FString&, int32)
constexpr uint32_t MountPakDelegate = 0xa61b4c8, MountPak = 0x237a940;

// Arena building
constexpr uint32_t WorldFromContext = 0x4401680, SpawnParamsCtor = 0x434fab0, SpawnActor = 0x3dd0cc0,
                   FinishSpawning = 0x37dd8d0, StaticLoadObject = 0x15a03c0, StaticMeshClass = 0x4250380,
                   MaterialClass = 0x376f830, MeshActorClass = 0x4262960;
constexpr int ComponentLocation = 0x210, MeshComponent = 0x2c0;  // AStaticMeshActor
constexpr int VtTeleportTo = 0x5f8, VtSetMobility = 0x5e0, VtSetMaterial = 0x6a0, VtSetStaticMesh = 0xae0;

// Custom models (SetPlayerModel)
constexpr uint32_t ProcMeshClass = 0x6552d50, CreateSection = 0x6557880, UpdateSection = 0x655ec50,
                   SkinnedMeshClass = 0x379a200, NewObject = 0x13e13d0, PostCreateComponent = 0x37e91f0,
                   FinishAddComponent = 0x37dd7a0, SetOwnerNoSee = 0x3aa76f0, SetOnlyOwnerSee = 0x3aa7650,
                   GetBoneIndex = 0x3ad6210, SetMidVector = 0x3e32e60, LineTrace = 0x3d3c470;
constexpr int VtGetSocketTransform = 0x508, VtCreateMid = 0x6c0, VtSetViewTarget = 0xd60 /* APlayerController */,
              VtTickEnabled = 0x410 /* components */;
constexpr int ObjectName = 0x18, ObjectClass = 0x10, ObjectOuter = 0x20, ClassChain = 0x30, ClassDepth = 0x38;
constexpr int ActorHidden = 0x60 /* 0x80 */, RootComponent = 0x1c0, AttachChildren = 0xe8, ComponentToWorld = 0x1f0,
              OwnerSeeFlags = 0x27d /* 1 NoSee, 2 OnlySee */, AnimTickOption = 0x7e4, CharacterMesh = 0x340,
              Mesh1P = 0xfa8, CharacterMovement = 0x348, CapsuleComponent = 0x350, PawnController = 0x2f0,
              ShowMouseCursor = 0x564 /* bit 1 */, ControlRotation = 0x338;

// Textures, materials and moving parts
constexpr uint32_t CreateTexture = 0x42d8830, Malloc = 0x5ee3590, Free = 0x1214d40, MipCtor = 0x42d59d0,
                   BulkLock = 0x142c070, BulkRealloc = 0x142d890, BulkUnlock = 0x142ec50, SetMidTexture = 0x3e32c70,
                   SetMidScalar = 0x3e32450, SetVisibility = 0x3af4750, SetWorldPose = 0x3ae6390,
                   SetCastShadow = 0x3aa5190;
constexpr int TexturePlatformData = 0x160, PlatformMips = 0x18, MipBulk = 0x20, MipBytes = 0x50,
              TextureFlags = 0xd0 /* &1 = NeverStream */, VtUpdateResource = 0x328, VtSetCollisionEnabled = 0x768,
              VtSetCollisionProfile = 0x770, VtDestroyComponent = 0x490;

// Weapons, widgets and calling the engine's own script functions
constexpr Slot WeaponTrace{0x8fa8fd0, 0x758, 0x5b3fb20};  // AKAbilityTargetActor_WeaponTrace: a player fires a shot
constexpr Slot MeleeTraceBegin{0x8fc3a28, 0x2f0,
                               0x5c979c0};  // UKAnimNotifyState_MeleeTrace::NotifyBegin: a swing connects from here on
constexpr uint32_t ObjectiveIndicatorClass = 0x5f5dfe0, ObjectiveLogClass = 0x5f5e5b0, HeightFogClass = 0x373f1b0,
                   SetRenderOpacity = 0x362e460, FindFunction = 0x1570510;
constexpr int VtProcessEvent = 0x260;
// A light that follows the player
constexpr uint32_t PointLightClass = 0x3a662c0, PrimitiveClass = 0x37b7c00, SetLightColor = 0x3aa6d50,
                   UpdateBrightness = 0x3aac330, SetLightShadows = 0x3aa51c0, SetLightingChannels = 0x3aa6fd0;
constexpr int LightIntensity = 0x274, LightChannels = 0x2e9, LightUnits = 0x3b0 /* 1 = candelas */, LightRadius = 0x3bc;

// Console and cheats. Attribute sets: value at +0x38, maximum at +0x48 (each a vtable, base and current value).
constexpr Slot ItemEffect{0x9185b48, 0x2b8,
                          0xc8ab00};  // UKAttributeSet_Item, one per character: values of the item in hand
constexpr int CurrentAmmo = 0x98;
constexpr Slot HealthEffect{0x8fcf330, 0x2b8, 0xc8ab00}, HealthCurrent{0x8fcf330, 0x2c8, 0x5b25a30},
    HealthBase{0x8fcf330, 0x2d8, 0x5b25290};
constexpr Slot StaminaEffect{0x8fdf268, 0x2b8, 0xc8ab00}, StaminaCurrent{0x8fdf268, 0x2c8, 0x5b25e50},
    StaminaBase{0x8fdf268, 0x2d8, 0x5b255d0};
constexpr Slot GlobalCurrent{0x8fcef48, 0x2c8, 0x5b25700}, GlobalBase{0x8fcef48, 0x2d8, 0x1191c90};
constexpr int AttributeProperty = 0x10, PropertyOffset = 0x44, EffectMagnitude = 0x3c;
constexpr uint32_t CheatManagerClass = 0x5cc4b90, SetCanBeDamaged = 0x37ef440, AssetManager = 0x5dd8950,
                   ItemTypes = 0x5dd8df0, ConsoleManager = 0xa5f0368;
constexpr int CheatManager = 0x428, OwnCheatManager = 0x7b0;  // APlayerController
constexpr int VtSuicide = 0x570, VtSpawnItem = 0x600, VtCure = 0x640, VtRecover = 0x660, VtSetStamina = 0x680,
              VtSetHealth = 0x690, VtHeal = 0x6a0, VtHurt = 0x6b0, VtNoTarget = 0x6d0;  // UKCheatManager
constexpr int VtAssetIdList = 0x358, VtConsoleInput = 0xe8, VtConsoleCommand = 0xde8 /* APlayerController */;

// Playing with others. Game modes: asked when somebody connects, gets a controller, is in, and leaves.
constexpr uint32_t GameModesA[] = {0x9063260, 0x9066300, 0x9283000, 0x92960a0}, PreLoginA = 0x5d71af0,
                   LoginA = 0x5d6ab60, PostLoginA = 0x5d716d0, LogoutA = 0x5d6ae30;  // AKGameMode and children
constexpr uint32_t GameModesB[] = {0x9063db8, 0x9064808, 0x9293f90}, PreLoginB = 0x5da7170, LoginB = 0x5da2620,
                   PostLoginB = 0x5da6900, LogoutB = 0x5da2780;      // AKGameModeBase and children
constexpr uint32_t GameModesC[] = {0x9065850}, LogoutC = 0x5da29f0;  // a child of AKGameMode with its own way out
constexpr int VtLeaveMap = 0x850, WorldMode = 0x1a8, WorldNextUrl = 0x820, ModeBits = 0x340, ModeSeamless = 1,
              ModeState = 0x358, MatchTimeLeft = 0x360 /* of WorldMatch */;
constexpr uint32_t LeaveMap = 0x3c28f90 /* AGameMode::StartToLeaveMap */, WaitingPostMatch = 0xa873fc8 /* FName */,
                   ServerTravel = 0x4377460;          // UWorld::ServerTravel(url, absolute, skip notify)
constexpr Slot LoadMap{0x9044dd0, 0x4d8, 0x44087e0};  // UEngine::LoadMap, of GEngine. The old level is still there
constexpr Slot LoadPackage{0x7eb4b78, 0x30, 0x15c2080};  // of the async loader, what soft references go through
constexpr int VtReturnToMenu =
    0xb50;  // APlayerController::ClientReturnToMainMenuWithTextReason, the part that runs on the player's side
constexpr Slot ReturnToMenu{0x9104840, 0xb50, 0x5c23650};  // the same for the player's controller in a match
constexpr int VtPreLogin = 0x860, VtLogin = 0x870, VtPostLogin = 0x878, VtLogout = 0x888, PlayerState = 0x2c8,
              ControllerCharacter = 0x300, ChatComponent = 0x7a8, ComponentOwner = 0xc0;
constexpr Slot ServerChat{0x9069978, 0x4f8, 0x5cf6d00};  // UKGameplayChatComponent::ServerSendMessage, on the server
constexpr int VtClientChat = 0x4e8;                      // ...::ClientReceiveMessage(sender, text, type, opacity)
// The home screen's tab bar (UKTabHeaderWidget): RegisteredTabs, ActiveTabID
constexpr int TabsRegistered = 0x3b0, TabsActive = 0x3c0, EditText = 0x168, TextFont = 0x1d0;
// The skill picker of the CHARACTER page: the panel with its buttons, the list of them, and the one for other
// choices. And the request for the
// retirement rank: KBackendPlayer_Client::QueryRetirementProgress(delegate).
constexpr int PickerPanel = 0x4f8, PickerButtons = 0x500, PickerReroll = 0x510;
constexpr uint32_t QueryRetirement = 0x5e371c0;
// Who the player at this PC is, and the login of an ID: IOnlineIdentity::GetUniquePlayerId and GetUserAccount of the
// publisher's own online layer. And who a player
// state belongs to: a shared pointer, and behind it the kind, for which a table says whether it is one.
constexpr Slot LocalPlayerId{0x8f91850, 0x60, 0x593e4d0}, LoginAccount{0x8f6e6c8, 0x100, 0x5837ed0};
// The scoreboard: the chosen row, the small menu it opened, whose row it is, and one of that menu's buttons.
constexpr int BoardRow = 0x558, BoardPopup = 0x560, RowPlayer = 0x380, ActionsBlock = 0x688,
              MenuUnstuck = 0x420 /* UKInGameMenuWidgetBase */;
constexpr int ButtonStyle = 0x380, ButtonSize = 0x36c;  // UCommonButtonBase: Style, MinWidth and MinHeight
constexpr int StateId = 0x2d8, StateIdKind = 0x2e8, StateBits = 0x2ca, StateSpectator = 2, StateOnlySpectator = 4;
constexpr int ControllerBits = 0x8c0, HasSpawned = 8, FlowDone = 0xd9;  // AKPlayerController, and its intro
constexpr uint32_t PlayerFlow = 0x5c149f0;  // the controller's UKGameMode_PlayerFlowComponent
constexpr uint32_t IdKinds = 0x814d6d0;
// Every web request of the game gets its address here: the platform request's SetURL(const FString&)
constexpr Slot SetRequestUrl{0x7f1c440, 0x68, 0x1a0e270};
// The game's own menus: every live object (chunks of 65536 entries of 0x18 bytes), and the click handler of the two
// buttons on the home screen.
constexpr uint32_t ObjectChunks = 0xa715400, ObjectCount = 0xa715414;
constexpr int TableRows = 0x30;  // UDataTable
constexpr int LayerFilter = 0x38 /* of a DataLayerAsset: 0 everywhere, 1 only players, 2 only servers */,
              PieceOnlyPlayers = 0x58 /* of a WorldPartitionRuntimeCell */;
constexpr int ObjectDead = 0x10200000, ObjectIndex = 0xc;
constexpr Slot DeployClicked{0x9368ab8, 0x538, 0x4d6a910},
    ClearClicked{0x8f0da30, 0x538, 0x4d6a910};              // UCommonButtonBase::HandleButtonClicked
constexpr int SentLayers[] = {0x4d0, 0x4e0, 0x630, 0x640};  // of WorldDataLayers
constexpr Slot LayersProcess{0x89af588, VtProcessEvent, 0x37eacd0};
constexpr uint32_t ChatTag = 0xaade7e0, TextFromString = 0x1254e00, TextToString = 0x1255fd0;

// Fights. ProcessEvent of players and zombies: the game reports deaths through it.
constexpr Slot PickupUse{0x90ff158, 8, 0x5de4b60},
    BonyPickupUse{0x9100a88, 8, 0x5de4b60};  // their interaction interface: used without a named action
constexpr uint32_t PickupUseBase = 0x300, PickupTapAction = 0x458, PickupHoldAction = 0x460;
constexpr Slot PickupEvents{0x90fe9d0, 0x260, 0x37eacd0},
    BonyPickupEvents{0x9100300, 0x260, 0x37eacd0};  // KPickup_Static, KPickup_Skeletal
constexpr int PickupDescriptor = 0x448, PickupInteract = 0x478, PickupName = 0x488, PickupLastOwner = 0x620,
              PickupMesh = 0x928, InteractWays = 0x770,
              InteractKinds = 0x680 /* bits: 2 tap, 4 hold; then the seconds to hold */, ActionKind = 0x40,
              InteractWayAction = 0x28 /* then enabled */, DescName = 0xf8 /* then the description */, DescIcon = 0x188,
              DescWeight = 0x60 /* grams */, WheelScreen = 0x1ad0 /* on the player */, WheelBox = 0x508,
              WheelNow = 0x3d0, WheelSlot = 0x480;
constexpr Slot PlayerEvents{CharVt, 0x260, 0x37eacd0},
    ZombieEvents{0x91cbf40, 0x260, 0x37eacd0};           // the second is AKAICharacter
constexpr Slot DamageTick{0x92727d8, 0x518, 0x5d467d0};  // AKDamageManager::Tick: every hit waits in a list for it
constexpr int HealthComponent = 0x9a0, ObjectFlags = 0x8 /* 0x10 = a class's template */,
              ObjectSerial = 0x10 /* in the object list */;
constexpr int DamageLock = 0x2f8, DamageList = 0x320, DamageSize = 0xb0, DamageTarget = 0xa8, PacketDamage = 0x1c,
              PacketStability = 0x20, PacketLimb = 0x24, PacketReaction = 0x2c, PacketBone = 0x9c, PacketAttack = 0xa5,
              CanBeDamaged = 0x62 /* bit 4 */;

constexpr Slot ChatEvents{0x9069978, 0x260,
                          0x1574680};  // ProcessEvent of UKGameplayChatComponent: what the server says arrives here
// UKBackendCharacter::IsRetirementAvailable as Blueprints call it: level 99 and not retired already
constexpr uint32_t IsRetirementAvailable = 0x5dffe10;
constexpr int FunctionCode = 0xd8 /* of a UFunction */, FrameCode = 0x20 /* of an FFrame */, CharacterRetired = 0x79;
constexpr int FirstPersonType = 0x283;  // 1 what only the player sees of themselves, 2 what others see
constexpr int FontSize = 0x48;          // of a FSlateFontInfo
constexpr int StructSuper = 0x40, StructChildren = 0x48 /* functions; the next one at +0x28 */, StructProperties = 0x50,
              StructSize = 0x58, PropertyNext = 0x18, PropertyName = 0x20, PropertyStruct = 0x70;  // UStruct and FField

// The game's console, and the engine's list of commands
constexpr Slot ConsoleCommand{0x9025fe8, 0x2c0, 0x4316bc0};  // UKConsole
constexpr Slot ConsoleSuggest{0x9025fe8, 0x310, 0x4343750};
constexpr int ConsoleInput = 0x78, ConsoleSuggestions = 0x108, EngineConsoleClass = 0x140, ViewportConsole = 0x40,
              ConsoleTarget = 0x38, ConsoleState = 0xd8, ConsoleIgnores = 0xb0,
              PlayerController = 0x30 /* ULocalPlayer */, GameInstance = 0x80 /* UGameViewportClient */,
              LocalPlayers = 0x38 /* UGameInstance */, VtConsoleOutput = 0x2d0, VtStartTyping = 0x2d8,
              VtConsoleState = 0x398, VtConsoleChar = 0x360, VtConsoleKey = 0x368, VtRegisterCommand = 0x80,
              VtFindCommand = 0xc8;
constexpr int LobbyMaps = 0x5d8, LobbyChoice = 0x510 /* null while the widget is closed */, MapTitle = 0x60,
              PreferenceText = 0x398, PreferenceShown = 0x3d0;  // UKOptionsMenuWidget_PrivateLobbies: the maps on offer
constexpr int RootWidget = 0x30 /* UWidgetTree */, WidgetSlot = 0x30 /* UWidget */;

// A match. The game state of a world, and in it the players, how far it is and what the early ones left.
constexpr int WorldMatch = 0x1b0, MatchPlayers = 0x2d8, MatchState = 0x318, MatchPool = 0x428;
// A player's state: bits (4 alive, 8 extracted, then 4 left early), supplies (then the critical ones), and what the end
// screen adds to the levels: experience, and supplies, critical ones and credits.
constexpr int PlayerBits = 0x3d0, PlayerSupplies = 0x3d4, PlayerCharacterXp = 0x558, PlayerAccountXp = 0x55c,
              PlayerMatchXp = 0x560, PlayerCredits = 0x564;
constexpr int LevelNow = 0x308 /* the difficulty */,
              QuestsDone = 0xf8 /* list of {asset, result}, 0x30 each; result 2 = done */;
// AKPlayerController::ClientSetEndGameProperties on the player's side, and two numbers in what it brings
constexpr Slot EndProperties{0x9104840, 0x10c8, 0x5c24800};
constexpr int EndCharacterXp = 0x14, EndCredits = 0x1c;

// UCharacterMovementComponent
constexpr int UpdatedComponent = 0xc0, Velocity = 0xd8, CharacterOwner = 0x1a0, MovementMode = 0x251,
              Flags309 = 0x309 /* &4 = bForceMaxAccel */, Acceleration = 0x348, AnalogInputModifier = 0x430,
              HasRootMotion = 0xff0;
// ACharacter / AActor
constexpr int LocalRole = 0x170, JumpFlags = 0x460 /* &8 = bPressedJump */, JumpKeyHoldTime = 0x464,
              Mobility = 0x1ab /* USceneComponent */;
}
