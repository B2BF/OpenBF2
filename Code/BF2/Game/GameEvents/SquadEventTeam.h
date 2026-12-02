// [CHOSEN, not recovered] Team check for client squad requests.
//
// Retail passes the team a client names in a squad request straight to SquadManager. A request
// naming a team the sender is not on reaches the other team's squad: the sender lands in that
// squad's member set, or becomes its leader, while their own team and squad say otherwise. Leaving
// and disconnecting then look in the sender's real team, so the entry is never cleared, and the
// squad refuses every later creation until an admin squad reset.

#ifndef GAME_GAMEEVENTS_SQUADEVENTTEAM_H
#define GAME_GAMEEVENTS_SQUADEVENTTEAM_H

#include "../Objects/IPlayer.h"
#include "../../Scene/Object/PlayerManager.h"

namespace dice {
namespace hfe {

// Returns whether the connection's player exists and is currently on team.
inline bool isSenderOnTeam(int connectionId, int team)
{
    world::IPlayer* const sender = world::playerManager->getPlayerFromId(connectionId);
    return sender && sender->getTeam() == team;
}

} // namespace hfe
} // namespace dice

#endif // GAME_GAMEEVENTS_SQUADEVENTTEAM_H
