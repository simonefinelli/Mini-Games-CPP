/**
 * @file core.h
 *
 * @author SimoX
 * @date 2023-08-14
 */

#include <string>
#include "player.h"

#ifndef BATTLESHIP_CORE_H
#define BATTLESHIP_CORE_H

GameData initialize_game();

bool game_is_over(const GameData &gd);

#endif //BATTLESHIP_CORE_H
