// Native fh2utils.* console command bindings for Forgotten Hope 2 mod support.
#include "Fh2UtilsConsole.h"
#if !DEDICATED
#include "BF2HudManager.h"
#include "Bf2MenuMapNode.h"
#include "HudColors.h"
#include "../Core/ConsoleObjectBase.h"
#include "../Core/ConsoleObjects.h"
#include "../Core/SettingsRepostitory.h"
#include "../Game/HudInformationLayer.h"
#include "../Game/Main/BF2ClientSeams.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace dice { namespace hfe { namespace world {
void fh2SetActiveZoomFactor(int index, float factor);
void fh2SetActiveAlwaysAllowReload(bool allow);
void fh2SetActiveRoundsPerMinuteAlt(int rpm);
std::string fh2GetActiveFireArmName();
} } }

namespace dice { namespace hfe { namespace hud {
namespace {

struct Fh2UtilsConfig {
    float minimapRotationSpeed = -24.0f;
    float minimapInterpolationSpeed = -10.0f;
    float weaponScrollMenuDelay = 1.0f;
    bool disableMinimapFrame = false;
    bool roundMinimapMask = false;
    bool hideTicketsInRoundWonText = false;
    std::string resetToDefaultsCmd;
    std::string minimapAlphaVar;
    std::string minimapFullyOpenVar;
    std::string secondaryAlphaVar;
    std::map<std::string, Fh2Color> colors;
    std::map<std::string, std::string> toggleSettings;
    std::map<std::string, std::string> chatListSettings;
    struct SniperRangeEntry {
        float pitch = 0.0f;
        std::string label;
    };
    struct SniperRangingConfig {
        std::vector<SniperRangeEntry> entries;
        int currentIndex = 0;
    };
    std::map<std::string, SniperRangingConfig> sniperRanging;
    std::map<std::string, float> fireDelayAfterProne;
    Fh2LeanConfig lean;
    float chatFadeTime = 0.1f;
};

Fh2UtilsConfig& config()
{
    static Fh2UtilsConfig s_cfg;
    return s_cfg;
}

ConsoleObjects::ConsoleObjectList& bindingStorage()
{
    static ConsoleObjects::ConsoleObjectList s_bindings;
    return s_bindings;
}

bool parseBool(const std::string& value)
{
    if (value.empty()) return false;
    if (value == "0" || value == "false" || value == "FALSE" || value == "False") return false;
    return std::atoi(value.c_str()) != 0 || value == "true" || value == "TRUE" || value == "True";
}

float parseFloat(const std::string& value)
{
    return static_cast<float>(std::atof(value.c_str()));
}

void setHudBoolIfRegistered(const char* name, bool value)
{
    if (!g_hudInformationLayer) return;
    HudInformationLayer* const layer =
        static_cast<HudInformationLayer*>(g_hudInformationLayer);
    if (bool* slot = layer->getBoolByName(std::string(name)))
        *slot = value;
}

void applyFh2Color(const std::string& name, const Fh2Color& c)
{
    const meme::Color mc = { c.r, c.g, c.b, c.a };
    if (name == "ScoreboardEnemyDeadTextColor") {
        scoreboardDeadColors[1] = mc;
    } else if (name == "ScoreboardFriendlyDeadTextColor") {
        scoreboardDeadColors[2] = mc;
        scoreboardDeadColors[3] = mc;
    } else if (name == "ScoreboardFriendlyNamesTextColor") {
        scoreboardNameColors[2] = mc;
    } else if (name == "ScoreboardEnemyNamesTextColor") {
        scoreboardNameColors[1] = mc;
        scoreboardNameColors[3] = mc;
    } else if (name == "ScoreboardSquadNamesTextColor") {
        scoreboardSquadColors[1] = mc;
        scoreboardSquadColors[2] = mc;
        scoreboardSquadColors[3] = mc;
    } else if (name == "MinimapFriendlyUnitIconColor") {
        mapObjectColors[2] = mc;
    } else if (name == "CommanderListBoxesColor") {
        commanderCellColors[0] = mc;
    } else if (name == "CommanderListBoxesHighlightedColor") {
        commanderCellColors[1] = mc;
        commanderHighlightColors[1] = mc;
    } else if (name == "CommanderSquadIconColor") {
        commanderSquadIconColors[0] = mc;
        commanderSquadIconColors[1] = mc;
    } else if (name == "OrderMoveColor") {
        mapOrderColors[4] = mc;
    } else if (name == "OrderAttackColor") {
        mapOrderColors[5] = mc;
    } else if (name == "OrderDefendColor") {
        mapOrderColors[6] = mc;
    } else if (name == "OrderRepairColor") {
        mapOrderColors[7] = mc;
    } else if (name == "OrderDestroyColor") {
        mapOrderColors[8] = mc;
    } else if (name == "OrderMineColor") {
        mapOrderColors[9] = mc;
    }
}

class Fh2UtilsBindingBase : public ConsoleObjectBaseImpl {
protected:
    Fh2UtilsBindingBase(const char* objectName, const char* functionName,
                        int minArgs, int maxArgs, const char* returnType = "void")
        : m_hasResult(false)
    {
        m_objectName = objectName;
        m_functionName = functionName;
        m_isDynamic = false;
        m_type = 0;
        m_access = 2;
        m_category = 0;
        m_minNoArgs = minArgs;
        m_maxNoArgs = maxArgs;
        m_returnType = returnType;
        m_hasReturnValue = (std::strcmp(returnType, "void") != 0);
        for (int i = 0; i < maxArgs && i < 8; ++i) {
            m_argTypes[i] = "std::string";
            m_argNeedsConversion[i] = 0;
        }
        bindingStorage().push_back(this);
    }

public:
    bool isObjectActive() const override { return true; }
    std::string getReturnValueAsString() const override { return m_hasResult ? m_result : std::string(); }
    std::string getObjectDeltaAsString() const override { return "No Delta"; }
    bool objectHasRange() const override { return false; }
    std::pair<const void*, const void*> getObjectRange() const override
    { return std::pair<const void*, const void*>(nullptr, nullptr); }
    std::pair<std::string, std::string> getObjectRangeAsString() const override
    { return std::pair<std::string, std::string>(); }
    void checkObjectRange(bool) override {}
    bool objectHasBundledType() const override { return false; }
    std::string getObjectTypeDescription() const override { return ""; }

    void setArgFromString(int index, const std::string& value) override
    {
        if (index >= 1 && index <= 8) {
            m_rawArgs[index - 1] = value;
            m_args[index - 1] = &m_rawArgs[index - 1];
        }
    }

    std::string execute(std::string* args, int count) override
    {
        m_argCount = count;
        for (int i = 0; i < count && i < 8; ++i) {
            m_rawArgs[i] = args ? args[i] : std::string();
            m_args[i] = &m_rawArgs[i];
        }
        executeObjectMethod();
        return getReturnValueAsString();
    }

protected:
    std::string arg(int index) const
    {
        if (index >= 0 && index < m_argCount && index < 8 && m_args[index])
            return *m_args[index];
        return std::string();
    }

    void setResult(const std::string& value)
    {
        m_result = value;
        m_hasResult = true;
        m_hasReturnValue = true;
    }

    std::string m_rawArgs[8];
    std::string m_result;
    bool m_hasResult;
};

class SettingsRepoStringGetBinding final : public Fh2UtilsBindingBase {
public:
    SettingsRepoStringGetBinding()
        : Fh2UtilsBindingBase("fh2utils.settingsRepository", "stringGet", 2, 2, "std::string") {}
    void executeObjectMethod() override
    {
        const std::string key = arg(0);
        const std::string fallback = arg(1);
        std::string value = fallback;
        if (settings) {
            const std::string found = settings->stringGet(key, fallback);
            if (!found.empty())
                value = found;
        }
        setResult(value);
    }
};

class ToggleableHudSettingsBinding final : public Fh2UtilsBindingBase {
public:
    ToggleableHudSettingsBinding()
        : Fh2UtilsBindingBase("fh2utils", "toggleableHudSettings", 2, 2) {}
    void executeObjectMethod() override
    {
        const std::string name = arg(0);
        const std::string val = arg(1);
        config().toggleSettings[name] = val;
        // Only propagate direct boolean show/hide toggles when given a literal 0/1/bool.
        const bool isNumericOrBool = (!val.empty() &&
            ((val[0] >= '0' && val[0] <= '9') || val == "true" || val == "false" ||
             val == "TRUE" || val == "FALSE" || val == "True" || val == "False"));
        if (!isNumericOrBool) return;
        const bool enabled = parseBool(val);
        if (name == "ShowVehicleHud") setHudBoolIfRegistered("FH2VehicleHudShow", enabled);
        else if (name == "ShowAmmoHud") setHudBoolIfRegistered("FH2AmmoCountShow", enabled);
        else if (name == "ShowMinimap") setHudBoolIfRegistered("FH2MinimapShow", enabled);
        else if (name == "ShowCrosshair") setHudBoolIfRegistered("FH2CrosshairShow", enabled);
        else if (name == "ShowServerMessages") setHudBoolIfRegistered("FH2ServerMessagesShow", enabled);
        else if (name == "ShowDeviationInd") setHudBoolIfRegistered("FH2DeviationIndShow", enabled);
    }
};

class BindMinimapAlphaBinding final : public Fh2UtilsBindingBase {
public:
    BindMinimapAlphaBinding()
        : Fh2UtilsBindingBase("fh2utils", "bindMinimapAlphaToVariable", 1, 1) {}
    void executeObjectMethod() override
    { config().minimapAlphaVar = arg(0); }
};

class BindMinimapFullyOpenBinding final : public Fh2UtilsBindingBase {
public:
    BindMinimapFullyOpenBinding()
        : Fh2UtilsBindingBase("fh2utils", "bindMinimapFullyOpenToVariable", 1, 1) {}
    void executeObjectMethod() override
    { config().minimapFullyOpenVar = arg(0); }
};

class CancelSquadOrderBinding final : public Fh2UtilsBindingBase {
public:
    CancelSquadOrderBinding()
        : Fh2UtilsBindingBase("fh2utils", "cancelSquadOrder", 0, 0) {}
    void executeObjectMethod() override
    {
        if (hudManager && hudManager->getMap())
            hudManager->getMap()->clearOrder();
    }
};

class ChangeColorBinding final : public Fh2UtilsBindingBase {
public:
    ChangeColorBinding()
        : Fh2UtilsBindingBase("fh2utils", "changeColor", 2, 5) {}
    void executeObjectMethod() override
    {
        const std::string name = arg(0);
        Fh2Color c;
        if (m_argCount == 2) {
            c.a = parseFloat(arg(1));
        } else {
            if (m_argCount >= 2) c.r = parseFloat(arg(1));
            if (m_argCount >= 3) c.g = parseFloat(arg(2));
            if (m_argCount >= 4) c.b = parseFloat(arg(3));
            if (m_argCount >= 5) c.a = parseFloat(arg(4));
        }
        config().colors[name] = c;
        applyFh2Color(name, c);
    }
};

class DisableMinimapFrameBinding final : public Fh2UtilsBindingBase {
public:
    DisableMinimapFrameBinding()
        : Fh2UtilsBindingBase("fh2utils", "disableMinimapFrame", 1, 1) {}
    void executeObjectMethod() override
    { config().disableMinimapFrame = parseBool(arg(0)); }
};

class SetRoundMinimapMaskBinding final : public Fh2UtilsBindingBase {
public:
    SetRoundMinimapMaskBinding()
        : Fh2UtilsBindingBase("fh2utils", "setRoundMinimapMask", 1, 1) {}
    void executeObjectMethod() override
    { config().roundMinimapMask = parseBool(arg(0)); }
};

class SetMinimapRotationSpeedBinding final : public Fh2UtilsBindingBase {
public:
    SetMinimapRotationSpeedBinding()
        : Fh2UtilsBindingBase("fh2utils", "setMinimapRotationSpeed", 1, 1) {}
    void executeObjectMethod() override
    { config().minimapRotationSpeed = parseFloat(arg(0)); }
};

class SetMinimapInterpolationSpeedBinding final : public Fh2UtilsBindingBase {
public:
    SetMinimapInterpolationSpeedBinding()
        : Fh2UtilsBindingBase("fh2utils", "setMinimapInterpolationSpeed", 1, 1) {}
    void executeObjectMethod() override
    { config().minimapInterpolationSpeed = parseFloat(arg(0)); }
};

class SetWeaponScrollMenuDelayBinding final : public Fh2UtilsBindingBase {
public:
    SetWeaponScrollMenuDelayBinding()
        : Fh2UtilsBindingBase("fh2utils", "setWeaponScrollMenuDelay", 1, 1) {}
    void executeObjectMethod() override
    { config().weaponScrollMenuDelay = parseFloat(arg(0)); }
};

class HideTicketsInRoundWonTextBinding final : public Fh2UtilsBindingBase {
public:
    HideTicketsInRoundWonTextBinding()
        : Fh2UtilsBindingBase("fh2utils", "hideTicketsInRoundWonText", 1, 1) {}
    void executeObjectMethod() override
    { config().hideTicketsInRoundWonText = parseBool(arg(0)); }
};

class SetNodeSecondaryAlphaVarBinding final : public Fh2UtilsBindingBase {
public:
    SetNodeSecondaryAlphaVarBinding()
        : Fh2UtilsBindingBase("fh2utils", "setNodeSecondaryAlphaVariable", 1, 1) {}
    void executeObjectMethod() override
    { config().secondaryAlphaVar = arg(0); }
};

class ResetToDefaultsCmdBinding final : public Fh2UtilsBindingBase {
public:
    ResetToDefaultsCmdBinding()
        : Fh2UtilsBindingBase("fh2utils", "resetToDefaultsCmd", 1, 1) {}
    void executeObjectMethod() override
    { config().resetToDefaultsCmd = arg(0); }
};

class IngameChatListSettingsBinding final : public Fh2UtilsBindingBase {
public:
    IngameChatListSettingsBinding()
        : Fh2UtilsBindingBase("fh2utils", "ingameChatListSettings", 0, 4) {}
    void executeObjectMethod() override
    {
        if (m_argCount >= 2)
            config().chatListSettings[arg(0)] = arg(1);
    }
};

class SetIngameChatFadeTimeBinding final : public Fh2UtilsBindingBase {
public:
    SetIngameChatFadeTimeBinding()
        : Fh2UtilsBindingBase("fh2utils", "setIngameChatListFadeInOutTime", 1, 2) {}
    void executeObjectMethod() override
    { config().chatFadeTime = parseFloat(arg(0)); }
};

std::string toLowerAscii(const std::string& s)
{
    std::string out = s;
    for (size_t i = 0; i < out.size(); ++i) {
        if (out[i] >= 'A' && out[i] <= 'Z') out[i] = static_cast<char>(out[i] - 'A' + 'a');
    }
    return out;
}

class CreateSniperRangingConfigBinding final : public Fh2UtilsBindingBase {
public:
    CreateSniperRangingConfigBinding()
        : Fh2UtilsBindingBase("fh2utils", "createSniperRangingConfig", 2, 3) {}
    void executeObjectMethod() override
    {
        if (arg(0).empty() || arg(1).empty()) return;
        const std::string key = toLowerAscii(arg(0));
        Fh2UtilsConfig::SniperRangingConfig cfg;
        const std::string& spec = arg(1);
        size_t pos = 0;
        while (pos < spec.size()) {
            size_t comma = spec.find(',', pos);
            if (comma == std::string::npos) comma = spec.size();
            const std::string token = spec.substr(pos, comma - pos);
            const size_t colon = token.find(':');
            if (colon != std::string::npos) {
                Fh2UtilsConfig::SniperRangeEntry entry;
                entry.pitch = parseFloat(token.substr(0, colon));
                entry.label = token.substr(colon + 1);
                if (!entry.label.empty()) cfg.entries.push_back(entry);
            }
            pos = comma + 1;
        }
        if (!cfg.entries.empty()) {
            int idx = !arg(2).empty() ? std::atoi(arg(2).c_str()) : 0;
            if (idx < 0) idx = 0;
            if (idx >= static_cast<int>(cfg.entries.size()))
                idx = static_cast<int>(cfg.entries.size()) - 1;
            cfg.currentIndex = idx;
            config().sniperRanging[key] = cfg;
        }
    }
};

class SniperSaveScriptBinding final : public Fh2UtilsBindingBase {
public:
    SniperSaveScriptBinding()
        : Fh2UtilsBindingBase("fh2utils", "sniperSaveScript", 1, 1) {}
    void executeObjectMethod() override {}
};

class SetZoomFactorBinding final : public Fh2UtilsBindingBase {
public:
    SetZoomFactorBinding()
        : Fh2UtilsBindingBase("fh2utils", "zoom.setZoomFactor", 2, 2) {}
    void executeObjectMethod() override
    {
        if (arg(0).empty() || arg(1).empty()) return;
        world::fh2SetActiveZoomFactor(std::atoi(arg(0).c_str()), parseFloat(arg(1)));
    }
};

class AlwaysAllowReloadBinding final : public Fh2UtilsBindingBase {
public:
    AlwaysAllowReloadBinding()
        : Fh2UtilsBindingBase("fh2utils", "ammo.alwaysAllowReload", 1, 1) {}
    void executeObjectMethod() override
    { world::fh2SetActiveAlwaysAllowReload(parseBool(arg(0))); }
};

class RoundsPerMinuteAltBinding final : public Fh2UtilsBindingBase {
public:
    RoundsPerMinuteAltBinding()
        : Fh2UtilsBindingBase("fh2utils", "fire.roundsPerMinuteAlt", 1, 1) {}
    void executeObjectMethod() override
    { world::fh2SetActiveRoundsPerMinuteAlt(std::atoi(arg(0).c_str())); }
};

class FireDelayAfterProneBinding final : public Fh2UtilsBindingBase {
public:
    FireDelayAfterProneBinding()
        : Fh2UtilsBindingBase("fh2utils", "fireDelayAfterProne", 1, 1) {}
    void executeObjectMethod() override
    {
        const std::string name = world::fh2GetActiveFireArmName();
        if (!name.empty())
            config().fireDelayAfterProne[toLowerAscii(name)] = parseFloat(arg(0));
    }
};

class LeanMaxAngleBinding final : public Fh2UtilsBindingBase {
public:
    LeanMaxAngleBinding() : Fh2UtilsBindingBase("fh2utils", "leanMaxAngle", 1, 1) {}
    void executeObjectMethod() override { config().lean.maxAngle = parseFloat(arg(0)); }
};
class LeanChangeSpeedBinding final : public Fh2UtilsBindingBase {
public:
    LeanChangeSpeedBinding() : Fh2UtilsBindingBase("fh2utils", "leanChangeSpeed", 1, 1) {}
    void executeObjectMethod() override { config().lean.changeSpeed = parseFloat(arg(0)); }
};
class LeanCameraLerpSpeedBinding final : public Fh2UtilsBindingBase {
public:
    LeanCameraLerpSpeedBinding() : Fh2UtilsBindingBase("fh2utils", "leanCameraLerpSpeed", 1, 1) {}
    void executeObjectMethod() override { config().lean.cameraLerpSpeed = parseFloat(arg(0)); }
};
class LeanCameraRotationAmountBinding final : public Fh2UtilsBindingBase {
public:
    LeanCameraRotationAmountBinding() : Fh2UtilsBindingBase("fh2utils", "leanCameraRotationAmount", 1, 1) {}
    void executeObjectMethod() override { config().lean.cameraRotationAmount = parseFloat(arg(0)); }
};
class LeanBlockRayLengthBinding final : public Fh2UtilsBindingBase {
public:
    LeanBlockRayLengthBinding() : Fh2UtilsBindingBase("fh2utils", "leanBlockRayLength", 1, 1) {}
    void executeObjectMethod() override { config().lean.blockRayLength = parseFloat(arg(0)); }
};
class LeanTorsoPivotYOffsetBinding final : public Fh2UtilsBindingBase {
public:
    LeanTorsoPivotYOffsetBinding() : Fh2UtilsBindingBase("fh2utils", "leanTorsoPivotYOffset", 1, 1) {}
    void executeObjectMethod() override { config().lean.torsoPivotYOffset = parseFloat(arg(0)); }
};
class LeanAngle3pScaleBinding final : public Fh2UtilsBindingBase {
public:
    LeanAngle3pScaleBinding() : Fh2UtilsBindingBase("fh2utils", "leanAngle3pScale", 2, 2) {}
    void executeObjectMethod() override
    {
        const int idx = std::atoi(arg(0).c_str());
        if (idx < 0 || idx > 1) return;
        const std::string& spec = arg(1);
        size_t pos = 0;
        for (int k = 0; k < 5 && pos < spec.size(); ++k) {
            size_t slash = spec.find('/', pos);
            if (slash == std::string::npos) slash = spec.size();
            config().lean.angle3pScale[idx][k] = parseFloat(spec.substr(pos, slash - pos));
            pos = slash + 1;
        }
    }
};

SettingsRepoStringGetBinding g_settingsRepoStringGet;
ToggleableHudSettingsBinding g_toggleableHudSettings;
BindMinimapAlphaBinding g_bindMinimapAlpha;
BindMinimapFullyOpenBinding g_bindMinimapFullyOpen;
CancelSquadOrderBinding g_cancelSquadOrder;
ChangeColorBinding g_changeColor;
DisableMinimapFrameBinding g_disableMinimapFrame;
SetRoundMinimapMaskBinding g_setRoundMinimapMask;
SetMinimapRotationSpeedBinding g_setMinimapRotationSpeed;
SetMinimapInterpolationSpeedBinding g_setMinimapInterpolationSpeed;
SetWeaponScrollMenuDelayBinding g_setWeaponScrollMenuDelay;
HideTicketsInRoundWonTextBinding g_hideTicketsInRoundWonText;
SetNodeSecondaryAlphaVarBinding g_setNodeSecondaryAlphaVar;
ResetToDefaultsCmdBinding g_resetToDefaultsCmd;
IngameChatListSettingsBinding g_ingameChatListSettings;
SetIngameChatFadeTimeBinding g_setIngameChatFadeTime;
CreateSniperRangingConfigBinding g_createSniperRangingConfig;
SniperSaveScriptBinding g_sniperSaveScript;
SetZoomFactorBinding g_setZoomFactor;
AlwaysAllowReloadBinding g_alwaysAllowReload;
RoundsPerMinuteAltBinding g_roundsPerMinuteAlt;
FireDelayAfterProneBinding g_fireDelayAfterProne;
LeanMaxAngleBinding g_leanMaxAngle;
LeanChangeSpeedBinding g_leanChangeSpeed;
LeanCameraLerpSpeedBinding g_leanCameraLerpSpeed;
LeanCameraRotationAmountBinding g_leanCameraRotationAmount;
LeanBlockRayLengthBinding g_leanBlockRayLength;
LeanTorsoPivotYOffsetBinding g_leanTorsoPivotYOffset;
LeanAngle3pScaleBinding g_leanAngle3pScale;

} // namespace

void registerFh2UtilsConsoleObjects()
{
    mainConsoleObjects->registerConsoleObjects(bindingStorage());
}

void unregisterFh2UtilsConsoleObjects()
{
    mainConsoleObjects->unregisterConsoleObjects(bindingStorage());
}

bool fh2UtilsGetColor(const std::string& name, Fh2Color& out)
{
    const auto it = config().colors.find(name);
    if (it == config().colors.end()) return false;
    out = it->second;
    return true;
}

bool fh2UtilsGetDisableMinimapFrame() { return config().disableMinimapFrame; }
bool fh2UtilsGetRoundMinimapMask() { return config().roundMinimapMask; }
bool fh2UtilsGetHideTicketsInRoundWonText() { return config().hideTicketsInRoundWonText; }
float fh2UtilsGetMinimapRotationSpeed() { return config().minimapRotationSpeed; }
float fh2UtilsGetMinimapInterpolationSpeed() { return config().minimapInterpolationSpeed; }
float fh2UtilsGetWeaponScrollMenuDelay() { return config().weaponScrollMenuDelay; }

bool fh2UtilsGetSniperRanging(const std::string& weaponName,
                             std::string& prevOut,
                             std::string& currOut,
                             std::string& nextOut)
{
    const auto it = config().sniperRanging.find(toLowerAscii(weaponName));
    if (it == config().sniperRanging.end() || it->second.entries.empty()) return false;
    const auto& cfg = it->second;
    const int idx = cfg.currentIndex;
    currOut = cfg.entries[idx].label;
    prevOut = (idx > 0) ? cfg.entries[idx - 1].label : std::string();
    nextOut = (idx + 1 < static_cast<int>(cfg.entries.size())) ? cfg.entries[idx + 1].label : std::string();
    return true;
}

bool fh2UtilsGetFireDelayAfterProne(const std::string& weaponName, float& delayOut)
{
    const auto it = config().fireDelayAfterProne.find(toLowerAscii(weaponName));
    if (it == config().fireDelayAfterProne.end()) return false;
    delayOut = it->second;
    return true;
}

const Fh2LeanConfig& fh2UtilsGetLeanConfig() { return config().lean; }

} } }
#endif // !DEDICATED
