// Native fh2utils.* console command bindings for Forgotten Hope 2 mod support.
#ifndef MENU_FH2UTILSCONSOLE_H
#define MENU_FH2UTILSCONSOLE_H
#include "../Core/BuildConfig.h"
#if !DEDICATED
#include <string>
namespace dice { namespace hfe { namespace hud {

struct Fh2Color {
    float r = 1.0f;
    float g = 1.0f;
    float b = 1.0f;
    float a = 1.0f;
};

void registerFh2UtilsConsoleObjects();
void unregisterFh2UtilsConsoleObjects();

// Accessors for Phase 3 wiring (changeColor / minimap config / etc.).
bool fh2UtilsGetColor(const std::string& name, Fh2Color& out);
bool fh2UtilsGetDisableMinimapFrame();
bool fh2UtilsGetRoundMinimapMask();
bool fh2UtilsGetHideTicketsInRoundWonText();
float fh2UtilsGetMinimapRotationSpeed();
float fh2UtilsGetMinimapInterpolationSpeed();
float fh2UtilsGetWeaponScrollMenuDelay();
struct Fh2LeanConfig {
    float maxAngle = 25.0f;
    float changeSpeed = 4.0f;
    float cameraLerpSpeed = 0.3f;
    float cameraRotationAmount = 0.4f;
    float blockRayLength = 0.3f;
    float torsoPivotYOffset = 0.52f;
    float angle3pScale[2][5] = {
        { 0.8f, 0.52f, 0.34f, 0.17f, 0.0f },
        { 0.624f, 0.21f, 0.21f, 0.0f, -0.26f }
    };
};

bool fh2UtilsGetSniperRanging(const std::string& weaponName,
                             std::string& prevOut,
                             std::string& currOut,
                             std::string& nextOut);
bool fh2UtilsGetFireDelayAfterProne(const std::string& weaponName, float& delayOut);
const Fh2LeanConfig& fh2UtilsGetLeanConfig();

} } }
#endif // !DEDICATED
#endif // MENU_FH2UTILSCONSOLE_H
